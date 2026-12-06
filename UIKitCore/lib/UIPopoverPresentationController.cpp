#include <UIPopoverPresentationController.h>

#include "BarItemAccess.hpp"
#include "PreferredZoomTransition.hpp"
#include "PresentationControllerFactory.hpp"
#include "PresentationViewAccess.hpp"
#include <CADisplayLink.h>
#include <CAShapeLayer.h>
#include <UISheetPresentationController.h>
#include <UITapGestureRecognizer.h>
#include <UIViewController.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace NXKit {
namespace {
constexpr NXFloat arrowHeight = 12;
constexpr NXFloat arrowHalfWidth = 12;
constexpr NXFloat cornerRadius = 24;

class PopoverShield final : public UIView {
public:
    using UIView::UIView;
    std::weak_ptr<UIPopoverPresentationController> controller;

    std::shared_ptr<UIView> hitTest(NXPoint point, UIEvent* event) override {
        if (const auto popover = controller.lock()) {
            for (const auto& view : popover->passthroughViews()) {
                if (view && view->window() == window() &&
                    view->hitTest(convertToView(point, view), event))
                    return nullptr;
            }
        }
        return UIView::hitTest(point, event);
    }
};

bool permits(UIPopoverArrowDirection directions, UIPopoverArrowDirection direction) {
    return (static_cast<unsigned>(directions) & static_cast<unsigned>(direction)) != 0;
}
} // namespace

void UIPopoverPresentationController::setNeedsLayout() {
    if (const auto container = containerView()) container->setNeedsLayout();
}

void UIPopoverPresentationController::setSourceView(std::shared_ptr<UIView> view) {
    _sourceView = std::move(view);
    _barButtonItem.reset();
    setNeedsLayout();
}

void UIPopoverPresentationController::setSourceRect(NXRect rect) {
    _sourceRect = rect;
    setNeedsLayout();
}

void UIPopoverPresentationController::setBarButtonItem(std::shared_ptr<UIBarButtonItem> item) {
    _barButtonItem = std::move(item);
    _sourceView.reset();
    setNeedsLayout();
}

void UIPopoverPresentationController::setPermittedArrowDirections(UIPopoverArrowDirection directions) {
    _permittedDirections = directions;
    setNeedsLayout();
}

void UIPopoverPresentationController::setCanOverlapSourceViewRect(bool value) {
    _canOverlapSource = value;
    setNeedsLayout();
}

void UIPopoverPresentationController::setPopoverLayoutMargins(UIEdgeInsets margins) {
    _margins = margins;
    setNeedsLayout();
}

void UIPopoverPresentationController::setBackgroundColor(std::optional<UIColor> color) {
    _background = std::move(color);
    setNeedsLayout();
}

void UIPopoverPresentationController::setPassthroughViews(std::vector<std::shared_ptr<UIView>> views) {
    _passthroughViews = std::move(views);
}

std::shared_ptr<UISheetPresentationController>
UIPopoverPresentationController::adaptiveSheetPresentationController() {
    if (!_adaptiveSheet) {
        const auto target = presentedViewController();
        const auto source = presentingViewController();
        _adaptiveSheet = std::dynamic_pointer_cast<UISheetPresentationController>(
            Internal::makePresentationController(target, source, UIModalPresentationStyle::formSheet));
        if (!_adaptiveSheet)
            _adaptiveSheet = std::make_shared<UISheetPresentationController>(target, source);
    }
    return _adaptiveSheet;
}

UIModalPresentationStyle UIPopoverPresentationController::adaptivePresentationStyle(
    const std::shared_ptr<UITraitCollection>& traits) {
    if (const auto observer = delegate(); observer && traits)
        if (const auto style = observer->adaptivePresentationStyle(*this, *traits)) return *style;
    return traits && traits->horizontalSizeClass() == UIUserInterfaceSizeClass::compact
        ? UIModalPresentationStyle::formSheet : UIModalPresentationStyle::none;
}

