#include "PreferredZoomTransition.hpp"
#include <UIViewController.h>
#include "BarItemAccess.hpp"
#include "NavigationItemAccess.hpp"
#include "PresentationControllerFactory.hpp"
#include "PresentationViewAccess.hpp"
#include "LayerAnimationTimeline.hpp"
#include "ModalCurlTransition.hpp"
#include <CADisplayLink.h>
#include <UIPresentationController.h>
#include <UIPopoverPresentationController.h>
#include <UISheetPresentationController.h>
#include <UIPress.h>
#include <UIWindow.h>
#include <DispatchQueue.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <stdexcept>
#include <vector>

using namespace NXKit;

void UIPercentDrivenInteractiveTransition::setCompletionSpeed(double value) {
    if (std::isfinite(value) && value > 0) _completionSpeed = value;
}

namespace {

bool isContextual(UIModalPresentationStyle style) {
    return style == UIModalPresentationStyle::currentContext ||
           style == UIModalPresentationStyle::overCurrentContext;
}

bool isSheet(UIModalPresentationStyle style) {
    return style == UIModalPresentationStyle::automatic ||
           style == UIModalPresentationStyle::pageSheet ||
           style == UIModalPresentationStyle::formSheet;
}

bool coversPresenter(const UIPresentationController& presentation) {
    return presentation.shouldRemovePresentersView() ||
           presentation.presentationStyle() == UIModalPresentationStyle::fullScreen ||
           presentation.presentationStyle() == UIModalPresentationStyle::currentContext;
}

class DefaultPresentationController final : public UIPresentationController {
public:
    DefaultPresentationController(
        const std::shared_ptr<UIViewController>& presentedViewController,
        const std::shared_ptr<UIViewController>& presentingViewController,
        UIModalPresentationStyle style
    ) : UIPresentationController(presentedViewController, presentingViewController),
        _style(style) {}

    [[nodiscard]] UIModalPresentationStyle presentationStyle() const override {
        return _style;
    }

    [[nodiscard]] NXRect frameOfPresentedViewInContainerView() const override {
        const auto presenter = presentingViewController();
        const auto container = containerView();
        if (isContextual(_style) && presenter && container) {
            return Internal::boundsInView(*presenter->view(), container).intersection(container->bounds());
        }
        return UIPresentationController::frameOfPresentedViewInContainerView();
    }

    [[nodiscard]] bool shouldRemovePresentersView() const override {
        const auto presented = presentedViewController();
        return _style == UIModalPresentationStyle::fullScreen &&
            !(presented && presented->preferredTransition() && presented->preferredTransition()->sourceViewProvider());
    }

private:
    UIModalPresentationStyle _style;
};

std::shared_ptr<UIView> modalView(const std::shared_ptr<UIViewController>& controller) {
    if (!controller) return nullptr;
    if (const auto presentation = controller->activePresentationController();
        presentation && presentation->presentedViewController() == controller) {
        if (const auto view = presentation->presentedView()) return view;
    }
    return controller->view();
}

class PresentationTransitionContext final
    : public UIViewControllerContextTransitioning,
      public UIViewControllerTransitionCoordinator,
      public std::enable_shared_from_this<PresentationTransitionContext> {
public:
    using Completion = std::function<void(bool)>;

    PresentationTransitionContext(
        std::shared_ptr<UIView> containerView,
        std::shared_ptr<UIViewController> fromViewController,
        std::shared_ptr<UIViewController> toViewController,
        NXRect fromInitialFrame,
        NXRect fromFinalFrame,
        NXRect toInitialFrame,
        NXRect toFinalFrame,
        bool animated,
        UIModalPresentationStyle presentationStyle,
        Completion completion
    ) : _containerView(std::move(containerView)),
        _fromViewController(std::move(fromViewController)),
        _toViewController(std::move(toViewController)),
        _fromInitialFrame(fromInitialFrame),
        _fromFinalFrame(fromFinalFrame),
        _toInitialFrame(toInitialFrame),
        _toFinalFrame(toFinalFrame),
        _animated(animated),
        _presentationStyle(presentationStyle),
        _completion(std::move(completion)) {}

    [[nodiscard]] std::shared_ptr<UIView> containerView() const override {
        return _containerView;
    }

    [[nodiscard]] std::shared_ptr<UIViewController> viewControllerForKey(
        UITransitionContextViewControllerKey key
    ) const override {
        return key == UITransitionContextViewControllerKey::from
            ? _fromViewController
            : _toViewController;
    }

    [[nodiscard]] std::shared_ptr<UIView> viewForKey(
        UITransitionContextViewKey key
    ) const override {
        const auto controller = key == UITransitionContextViewKey::from
            ? _fromViewController
            : _toViewController;
        return modalView(controller);
    }

    [[nodiscard]] NXRect initialFrameForViewController(
        const std::shared_ptr<UIViewController>& viewController
    ) const override {
        if (viewController == _fromViewController) {
            return _fromInitialFrame;
        }
        if (viewController == _toViewController) {
            return _toInitialFrame;
        }
        return NXRect::null;
    }

    [[nodiscard]] NXRect finalFrameForViewController(
        const std::shared_ptr<UIViewController>& viewController
    ) const override {
        if (viewController == _fromViewController) {
            return _fromFinalFrame;
        }
        if (viewController == _toViewController) {
            return _toFinalFrame;
        }
        return NXRect::null;
    }

    [[nodiscard]] bool isAnimated() const override { return _animated; }
    [[nodiscard]] bool isInteractive() const override { return _interactive; }
    [[nodiscard]] double transitionDuration() const override { return _duration; }
    [[nodiscard]] bool initiallyInteractive() const override { return _initiallyInteractive; }
    [[nodiscard]] double percentComplete() const override {
        if (_timeline) return _timeline->progress();
        return _completed && _didComplete ? 1 : _progress;
    }

    bool animateAlongsideTransition(Animation animations, Animation completion) override {
        if (_animationStarted || _completed) return false;
        if (animations) _alongside.push_back(std::move(animations));
        if (completion) _observers.push_back(std::move(completion));
        return true;
    }

    bool animateAlongsideTransitionInView(const std::shared_ptr<UIView>& view,
                                         Animation animations, Animation completion) override {
        if (view && view != _containerView && !view->isDescendantOf(_containerView)) return false;
        return animateAlongsideTransition(std::move(animations), std::move(completion));
    }

    void notifyWhenInteractionChanges(Animation callback) override {
        if (_interactive && callback) _interactionObservers.push_back(std::move(callback));
    }

    void run(const std::shared_ptr<UIViewControllerAnimatedTransitioning>& animator,
             const std::shared_ptr<UIViewControllerInteractiveTransitioning>& interaction) {
        const auto self = shared_from_this();
        _duration = animator->transitionDuration(self);
        if (!std::isfinite(_duration) || _duration < 0)
            throw std::invalid_argument("A transition animator must return a finite, non-negative duration");
        _interaction = interaction;
        _interactive = _initiallyInteractive = _animated && _duration > 0 && interaction &&
                                               interaction->wantsInteractiveStart();
        _animationStarted = true;
        if (_interactive)
            _timeline = std::make_unique<Internal::LayerAnimationTimeline>(_containerView->layer(), _duration);
        try {
            _runningAnimator = true;
            animator->animateTransition(self);
            _runningAnimator = false;
        } catch (...) {
            _runningAnimator = false;
            _interactive = false;
            _timeline.reset();
            throw;
        }
        auto animations = std::move(_alongside);
        if (!animations.empty() && !_completed) {
            const auto update = [&] { for (const auto& action : animations) action(*this); };
            if (_animated) UIView::animate(_duration, update);
            else update();
        }
        if (_timeline && !_completed) {
            _timeline->capture(_containerView->layer());
            try {
                _interaction->startInteractiveTransition(self);
            } catch (...) {
                _interactive = false;
                _timeline.reset();
                throw;
            }
        } else if (_deferredCompletion) {
            completeTransition(*_deferredCompletion);
        }
    }

    void updateInteractiveTransition(double progress) override {
        if (_interactive && _timeline && std::isfinite(progress)) _timeline->seek(progress);
    }
    void finishInteractiveTransition() override { endInteraction(true); }
    void cancelInteractiveTransition() override { endInteraction(false); }
    void pauseInteractiveTransition() override {
        if (!_settling || !_timeline || _completed) return;
        _settling->invalidate();
        _settling.reset();
        _timeline->seek(_timeline->progress());
        _interactive = true;
        _cancelling = false;
    }

    [[nodiscard]] UIModalPresentationStyle presentationStyle() const override {
        return _presentationStyle;
    }

    [[nodiscard]] bool transitionWasCancelled() const override {
        return _cancelling || (_completed && !_didComplete);
    }

    void completeTransition(bool didComplete) override {
        if (_completed) {
            return;
        }
        if (_runningAnimator) {
            _deferredCompletion = didComplete;
            return;
        }
        if (_interactive) return;

        const auto keepAlive = shared_from_this();
        _completed = true;
        _didComplete = didComplete;
        auto observers = std::move(_observers);
        auto completion = std::move(_completion);
        _completion = nullptr;
        if (completion) {
            completion(didComplete);
        }
        for (const auto& observer : observers) observer(*this);
    }

private:
    void endInteraction(bool finish) {
        if (!_interactive || !_timeline) return;
        _interactive = false;
        _cancelling = !finish;
        const auto callbacks = std::move(_interactionObservers);
        for (const auto& callback : callbacks) callback(*this);
        const auto target = finish ? 1. : 0.;
        const auto remaining = std::abs(target - _timeline->progress());
        if (remaining < .0001) {
            completeInteraction(finish);
            return;
        }
        const auto speed = _interaction->completionSpeed();
        const auto settleDuration = std::clamp(_duration * remaining / (std::isfinite(speed) && speed > 0 ? speed : 1), .06, .65);
        const auto timing = _interaction->timingCurve();
        std::function<double(double)> curve;
        if (timing) curve = [timing](double value) { return timing->at(static_cast<float>(value)); };
        else switch (_interaction->completionCurve()) {
            case UIViewAnimationCurve::easeInOut: curve = CAMediaTimingFunction::easeInOutCubic; break;
            case UIViewAnimationCurve::easeIn: curve = CAMediaTimingFunction::easeInCubic; break;
            case UIViewAnimationCurve::easeOut: curve = CAMediaTimingFunction::easeOutCubic; break;
            case UIViewAnimationCurve::linear: curve = CAMediaTimingFunction::linear; break;
        }
        _timeline->settle(target, 0, settleDuration, std::move(curve));
        const auto weak = weak_from_this();
        const Timer start;
        _settling = std::make_shared<CADisplayLink>([weak, start, settleDuration, finish] {
            const auto context = weak.lock();
            if (!context) return;
            if (Timer() - start < settleDuration * 1000) {
                CALayer::requestFramerate(120);
                return;
            }
            context->_settling->invalidate();
            context->_settling.reset();
            context->completeInteraction(finish);
        });
        CALayer::requestFramerate(120);
    }

    void completeInteraction(bool finish) {
        const auto keepAlive = shared_from_this();
        auto timeline = std::move(_timeline);
        _progress = finish ? 1 : 0;
        if (finish) timeline->complete();
        else timeline->discard();
        completeTransition(finish);
    }

    std::shared_ptr<UIView> _containerView;
    std::shared_ptr<UIViewController> _fromViewController;
    std::shared_ptr<UIViewController> _toViewController;
    NXRect _fromInitialFrame;
    NXRect _fromFinalFrame;
    NXRect _toInitialFrame;
    NXRect _toFinalFrame;
    bool _animated;
    UIModalPresentationStyle _presentationStyle;
    Completion _completion;
    std::shared_ptr<UIViewControllerInteractiveTransitioning> _interaction;
    std::unique_ptr<Internal::LayerAnimationTimeline> _timeline;
    std::shared_ptr<CADisplayLink> _settling;
    std::vector<Animation> _alongside, _observers, _interactionObservers;
    std::optional<bool> _deferredCompletion;
    double _duration = 0, _progress = 0;
    bool _interactive = false, _initiallyInteractive = false, _animationStarted = false;
    bool _runningAnimator = false, _cancelling = false;
    bool _completed = false;
    bool _didComplete = false;
};

class ModalTransitionAnimator final : public UIViewControllerAnimatedTransitioning {
public:
    ModalTransitionAnimator(UIModalTransitionStyle style, bool presenting,
                            const std::shared_ptr<UIViewController>& source)
        : _style(style), _presenting(presenting), _source(source) {}

