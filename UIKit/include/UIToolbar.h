#pragma once
#include <UIBarButtonItem.h>
#include <UIBarPosition.h>
#include <UIView.h>
namespace NXKit {
class UIToolbarDelegate : public UIBarPositioningDelegate {};
/** Initial portable toolbar: live bar items/custom views, flexible/fixed
   spaces, enabled/actions/menus and individual glass capsules. Appearance
   objects, background positioning and animated item transitions remain
   incomplete. */
class UIToolbar : public UIView {
public:
  static std::shared_ptr<UIView> init() { return new_shared<UIToolbar>(); }
  explicit UIToolbar(NXRect frame = {});
  void setItems(std::vector<std::shared_ptr<UIBarButtonItem>>,
                bool animated = false);
  const std::vector<std::shared_ptr<UIBarButtonItem>> &items() const {
    return _items;
  }
  void setDelegate(std::shared_ptr<UIToolbarDelegate> d) {
    _delegate = d;
    setNeedsLayout();
  }
  std::shared_ptr<UIToolbarDelegate> delegate() const {
    return _delegate.lock();
  }
  void layoutSubviews() override;
  NXSize sizeThatFits(NXSize size) override;
  bool point(NXPoint, UIEvent *) override;

private:
  std::vector<std::shared_ptr<UIBarButtonItem>> _items;
  std::vector<std::shared_ptr<UIView>> _controls, _capsules;
  std::weak_ptr<UIToolbarDelegate> _delegate;
  void rebuild();
};
} // namespace NXKit
