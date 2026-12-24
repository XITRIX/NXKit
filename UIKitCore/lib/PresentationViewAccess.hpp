#pragma once
#include <UIView.h>
#include <UIViewController.h>
#include <UIWindow.h>
namespace NXKit::Internal {
class PresentationSourceVisibility;
// Presentation geometry is logical; a component kit may transform its visual
// surface without changing the safe area exposed to the controller content.
class PresentationViewAccess {
public:
  static void paceKeyboardTransition() {
    const auto prototype = UIView::currentAnimationPrototype;
    if (prototype) prototype->animationGroup->_keyboardStart.emplace();
  }
  static bool animateAnchoredPopover(UIPopoverPresentationController& popover,
                                    bool presenting, std::function<void(bool)> completion);
  static void disallowPresentationInterruption(UIViewController& controller) {
    controller._activePresentationCanBeInterrupted = false;
  }
  static void setModalSourceVisibility(UIViewController& controller,
                                       std::shared_ptr<PresentationSourceVisibility> source) {
    controller._modalSourceVisibility = std::move(source);
  }
  static void setPresentationGlass(UIView& view, const std::shared_ptr<UIView>& surface) {
    view._presentationGlassSurface = surface;
  }
  static std::shared_ptr<UIView> presentationGlassSurface(const UIView& view) {
    return view._presentationGlassSurface.lock();
  }
  static void inheritPresentationTraits(UIView& host, const UIView& content) {
    if (host._traitCollection == content._traitCollection) return;
    const auto previous = host._traitCollection;
    host._traitCollection = content._traitCollection;
    host.traitCollectionDidChange(previous);
  }
  static void retainPresentationSource(CALayer& layer) {
    ++layer._presentationSourceUses;
    if (layer._presentation) layer._presentation->_presentationSourceUses = layer._presentationSourceUses;
    if (layer._presentationSourceUses == 1) layer.setNeedsDisplay();
  }
  static void releasePresentationSource(CALayer& layer) {
    --layer._presentationSourceUses;
    if (layer._presentation) layer._presentation->_presentationSourceUses = layer._presentationSourceUses;
    if (!layer._presentationSourceUses) layer.setNeedsDisplay();
  }
  static void suppressSnapshotOriginal(UIView &view, bool suppressed) {
    view.layer()->setSnapshotSuppressed(suppressed);
  }
  static void setLogicalFrame(UIView& view, NXRect frame) {
    const auto layer = view.layer();
    const auto anchor = layer->anchorPoint();
    const auto position = frame.origin + NXPoint{frame.width() * anchor.x, frame.height() * anchor.y};
    const auto bounds = view.bounds();
    const bool moved = layer->position() != position;
    if (moved) layer->setPosition(position);
    if (bounds.size != frame.size) view.setBounds({bounds.origin, frame.size});
    else if (moved) view.updateCornerConfigurationTree();
    if (moved) {
      view.setNeedsUpdateSafeAreaInsets();
      if (view._preservesSuperviewLayoutMargins) view.setNeedsUpdateLayoutMargins();
    }
  }
  static bool animatesGeometry(const CALayer& layer) {
    return layer.animations.contains("bounds") || layer.animations.contains("position") ||
        layer.animations.contains("transform") || layer.animations.contains("presentationOffsetY");
  }
  static void drawSnapshot(UIView &view, SkCanvas *canvas) {
    const auto traits = UITraitCollection::current();
    const auto tint = UIColor::_currentTint;
    view.updateCurrentEnvironment();
    view.layer()->presentationOrSelf()->skiaRender(canvas, true, CALayer::RenderMode::snapshotRoot);
    UITraitCollection::setCurrent(traits);
    UIColor::_currentTint = tint;
  }
  static void setTransitionOffsetY(UIView &view, NXFloat offset) {
    view.layer()->setPresentationOffsetY(offset);
  }
  static NXFloat transitionOffsetY(const CALayer &layer) {
    return layer._presentationOffsetY;
  }
  static void setTransitionRotationY(UIView &view, NXFloat degrees) {
    view.layer()->setPresentationRotationY(degrees);
  }
  static void setTransitionVisualTransform(UIView &view, NXAffineTransform transform) {
    view.layer()->setPresentationVisualTransform(transform);
  }
  static NXAffineTransform transitionVisualTransform(const CALayer &layer) {
    return layer._presentationVisualTransform;
  }
  static void setTransientFocusRoot(UIWindow &window, const std::shared_ptr<UIView>& root) {
    window._transientFocusRoot = root;
  }
  static void clearTransientFocusRoot(UIWindow &window, const UIView* root) {
    if (window._transientFocusRoot.lock().get() == root) window._transientFocusRoot.reset();
  }
  static bool transferTouch(UIWindow& window, const std::shared_ptr<UITouch>& touch,
                            const std::shared_ptr<UIView>& receiver) {
    return window.transferResponderTouch(touch, receiver);
  }
  static void beginPansBehindPresentation(UIWindow& window, const UIView& presentation,
                                          const std::shared_ptr<UITouch>& touch, const std::shared_ptr<UIEvent>& event) {
    window.beginPansBehindPresentation(presentation, touch, event);
  }
  static bool hasRecognizedPan(const UIWindow& window, const std::shared_ptr<UITouch>& touch) {
    return window.hasRecognizedPan(touch);
  }
  static void setSafeAreaOverride(UIView &view,
                                  std::optional<UIEdgeInsets> insets) {
    if (view._presentationSafeAreaInsets == insets)
      return;
    view._presentationSafeAreaInsets = insets;
    view.setNeedsUpdateSafeAreaInsets();
  }
};

// A modal keeps its live origin in layout while its animation owns the image.
class PresentationSourceVisibility {
public:
  explicit PresentationSourceVisibility(const UIView& source) : _layer(source.layer()) {
    if (const auto layer = _layer.lock()) PresentationViewAccess::retainPresentationSource(*layer);
  }
  ~PresentationSourceVisibility() {
    if (const auto layer = _layer.lock()) PresentationViewAccess::releasePresentationSource(*layer);
  }
  PresentationSourceVisibility(const PresentationSourceVisibility&) = delete;
  PresentationSourceVisibility& operator=(const PresentationSourceVisibility&) = delete;

private:
  std::weak_ptr<CALayer> _layer;
};
} // namespace NXKit::Internal