    [[nodiscard]] double transitionDuration(
        const std::shared_ptr<UIViewControllerContextTransitioning>&
    ) const override {
        switch (_style) {
            case UIModalTransitionStyle::partialCurl: return Internal::modalCurlDuration;
            case UIModalTransitionStyle::flipHorizontal: return .62;
            case UIModalTransitionStyle::coverVertical: return _presenting ? .38 : .28;
            case UIModalTransitionStyle::crossDissolve: return .50;
        }
        return .5;
    }

    void animateTransition(
        const std::shared_ptr<UIViewControllerContextTransitioning>& context
    ) override {
        const auto container = context->containerView();
        const bool animatesToVisible = _presenting;
        const auto transitionKey = _presenting
            ? UITransitionContextViewKey::to
            : UITransitionContextViewKey::from;
        const auto transitionView = context->viewForKey(transitionKey);
        if (!transitionView || !container) {
            context->completeTransition(false);
            return;
        }

        const auto transitionController = context->viewControllerForKey(
            _presenting ? UITransitionContextViewControllerKey::to
                        : UITransitionContextViewControllerKey::from);
        const auto otherController = context->viewControllerForKey(
            _presenting ? UITransitionContextViewControllerKey::from : UITransitionContextViewControllerKey::to);
        const auto source = _source.lock();
        if (context->isAnimated() && !context->isInteractive() && transitionController &&
            Internal::animatePreferredZoom(transitionController, source ? source : otherController, transitionView,
                                           _presenting, [context](bool finished) {
                                               context->completeTransition(finished);
                                           }, true)) return;
        if (_style == UIModalTransitionStyle::coverVertical && context->isAnimated() && !context->isInteractive() &&
            transitionController) {
            const auto popover = std::dynamic_pointer_cast<UIPopoverPresentationController>(
                transitionController->presentationController());
            if (popover && Internal::PresentationViewAccess::animateAnchoredPopover(*popover, _presenting,
                [context](bool finished) { context->completeTransition(finished); })) {
                // This display-link animation owns its overlay until handoff.
                // Serialize early dismissal instead of starting another clock over it.
                if (_presenting) Internal::PresentationViewAccess::disallowPresentationInterruption(*transitionController);
                return;
            }
        }
        if (_style == UIModalTransitionStyle::partialCurl && context->isAnimated() && !context->isInteractive() &&
            Internal::animateModalCurl(container,
                context->viewForKey(_presenting ? UITransitionContextViewKey::from : UITransitionContextViewKey::to),
                _presenting, [context](bool finished) { context->completeTransition(finished); })) return;
        if (_style == UIModalTransitionStyle::flipHorizontal && context->isAnimated() && !context->isInteractive()) {
            const auto from = context->viewForKey(UITransitionContextViewKey::from);
            const auto to = context->viewForKey(UITransitionContextViewKey::to);
            if (from && to) {
                constexpr auto rotation = Internal::PresentationViewAccess::setTransitionRotationY;
                const NXFloat direction = _presenting ? 1 : -1;
                const auto backdrop = new_shared<UIView>(container->bounds());
                backdrop->setBackgroundColor(UIColor::black);
                backdrop->setUserInteractionEnabled(false);
                container->insertSubviewBelow(backdrop, _presenting ? from : to);
                UIView::performWithoutAnimation([&] { rotation(*to, direction * 180); });
                UIView::animate(transitionDuration(context), 0,
                    UIViewAnimationOptions(curveEaseInOut | preferredFramesPerSecond120),
                    [from, to, direction] {
                        rotation(*from, direction * -180);
                        rotation(*to, 0);
                    }, [from, to, backdrop, context](bool finished) {
                        UIView::performWithoutAnimation([&] { rotation(*from, 0); rotation(*to, 0); });
                        backdrop->removeFromSuperview();
                        context->completeTransition(finished);
                    });
                return;
            }
        }
        const bool sheetTransition = transitionController &&
            std::dynamic_pointer_cast<UISheetPresentationController>(
                transitionController->activePresentationController()) != nullptr;
        const auto travel = std::max(0.f, container->bounds().maxY() - transitionView->frame().minY());
        const auto restingTransform = transitionView->transform();
        const auto restingAlpha = transitionView->alpha();
        const auto applyVisibleState = [transitionView, restingTransform, restingAlpha, sheetTransition]() {
            transitionView->setAlpha(restingAlpha);
            Internal::PresentationViewAccess::setTransitionOffsetY(*transitionView, 0);
            if (!sheetTransition) transitionView->setTransform(restingTransform);
        };
        const auto applyHiddenState = [transitionView, travel, restingTransform, style = _style]() {
            switch (style) {
                case UIModalTransitionStyle::coverVertical:
                    Internal::PresentationViewAccess::setTransitionOffsetY(*transitionView, travel);
                    break;
                case UIModalTransitionStyle::flipHorizontal:
                    transitionView->setAlpha(0);
                    transitionView->setTransform(NXAffineTransform::scaleBy(0.01f, 1));
                    break;
                case UIModalTransitionStyle::crossDissolve:
                    transitionView->setAlpha(0);
                    break;
                case UIModalTransitionStyle::partialCurl:
                    transitionView->setAlpha(0);
                    break;
            }
        };

        if (animatesToVisible) {
            applyHiddenState();
        } else if (_style != UIModalTransitionStyle::coverVertical) {
            applyVisibleState();
        }

        const std::function<void()> animations = animatesToVisible
            ? std::function<void()>(applyVisibleState)
            : std::function<void()>(applyHiddenState);
        if (!context->isAnimated()) {
            animations();
            if (!animatesToVisible) {
                applyVisibleState();
            }
            context->completeTransition(true);
            return;
        }

        UIView::animate(
            transitionDuration(context),
            0,
            UIViewAnimationOptions(
                (_presenting && _style == UIModalTransitionStyle::coverVertical ? customEaseOut : curveEaseOut)
                    | preferredFramesPerSecond120
                    | allowUserInteraction
                    | beginFromCurrentState
            ),
            animations,
            [context, applyVisibleState, animatesToVisible](bool finished) {
                if (!animatesToVisible) {
                    UIView::performWithoutAnimation(applyVisibleState);
                }
                context->completeTransition(finished);
            }
        );
    }

private:
    UIModalTransitionStyle _style;
    bool _presenting;
    std::weak_ptr<UIViewController> _source;
};

} // namespace