NXRect UIPopoverPresentationController::frameOfPresentedViewInContainerView() const {
    _transitionSource.reset();
    _transitionAnchor = NXRect::null;
    const auto container = containerView();
    if (!container) return {};
    auto available = container->bounds().insetBy(UIEdgeInsets::zero - container->safeAreaInsets());
    const auto target = presentedViewController();
    const bool zoom = target && target->preferredTransition() && target->preferredTransition()->sourceViewProvider();
    auto view = _barButtonItem ? Internal::BarItemAccess::presentationSource(*_barButtonItem) : _sourceView;
    const bool glass = view && Internal::PresentationViewAccess::presentationGlassSurface(*view);
    const auto anchorBounds = glass ? Internal::modelBoundsInView : Internal::boundsInView;
    if (zoom || glass) {
        const auto presenter = presentingViewController();
        const auto preferredMargins = presenter ? presenter->systemMinimumLayoutMargins() : UIEdgeInsets{};
        const auto margins = container->layoutMargins();
        available = available.insetBy({0, -std::max(margins.left, preferredMargins.left) - arrowHeight,
            0, -std::max(margins.right, preferredMargins.right) - arrowHeight});
    } else {
        available = available.insetBy(UIEdgeInsets::zero - _margins);
    }
    if (available.width() <= 0 || available.height() <= 0) return {};
    const auto preferred = target ? target->preferredContentSize() : NXSize{};
    const NXSize desired{std::min(available.width(), preferred.width > 0 ? preferred.width : 320.f),
                         std::min(available.height(), preferred.height > 0 ? preferred.height : 320.f)};
    auto sourceRect = _sourceRect;
    if (view && (!view->window() || view->window() != container->window())) view.reset();
    if (view) {
        if (sourceRect.isNull()) sourceRect = view->bounds();
        const auto anchor = anchorBounds(*view, container);
        if (_lastSourceFrame && anchor != *_lastSourceFrame)
            if (const auto observer = std::dynamic_pointer_cast<UIPopoverPresentationControllerDelegate>(delegate()))
                observer->willRepositionPopover(const_cast<UIPopoverPresentationController&>(*this), sourceRect, view);
        _lastSourceFrame = anchor;
    }

    _arrowDirection = UIPopoverArrowDirection::unknown;
    if (!view || view->window() != container->window())
        return {available.midX() - desired.width / 2, available.midY() - desired.height / 2, desired.width, desired.height};

    const auto sourceFrame = anchorBounds(*view, container);
    const auto sourceBounds = view->bounds();
    const auto sx = sourceBounds.width() > 0 ? sourceFrame.width() / sourceBounds.width() : 1;
    const auto sy = sourceBounds.height() > 0 ? sourceFrame.height() / sourceBounds.height() : 1;
    const NXRect anchor{sourceFrame.minX() + (sourceRect.minX() - sourceBounds.minX()) * sx,
                        sourceFrame.minY() + (sourceRect.minY() - sourceBounds.minY()) * sy,
                        sourceRect.width() * sx, sourceRect.height() * sy};
    _transitionSource = view;
    _transitionAnchor = anchor;
    if (zoom || glass) {
        return {std::clamp(anchor.midX() - desired.width / 2, available.minX(), available.maxX() - desired.width),
                std::clamp(anchor.midY() - desired.height / 2, available.minY(), available.maxY() - desired.height),
                desired.width, desired.height};
    }
    if (_permittedDirections == UIPopoverArrowDirection::unknown)
        return {available.midX() - desired.width / 2, available.midY() - desired.height / 2, desired.width, desired.height};
    using Direction = UIPopoverArrowDirection;
    const std::array candidates{
        std::pair{Direction::up, available.maxY() - (_canOverlapSource ? anchor.midY() : anchor.maxY())},
        std::pair{Direction::down, (_canOverlapSource ? anchor.midY() : anchor.minY()) - available.minY()},
        std::pair{Direction::left, available.maxX() - (_canOverlapSource ? anchor.midX() : anchor.maxX())},
        std::pair{Direction::right, (_canOverlapSource ? anchor.midX() : anchor.minX()) - available.minX()}
    };
    NXRect result{available.midX() - desired.width / 2, available.midY() - desired.height / 2, desired.width, desired.height};
    NXFloat best = 0;
    for (const auto& [direction, clearance] : candidates) {
        if (!permits(_permittedDirections, direction) || clearance <= arrowHeight) continue;
        const bool vertical = direction == Direction::up || direction == Direction::down;
        const auto width = vertical ? desired.width : std::min(desired.width, clearance - arrowHeight);
        const auto height = vertical ? std::min(desired.height, clearance - arrowHeight) : desired.height;
        if (width * height <= best) continue;
        best = width * height;
        _arrowDirection = direction;
        auto x = std::clamp(anchor.midX() - width / 2, available.minX(), available.maxX() - width);
        auto y = std::clamp(anchor.midY() - height / 2, available.minY(), available.maxY() - height);
        if (direction == Direction::up) y = (_canOverlapSource ? anchor.midY() : anchor.maxY()) + arrowHeight;
        if (direction == Direction::down) y = (_canOverlapSource ? anchor.midY() : anchor.minY()) - arrowHeight - height;
        if (direction == Direction::left) x = (_canOverlapSource ? anchor.midX() : anchor.maxX()) + arrowHeight;
        if (direction == Direction::right) x = (_canOverlapSource ? anchor.midX() : anchor.minX()) - arrowHeight - width;
        result = {std::clamp(x, available.minX(), available.maxX() - width),
                  std::clamp(y, available.minY(), available.maxY() - height), width, height};
    }
    const auto insetX = std::min(cornerRadius + arrowHalfWidth, result.width() / 2);
    const auto insetY = std::min(cornerRadius + arrowHalfWidth, result.height() / 2);
    _arrowTip = {std::clamp(anchor.midX(), result.minX() + insetX, result.maxX() - insetX),
                 std::clamp(anchor.midY(), result.minY() + insetY, result.maxY() - insetY)};
    return result;
}

