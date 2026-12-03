#pragma once
#include <UIView.h>
#include <UIWindow.h>
namespace NXKit::Internal {
// Presentation geometry is logical; a component kit may transform its visual
// surface without changing the safe area exposed to the controller content.
class PresentationViewAccess {
public:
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
} // namespace NXKit::Internal