UIViewController::UIViewController() {
    const auto weakSelf = weak_from_base<UIViewController>();
    registerAction(UIResponderAction {
        .identifier = "UIKit.viewController.dismissPresentation",
        .inputIdentifier = UIResponderActionInputMenu,
        .isEnabled = true,
        .action = UIAction("Dismiss", [weakSelf]() {
            if (const auto self = weakSelf.lock()) {
                self->dismiss(true);
            }
        }),
        .matches = [](const std::shared_ptr<UIPress>& press) {
            return press && press->type() == UIPressType::menu;
        },
        .canPerform = [weakSelf]() {
            if (const auto self = weakSelf.lock()) {
                // Contained children resolve through their container. Only the
                // root controller installed by a presentation owns its default
                // dismissal fallback.
                return self->_parent.expired()
                    && !self->_presentingViewController.expired();
            }
            return false;
        },
        .priority = -100,
    });
}

bool UIViewController::allowsActionDispatch() const {
    return (!_presentedViewController || performsActionsWhilePresentingModally()) &&
           (!_view || _view->allowsActionDispatch());
}

std::shared_ptr<UIResponder> UIViewController::next() {
    if (!_view->_superview.expired()) {
        return _view->_superview.lock();
    }
    return nullptr;
}

std::shared_ptr<UIView> UIViewController::view() {
    loadViewIfNeeded();
    return _view;
}

void UIViewController::setView(std::shared_ptr<UIView> view) {
    if (_view) _view->_parentController.reset();
    _view = std::move(view);
    _view->_parentController = weak_from_this();

    if (traitCollection() != nullptr) {
        const auto previous = _view->_traitCollection;
        _view->_traitCollection = traitCollection();
        _view->traitCollectionDidChange(previous);
    }

    viewDidLoad();
}

bool UIViewController::viewIsLoaded() {
    return _view != nullptr;
}

void UIViewController::loadViewIfNeeded() {
    if (!viewIsLoaded()) {
        loadView();
    }
}

void UIViewController::loadView() {
    auto root = new_shared<UIView>();
    root->setLayoutMargins({0,0,0,0});
    setView(root);
}

void UIViewController::viewWillAppear(bool animated) {
    for (auto& child: _children) {
        DispatchQueue::main()->async([child, animated]() { child->viewWillAppear(animated); });
    }
}

void UIViewController::viewDidAppear(bool animated) {
    for (auto& child: _children) {
        DispatchQueue::main()->async([child, animated]() { child->viewDidAppear(animated); });
    }
}

void UIViewController::viewWillDisappear(bool animated) {
    for (auto& child: _children) {
        DispatchQueue::main()->async([child, animated]() { child->viewWillDisappear(animated); });
    }
}

void UIViewController::viewDidDisappear(bool animated) {
    for (auto& child: _children) {
        DispatchQueue::main()->async([child, animated]() { child->viewDidDisappear(animated); });
    }
}

void UIViewController::addChild(const std::shared_ptr<UIViewController>& child) {
    if (!child) {
        throw std::invalid_argument("UIViewController::addChild requires a non-null child");
    }
    if (child.get() == this) {
        throw std::invalid_argument("A view controller cannot contain itself");
    }
    if (!child->_parent.expired()) {
        throw std::invalid_argument("The child view controller already has a parent");
    }

    for (auto ancestor = shared_from_this(); ancestor; ancestor = ancestor->parent().lock()) {
        if (ancestor == child) {
            throw std::invalid_argument("Adding this child would create a controller hierarchy cycle");
        }
    }

    auto parent = shared_from_this();
    child->willMoveToParent(parent);
    child->_parent = parent;
    _children.push_back(child);

    child->_traitCollection = traitsForChild(child);
    child->traitCollectionDidChange(nullptr);
}