void UIPopoverPresentationController::presentationTransitionWillBegin() {
    const auto container = containerView();
    const auto root = presentedView();
    if (!container || !root) return;
    if (const auto observer = std::dynamic_pointer_cast<UIPopoverPresentationControllerDelegate>(delegate()))
        observer->prepareForPopoverPresentation(*this);
    _originalBackground = root->backgroundColor();
    _originalCorner = root->layer()->cornerRadius();
    _originalCurve = root->layer()->cornerCurve();
    _originalClips = root->clipsToBounds();
    root->setClipsToBounds(true);
    root->layer()->setCornerRadius(cornerRadius);
    root->layer()->setCornerCurve(CALayerCornerCurve::continuous);
    auto shield = new_shared<PopoverShield>(container->bounds());
    shield->controller = std::dynamic_pointer_cast<UIPopoverPresentationController>(
        presentedViewController()->presentationController());
    const auto weak = shield->controller;
    const auto tap = new_shared<UITapGestureRecognizer>();
    tap->onStateChanged = [weak](const auto& recognizer) {
        if (recognizer->state() == UIGestureRecognizerState::ended)
            if (const auto popover = weak.lock()) popover->requestInteractiveDismissal();
    };
    shield->addGestureRecognizer(tap);
    _arrow = new_shared<CAShapeLayer>();
    shield->layer()->addSublayer(_arrow);
    _shield = shield;
    if (root->superview().lock() == container) container->insertSubviewBelow(_shield, root);
    else container->addSubview(_shield);
}

void UIPopoverPresentationController::containerViewDidLayoutSubviews() {
    if (!_shield || !_arrow) return;
    _shield->setFrame(containerView()->bounds());
    const auto root = presentedView();
    const auto target = presentedViewController();
    const bool zoom = target && target->preferredTransition() && target->preferredTransition()->sourceViewProvider();
    const auto source = _transitionSource.lock();
    const bool glass = source && Internal::PresentationViewAccess::presentationGlassSurface(*source);
    root->layer()->setCornerRadius(zoom || glass ? 36 : cornerRadius);
    const auto color = _background.value_or(_originalBackground.value_or(UIColor::secondarySystemGroupedBackground));
    layoutPopoverBackground(*root, color, glass);
    _arrow->setFillColor(color);
    const auto frame = root->frame();
    const auto path = std::make_shared<UIBezierPath>();
    using Direction = UIPopoverArrowDirection;
    const auto horizontal = _arrowDirection == Direction::up || _arrowDirection == Direction::down;
    if (_arrowDirection != Direction::unknown) {
        const auto outward = (_arrowDirection == Direction::up || _arrowDirection == Direction::left) ? -1.f : 1.f;
        const auto edge = horizontal
            ? (_arrowDirection == Direction::up ? frame.minY() : frame.maxY())
            : (_arrowDirection == Direction::left ? frame.minX() : frame.maxX());
        const auto along = horizontal ? _arrowTip.x : _arrowTip.y;
        const auto point = [horizontal](NXFloat a, NXFloat b) {
            return horizontal ? NXPoint{a, b} : NXPoint{b, a};
        };
        path->moveToPoint(point(along - arrowHalfWidth, edge - outward));
        path->addLineToPoint(point(along, edge + outward * arrowHeight));
        path->addLineToPoint(point(along + arrowHalfWidth, edge - outward));
        path->closePath();
    }
    _arrow->setPath(path->cgPath());
}

