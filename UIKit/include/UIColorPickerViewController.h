#pragma once

#include <UIViewController.h>

namespace NXKit {
class UIColorPickerViewController;

class UIColorPickerViewControllerDelegate {
public:
  virtual ~UIColorPickerViewControllerDelegate() = default;
  virtual void colorPickerViewControllerDidSelectColor(
      const std::shared_ptr<UIColorPickerViewController> &) {}
  virtual void colorPickerViewControllerDidSelectColor(
      const std::shared_ptr<UIColorPickerViewController> &picker, UIColor,
      bool continuously) {
    colorPickerViewControllerDidSelectColor(picker);
  }
  virtual void colorPickerViewControllerDidFinish(
      const std::shared_ptr<UIColorPickerViewController> &) {}
};

class UIColorPickerViewController : public UIViewController {
public:
  std::weak_ptr<UIColorPickerViewControllerDelegate> delegate;
  UIColor selectedColor() const { return _color; }
  void setSelectedColor(UIColor value);
  bool supportsAlpha() const { return _supportsAlpha; }
  void setSupportsAlpha(bool value);
  bool supportsEyedropper() const { return _supportsEyedropper; }
  void setSupportsEyedropper(bool value);
  NXFloat maximumLinearExposure() const { return _maximumLinearExposure; }
  void setMaximumLinearExposure(NXFloat value);

  void viewDidLoad() override;
  void viewDidLayoutSubviews() override;
  void viewWillDisappear(bool animated) override;
  void traitCollectionDidChange(std::shared_ptr<UITraitCollection>) override;

private:
  struct State;
  std::shared_ptr<State> _state;
  UIColor _color = UIColor::black;
  bool _supportsAlpha = true;
  bool _supportsEyedropper = true;
  NXFloat _maximumLinearExposure = 1;
  void select(UIColor color, bool continuous);
  void refresh();
};
} // namespace NXKit
