#include <UIColorPickerViewController.h>
namespace NXKit {
void UIColorPickerViewController::setSelectedColor(UIColor value) {
  _color = value;
  if (viewIsLoaded())
    updateComponents();
}
void UIColorPickerViewController::setSupportsAlpha(bool value) {
  _supportsAlpha = value;
  if (viewIsLoaded()) {
    _sliders[3]->setHidden(!value);
    _labels[3]->setHidden(!value);
    view()->setNeedsLayout();
  }
}
void UIColorPickerViewController::viewDidLoad() {
  UIViewController::viewDidLoad();
  view()->setBackgroundColor(UIColor::systemBackground);
  _preview = new_shared<UIView>();
  view()->addSubview(_preview);
  const std::array<std::string, 4> names = {"Red", "Green", "Blue", "Alpha"};
  for (size_t i = 0; i < 4; ++i) {
    _labels[i] = new_shared<UILabel>();
    _labels[i]->setText(names[i]);
    _sliders[i] = new_shared<UISlider>();
    _sliders[i]->addAction(
        UIAction("",
                 [weak = weak_from_base<UIColorPickerViewController>()] {
                   if (auto self = weak.lock())
                     self->colorChanged();
                 }),
        UIControlEvent::valueChanged);
    view()->addSubview(_labels[i]);
    view()->addSubview(_sliders[i]);
  }
  auto c = UIButtonConfiguration::filledButtonConfiguration();
  c.setTitle("Done");
  _done = UIButton::buttonWithConfiguration(
      c, UIAction("", [weak = weak_from_base<UIColorPickerViewController>()] {
        if (auto self = weak.lock()) {
          if (auto observer = self->delegate.lock())
            observer->colorPickerViewControllerDidFinish(self);
          self->dismiss(true);
        }
      }));
  view()->addSubview(_done);
  updateComponents();
  setSupportsAlpha(_supportsAlpha);
}
void UIColorPickerViewController::updateComponents() {
  auto c = _color.resolvedColorWithTraitCollection(traitCollection());
  const std::array<NXFloat, 4> components = {c.r() / 255.f, c.g() / 255.f,
                                             c.b() / 255.f, c.a() / 255.f};
  for (size_t i = 0; i < 4; ++i)
    _sliders[i]->setValue(components[i]);
  _preview->setBackgroundColor(_color);
}
void UIColorPickerViewController::colorChanged() {
  _color = UIColor(static_cast<unsigned char>(_sliders[0]->value() * 255),
                   static_cast<unsigned char>(_sliders[1]->value() * 255),
                   static_cast<unsigned char>(_sliders[2]->value() * 255),
                   static_cast<unsigned char>(
                       (_supportsAlpha ? _sliders[3]->value() : 1) * 255));
  _preview->setBackgroundColor(_color);
  if (auto observer = delegate.lock())
    observer->colorPickerViewControllerDidSelectColor(
        shared_from_base<UIColorPickerViewController>(), _color, true);
}
void UIColorPickerViewController::viewDidLayoutSubviews() {
  UIViewController::viewDidLayoutSubviews();
  const auto b = view()->bounds();
  const auto m = view()->layoutMargins();
  const auto safe = view()->safeAreaInsets();
  const auto width = std::max(0.f, b.width() - m.left - m.right);
  NXFloat y = safe.top + 16;
  const auto previewHeight = std::min(
      width / 3, std::max(0.f, (b.height() - safe.top - safe.bottom) / 4));
  _preview->setFrame({m.left, y, width, previewHeight});
  y += previewHeight + 16;
  for (size_t i = 0; i < (_supportsAlpha ? 4 : 3); ++i) {
    const auto labelHeight = _labels[i]->sizeThatFits({width, 1000}).height;
    _labels[i]->setFrame({m.left, y, width, labelHeight});
    y += labelHeight;
    const auto height = _sliders[i]->sizeThatFits({width, 1000}).height;
    _sliders[i]->setFrame({m.left, y, width, height});
    y += height + 12;
  }
  const auto height = _done->sizeThatFits({width, 1000}).height;
  _done->setFrame(
      {m.left, b.height() - safe.bottom - height - 16, width, height});
}
} // namespace NXKit