std::shared_ptr<UITraitCollection> UIViewController::overrideTraitCollectionForChild(const std::shared_ptr<UIViewController>& child)const{for(const auto& entry:_childTraitOverrides)if(entry.child.lock()==child)return entry.traits;return nullptr;}
std::shared_ptr<UITraitCollection> UIViewController::traitsForChild(const std::shared_ptr<UIViewController>& child)const{auto override=overrideTraitCollectionForChild(child);if(!override)return _traitCollection;auto base=_traitCollection?_traitCollection:std::make_shared<UITraitCollection>();return base->traitsByApplyingTraits(override);}
void UIViewController::setOverrideTraitCollection(std::shared_ptr<UITraitCollection> traits,const std::shared_ptr<UIViewController>& child){if(!child||child->parent().lock().get()!=this)throw std::invalid_argument("Trait override requires an attached child controller");std::erase_if(_childTraitOverrides,[&](const auto& entry){return entry.child.expired()||entry.child.lock()==child;});if(traits)_childTraitOverrides.push_back({child,traits->copy()});auto previous=child->_traitCollection;child->_traitCollection=traitsForChild(child);child->traitCollectionDidChange(previous);}

void UIViewController::willMoveToParent(const std::shared_ptr<UIViewController>& parent) {
}

void UIViewController::didMoveToParent(std::shared_ptr<UIViewController> parent) {
}

void UIViewController::removeFromParent() {
    if (auto spt = _parent.lock()) {
        spt->_children.erase(std::remove(spt->_children.begin(), spt->_children.end(), shared_from_this()), spt->_children.end());
        std::erase_if(spt->_childTraitOverrides,[&](const auto& entry){return entry.child.expired()||entry.child.lock()==shared_from_this();});
        this->_parent.reset();
        _containerSafeAreaInsets = {};
        invalidateContainerSafeAreaInsets();
        didMoveToParent(nullptr);
    }
}

void UIViewController::setAdditionalSafeAreaInsets(UIEdgeInsets additionalSafeAreaInsets) {
    if (_additionalSafeAreaInsets == additionalSafeAreaInsets) return;
    _additionalSafeAreaInsets = additionalSafeAreaInsets;
    view()->setNeedsUpdateSafeAreaInsets();
}

UIEdgeInsets UIViewController::avoidanceInsets() {
    if (!_view) return {};
    const auto safeArea = _view->safeAreaInsets();
    return {safeArea.top, 0, safeArea.bottom, 0};
}

void UIViewController::setAvoidanceInsetsNeedsUpdate() {
    if (_view) {
        if (const auto window = _view->window()) window->_overlayInsetsNeedUpdate = true;
    }
}

void UIViewController::setViewRespectsSystemMinimumLayoutMargins(bool viewRespectsSystemMinimumLayoutMargins) {
    if (_viewRespectsSystemMinimumLayoutMargins == viewRespectsSystemMinimumLayoutMargins) return;
    _viewRespectsSystemMinimumLayoutMargins = viewRespectsSystemMinimumLayoutMargins;
//    view()->setNeedsUpdateLayoutMargins();
}