void UIPopoverPresentationController::layoutPopoverBackground(UIView& root, UIColor color, bool) {
    root.setBackgroundColor(color);
}

void UIPopoverPresentationController::removeChrome() {
    if (!_shield) return;
    _shield->removeFromSuperview();
    _shield.reset();
    _arrow.reset();
    _lastSourceFrame.reset();
    _transitionSource.reset();
    _transitionAnchor = NXRect::null;
    _arrowDirection = UIPopoverArrowDirection::unknown;
    if (const auto root = presentedView()) {
        root->setClipsToBounds(_originalClips);
        root->layer()->setCornerRadius(_originalCorner);
        root->layer()->setCornerCurve(_originalCurve);
        root->setBackgroundColor(_originalBackground);
    }
}

void UIPopoverPresentationController::presentationTransitionDidEnd(bool completed) {
    if (!completed) removeChrome();
}

void UIPopoverPresentationController::dismissalTransitionDidEnd(bool completed) {
    if (completed) removeChrome();
}

bool Internal::PresentationViewAccess::animateAnchoredPopover(UIPopoverPresentationController& popover,
                                                             bool presenting, ZoomCompletion completion) {
    const auto controller = popover.presentedViewController();
    const auto root = popover.presentedView();
    const auto source = popover._transitionSource.lock();
    const auto container = popover.containerView();
    if (!controller || !root || !source || !container || !source->window() ||
        source->window() != root->window() || popover._transitionAnchor.isNull()) return false;
    if (animateAttachedGlassPresentation(controller, source, root, presenting, completion)) return true;

    const auto resting = boundsInView(*root, container);
    if (resting.width() <= 0 || resting.height() <= 0) return false;
    const auto anchor = popover._transitionAnchor;
    const auto arrow = popover._arrow;
    const auto opacity = root->alpha();
    const auto apply = [root, arrow, resting, anchor, opacity](NXFloat progress) {
        const auto scale = std::lerp(.08f, 1.f, progress);
        const auto shift = NXPoint{anchor.midX() - resting.midX(), anchor.midY() - resting.midY()} * (1 - progress);
        const auto pose = NXAffineTransform::translationBy(shift.x, shift.y) * NXAffineTransform::scaleBy(scale, scale);
        UIView::performWithoutAnimation([&] {
            setTransitionVisualTransform(*root, pose);
            root->layer()->setOpacity(opacity * std::min(progress * 2, 1.f));
            if (arrow) {
                const auto x = resting.midX() * (1 - scale) + shift.x;
                const auto y = resting.midY() * (1 - scale) + shift.y;
                arrow->setAffineTransform(NXAffineTransform::translationBy(x, y) * NXAffineTransform::scaleBy(scale, scale));
                arrow->setOpacity(std::min(progress * 2, 1.f));
            }
        });
    };
    apply(presenting ? 0.f : 1.f);
    const Timer start;
    const auto clock = std::make_shared<std::shared_ptr<CADisplayLink>>();
    *clock = std::make_shared<CADisplayLink>([=, completion = std::move(completion)] {
        const auto time = std::min(1., (Timer() - start) / (presenting ? 340. : 220.));
        constexpr auto settle = [](double t) { return 1 - (1 + t * 7) * std::exp(-t * 7); };
        apply(static_cast<NXFloat>(presenting ? settle(time) / settle(1) : 1 - time * time));
        if (time < 1) {
            CALayer::requestFramerate(120);
            return;
        }
        (*clock)->invalidate();
        clock->reset();
        apply(1);
        completion(true);
    });
    CALayer::requestFramerate(120);
    return true;
}
} // namespace NXKit
