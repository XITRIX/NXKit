#pragma once
#include <UIView.h>
namespace NXKit::Internal {
class ViewTraitAccess {
public:
  static void inherit(UIView &view,
                      const std::shared_ptr<UITraitCollection> &traits) {
    const auto previous = view._traitCollection;
    view._traitCollection = traits;
    view.traitCollectionDidChange(previous);
  }
};
} // namespace NXKit::Internal