void UIViewController::present(const std::shared_ptr<UIViewController>& otherViewController, bool animated, const std::function<void()>& completion) {
    if (!otherViewController) {
        throw std::invalid_argument("UIViewController::present requires a non-null view controller");
    }
    if (!otherViewController->parent().expired()) {
        throw std::invalid_argument(
            "A presented view controller cannot already belong to a parent container"
        );
    }

    const auto sourceViewController = shared_from_this();
    const auto style = otherViewController->modalPresentationStyle();
    if (style == UIModalPresentationStyle::none)
        throw std::invalid_argument("None is an adaptive presentation decision, not a modal presentation style");
    auto presentingViewController = rootVC();
    if (isContextual(style)) {
        for (auto candidate = sourceViewController; candidate; candidate = candidate->parent().lock()) {
            if (candidate->definesPresentationContext()) {
                presentingViewController = candidate;
                break;
            }
        }
    }
    if (presentingViewController == otherViewController) {
        throw std::invalid_argument("A view controller cannot present itself");
    }

    const auto sourceCoordinator = modalTransitionCoordinator();
    const auto targetCoordinator = otherViewController->modalTransitionCoordinator();
    const auto activeCoordinator = sourceCoordinator->_isModalTransitionInFlight
        ? sourceCoordinator
        : (targetCoordinator->_isModalTransitionInFlight
            ? targetCoordinator
            : nullptr);
    if (activeCoordinator) {
        activeCoordinator->enqueueModalOperation({
            PendingModalOperationKind::present,
            sourceViewController,
            otherViewController,
            animated,
            completion,
        });
        return;
    }

    if (presentingViewController->_presentedViewController) {
        // UIKit ignores a presentation request when this controller already
        // owns a presented controller. Treat repeated input the same way
        // instead of terminating an application with an uncaught exception.
        return;
    }
    if (!presentingViewController->_presentingViewController.expired()
        && presentingViewController->modalTransitionStyle()
            == UIModalTransitionStyle::partialCurl) {
        throw std::logic_error(
            "A controller presented with partial curl cannot present another controller"
        );
    }
    if (!otherViewController->_presentingViewController.expired()) {
        throw std::logic_error("The view controller is already being presented");
    }
    if (presentingViewController->_isPerformingModalTransition
        || otherViewController->_isPerformingModalTransition) {
        throw std::logic_error("A modal transition is already in progress");
    }
    if (otherViewController->modalTransitionStyle()
            == UIModalTransitionStyle::partialCurl
        && otherViewController->modalPresentationStyle()
            != UIModalPresentationStyle::fullScreen) {
        throw std::invalid_argument(
            "The partial-curl transition requires full-screen presentation"
        );
    }

    const auto window = presentingViewController->view()->window();
    if (!window) {
        throw std::logic_error(
            "UIViewController::present requires the presenting view to be in a window"
        );
    }
    const auto transitioningDelegate = otherViewController->transitioningDelegate();
    std::shared_ptr<UIPresentationController> presentationController;
    std::shared_ptr<UIViewControllerAnimatedTransitioning> animator;
    std::shared_ptr<UIViewControllerInteractiveTransitioning> interaction;
    if (transitioningDelegate) {
        if (style == UIModalPresentationStyle::custom)
            presentationController = transitioningDelegate->presentationControllerForPresented(
                otherViewController, presentingViewController, sourceViewController);
        animator = transitioningDelegate->animationControllerForPresented(
            otherViewController,
            presentingViewController,
            sourceViewController
        );
        if (animated && animator)
            interaction = transitioningDelegate->interactionControllerForPresentation(animator);
    }

    if (!presentationController && isSheet(style)) {
        presentationController = otherViewController->sheetPresentationController();
    } else if (!presentationController && style == UIModalPresentationStyle::popover) {
        const auto popover = otherViewController->popoverPresentationController();
        popover->setPresentingViewController(presentingViewController);
        const auto traits = window->traitCollection();
        otherViewController->_popoverAdaptationTraits = traits;
        presentationController = popover;
        const auto adaptedStyle = popover->adaptivePresentationStyle(traits);
        if (isSheet(adaptedStyle)) {
            presentationController = popover->adaptiveSheetPresentationController();
            if (const auto observer = popover->delegate()) {
                if (!presentationController->delegate()) presentationController->setDelegate(observer);
                observer->prepareAdaptivePresentationController(*popover, *presentationController);
            }
        } else if (adaptedStyle == UIModalPresentationStyle::fullScreen || adaptedStyle == UIModalPresentationStyle::overFullScreen) {
            presentationController = new_shared<DefaultPresentationController>(otherViewController, presentingViewController, adaptedStyle);
            presentationController->setDelegate(popover->delegate());
        }
    } else if (!presentationController) {
        presentationController = Internal::makePresentationController(otherViewController, presentingViewController, style);
    }
    if (!presentationController) {
        presentationController = new_shared<DefaultPresentationController>(
            otherViewController,
            presentingViewController,
            style
        );
    }
    const bool usesBuiltInAnimator = !animator;
    if (usesBuiltInAnimator) {
        animator = new_shared<ModalTransitionAnimator>(
            otherViewController->_preferredTransition ? otherViewController->_preferredTransition->fallbackStyle() :
            isContextual(style) && presentingViewController->providesPresentationContextTransitionStyle()
                ? presentingViewController->modalTransitionStyle() : otherViewController->modalTransitionStyle(),
            true, sourceViewController
        );
    }

    sourceCoordinator->_isModalTransitionInFlight = true;
    presentingViewController->_presentedViewController = otherViewController;
    otherViewController->_presentingViewController = presentingViewController;
    otherViewController->_presentationSourceViewController = sourceViewController;
    otherViewController->_presentationController = presentationController;
    presentingViewController->_isPerformingModalTransition = true;
    otherViewController->_isPerformingModalTransition = true;
    otherViewController->_isBeingPresented = true;
    otherViewController->_activePresentationCanBeInterrupted =
        animated && usesBuiltInAnimator &&
        otherViewController->modalTransitionStyle() != UIModalTransitionStyle::flipHorizontal &&
        otherViewController->modalTransitionStyle() != UIModalTransitionStyle::partialCurl &&
        (!otherViewController->_preferredTransition || !otherViewController->_preferredTransition->sourceViewProvider());

    presentationController->setPresentingViewController(presentingViewController);
    presentationController->setContainerView(window);
    otherViewController->_traitsBeforePresentation = otherViewController->_traitCollection;
    otherViewController->_traitCollection = presentationController->traitsForPresentedController(
        presentingViewController->_traitCollection);
    otherViewController->traitCollectionDidChange(otherViewController->_traitsBeforePresentation);
    const bool removesPresentersView =
        presentationController->shouldRemovePresentersView();
    const bool coversPresentersView = coversPresenter(*presentationController);
    // viewDidLoad may configure the lazily created presentation controller,
    // including content-sized detents. Resolve its frame after that setup.
    otherViewController->loadViewIfNeeded();
    auto finalPresentedFrame =
        presentationController->frameOfPresentedViewInContainerView();
    otherViewController->view()->setFrame(finalPresentedFrame);

    const auto weakPresented = std::weak_ptr<UIViewController>(otherViewController);
    const auto weakPresenting = std::weak_ptr<UIViewController>(presentingViewController);
    const auto weakWindow = std::weak_ptr<UIWindow>(window);
    const auto weakCoordinator = std::weak_ptr<UIViewController>(sourceCoordinator);
    const auto context = std::make_shared<PresentationTransitionContext>(
        window,
        presentingViewController,
        otherViewController,
        modalView(presentingViewController)->frame(),
        modalView(presentingViewController)->frame(),
        finalPresentedFrame,
        finalPresentedFrame,
        animated,
        presentationController->presentationStyle(),
        [
            weakPresented,
            weakPresenting,
            weakWindow,
            weakCoordinator,
            presentationController,
            animator,
            removesPresentersView,
            coversPresentersView,
            animated,
            completion
        ](bool completed) {
            const auto presented = weakPresented.lock();
            const auto presenting = weakPresenting.lock();
            const auto containingWindow = weakWindow.lock();
            if (!presented || !presenting) {
                animator->animationEnded(false);
                if (const auto coordinator = weakCoordinator.lock()) {
                    coordinator->completeModalTransition();
                }
                return;
            }

            // A built-in dismissal can reverse an in-flight presentation. The
            // presentation itself is cancelled, but its hierarchy and modal
            // relationships must remain installed until the dismissal reaches
            // its own endpoint. Dismissal owns the matching appearance calls
            // and eventually completes the stack coordinator.
            if (!completed && presented->_isReversingModalPresentation) {
                presented->_isBeingPresented = false;
                presented->_activePresentationCanBeInterrupted = false;
                presentationController->presentationTransitionDidEnd(false);
                animator->animationEnded(false);
                return;
            }

            if (completed) {
                if (removesPresentersView) modalView(presenting)->removeFromSuperview();
                if (coversPresentersView) presenting->viewDidDisappear(animated);
                presented->viewDidAppear(animated);
            } else {
                presented->viewWillDisappear(animated);
                if (coversPresentersView) presenting->viewWillAppear(animated);
                modalView(presented)->removeFromSuperview();
                if (containingWindow) {
                    containingWindow->removePresentedViewController(presented);
                }
                if (coversPresentersView) presenting->viewDidAppear(animated);
                presented->viewDidDisappear(animated);
            }

            presented->_isBeingPresented = false;
            presented->_isPerformingModalTransition = false;
            presented->_activePresentationCanBeInterrupted = false;
            presenting->_isPerformingModalTransition = false;
            presented->_activeTransitionContext.reset();
            presenting->_activeTransitionContext.reset();
            presentationController->presentationTransitionDidEnd(completed);
            if (completed && presented->_preferredTransition && presented->_preferredTransition->sourceViewProvider() &&
                !std::dynamic_pointer_cast<UISheetPresentationController>(presentationController)) {
                presented->_zoomDismissGesture = Internal::makeZoomDismissGesture(presented,
                    [weak = std::weak_ptr<UIPresentationController>(presentationController)](auto onDismiss) {
                        const auto controller = weak.lock();
                        return controller && controller->requestInteractiveDismissal(std::move(onDismiss));
                    });
                presented->view()->addGestureRecognizer(presented->_zoomDismissGesture);
            }
            if (!completed) {
                presented->_modalSourceVisibility.reset();
                presenting->_presentedViewController.reset();
                presented->_presentingViewController.reset();
                presented->_presentationSourceViewController.reset();
                presented->_presentationController.reset();
                presentationController->setContainerView(nullptr);
                presented->restoreTraitsAfterPresentation();
            }
            animator->animationEnded(completed);

            if (containingWindow) {
                containingWindow->updateFocus();
            }
            if (completed) {
                completion();
            }
            if (const auto coordinator = weakCoordinator.lock()) {
                coordinator->completeModalTransition();
            }
        }
    );
    otherViewController->_activeTransitionContext = context;
    presentingViewController->_activeTransitionContext = context;

    try {
        if (coversPresentersView) {
            presentingViewController->viewWillDisappear(animated);
        }
        otherViewController->viewWillAppear(animated);
        if (const auto popover = otherViewController->_configuredPopoverPresentationController;
            popover && popover != presentationController)
            if (const auto observer = popover->delegate())
                observer->willPresentWithAdaptiveStyle(*popover, presentationController->presentationStyle(), context);
        presentationController->presentationTransitionWillBegin();
        const auto presentedView = modalView(otherViewController);
        otherViewController->_focusBeforePresentation = window->focusSystem()->focusedItem();
        window->addSubview(presentedView);
        window->addPresentedViewController(otherViewController);
        presentationController->containerViewWillLayoutSubviews();
        presentationController->applyPresentedFrame(*presentedView,
            presentationController->frameOfPresentedViewInContainerView());
        otherViewController->view()->layoutSubviews();
        presentationController->containerViewDidLayoutSubviews();
        window->updateFocus();
        context->run(animator, interaction);
    } catch (...) {
        context->completeTransition(false);
        throw;
    }
}

