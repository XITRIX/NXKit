#include "include/effects/SkGradient.h"
#include <CAGradientLayer.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace NXKit {
namespace {
void validatePoint(NXPoint p) {
  if (!std::isfinite(p.x) || !std::isfinite(p.y))
    throw std::invalid_argument("Gradient point must be finite");
}
} // namespace
CAGradientLayer::CAGradientLayer(CAGradientLayer *layer)
    : CALayer(layer), _colors(layer->_colors), _locations(layer->_locations),
      _start(layer->_start), _end(layer->_end), _type(layer->_type) {}
std::shared_ptr<CALayer> CAGradientLayer::copy() {
  return new_shared<CAGradientLayer>(this);
}
void CAGradientLayer::setColors(std::vector<UIColor> value) {
  if (_locations && !value.empty() && _locations->size() != value.size())
    throw std::invalid_argument("Gradient color/stop count mismatch");
  if (_colors == value)
    return;
  onWillSet("colors");
  _colors = std::move(value);
}
void CAGradientLayer::setLocations(std::optional<std::vector<NXFloat>> value) {
  if (value) {
    if (!_colors.empty() && value->size() != _colors.size())
      throw std::invalid_argument("Gradient color/stop count mismatch");
    NXFloat previous = 0;
    for (auto position : *value) {
      if (!std::isfinite(position) || position < previous || position > 1)
        throw std::invalid_argument("Gradient stops must increase in [0,1]");
      previous = position;
    }
  }
  if (value == _locations)
    return;
  onWillSet("locations");
  _locations = std::move(value);
}
void CAGradientLayer::setStartPoint(NXPoint value) {
  validatePoint(value);
  if (_start == value)
    return;
  onWillSet("startPoint");
  _start = value;
}
void CAGradientLayer::setEndPoint(NXPoint value) {
  validatePoint(value);
  if (_end == value)
    return;
  onWillSet("endPoint");
  _end = value;
}
void CAGradientLayer::setType(CAGradientLayerType value) {
  if (value != CAGradientLayerType::axial &&
      value != CAGradientLayerType::radial)
    throw std::invalid_argument("Unsupported gradient type");
  if (_type == value)
    return;
  onWillSet("type");
  _type = value;
}
void CAGradientLayer::draw(SkCanvas *canvas) {
  if (_colors.empty())
    return;
  std::vector<SkColor4f> colors;
  for (const auto &color : _colors)
    colors.push_back(SkColor4f::FromColor(color.raw()));
  SkPaint paint;
  paint.setAntiAlias(true);
  if (colors.size() == 1)
    paint.setColor(colors[0], nullptr);
  else {
    const auto size = bounds().size;
    SkPoint points[] = {{_start.x * size.width, _start.y * size.height},
                        {_end.x * size.width, _end.y * size.height}};
    const SkSpan<const float> positions =
        _locations && !_locations->empty()
            ? SkSpan<const float>(_locations->data(), _locations->size())
            : SkSpan<const float>{};
    const SkGradient gradient(
        SkGradient::Colors(
            SkSpan<const SkColor4f>(colors.data(), colors.size()), positions,
            SkTileMode::kClamp),
        {});
    if (_type == CAGradientLayerType::axial)
      paint.setShader(SkShaders::LinearGradient(points, gradient));
    else {
      const auto rx = std::max(.001f, std::abs(points[1].x() - points[0].x()));
      const auto ry = std::max(.001f, std::abs(points[1].y() - points[0].y()));
      SkMatrix matrix;
      matrix.setScaleTranslate(rx, ry, points[0].x(), points[0].y());
      paint.setShader(SkShaders::RadialGradient({0, 0}, 1, gradient, &matrix));
    }
  }
  canvas->drawRect(SkRect::MakeWH(bounds().width(), bounds().height()), paint);
}
std::optional<AnimatableProperty> CAGradientLayer::value(std::string key) {
  if (key == "colors")
    return _colors;
  if (key == "locations")
    return _locations;
  if (key == "startPoint")
    return _start;
  if (key == "endPoint")
    return _end;
  return CALayer::value(key);
}
void CAGradientLayer::update(std::shared_ptr<CALayer> presentation,
                             std::shared_ptr<CABasicAnimation> animation,
                             float progress) {
  if (animation->keyPath && animation->fromValue) {
    auto target = std::static_pointer_cast<CAGradientLayer>(presentation);
    const auto &key = *animation->keyPath;
    if (key == "startPoint" || key == "endPoint") {
      if (auto start = std::any_cast<NXPoint>(&*animation->fromValue)) {
        auto end = animation->toValue
                       ? std::any_cast<NXPoint>(&*animation->toValue)
                       : nullptr;
        auto value =
            *start +
            ((end ? *end : (key == "startPoint" ? _start : _end)) - *start) *
                progress;
        if (key == "startPoint")
          target->setStartPoint(value);
        else
          target->setEndPoint(value);
      }
    } else if (key == "colors") {
      if (auto start =
              std::any_cast<std::vector<UIColor>>(&*animation->fromValue)) {
        auto end =
            animation->toValue
                ? std::any_cast<std::vector<UIColor>>(&*animation->toValue)
                : nullptr;
        const auto &colors = end ? *end : _colors;
        if (start->size() == colors.size()) {
          auto value = *start;
          for (size_t i = 0; i < value.size(); ++i)
            value[i] = value[i].interpolationTo(colors[i], progress);
          target->setColors(std::move(value));
        }
      }
    } else if (key == "locations") {
      if (auto start = std::any_cast<std::optional<std::vector<NXFloat>>>(
              &*animation->fromValue)) {
        auto end = animation->toValue
                       ? std::any_cast<std::optional<std::vector<NXFloat>>>(
                             &*animation->toValue)
                       : nullptr;
        const auto &locations = end ? *end : _locations;
        if (*start && locations && (*start)->size() == locations->size()) {
          auto values = **start;
          for (size_t i = 0; i < values.size(); ++i)
            values[i] += ((*locations)[i] - values[i]) * progress;
          target->setLocations(std::move(values));
        }
      }
    }
  }
  CALayer::update(std::move(presentation), std::move(animation), progress);
}
} // namespace NXKit
