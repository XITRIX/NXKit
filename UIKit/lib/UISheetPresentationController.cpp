#include "PresentationControllerFactory.hpp"
#include "UIKitSheetPresentationController.hpp"
#include <BackdropEffectView.h>
#include <UIControl.h>
#include <UINavigationController.h>
#include <UIPanGestureRecognizer.h>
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
// Admit the movement before UIPan consumes its one-touch recognition distance.
// This also works when samples share a timestamp and velocity is still zero.
class SheetPanGesture final : public UIPanGestureRecognizer {
public:
  explicit SheetPanGesture(std::function<void()> action)
      : _action(std::move(action)) {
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
  void presentationTransitionWillBegin() override {
    auto root = presentedView();
    auto container = containerView();
    if (!root || !container || _dimming)
      return;
    _originalBackground = root->backgroundColor();
    _originalTransform = root->transform();
    _originalCorner = root->layer()->cornerRadius();
    _originalCornerCurve = root->layer()->cornerCurve();
    _originalClips = root->clipsToBounds();
    root->setBackgroundColor(std::nullopt);
    root->setClipsToBounds(true);
    _glass = new_shared<BackdropEffectView>(
        UIGlassEffect(UIGlassEffectStyle::regular));
    _glass->setUserInteractionEnabled(false);
    root->insertSubviewAt(_glass, 0);
    _opaqueBackground = new_shared<UIView>();
    _opaqueBackground->setBackgroundColor(
        UIColor::secondarySystemGroupedBackground);
    _opaqueBackground->setUserInteractionEnabled(false);
    _opaqueBackground->setHidden(true);
    root->insertSubviewAt(_opaqueBackground, 0);
    _grabber = new_shared<UIView>();
    _grabber->setBackgroundColor(UIColor::tertiaryLabel);
    _grabber->layer()->setCornerRadius(2);
    _grabber->setUserInteractionEnabled(false);
    root->addSubview(_grabber);
    _dimming = new_shared<UIView>(container->bounds());
    _dimming->setBackgroundColor(UIColor::black);
    _dimming->setAlpha(.48f);
    container->addSubview(_dimming);
    const auto weak = weak_from_this();
    _tap = new_shared<UITapGestureRecognizer>();
    _tap->onStateChanged = [weak](auto gesture) {
      if (gesture->state() == UIGestureRecognizerState::ended)
        if (auto self = weak.lock(); self && self->allowsInteractiveDismissal())
          if (auto target = self->presentedViewController())
            target->dismiss(true);
    };
    _dimming->addGestureRecognizer(_tap);
    _pan = new_shared<SheetPanGesture>([weak] {
      if (auto self = weak.lock())
        self->drag();
    });
    _pan->delegate = shared_from_this();
    root->addGestureRecognizer(_pan);
  }
  void containerViewWillLayoutSubviews() override {
    // UIView::setFrame is expressed in the transformed coordinate space.
    // Reset only the model pose before UIKitCore applies the logical frame.
    if (auto root = presentedView())
      UIView::performWithoutAnimation(
          [&] { root->setTransform(NXAffineTransform::identity); });
    UISheetPresentationController::containerViewWillLayoutSubviews();
  }
  void containerViewDidLayoutSubviews() override {
    auto root = presentedView();
    auto container = containerView();
    if (!root || !container)
      return;
    const auto bounds = root->bounds();
    // At the largest available detent native form sheets become edge-attached
    // and opaque. Keep this appearance separate from the root's background API.
    const bool edgeAttached = selectedDetentValue() >= maximumDetentValue();
    if (_opaqueBackground) {
      _opaqueBackground->setFrame(bounds);
      _opaqueBackground->setHidden(!edgeAttached);
    }
    if (_glass)
      _glass->setHidden(edgeAttached);
    if (_dimming)
      _dimming->setFrame(container->bounds());
    if (_glass)
      _glass->setFrame(bounds);
    if (_grabber) {
      const auto width = std::min(60.f, bounds.width());
      _grabber->setFrame(
          {bounds.midX() - width / 2, bounds.minY() + 6, width, 4});
      _grabber->setHidden(!prefersGrabberVisible());
    }
    const auto inset = std::min(floatingInset, bounds.width() / 2);
    const auto scale =
        bounds.width() > 0
            ? std::max(0.f, (bounds.width() - inset * 2) / bounds.width())
            : 1.f;
    const auto radius =
        std::min({36.f, bounds.width() / 2, bounds.height() / 2});
    root->layer()->setCornerRadius(radius);
    root->layer()->setCornerCurve(CALayerCornerCurve::continuous);
    if (_glass) {
      _glass->layer()->setCornerRadius(radius);
      _glass->layer()->setCornerCurve(CALayerCornerCurve::continuous);
    }
    root->setTransform(
        edgeAttached
            ? NXAffineTransform::identity
            : NXAffineTransform{scale, 0, 0, scale, 0,
                                bounds.height() * (1 - scale) / 2 - inset});
  }
  void presentationTransitionDidEnd(bool completed) override {
    if (!completed) {
      UISheetPresentationController::dismissalTransitionDidEnd(true);
      cleanup();
    }
  }
  void dismissalTransitionDidEnd(bool completed) override {
    UISheetPresentationController::dismissalTransitionDidEnd(completed);
    if (completed)
      cleanup();
  }
  bool gestureRecognizerShouldReceiveTouch(
      std::shared_ptr<UIGestureRecognizer> gesture,
      std::shared_ptr<UITouch> touch) override {
    if (gesture != _pan)
      return true;
    auto root = presentedView();
    if (!root)
      return false;
    for (auto hit = touch->view().lock(); hit && hit != root;
         hit = hit->superview().lock())
      if (std::dynamic_pointer_cast<UIControl>(hit))
        return false;
    NXFloat header = prefersGrabberVisible() ? grabberReservation : 0;
    if (auto navigation = std::dynamic_pointer_cast<UINavigationController>(
            presentedViewController()))
      header = std::max(header, navigation->navigationBar()->frame().maxY());
    return touch->locationIn(root).y <= root->bounds().minY() + header;
  }
  bool gestureRecognizerShouldReceivePress(std::shared_ptr<UIGestureRecognizer>,
                                           std::shared_ptr<UIPress>) override {
    return false;
  }
  bool gestureRecognizerShouldBegin(
      std::shared_ptr<UIGestureRecognizer> gesture) override {
    if (gesture != _pan)
      return true;
    return presentedViewController() &&
           !presentedViewController()->isBeingPresented() &&
           !presentedViewController()->isBeingDismissed();
  }

private:
  void cleanup() {
    _dragging = false;
    if (auto root = presentedView()) {
      if (_pan)
        root->removeGestureRecognizer(_pan);
      if (_glass)
        _glass->removeFromSuperview();
      if (_opaqueBackground)
        _opaqueBackground->removeFromSuperview();
      if (_grabber)
        _grabber->removeFromSuperview();
      root->setTransform(_originalTransform);
      root->layer()->setCornerRadius(_originalCorner);
      root->layer()->setCornerCurve(_originalCornerCurve);
      root->setClipsToBounds(_originalClips);
      root->setBackgroundColor(_originalBackground);
    }
    if (_dimming)
      _dimming->removeFromSuperview();
    _pan.reset();
    _tap.reset();
    _glass.reset();
    _opaqueBackground.reset();
    _grabber.reset();
    _dimming.reset();
  }
  void drag() {
    if (!_pan)
      return;
    const auto state = _pan->state();
    if (state == UIGestureRecognizerState::began) {
      _dragging = true;
      _dragStart = selectedDetentValue();
    }
    if (state == UIGestureRecognizerState::began ||
        state == UIGestureRecognizerState::changed) {
      const auto value =
          _dragStart - _pan->translationInView(containerView()).y;
      const auto values = resolvedDetentValues();
      const auto minimum =
          values.empty() ? 0.f
                         : *std::min_element(values.begin(), values.end());
      setInteractiveDetentValue(
          allowsInteractiveDismissal() ? value : std::max(value, minimum));
      layoutPresentedView();
      return;
    }
    if (state != UIGestureRecognizerState::ended &&
        state != UIGestureRecognizerState::cancelled &&
        state != UIGestureRecognizerState::failed)
      return;
    if (!_dragging)
      return;
    _dragging = false;
    auto target = presentedViewController();
    if (!containerView() || !target || target->isBeingDismissed() ||
        !target->view()->superview().lock()) {
      setInteractiveDetentValue(std::nullopt);
      return;
    }
    const auto value = selectedDetentValue();
    const auto values = resolvedDetentValues();
    if (values.empty())
      return;
    const auto minimum = *std::min_element(values.begin(), values.end());
    const auto velocity = _pan->velocityIn(containerView()).y;
    if (state == UIGestureRecognizerState::ended &&
        allowsInteractiveDismissal() &&
        (value < minimum * .7f || (velocity > 1100 && value < minimum))) {
      setInteractiveDetentValue(std::nullopt);
      if (auto target = presentedViewController())
        target->dismiss(true);
      return;
    }
    auto nearest = std::min_element(
        values.begin(), values.end(), [value, velocity](auto a, auto b) {
          const auto proposed = value - velocity * .12f;
          return std::abs(a - proposed) < std::abs(b - proposed);
        });
    const auto index = std::size_t(nearest - values.begin());
    animateChanges([&] { selectDetentAtIndex(index); });
  }
  std::shared_ptr<UIView> _dimming, _grabber, _opaqueBackground;
  std::shared_ptr<BackdropEffectView> _glass;
  std::shared_ptr<UIPanGestureRecognizer> _pan;
  std::shared_ptr<UITapGestureRecognizer> _tap;
  std::optional<UIColor> _originalBackground;
  NXAffineTransform _originalTransform;
  NXFloat _originalCorner = 0, _dragStart = 0;
  bool _originalClips = false, _dragging = false;
  CALayerCornerCurve _originalCornerCurve = CALayerCornerCurve::circular;
};
} // namespace
void registerUIKitPresentationControllers() {
  setPresentationControllerFactory(
      [](const auto &presented,
         const auto &presenting) -> std::shared_ptr<UIPresentationController> {
        switch (presented->modalPresentationStyle()) {
        case UIModalPresentationStyle::automatic:
        case UIModalPresentationStyle::pageSheet:
        case UIModalPresentationStyle::formSheet:
          return std::make_shared<UIKitSheetPresentationController>(presented,
                                                                    presenting);
        default:
          return nullptr;
        }
      });
}
} // namespace NXKit::Internal
