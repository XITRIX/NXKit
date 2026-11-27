#include <UIActivityIndicatorView.h>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <tools/IBTools.h>
namespace NXKit {
UIActivityIndicatorView::UIActivityIndicatorView(
    UIActivityIndicatorViewStyle style)
    : _style(style) {
  if (style != UIActivityIndicatorViewStyle::medium &&
      style != UIActivityIndicatorViewStyle::large)
    throw std::invalid_argument("Unsupported activity style");
  setUserInteractionEnabled(false);
  for (auto &segment : _segments) {
    segment = new_shared<CALayer>();
    layer()->addSublayer(segment);
  }
  setHidden(true);
}
void UIActivityIndicatorView::setStyle(UIActivityIndicatorViewStyle value) {
  if (value != UIActivityIndicatorViewStyle::medium &&
      value != UIActivityIndicatorViewStyle::large)
    throw std::invalid_argument("Unsupported activity style");
  if (_style == value)
    return;
  _style = value;
  invalidateIntrinsicContentSize();
  setNeedsLayout();
}
bool UIActivityIndicatorView::applyXMLAttribute(const std::string &name,
                                                const std::string &value) {
  if (UIView::applyXMLAttribute(name, value))
    return true;
  if (name == "style") {
    if (value == "large")
      setStyle(UIActivityIndicatorViewStyle::large);
    else if (value == "medium")
      setStyle(UIActivityIndicatorViewStyle::medium);
    else
      return false;
    return true;
  }
  if (name == "hidesWhenStopped") {
    if (auto parsed = valueToBool(value)) {
      setHidesWhenStopped(*parsed);
      return true;
    }
  }
  return false;
}
NXSize UIActivityIndicatorView::sizeThatFits(NXSize) {
  const NXFloat size = _style == UIActivityIndicatorViewStyle::large ? 37 : 20;
  return {size, size};
}
void UIActivityIndicatorView::startAnimating() {
  if (isAnimating())
    return;
  setHidden(false);
  _start = Timer();
  _displayLink = std::make_unique<CADisplayLink>(
      [weak = weak_from_base<UIActivityIndicatorView>()] {
        if (auto self = weak.lock())
          self->setNeedsLayout();
      });
  setNeedsLayout();
}
void UIActivityIndicatorView::stopAnimating() {
  _displayLink.reset();
  setHidden(_hidesWhenStopped);
}
void UIActivityIndicatorView::layoutSubviews() {
  UIView::layoutSubviews();
  const auto intrinsic = sizeThatFits({});
  const auto size =
      std::min({bounds().width(), bounds().height(), intrinsic.width});
  const NXFloat radius = size * .35f, length = size * .23f,
                thickness = size * .09f;
  const auto step =
      isAnimating() ? int(_start.getElapsedTimeInSeconds() * 12) % 12 : 0;
  for (int i = 0; i < 12; ++i) {
    const auto angle = NXFloat(i) * 2 * std::numbers::pi_v<NXFloat> / 12;
    auto &segment = _segments[i];
    segment->setBounds({0, 0, thickness, length});
    segment->setPosition({bounds().width() / 2 + std::sin(angle) * radius,
                          bounds().height() / 2 - std::cos(angle) * radius});
    segment->setCornerRadius(thickness / 2);
    segment->setTransform(NXTransform3D::identity.rotationBy(angle, 0, 0, 1));
    segment->setBackgroundColor(_color.withAlphaComponent(
        .15f + .85f * NXFloat((i - step + 12) % 12) / 11));
  }
}
} // namespace NXKit
