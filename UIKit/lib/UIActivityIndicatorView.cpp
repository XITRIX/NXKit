#include <UIActivityIndicatorView.h>

#include <CADisplayLink.h>
#include <tools/IBTools.h>

#include "include/core/SkPathBuilder.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace NXKit {
namespace {

using Clock = std::chrono::steady_clock;

NXFloat diameterForStyle(UIActivityIndicatorViewStyle style) {
  switch (style) {
    case UIActivityIndicatorViewStyle::whiteLarge:
    case UIActivityIndicatorViewStyle::large:
      return 37;
    case UIActivityIndicatorViewStyle::white:
    case UIActivityIndicatorViewStyle::gray:
    case UIActivityIndicatorViewStyle::medium:
      return 20;
  }
  throw std::invalid_argument("Unsupported activity indicator style");
}

UIColor defaultColorForStyle(UIActivityIndicatorViewStyle style) {
  switch (style) {
    case UIActivityIndicatorViewStyle::whiteLarge:
    case UIActivityIndicatorViewStyle::white:
      return UIColor::white;
    case UIActivityIndicatorViewStyle::gray:
      return UIColor::black.withAlphaComponent(.45f);
    case UIActivityIndicatorViewStyle::medium:
    case UIActivityIndicatorViewStyle::large:
      return UIColor::secondaryLabel;
  }
  throw std::invalid_argument("Unsupported activity indicator style");
}

NXRect frameForStyle(UIActivityIndicatorViewStyle style) {
  const auto diameter = diameterForStyle(style);
  return {0, 0, diameter, diameter};
}

SkPath makeBladePath(float halfWidth, float insideRadius) {
  constexpr float outsideRadius = .5f;
  const auto capDepth = .8f * halfWidth;
  const auto outerShoulder = -outsideRadius + capDepth;
  const auto innerShoulder = -insideRadius - capDepth;
  SkPathBuilder builder;
  builder.moveTo(-halfWidth, outerShoulder);
  builder.quadTo(-halfWidth, -outsideRadius, 0, -outsideRadius);
  builder.quadTo(halfWidth, -outsideRadius, halfWidth, outerShoulder);
  builder.lineTo(halfWidth, innerShoulder);
  builder.quadTo(halfWidth, -insideRadius, 0, -insideRadius);
  builder.quadTo(-halfWidth, -insideRadius, -halfWidth, innerShoulder);
  builder.close();
  return builder.detach();
}

class ActivityIndicatorLayer final : public CALayer {
public:
  ActivityIndicatorLayer() = default;
  explicit ActivityIndicatorLayer(ActivityIndicatorLayer *other)
      : CALayer(other), _diameter(other->_diameter), _color(other->_color),
        _animationStart(other->_animationStart) {}

  std::shared_ptr<CALayer> copy() override {
    return new_shared<ActivityIndicatorLayer>(this);
  }

  void setStyle(NXFloat diameter, UIColor color) {
    _diameter = diameter;
    _color = color;
    setNeedsDisplay();
  }

  void setAnimating(bool animating) {
    _animationStart = animating ? std::optional{Clock::now()} : std::nullopt;
    setNeedsDisplay();
  }

  void draw(SkCanvas *canvas) override {
    const auto size = bounds().size;
    // The large style reserves 37 points, including a one-point inset on each side.
    const bool large = _diameter > 20;
    const auto inkDiameter = large ? _diameter - 2 : _diameter;
    const auto diameter = std::min({size.width, size.height, inkDiameter});
    if (diameter <= 0 || !std::isfinite(diameter)) return;

    constexpr double revolutionSeconds = 1;
    const auto elapsed = _animationStart
        ? std::chrono::duration<double>(Clock::now() - *_animationStart).count() : 0;
    constexpr int spokeCount = 8;
    constexpr int stepDegrees = 360 / spokeCount;
    constexpr float minimumOpacity = .21f;
    const auto phase = std::fmod(elapsed / revolutionSeconds, 1.) * spokeCount;
    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setColor(_color.raw());
    const auto baseOpacity = paint.getAlphaf();

    static const auto mediumBlade = makeBladePath(.064f, .168f);
    static const auto largeBlade = makeBladePath(.072f, .161f);
    const auto& blade = large ? largeBlade : mediumBlade;
    canvas->save();
    canvas->translate(size.width / 2, size.height / 2);
    canvas->scale(diameter, diameter);
    for (int spoke = 0; spoke < spokeCount; ++spoke) {
      const auto offset = phase - spoke;
      const auto age = offset < 0 ? offset + spokeCount : offset;
      // Fade behind the sweep and rise into it over the last angular step.
      // Both sides meet at full brightness when the phase crosses a spoke.
      const auto intensity = age <= spokeCount - 1
          ? 1 - age / (spokeCount - 1)
          : age - (spokeCount - 1);
      paint.setAlphaf(baseOpacity * std::lerp(minimumOpacity, 1.f, float(intensity * intensity)));
      canvas->drawPath(blade, paint);
      canvas->rotate(stepDegrees);
    }
    canvas->restore();
  }

private:
  NXFloat _diameter = diameterForStyle(UIActivityIndicatorViewStyle::medium);
  UIColor _color = UIColor::secondaryLabel;
  std::optional<Clock::time_point> _animationStart;
};

} // namespace

