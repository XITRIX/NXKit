#pragma once
#include <UIButton.h>
#include <UISlider.h>
#include <UIViewController.h>
#include <array>
namespace NXKit {
class UIColorPickerViewController;
class UIColorPickerViewControllerDelegate {
public:
  virtual ~UIColorPickerViewControllerDelegate() = default;
  virtual void colorPickerViewControllerDidSelectColor(
      const std::shared_ptr<UIColorPickerViewController> &, UIColor, bool) {}
  virtual void colorPickerViewControllerDidFinish(
      const std::shared_ptr<UIColorPickerViewController> &) {}
};
/** Minimum portable picker: RGBA sliders, preview, continuous delegate updates
    and finish. Native grid/spectrum/eyedropper/saved-color UI is not
   implemented. */
class UIColorPickerViewController : public UIViewController {
public:
  std::weak_ptr<UIColorPickerViewControllerDelegate> delegate;
  UIColor selectedColor() const { return _color; }
  void setSelectedColor(UIColor value);
  bool supportsAlpha() const { return _supportsAlpha; }
  void setSupportsAlpha(bool value);
  void viewDidLoad() override;
  void viewDidLayoutSubviews() override;

private:
  UIColor _color = UIColor::white;
  bool _supportsAlpha = true;
  std::shared_ptr<UIView> _preview;
  std::array<std::shared_ptr<UISlider>, 4> _sliders;
  std::array<std::shared_ptr<UILabel>, 4> _labels;
  std::shared_ptr<UIButton> _done;
  void updateComponents();
  void colorChanged();
};
} // namespace NXKit