void UIViewController::dismiss(bool animated, const std::function<void()>& completion) {
    auto requester = rootVC();
    for (auto candidate = shared_from_this(); candidate; candidate = candidate->parent().lock()) {
        if (candidate->_presentedViewController) {
            requester = candidate;
            break;
        }
    }
    const auto coordinator = modalTransitionCoordinator();
    const auto firstDismissed = requester->_presentedViewController
        ? requester->_presentedViewController
        : (!requester->_presentingViewController.expired() ? requester : nullptr);
    if (!firstDismissed) {
        return;
    }

    const auto finalPresenting = firstDismissed->_presentingViewController.lock();
    if (!finalPresenting) {
        return;
    }

    std::vector<std::shared_ptr<UIViewController>> dismissedControllers;
    for (auto controller = firstDismissed; controller;
         controller = controller->_presentedViewController) {
        dismissedControllers.push_back(controller);
    }
    const auto topDismissed = dismissedControllers.back();

    // UIKit's begin-from-current-state behavior can reverse a standard modal
    // presentation immediately. Custom presentation styles continue to
    // serialize until NXKit has a UIViewPropertyAnimator-compatible
    // interruptible-animator contract.
    const bool interruptsActivePresentation =
        coordinator->_isModalTransitionInFlight
            && topDismissed->_isBeingPresented
            && topDismissed->_activePresentationCanBeInterrupted
            && topDismissed->_activeTransitionContext
            && topDismissed->modalPresentationStyle()
                != UIModalPresentationStyle::custom;
    if (coordinator->_isModalTransitionInFlight
        && !interruptsActivePresentation) {
        coordinator->enqueueModalOperation({
            PendingModalOperationKind::dismiss,
            shared_from_this(),
            nullptr,
            animated,
            completion,
        });
        return;
    }

    if (finalPresenting->_isPerformingModalTransition
        && !interruptsActivePresentation) {
        throw std::logic_error("A modal transition is already in progress");
    }
    for (const auto& controller : dismissedControllers) {
        if (controller->_isPerformingModalTransition
            && !interruptsActivePresentation) {
            throw std::logic_error("A modal transition is already in progress");
        }
    }

    const auto window = topDismissed->view()->window();
    if (!window) {
        throw std::logic_error(
            "UIViewController::dismiss requires the presented view to be in a window"
        );
    }

    auto presentationController = topDismissed->_presentationController;
    if (!presentationController) {
        throw std::logic_error("The presented controller has no presentation controller");
    }

    std::shared_ptr<UIViewControllerAnimatedTransitioning> animator;
    std::shared_ptr<UIViewControllerInteractiveTransitioning> interaction;
    const auto transitioningDelegate = topDismissed->transitioningDelegate();
    if (transitioningDelegate) {
        animator = transitioningDelegate->animationControllerForDismissed(topDismissed);
        if (animated && animator)
            interaction = transitioningDelegate->interactionControllerForDismissal(animator);
    }
    if (!animator) {
        animator = new_shared<ModalTransitionAnimator>(
            topDismissed->_preferredTransition ? topDismissed->_preferredTransition->fallbackStyle()
                : isContextual(topDismissed->modalPresentationStyle()) && finalPresenting->providesPresentationContextTransitionStyle()
                ? finalPresenting->modalTransitionStyle()
                                               : topDismissed->modalTransitionStyle(),
            false, topDismissed->_presentationSourceViewController.lock()
        );
    }

    if (interruptsActivePresentation) {
        topDismissed->_isReversingModalPresentation = true;
        const auto presentationContext = topDismissed->_activeTransitionContext;
        try {
            presentationContext->completeTransition(false);
        } catch (...) {
            topDismissed->_isReversingModalPresentation = false;
            throw;
        }
        topDismissed->_isReversingModalPresentation = false;
    }

    coordinator->_isModalTransitionInFlight = true;
    finalPresenting->_isPerformingModalTransition = true;
    for (const auto& controller : dismissedControllers) {
        controller->_isPerformingModalTransition = true;
        controller->_isBeingDismissed = true;
    }

    const auto finalPresenterView = modalView(finalPresenting);
    const auto dismissedView = modalView(topDismissed);
    const bool finalPresenterWasDetached = finalPresenterView->superview().expired();
    if (finalPresenterWasDetached) {
        if (const auto presentation = finalPresenting->_presentationController)
            presentation->applyPresentedFrame(*finalPresenterView, presentation->frameOfPresentedViewInContainerView());
        else
            finalPresenterView->setFrame(window->bounds());
        window->insertSubviewBelow(finalPresenterView, dismissedView);
    }
    const bool finalPresenterNeedsAppearance =
        finalPresenterWasDetached ||
        (firstDismissed->_presentationController && coversPresenter(*firstDismissed->_presentationController));
    std::vector<std::shared_ptr<UIViewController>> visibleIntermediateControllers;
    for (const auto& controller : dismissedControllers) {
        if (controller == topDismissed) {
            continue;
        }
        if (!modalView(controller)->superview().expired()) {
            visibleIntermediateControllers.push_back(controller);
        }
    }

    const auto focusBeforePresentation = firstDismissed->_focusBeforePresentation;
    const auto weakFinalPresenting = std::weak_ptr<UIViewController>(finalPresenting);
    const auto weakWindow = std::weak_ptr<UIWindow>(window);
    const auto weakCoordinator = std::weak_ptr<UIViewController>(coordinator);
    const auto context = std::make_shared<PresentationTransitionContext>(
        window,
        topDismissed,
        finalPresenting,
        dismissedView->frame(),
        dismissedView->frame(),
        finalPresenterView->frame(),
        finalPresenterView->frame(),
        animated,
        presentationController ? presentationController->presentationStyle() : topDismissed->modalPresentationStyle(),
        [
            dismissedControllers,
            visibleIntermediateControllers,
            focusBeforePresentation,
            weakFinalPresenting,
            weakWindow,
            weakCoordinator,
            presentationController,
            animator,
            finalPresenterNeedsAppearance,
            animated,
            completion
        ](bool completed) {
            const auto finalPresenter = weakFinalPresenting.lock();
            const auto containingWindow = weakWindow.lock();
            if (!finalPresenter) {
                animator->animationEnded(false);
                if (const auto strongCoordinator = weakCoordinator.lock()) {
                    strongCoordinator->completeModalTransition();
                }
                return;
            }
            const auto top = dismissedControllers.back();

            if (completed) {
                top->viewDidDisappear(animated);
                for (const auto& intermediate : visibleIntermediateControllers) {
                    intermediate->viewDidDisappear(false);
                }
                if (finalPresenterNeedsAppearance) {
                    finalPresenter->viewDidAppear(animated);
                }

                for (auto controller = dismissedControllers.rbegin();
                     controller != dismissedControllers.rend(); ++controller) {
                    (*controller)->_modalSourceVisibility.reset();
                    if ((*controller)->_zoomDismissGesture) {
                        (*controller)->view()->removeGestureRecognizer((*controller)->_zoomDismissGesture);
                        (*controller)->_zoomDismissGesture.reset();
                    }
                    modalView(*controller)->removeFromSuperview();
                    if (containingWindow) {
                        containingWindow->removePresentedViewController(*controller);
                    }
                    if ((*controller)->_presentationController) {
                        (*controller)->_presentationController
                            ->dismissalTransitionDidEnd(true);
                        (*controller)->_presentationController
                            ->setContainerView(nullptr);
                    }
                }

                finalPresenter->_presentedViewController.reset();
                for (const auto& controller : dismissedControllers) {
                    controller->_presentedViewController.reset();
                    controller->_presentingViewController.reset();
                    controller->_presentationSourceViewController.reset();
                    controller->_presentationController.reset();
                    controller->restoreTraitsAfterPresentation();
                }
            } else {
                top->viewWillAppear(animated);
                for (const auto& intermediate : visibleIntermediateControllers) {
                    intermediate->viewWillAppear(false);
                }
                if (finalPresenterNeedsAppearance) {
                    finalPresenter->viewWillDisappear(animated);
                }
                top->viewDidAppear(animated);
                for (const auto& intermediate : visibleIntermediateControllers) {
                    intermediate->viewDidAppear(false);
                }
                if (finalPresenterNeedsAppearance) {
                    modalView(finalPresenter)->removeFromSuperview();
                    finalPresenter->viewDidDisappear(animated);
                }
                for (const auto& controller : dismissedControllers) {
                    if (controller->_presentationController) {
                        controller->_presentationController
                            ->dismissalTransitionDidEnd(false);
                    }
                }
            }

            for (const auto& controller : dismissedControllers) {
                controller->_isBeingDismissed = false;
                controller->_isPerformingModalTransition = false;
                controller->_activePresentationCanBeInterrupted = false;
                controller->_activeTransitionContext.reset();
            }
            finalPresenter->_isPerformingModalTransition = false;
            finalPresenter->_activeTransitionContext.reset();
            animator->animationEnded(completed);

            if (containingWindow) {
                const bool restore = completed && finalPresenter->restoresFocusAfterTransition();
                if (!restore || !containingWindow->focusSystem()->requestFocusUpdate(focusBeforePresentation.lock()))
                    containingWindow->updateFocus();
            }
            if (completed) {
                completion();
            }
            if (const auto strongCoordinator = weakCoordinator.lock()) {
                strongCoordinator->completeModalTransition();
            }
        }
    );
    topDismissed->_activeTransitionContext = context;
    finalPresenting->_activeTransitionContext = context;

    try {
        for (const auto& controller : dismissedControllers) {
            if (controller->_presentationController) controller->_presentationController->dismissalTransitionWillBegin();
        }
        if (finalPresenterNeedsAppearance) finalPresenting->viewWillAppear(animated);
        for (const auto& controller : visibleIntermediateControllers) controller->viewWillDisappear(false);
        topDismissed->viewWillDisappear(animated);
        context->run(animator, interaction);
    } catch (...) {
        context->completeTransition(false);
        throw;
    }
}

