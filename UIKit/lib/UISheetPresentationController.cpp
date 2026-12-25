#include "PresentationControllerFactory.hpp"
#include "PresentationViewAccess.hpp"
#include "BackdropInteractionAccess.hpp"
#include "GlassMorphAnimation.hpp"
#include "ScrollViewContainerAccess.hpp"
#include "UIKitSheetPresentationController.hpp"
#include <BackdropEffectView.h>
#include <UIControl.h>
#include <UINavigationController.h>
#include <UIPanGestureRecognizer.h>
#include <UIPopoverPresentationController.h>
#include <UIScrollView.h>
#include <UISheetPresentationController.h>
#include <UITapGestureRecognizer.h>
#include <UITouch.h>
#include <UIViewController.h>
#include <algorithm>
#include <cmath>

namespace NXKit::Internal {
namespace {
// Defaults measured from native form-sheet chrome. Layout always derives from
// the current container, safe area and resolved detents rather than a device.
constexpr NXFloat floatingInset = 8;
constexpr NXFloat grabberReservation = 16;
constexpr NXFloat sheetDimmingOpacity = .20f;

class BlurPresentationController final : public UIPresentationController {
public:
  using UIPresentationController::UIPresentationController;
  void presentationTransitionWillBegin() override {
    const auto container = containerView();
    BackdropEffect effect("uniform shader content; half4 main(float2 p) { return content.eval(p); }",
                          "content", 72, 24);
    effect.setBackdropScale(.5f);
    _blur = new_shared<BackdropEffectView>(effect);
    _blur->setFrame(container->bounds());
    _blur->setUserInteractionEnabled(false);
    container->addSubview(_blur);
  }
  void containerViewDidLayoutSubviews() override {
    if (_blur) _blur->setFrame(containerView()->bounds());
  }
  void presentationTransitionDidEnd(bool completed) override {
    if (!completed) removeBlur();
  }
  void dismissalTransitionDidEnd(bool completed) override {
    if (completed) removeBlur();
  }
private:
  void removeBlur() {
    if (_blur) _blur->removeFromSuperview();
    _blur.reset();
  }
  std::shared_ptr<UIView> _blur;
};

class UIKitPopoverPresentationController final : public UIPopoverPresentationController {
public:
  using UIPopoverPresentationController::UIPopoverPresentationController;

  void presentationTransitionDidEnd(bool completed) override {
    UIPopoverPresentationController::presentationTransitionDidEnd(completed);
    if (!completed) removeGlass();
  }

  void dismissalTransitionDidEnd(bool completed) override {
    UIPopoverPresentationController::dismissalTransitionDidEnd(completed);
    if (completed) removeGlass();
  }

protected:
  void layoutPopoverBackground(UIView& root, UIColor color, bool hasGlassSource) override {
    const bool usesSystemBackground = color == UIColor::systemBackground ||
        color == UIColor::secondarySystemGroupedBackground;
    if (!hasGlassSource || backgroundColor() || !usesSystemBackground) {
      removeGlass();
      UIPopoverPresentationController::layoutPopoverBackground(root, color, hasGlassSource);
      return;
    }
    // The dark popover raises both endpoints of the neutral material,
    // retaining the contrast and hue of its backdrop.
    const std::optional<NXFloat> luminosity =
        root.traitCollection()->userInterfaceStyle() == UIUserInterfaceStyle::dark
            ? std::optional<NXFloat>{.12f} : std::nullopt;
    if (!_glass || _glass->glassEffect()->luminosity() != luminosity) {
      UIGlassEffect material;
      material.setLuminosity(luminosity);
      if (_glass) {
        _glass->setEffect(material);
      } else {
        _glass = new_shared<BackdropEffectView>(material);
        _glass->setUserInteractionEnabled(false);
        root.insertSubviewAt(_glass, 0);
      }
    }
    root.setBackgroundColor(std::nullopt);
    _glass->layer()->setFrame(root.bounds());
    _glass->layer()->setCornerRadius(root.layer()->cornerRadius());
    _glass->layer()->setCornerCurve(root.layer()->cornerCurve());
  }

private:
  void removeGlass() {
    if (_glass) _glass->removeFromSuperview();
    _glass.reset();
  }