UIActivityIndicatorView::UIActivityIndicatorView()
    : UIActivityIndicatorView(NXRect{}) {}

UIActivityIndicatorView::UIActivityIndicatorView(NXRect frame)
    : UIView(frame, new_shared<ActivityIndicatorLayer>()) {
  setHidden(true);
}

UIActivityIndicatorView::UIActivityIndicatorView(UIActivityIndicatorViewStyle style)
    : UIActivityIndicatorView(frameForStyle(style)) {
  setActivityIndicatorViewStyle(style);
}

UIActivityIndicatorView::~UIActivityIndicatorView() = default;

void UIActivityIndicatorView::setActivityIndicatorViewStyle(UIActivityIndicatorViewStyle style) {
  if (_style == style) return;
  const auto diameter = diameterForStyle(style);
  _style = style;
  std::static_pointer_cast<ActivityIndicatorLayer>(layer())->setStyle(diameter, color());
  invalidateIntrinsicContentSize();
}

void UIActivityIndicatorView::setHidesWhenStopped(bool value) {
  _hidesWhenStopped = value;
  if (!isAnimating()) setHidden(value);
}

UIColor UIActivityIndicatorView::color() const {
  return _color ? *_color : defaultColorForStyle(_style);
}

void UIActivityIndicatorView::setColor(std::optional<UIColor> value) {
  if (_color == value) return;
  _color = std::move(value);
  std::static_pointer_cast<ActivityIndicatorLayer>(layer())->setStyle(diameterForStyle(_style), color());
}

void UIActivityIndicatorView::startAnimating() {
  if (isAnimating()) return;
  _animating = true;
  setHidden(false);
  std::static_pointer_cast<ActivityIndicatorLayer>(layer())->setAnimating(true);
  updateDisplayLink();
}

void UIActivityIndicatorView::stopAnimating() {
  if (isAnimating()) {
    _animating = false;
    updateDisplayLink();
    std::static_pointer_cast<ActivityIndicatorLayer>(layer())->setAnimating(false);
  }
  if (_hidesWhenStopped) setHidden(true);
}

void UIActivityIndicatorView::didMoveToSuperview() {
  UIView::didMoveToSuperview();
  updateDisplayLink();
}

void UIActivityIndicatorView::updateDisplayLink() {
  if (!isAnimating() || superview().expired()) {
    _displayLink.reset();
    return;
  }
  if (_displayLink) return;
  _displayLink = std::make_unique<CADisplayLink>(
      [weak = weak_from_base<UIActivityIndicatorView>()] {
        const auto indicator = weak.lock();
        if (!indicator || indicator->bounds().width() <= 0 || indicator->bounds().height() <= 0)
          return;
        // Keep the logical animation active while hidden or off-window.
        for (auto view = std::static_pointer_cast<UIView>(indicator);
             view && !view->isHidden() && view->alpha() >= .01f;
             view = view->superview().lock()) {
          if (view->isHierarchyRoot()) {
            CALayer::requestFramerate(60);
            indicator->layer()->setNeedsDisplay();
            return;
          }
        }
      });
}

NXSize UIActivityIndicatorView::intrinsicContentSize() const {
  const auto diameter = diameterForStyle(_style);
  return {diameter, diameter};
}

NXSize UIActivityIndicatorView::sizeThatFits(NXSize) {
  return intrinsicContentSize();
}

bool UIActivityIndicatorView::applyXMLAttribute(const std::string &name, const std::string &value) {
  if (name == "style" || name == "activityIndicatorViewStyle") {
    if (value == "medium") setActivityIndicatorViewStyle(UIActivityIndicatorViewStyle::medium);
    else if (value == "large") setActivityIndicatorViewStyle(UIActivityIndicatorViewStyle::large);
    else if (value == "white") setActivityIndicatorViewStyle(UIActivityIndicatorViewStyle::white);
    else if (value == "whiteLarge") setActivityIndicatorViewStyle(UIActivityIndicatorViewStyle::whiteLarge);
    else if (value == "gray") setActivityIndicatorViewStyle(UIActivityIndicatorViewStyle::gray);
    else return false;
    return true;
  }
  if (name == "color") {
    if (value == "nil") {
      setColor(std::nullopt);
      return true;
    }
    const auto parsed = valueToColor(value);
    if (!parsed) return false;
    setColor(parsed);
    return true;
  }
  if (name == "hidesWhenStopped") {
    const auto parsed = valueToBool(value);
    if (!parsed) return false;
    setHidesWhenStopped(*parsed);
    return true;
  }
  return UIView::applyXMLAttribute(name, value);
}

} // namespace NXKit