std::shared_ptr<UIViewController> UIViewController::presentedViewController() {
    for (auto controller = shared_from_this(); controller;
         controller = controller->parent().lock()) {
        if (controller->_presentedViewController) {
            return controller->_presentedViewController;
        }
    }
    return nullptr;
}

std::shared_ptr<UIViewController> UIViewController::presentingViewController() {
    return rootVC()->_presentingViewController.lock();
}

std::shared_ptr<UISheetPresentationController> UIViewController::sheetPresentationController() {
    auto root = rootVC();
    if (root.get() != this) return root->sheetPresentationController();
    if (!isSheet(_modalPresentationStyle)) return nullptr;
    if (!_configuredSheetPresentationController) {
        _configuredSheetPresentationController = std::dynamic_pointer_cast<UISheetPresentationController>(
            Internal::makePresentationController(shared_from_this(), _presentingViewController.lock(), _modalPresentationStyle));
        if (!_configuredSheetPresentationController)
            _configuredSheetPresentationController = std::make_shared<UISheetPresentationController>(
                shared_from_this(), _presentingViewController.lock());
    }
    return _configuredSheetPresentationController;
}

std::shared_ptr<UIPopoverPresentationController> UIViewController::popoverPresentationController() {
    auto root = rootVC();
    if (root.get() != this) return root->popoverPresentationController();
    if (_modalPresentationStyle != UIModalPresentationStyle::popover) return nullptr;
    if (!_configuredPopoverPresentationController) {
        _configuredPopoverPresentationController = std::dynamic_pointer_cast<UIPopoverPresentationController>(
            Internal::makePresentationController(shared_from_this(), _presentingViewController.lock(), _modalPresentationStyle));
        if (!_configuredPopoverPresentationController)
            _configuredPopoverPresentationController = std::make_shared<UIPopoverPresentationController>(
                shared_from_this(), _presentingViewController.lock());
    }
    return _configuredPopoverPresentationController;
}

std::shared_ptr<UIPresentationController> UIViewController::presentationController() {
    auto root = rootVC();
    if (root->_modalPresentationStyle == UIModalPresentationStyle::popover)
        return root->popoverPresentationController();
    if (root->_presentationController) return root->_presentationController;
    if (isSheet(root->_modalPresentationStyle)) return root->sheetPresentationController();
    return nullptr;
}

std::shared_ptr<UIPresentationController> UIViewController::activePresentationController() {
    return rootVC()->_presentationController;
}

void UIViewController::updatePopoverAdaptation(const std::shared_ptr<UIView>& container) {
    const auto popover = _configuredPopoverPresentationController;
    if (!popover || !_presentationController || _modalPresentationStyle != UIModalPresentationStyle::popover ||
        _isPerformingModalTransition) return;
    const auto traits = container->traitCollection();
    if (traits == _popoverAdaptationTraits) return;
    _popoverAdaptationTraits = traits;
    const auto style = popover->adaptivePresentationStyle(traits);
    // Keep on-screen adaptation confined to swapping related popover/sheet
    // chrome. A full-screen adaptation can own a detached presenter.
    if (style != UIModalPresentationStyle::none && !isSheet(style)) return;
    if (_presentationController->shouldRemovePresentersView()) return;
    std::shared_ptr<UIPresentationController> adapted = popover;
    if (isSheet(style)) adapted = popover->adaptiveSheetPresentationController();
    if (adapted == _presentationController) return;

    const auto presenter = _presentingViewController.lock();
    const auto observer = popover->delegate();
    if (observer && adapted != popover) {
        if (!adapted->delegate()) adapted->setDelegate(observer);
        observer->prepareAdaptivePresentationController(*popover, *adapted);
    }
    if (observer) observer->willPresentWithAdaptiveStyle(*popover, style, nullptr);
    _presentationController->dismissalTransitionDidEnd(true);
    _presentationController->setContainerView(nullptr);
    _presentationController = adapted;
    adapted->setPresentingViewController(presenter);
    adapted->setContainerView(container);
    const auto previousTraits = _traitCollection;
    _traitCollection = adapted->traitsForPresentedController(presenter ? presenter->traitCollection() : nullptr);
    traitCollectionDidChange(previousTraits);
    adapted->presentationTransitionWillBegin();
    adapted->presentationTransitionDidEnd(true);
}

void UIViewController::setPreferredContentSize(NXSize size) {
    if (!size.valid() || size.width < 0 || size.height < 0 || size == _preferredContentSize) return;
    _preferredContentSize = size;
    if (_presentationController)
        if (const auto container = _presentationController->containerView()) container->setNeedsLayout();
}

bool UIViewController::isBeingPresented() {
    return rootVC()->_isBeingPresented;
}

bool UIViewController::isBeingDismissed() {
    return rootVC()->_isBeingDismissed;
}

std::shared_ptr<UIViewControllerTransitionCoordinator> UIViewController::transitionCoordinator() {
    for (auto controller = shared_from_this(); controller; controller = controller->parent().lock())
        if (const auto coordinator = std::dynamic_pointer_cast<UIViewControllerTransitionCoordinator>(
                controller->_activeTransitionContext)) return coordinator;
    return nullptr;
}

