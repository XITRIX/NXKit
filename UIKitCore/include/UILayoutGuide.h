#pragma once
#include <Geometry.h>
#include <memory>
#include <string>
namespace NXKit {
class UIView;
/** Read-only geometry for UIView's built-in margin/safe-area guides. Constraint
    anchors, arbitrary guides and NSLayoutConstraint are not implemented. */
class UILayoutGuide {
public:
  NXRect layoutFrame() const;
  std::shared_ptr<UIView> owningView() const { return _view.lock(); }
  const std::string &identifier() const { return _identifier; }

private:
  friend class UIView;
  friend class KeyboardGuideTestHarness;
  struct KeyboardState;
  std::shared_ptr<KeyboardState> _keyboard;
  void updateKeyboard(NXFloat overlap, double duration);
  UILayoutGuide(std::shared_ptr<UIView> view, bool margins,
                bool readable = false)
      : _view(view), _margins(margins), _readable(readable),
        _identifier(readable  ? "UIViewReadableContentGuide"
                    : margins ? "UIViewLayoutMarginsGuide"
                              : "UIViewSafeAreaLayoutGuide") {}
  std::weak_ptr<UIView> _view;
  bool _margins, _readable;
  std::string _identifier;
};
} // namespace NXKit
