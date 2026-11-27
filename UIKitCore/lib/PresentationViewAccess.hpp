#pragma once
#include <UIView.h>
namespace NXKit::Internal {
// Presentation geometry is logical; a component kit may transform its visual
// surface without changing the safe area exposed to the controller content.
class PresentationViewAccess {
public:
  static void setSafeAreaOverride(UIView &view,
                                  std::optional<UIEdgeInsets> insets) {
    if (view._presentationSafeAreaInsets == insets)
      return;
    view._presentationSafeAreaInsets = insets;
    view.setNeedsUpdateSafeAreaInsets();
  }
};
} // namespace NXKit::Internal