void UIViewController::show(
    const std::shared_ptr<UIViewController>& viewController,
    const std::shared_ptr<UIResponder>& sender
) {
    if (!viewController) {
        throw std::invalid_argument("UIViewController::show requires a non-null view controller");
    }

    if (const auto parentViewController = parent().lock()) {
        parentViewController->show(viewController, sender ? sender : shared_from_this());
        return;
    }

    present(viewController, true);
}

void UIViewController::showDetailViewController(
    const std::shared_ptr<UIViewController>& viewController,
    const std::shared_ptr<UIResponder>& sender
) {
    if (const auto parentViewController = parent().lock()) {
        parentViewController->showDetailViewController(viewController, sender ? sender : shared_from_this());
        return;
    }
    present(viewController, true);
}

void UIViewController::traitCollectionDidChange(std::shared_ptr<UITraitCollection> previousTraitCollection) {
    const auto view = _view;
    const auto children = _children;
    const auto presented = _presentedViewController;
    UITraitEnvironment::traitCollectionDidChange(previousTraitCollection);
    if (view && _view == view) {
        const auto previous = view->_traitCollection;
        view->_traitCollection = _traitCollection;
        view->traitCollectionDidChange(previous);
    }
    // Client callbacks may change containment. New branches inherit on attach;
    // removed branches must not receive another delivery from this traversal.
    for (const auto& child : children) {
        if (child->parent().lock().get() != this) continue;
        const auto previous = child->_traitCollection;
        child->_traitCollection = traitsForChild(child);
        child->traitCollectionDidChange(previous);
    }
    if (presented && _presentedViewController == presented) {
        const auto previous = presented->_traitCollection;
        presented->_traitCollection = presented->_presentationController
            ? presented->_presentationController->traitsForPresentedController(_traitCollection) : _traitCollection;
        presented->traitCollectionDidChange(previous);
    }
}

void UIViewController::restoreTraitsAfterPresentation() {
    const auto previous = _traitCollection;
    _traitCollection = std::move(_traitsBeforePresentation);
    traitCollectionDidChange(previous);
}

std::vector<std::shared_ptr<UIFocusEnvironment>> UIViewController::preferredFocusEnvironments() {
    if (_restoresFocusAfterTransition) {
        if (auto item = _lastFocusedItem.lock()) return {item};
    }
    return {};
}

void UIViewController::didUpdateFocusIn(UIFocusUpdateContext context, UIFocusAnimationCoordinator* coordinator) {
    UIFocusEnvironment::didUpdateFocusIn(context, coordinator);
    if (const auto next = std::dynamic_pointer_cast<UIView>(context.nextFocusedItem().lock());
        next && viewIsLoaded() && next->isDescendantOf(view())) _lastFocusedItem = next;
}

std::shared_ptr<UIFocusEnvironment> UIViewController::parentFocusEnvironment() {
    if (_presentationController) {
        return _presentationController;
    }
    return std::dynamic_pointer_cast<UIFocusEnvironment>(next());
}

std::shared_ptr<UIViewController> UIViewController::rootVC() {
    auto root = shared_from_this();
    while (!root->parent().expired()) {
        root = root->parent().lock();
    }
    return root;
}

std::shared_ptr<UIViewController> UIViewController::modalTransitionCoordinator() {
    auto coordinator = rootVC();
    while (const auto presenter = coordinator->_presentingViewController.lock()) {
        coordinator = presenter->rootVC();
    }
    return coordinator;
}

void UIViewController::enqueueModalOperation(PendingModalOperation operation) {
    _pendingModalOperations.push_back(std::move(operation));
}

void UIViewController::completeModalTransition() {
    _isModalTransitionInFlight = false;
    drainPendingModalOperations();
}

void UIViewController::drainPendingModalOperations() {
    if (_isModalTransitionInFlight || _isDrainingModalOperations) {
        return;
    }

    _isDrainingModalOperations = true;
    try {
        while (!_isModalTransitionInFlight && !_pendingModalOperations.empty()) {
            auto operation = std::move(_pendingModalOperations.front());
            _pendingModalOperations.pop_front();
            const auto source = operation.source.lock();
            if (!source) {
                continue;
            }

            try {
                if (operation.kind == PendingModalOperationKind::present) {
                    source->present(
                        operation.presentedViewController,
                        operation.animated,
                        operation.completion
                    );
                } else {
                    source->dismiss(operation.animated, operation.completion);
                }
            } catch (const std::logic_error&) {
                // Presentation state can legitimately change while an operation
                // is waiting. Ignore a now-inapplicable queued request rather
                // than corrupting the active presentation hierarchy.
            }
        }
    } catch (...) {
        _isDrainingModalOperations = false;
        throw;
    }
    _isDrainingModalOperations = false;
}

std::shared_ptr<UINavigationControllerInterface> UIViewController::navigationController() const {
    for (auto ancestor = _parent.lock(); ancestor; ancestor = ancestor->_parent.lock()) {
        if (auto navigation = std::dynamic_pointer_cast<UINavigationControllerInterface>(ancestor)) {
            return navigation;
        }
    }
    return nullptr;
}

std::shared_ptr<UITabBarControllerInterface> UIViewController::tabBarController() const {
    for (auto ancestor = _parent.lock(); ancestor; ancestor = ancestor->_parent.lock()) {
        if (auto tabs = std::dynamic_pointer_cast<UITabBarControllerInterface>(ancestor)) {
            return tabs;
        }
    }
    return nullptr;
}

void UIViewController::setTitle(std::string title) {
    _title = std::move(title);
    if (_navigationItem) Internal::NavigationItemAccess::defaultTitle(*_navigationItem,_title);
    if (_tabBarItem && _ownsDefaultTabBarItem)
        Internal::BarItemAccess::setDefaultTitle(*_tabBarItem, _title);
}

std::shared_ptr<UITabBarItem> UIViewController::tabBarItem() {
    if (!_tabBarItem) {
        _tabBarItem = std::make_shared<UITabBarItem>();
        _ownsDefaultTabBarItem = true;
        Internal::BarItemAccess::setDefaultTitle(*_tabBarItem, _title);
    }
    return _tabBarItem;
}

void UIViewController::setTabBarItem(const std::shared_ptr<UITabBarItem>& item) {
    if (_tabBarItem == item) return;
    if (item) {
        if (const auto parent = _parent.lock()) {
            if (const auto tabs = std::dynamic_pointer_cast<UITabBarControllerInterface>(parent)) {
                for (const auto& other : tabs->viewControllers()) {
                    if (other.get() != this && other->tabBarItem() == item)
                        throw std::invalid_argument("Tab controllers require distinct tab bar items");
                }
            }
        }
    }
    _tabBarItem = item;
    _ownsDefaultTabBarItem = false;
    std::erase_if(_tabBarItemObservers, [](const auto& observer) { return observer.owner.expired(); });
    const auto observers = _tabBarItemObservers;
    for (const auto& observer : observers) {
        if (const auto owner = observer.owner.lock()) observer.changed();
    }
}

void UIViewController::invalidateContainerSafeAreaInsets() {
    if (_view) _view->setNeedsUpdateSafeAreaInsets();
}

std::shared_ptr<UINavigationItem> UIViewController::navigationItem() {
    if(!_navigationItem) { _navigationItem=std::make_shared<UINavigationItem>(); Internal::NavigationItemAccess::defaultTitle(*_navigationItem,_title); }
    return _navigationItem;
}