  std::shared_ptr<BackdropEffectView> _glass;
};

// Admit the movement before UIPan consumes its one-touch recognition distance.
// This also works when samples share a timestamp and velocity is still zero.
class SheetPanGesture final : public UIPanGestureRecognizer {
public:
  explicit SheetPanGesture(std::function<void()> action) : _action(std::move(action)) {
    setMaximumNumberOfTouches(1);
  }
  void touchesBegan(std::vector<std::shared_ptr<UITouch>> touches,
                    std::shared_ptr<UIEvent> event) override {
    UIPanGestureRecognizer::touchesBegan(touches, event);
    if (state() == UIGestureRecognizerState::possible && !touches.empty())
      _start = touches.front()->absoluteLocation();
  }
  void touchesMoved(std::vector<std::shared_ptr<UITouch>> touches,
                    std::shared_ptr<UIEvent> event) override {
    if (state() == UIGestureRecognizerState::possible && !touches.empty()) {
      const auto travel = touches.front()->absoluteLocation() - _start;
      if (std::max(std::abs(travel.x), std::abs(travel.y)) >= 10 &&
          std::abs(travel.x) >= std::abs(travel.y)) {
        setState(UIGestureRecognizerState::failed);
        return;
      }
    }
    UIPanGestureRecognizer::touchesMoved(std::move(touches), std::move(event));
  }

protected:
  void didChangeState() override {
    if (_action)
      _action();
  }

private:
  NXPoint _start;
  std::function<void()> _action;
};

class UIKitSheetPresentationController final
    : public UISheetPresentationController,
      public UIGestureRecognizerDelegate,
      public std::enable_shared_from_this<UIKitSheetPresentationController> {
public:
  using UISheetPresentationController::UISheetPresentationController;
  std::shared_ptr<UIView> presentedView() const override {
    return _glass ? _glass : UISheetPresentationController::presentedView();
  }

  void presentationTransitionWillBegin() override {
    auto content = UISheetPresentationController::presentedView();
    auto container = containerView();
    if (!content || !container || _dimming)
      return;
    _originalBackground = content->backgroundColor();
    const auto contentBackground = _originalBackground && _originalBackground->a() == 255 &&
        !std::dynamic_pointer_cast<UINavigationController>(presentedViewController());
    content->setBackgroundColor(std::nullopt);
    UIGlassEffect glassEffect(UIGlassEffectStyle::regular);
    glassEffect.setInteractive(true);
    _glass = new_shared<BackdropEffectView>(glassEffect);
    _glass->setClipsToBounds(true);
    BackdropInteractionAccess::useSheetInteraction(*_glass);
    BackdropInteractionAccess::setControlManaged(*_glass, true);
    // Adaptation can replace a popover while its content is still mounted.
    // In that case the glass takes the content's existing position in z-order.
    if (content->superview().lock() == container)
      container->insertSubviewBelow(_glass, content);
    _opaqueBackground = new_shared<UIView>();
    _opaqueBackground->setBackgroundColor(contentBackground ? *_originalBackground :
        UIColor::secondarySystemGroupedBackground);
    _opaqueBackground->setUserInteractionEnabled(false);
    _opaqueBackground->setAlpha(0);
    _glass->addSubview(_opaqueBackground);
    _glass->addSubview(content);
    _grabber = new_shared<UIView>();
    _grabber->setBackgroundColor(UIColor::tertiaryLabel);
    _grabber->layer()->setCornerRadius(2);
    _grabber->setUserInteractionEnabled(false);
    _glass->addSubview(_grabber);
    _dimming = new_shared<UIView>(container->bounds());
    _dimming->setBackgroundColor(UIColor::black);
    const auto dimmed = dimsPresenter();
    _dimming->setAlpha(0);
    _dimming->setUserInteractionEnabled(dimmed);
    if (_glass->superview().lock() == container) container->insertSubviewBelow(_dimming, _glass);
    else container->addSubview(_dimming);
    const auto coordinator = presentedViewController()->transitionCoordinator();
    if (!coordinator || !coordinator->animateAlongsideTransition([view = _dimming, dimmed](const auto&) {
          view->setAlpha(dimmed ? sheetDimmingOpacity : 0);
        })) _dimming->setAlpha(dimmed ? sheetDimmingOpacity : 0);
    const auto weak = weak_from_this();
    _tap = new_shared<UITapGestureRecognizer>();
    _tap->onStateChanged = [weak](auto gesture) {
      if (gesture->state() == UIGestureRecognizerState::ended)
        if (auto self = weak.lock()) self->requestInteractiveDismissal();
    };
    _dimming->addGestureRecognizer(_tap);
    _glassObserver = BackdropInteractionAccess::makeTouchObserver([weak](auto phase, const auto& touch) {
      const auto self = weak.lock();
      if (!self || !self->_glass) return;
      if (phase == UITouchPhase::began) {
        self->updateGlassInput();
        if (!self->canTrackDetentGesture()) return;
      }
      BackdropInteractionAccess::handleTouch(*self->_glass, phase, touch);
    });
    _glass->addGestureRecognizer(_glassObserver);
    _pan = new_shared<SheetPanGesture>([weak] {
      if (auto self = weak.lock()) self->drag();
    });
    _pan->delegate = shared_from_this();
    _glass->addGestureRecognizer(_pan);
  }

  void applyPresentedFrame(UIView& view, NXRect frame) override {
    UISheetPresentationController::applyPresentedFrame(view, frame);
    if (const auto content = UISheetPresentationController::presentedView(); content && content.get() != &view)
      PresentationViewAccess::setLogicalFrame(*content, view.bounds());
  }

  void containerViewDidLayoutSubviews() override {
    auto root = presentedView();
    auto container = containerView();
    if (!root || !container)
      return;
    if (const auto content = UISheetPresentationController::presentedView(); _glass && content)
      PresentationViewAccess::inheritPresentationTraits(*_glass, *content);
    const auto bounds = root->bounds();
    const auto frame = frameOfPresentedViewInContainerView();
    const auto maximum = maximumDetentValue();
    const auto detent = selectedDetentValue();
    // Every resting shorter detent is glass, including custom heights. As
    // the sheet grows past the highest shorter detent, the same progress
    // controls both the material and how far the panel sits from the edge.
    NXFloat shorter = 0;
    for (const auto value : resolvedDetentValues())
      if (value < maximum) shorter = std::max(shorter, value);
    const bool fullScreen = fillsCompactHeight();
    const auto fraction = !fullScreen && maximum > shorter ? std::clamp((detent - shorter) / (maximum - shorter), 0.f, 1.f) : 1.f;
    const auto solid = fraction * fraction * (3 - 2 * fraction);
    if (_opaqueBackground) {
      _opaqueBackground->setFrame(bounds);
      _opaqueBackground->setAlpha(solid);
    }
    _isFloatingDetent = fraction < 1;
    updateGlassInput();
    // Keep the content host in the hierarchy. Only its optical backdrop
    // fades out under the solid fill at full height.
    const auto remaining = 1 - fraction;
    if (_glass) BackdropInteractionAccess::setBackdropOpacity(*_glass,
        std::min(1.f, 5 * remaining * remaining * (1 + 2 * fraction)));
    if (_dimming) {
      _dimming->setFrame(container->bounds());
      const auto dimmed = dimsPresenter();
      const auto target = presentedViewController();
      if (!target || (!target->isBeingPresented() && !target->isBeingDismissed()))
        _dimming->setAlpha(dimmed ? sheetDimmingOpacity : 0);
      _dimming->setUserInteractionEnabled(dimmed);
    }
    if (_grabber) {
      const auto width = std::min(60.f, bounds.width());
      _grabber->setFrame(
          {bounds.midX() - width / 2, bounds.minY() + 6, width, 4});
      _grabber->setHidden(!prefersGrabberVisible());
    }
    const bool spansContainer = frame.width() >= container->bounds().width();
    const auto inset = std::min(floatingInset, bounds.width() / 2) * (spansContainer ? 1 - solid : 1);
    const auto scale =
        bounds.width() > 0
            ? std::max(0.f, (bounds.width() - inset * 2) / bounds.width())
            : 1.f;
    // When the compact-height sheet adapts to full screen, the window
    // provides the clipping. A second rounded mask exposes the dimmer.
    const auto radius = std::min({preferredCornerRadius().value_or(fullScreen ? 0 : 36),
                                  bounds.width() / 2, bounds.height() / 2});
    root->layer()->setCornerRadius(radius);
    root->layer()->setCornerCurve(CALayerCornerCurve::continuous);
    auto cornerConfiguration = UICornerConfiguration::corners(UICornerRadius::fixed(radius));
    if (!fullScreen && !preferredCornerRadius() && scale > 0) {
      if (const auto window = root->window()) {
        const auto screen = window->bounds();
        const auto bottomLeft = container->convertToView({frame.minX() + inset, frame.maxY() - inset}, window);
        const auto bottomRight = container->convertToView({frame.maxX() - inset, frame.maxY() - inset}, window);
        const auto bottomRadius = [&](UIRectCorner corner, NXPoint location, NXFloat horizontalInset) {
          const auto displayRadius = window->effectiveRadius(corner);
          const auto gap = std::max({0.f, horizontalInset, screen.maxY() - location.y});
          const auto concentric = std::clamp((displayRadius - gap) / scale, radius,
              std::min(bounds.width(), bounds.height()) / 2);
          // The live gap already includes detent progress, including zero at large.
          return UICornerRadius::fixed(concentric);
        };
        const auto top = UICornerRadius::fixed(radius);
        cornerConfiguration = UICornerConfiguration::uniformTopRadius(top,
            bottomRadius(UIRectCorner::bottomLeft, bottomLeft, bottomLeft.x - screen.minX()),
            bottomRadius(UIRectCorner::bottomRight, bottomRight, screen.maxX() - bottomRight.x));
      }
    }
    root->setCornerConfiguration(cornerConfiguration);
    const NXAffineTransform pose{scale, 0, 0, scale, 0, bounds.height() * (1 - scale) / 2 - inset};
    if (root->transform() != pose) root->setTransform(pose);
  }
  void presentationTransitionDidEnd(bool completed) override {
    // A built-in reversal leaves the host attached for the dismissal.
    if (!completed && (!_glass || _glass->superview().expired())) {
      UISheetPresentationController::dismissalTransitionDidEnd(true);
      cleanup();
    }
  }
  void dismissalTransitionWillBegin() override {
    _detentSettle.reset();
    _dragSource = DragSource::none;
    updateGlassInput();
    if (!_dimming) return;
    const auto target = presentedViewController();
    const auto coordinator = target ? target->transitionCoordinator() : nullptr;
    if (coordinator) coordinator->animateAlongsideTransition([view = _dimming](const auto&) {
      view->setAlpha(0);
    });
  }
  void dismissalTransitionDidEnd(bool completed) override {
    UISheetPresentationController::dismissalTransitionDidEnd(completed);
    if (completed)
      cleanup();
    else {
      if (_dimming) _dimming->setAlpha(dimsPresenter() ? sheetDimmingOpacity : 0);
      const auto root = presentedView();
      if (root && (hasInteractiveDetentValue() || PresentationViewAccess::transitionOffsetY(*root->layer()) > 0))
        settleToDetent(restingDetentValue(resolvedDetentValues()), 0);
    }
  }
  bool gestureRecognizerShouldReceiveTouch(
      std::shared_ptr<UIGestureRecognizer> gesture,
      std::shared_ptr<UITouch> touch) override {
    if (gesture != _pan)
      return true;
    auto root = presentedView();
    if (!root)
      return false;
    if (_dragSource != DragSource::none) return false;
    clearScrollCoordination();
    for (auto hit = touch->view().lock(); hit; hit = hit->superview().lock()) {
      if (const auto scroll = std::dynamic_pointer_cast<UIScrollView>(hit);
          scroll && ScrollViewContainerAccess::acceptsVerticalPan(*scroll)) {
        // A keyboard-dismissal pan already changes the sheet's visible height.
        // Do not also transfer the same travel to the detent or pull-to-dismiss.
        const auto mode = scroll->keyboardDismissMode();
        if (mode == UIScrollViewKeyboardDismissMode::interactive ||
            mode == UIScrollViewKeyboardDismissMode::interactiveWithAccessory) {
          const auto window = root->window();
          const auto editor = std::dynamic_pointer_cast<UIView>(UIResponder::currentFirstResponder());
          if (window && editor && editor->isDescendantOf(root) &&
              window->keyboardLayoutGuide()->layoutFrame().height() > window->safeAreaInsets().bottom)
            return false;
        }
        const auto weak = weak_from_this();
        _trackingScroll = scroll;
        ScrollViewContainerAccess::coordinatePresentationPan(*scroll, shared_from_this(),
            [weak](NXFloat proposed, NXFloat top) {
              if (const auto self = weak.lock()) return self->consumeScrollOffset(proposed, top);
              return proposed;
            }, [weak](auto state, NXFloat velocity) {
              if (const auto self = weak.lock()) self->finishDrag(state, velocity);
            });
        return false;
      }
      if (hit == root) break;
    }
    return true;
  }
  bool gestureRecognizerShouldReceivePress(std::shared_ptr<UIGestureRecognizer>,
                                           std::shared_ptr<UIPress>) override {
    return false;
  }
  bool gestureRecognizerShouldBegin(
      std::shared_ptr<UIGestureRecognizer> gesture) override {
    if (gesture != _pan)
      return true;
    return canTrackDetentGesture();
  }
private:
  enum class DragSource { none, card, scrollPull, scrollExpansion };

  void updateGlassInput() {
    const auto target = presentedViewController();
    if (_glass) BackdropInteractionAccess::setInputEnabled(*_glass,
        target && !target->isBeingDismissed() && _isFloatingDetent && !_detentSettle);
  }

  void prepareForAnimatedDetentChanges() override {
    if (_glass) BackdropInteractionAccess::cancelTouch(*_glass);
    if (!_detentSettle) return;
    _detentSettle.reset();
    setInteractiveDetentValue(std::nullopt);
    if (const auto root = presentedView())
      PresentationViewAccess::setTransitionOffsetY(*root, 0);
  }

  bool canTrackDetentGesture() const {
    const auto target = presentedViewController();
    const auto root = presentedView();
    return target && root && !target->isBeingPresented() && !target->isBeingDismissed() &&
        !PresentationViewAccess::animatesGeometry(*root->layer());
  }
  void clearScrollCoordination() {
    if (const auto scroll = _trackingScroll.lock())
      ScrollViewContainerAccess::clearPresentationPan(*scroll, this);
    _trackingScroll.reset();
  }

  void cleanup() {
    _detentSettle.reset();
    _dragSource = DragSource::none;
    clearScrollCoordination();
    if (_glass) {
      BackdropInteractionAccess::reset(*_glass);
      PresentationViewAccess::setTransitionOffsetY(*_glass, 0);
      _glass->removeGestureRecognizer(_pan);
      _glass->removeGestureRecognizer(_glassObserver);
      if (const auto content = UISheetPresentationController::presentedView()) {
        if (const auto parent = _glass->superview().lock())
          parent->insertSubviewBelow(content, _glass);
        else
          content->removeFromSuperview();
        content->setBackgroundColor(_originalBackground);
      }
      _glass->removeFromSuperview();
    }
    if (_opaqueBackground) _opaqueBackground->removeFromSuperview();
    if (_grabber) _grabber->removeFromSuperview();
    if (_dimming)
      _dimming->removeFromSuperview();
    _pan.reset();
    _glassObserver.reset();
    _tap.reset();
    _glass.reset();
    _opaqueBackground.reset();
    _grabber.reset();
    _dimming.reset();
  }
  bool beginDrag(DragSource source) {
    const bool catchesSettle = _detentSettle && hasInteractiveDetentValue();
    const auto limits = resolvedDetentValues();
    _minimumDetent = maximumDetentValue();
    _maximumDetent = 0;
    for (const auto detent : limits) {
      if (!std::isfinite(detent)) continue;
      _minimumDetent = std::min(_minimumDetent, detent);
      _maximumDetent = std::max(_maximumDetent, detent);
    }
    _maximumDetent = std::max(_maximumDetent, _minimumDetent);
    const auto position = catchesSettle ? _dragPosition : selectedDetentValue();
    if (source == DragSource::scrollExpansion && position >= _maximumDetent) return false;
    _detentSettle.reset();
    _dragPosition = position;
    _lastTranslation = 0;
    _dragSource = source;
    updateGlassInput();
    return true;
  }

  void settleToDetent(NXFloat destination, NXFloat velocity, std::optional<std::size_t> selection = std::nullopt) {
    const auto start = _dragPosition;
    const auto distance = std::abs(destination - start);
    // Keep the live height and pull offset available to either pan during
    // settlement. The public identifier can already report its destination.
    setInteractiveDetentValue(std::max(start, _minimumDetent));
    if (distance < .01f) {
      moveCard(destination);
      if (selection) selectDetentAtIndex(*selection);
      setInteractiveDetentValue(std::nullopt);
      layoutPresentedView();
      return;
    }
    const auto duration = std::clamp(distance / std::max(1600.f, std::abs(velocity)), .11f, .22f);
    const auto weak = weak_from_this();
    _detentSettle = runGlassMorph(duration, [weak, start, destination](double progress) {
      if (progress == 0) return;
      const auto self = weak.lock();
      if (!self) return;
      if (!self->hasInteractiveDetentValue()) {
        // A public selection or detent replacement now owns the geometry.
        self->_detentSettle.reset();
        if (const auto view = self->presentedView())
          PresentationViewAccess::setTransitionOffsetY(*view, 0);
        return;
      }
      const auto remaining = static_cast<NXFloat>(1 - progress);
      self->moveCard(std::lerp(destination, start, remaining * remaining * remaining));
    }, [weak] {
      if (const auto self = weak.lock(); self && self->_detentSettle) {
        self->_detentSettle.reset();
        self->setInteractiveDetentValue(std::nullopt);
        self->layoutPresentedView();
      }
    });
    if (selection) selectDetentAtIndex(*selection);
  }

  void moveCard(NXFloat position) {
    const auto previousHeight = std::max(_dragPosition, _minimumDetent);
    _dragPosition = std::min(position, _maximumDetent);
    const auto height = std::max(_dragPosition, _minimumDetent);
    const auto pull = height - _dragPosition;
    if (previousHeight != height) {
      setInteractiveDetentValue(height);
      layoutPresentedView();
    }
    if (const auto root = presentedView()) {
      const auto offset = allowsInteractiveDismissal() ? pull :
          Geometry::rubberBandClamp(pull, .4f, std::max(1.f, _minimumDetent));
      PresentationViewAccess::setTransitionOffsetY(*root, offset);
    }
  }

  NXFloat consumeScrollOffset(NXFloat proposed, NXFloat top) {
    const auto scroll = _trackingScroll.lock();
    if (!scroll || !canTrackDetentGesture()) return proposed;

    if (proposed < top) {
      if (_dragSource == DragSource::none) beginDrag(DragSource::scrollPull);
      moveCard(_dragPosition - (top - proposed));
      return top;
    }

    // Content must get back to its top before downward travel can move the
    // card. In the other direction, the card uses only the travel needed to
    // reach its next limit and the same pan can continue scrolling.
    const bool expands = prefersScrollingExpandsWhenScrolledToEdge();
    if (proposed == top) return proposed;
    if (_dragSource == DragSource::none &&
        (scroll->contentOffset().y > top + 1 || !expands || !beginDrag(DragSource::scrollExpansion))) return proposed;
    const auto limit = expands ? _maximumDetent : _minimumDetent;
    const auto consumed = std::min(proposed - top, std::max(0.f, limit - _dragPosition));
    if (consumed > 0) moveCard(_dragPosition + consumed);
    return proposed - consumed;
  }

  void finishDrag(UIGestureRecognizerState state, NXFloat velocity) {
    if (_dragSource == DragSource::none) return;
    _dragSource = DragSource::none;
    const auto target = presentedViewController();
    auto root = presentedView();
    if (!containerView() || !root || !target || target->isBeingDismissed() || root->superview().expired())
      return;

    const bool ended = state == UIGestureRecognizerState::ended;
    const auto pull = _minimumDetent - _dragPosition;
    if (ended && pull > 0 && (pull > _minimumDetent * .42f || velocity > 1100) &&
        requestInteractiveDismissal()) return;

    const auto values = resolvedDetentValues();
    // Cancelled contacts return to the detent owned before the drag. The
    // selected identifier has stayed unchanged throughout live tracking.
    const auto projected = std::max(_minimumDetent, _dragPosition) - velocity * .12f;
    const auto nearest = std::min_element(values.begin(), values.end(), [projected](auto a, auto b) {
      return std::abs(a - projected) < std::abs(b - projected);
    });
    if (ended && nearest != values.end() && std::isfinite(*nearest)) {
      settleToDetent(*nearest, velocity, static_cast<std::size_t>(nearest - values.begin()));
    } else {
      settleToDetent(restingDetentValue(values), 0);
    }
  }

  void drag() {
    const auto pan = _pan;
    if (!pan) return;
    const auto state = pan->state();
    if (state == UIGestureRecognizerState::began) beginDrag(DragSource::card);
    if (state == UIGestureRecognizerState::began || state == UIGestureRecognizerState::changed) {
      const auto translation = pan->translationInView(containerView()).y;
      moveCard(_dragPosition - (translation - _lastTranslation));
      _lastTranslation = translation;
    } else if (state == UIGestureRecognizerState::ended || state == UIGestureRecognizerState::cancelled ||
               state == UIGestureRecognizerState::failed) {
      finishDrag(state, pan->velocityIn(containerView()).y);
    }
  }
  std::shared_ptr<UIView> _dimming, _grabber, _opaqueBackground;
  std::shared_ptr<BackdropEffectView> _glass;
  std::shared_ptr<UIPanGestureRecognizer> _pan;
  std::shared_ptr<UIGestureRecognizer> _glassObserver;
  std::shared_ptr<CADisplayLink> _detentSettle;
  std::shared_ptr<UITapGestureRecognizer> _tap;
  std::weak_ptr<UIScrollView> _trackingScroll;
  std::optional<UIColor> _originalBackground;
  NXFloat _dragPosition = 0, _lastTranslation = 0, _minimumDetent = 0, _maximumDetent = 0;
  DragSource _dragSource = DragSource::none;
  bool _isFloatingDetent = false;
};
} // namespace
void registerUIKitPresentationControllers() {
  setPresentationControllerFactory(
      [](const auto &presented,
         const auto &presenting, auto style) -> std::shared_ptr<UIPresentationController> {
        switch (style) {
        case UIModalPresentationStyle::automatic:
        case UIModalPresentationStyle::pageSheet:
        case UIModalPresentationStyle::formSheet:
          return std::make_shared<UIKitSheetPresentationController>(presented,
                                                                    presenting);
        case UIModalPresentationStyle::blurOverFullScreen:
          return std::make_shared<BlurPresentationController>(presented, presenting);
        case UIModalPresentationStyle::popover:
          return std::make_shared<UIKitPopoverPresentationController>(presented, presenting);
        default:
          return nullptr;
        }
      });
}
} // namespace NXKit::Internal
