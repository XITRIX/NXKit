#include "include/core/SkContourMeasure.h"
#include "include/core/SkPathBuilder.h"
#include <CAShapeLayer.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace NXKit {
struct CGPath::Storage {
  SkPath path;
};
CGPath::CGPath() : storage(std::make_unique<Storage>()) {}
CGPath::CGPath(const CGPath &path)
    : storage(std::make_unique<Storage>(*path.storage)) {}
CGPath::~CGPath() = default;
namespace {
void finitePoint(NXPoint p) {
  if (!std::isfinite(p.x) || !std::isfinite(p.y))
    throw std::invalid_argument("Nonfinite path point");
}
} // namespace
UIBezierPath::UIBezierPath() : _path(std::shared_ptr<CGPath>(new CGPath())) {}
UIBezierPath::~UIBezierPath() = default;
std::shared_ptr<UIBezierPath>
UIBezierPath::bezierPathWithOvalInRect(NXRect rect) {
  finitePoint(rect.origin);
  if (!std::isfinite(rect.width()) || !std::isfinite(rect.height()) ||
      rect.width() < 0 || rect.height() < 0)
    throw std::invalid_argument("Invalid oval bounds");
  auto result = std::make_shared<UIBezierPath>();
  result->_path->storage->path =
      SkPathBuilder()
          .addOval(SkRect::MakeXYWH(rect.minX(), rect.minY(), rect.width(),
                                    rect.height()))
          .detach();
  return result;
}
void UIBezierPath::moveToPoint(NXPoint point) {
  finitePoint(point);
  SkPathBuilder builder(_path->storage->path);
  _path->storage->path = builder.moveTo(point.x, point.y).detach();
}
void UIBezierPath::addLineToPoint(NXPoint point) {
  finitePoint(point);
  SkPathBuilder builder(_path->storage->path);
  _path->storage->path = builder.lineTo(point.x, point.y).detach();
}
void UIBezierPath::addCurveToPoint(NXPoint end, NXPoint a, NXPoint b) {
  finitePoint(end);
  finitePoint(a);
  finitePoint(b);
  SkPathBuilder builder(_path->storage->path);
  _path->storage->path =
      builder.cubicTo(a.x, a.y, b.x, b.y, end.x, end.y).detach();
}
void UIBezierPath::closePath() {
  SkPathBuilder builder(_path->storage->path);
  _path->storage->path = builder.close().detach();
}
void UIBezierPath::applyTransform(NXAffineTransform transform) {
  for (auto v : {transform.m11, transform.m12, transform.m21, transform.m22,
                 transform.tX, transform.tY})
    if (!std::isfinite(v))
      throw std::invalid_argument("Nonfinite path transform");
  SkMatrix matrix;
  matrix.setAll(transform.m11, transform.m21, transform.tX, transform.m12,
                transform.m22, transform.tY, 0, 0, 1);
  SkPathBuilder builder(_path->storage->path);
  _path->storage->path = builder.transform(matrix).detach();
}
std::shared_ptr<CGPath> UIBezierPath::cgPath() const {
  return std::make_shared<CGPath>(*_path);
}
CAShapeLayer::CAShapeLayer(CAShapeLayer *layer)
    : CALayer(layer), _path(layer->_path), _fill(layer->_fill),
      _stroke(layer->_stroke), _lineWidth(layer->_lineWidth),
      _strokeStart(layer->_strokeStart), _strokeEnd(layer->_strokeEnd),
      _lineCap(layer->_lineCap) {}
std::shared_ptr<CALayer> CAShapeLayer::copy() {
  return new_shared<CAShapeLayer>(this);
}
void CAShapeLayer::setPath(std::shared_ptr<CGPath> path) {
  if (_path == path)
    return;
  _path = std::move(path);
  setNeedsDisplay();
}
void CAShapeLayer::setFillColor(std::optional<UIColor> color) {
  if (_fill == color)
    return;
  onWillSet("fillColor");
  _fill = std::move(color);
}
void CAShapeLayer::setStrokeColor(std::optional<UIColor> color) {
  if (_stroke == color)
    return;
  onWillSet("strokeColor");
  _stroke = std::move(color);
}
void CAShapeLayer::setLineWidth(NXFloat value) {
  if (!std::isfinite(value) || value < 0)
    throw std::invalid_argument("Invalid shape line width");
  if (_lineWidth == value)
    return;
  onWillSet("lineWidth");
  _lineWidth = value;
}
void CAShapeLayer::setStrokeStart(NXFloat value) {
  if (!std::isfinite(value))
    throw std::invalid_argument("Invalid stroke start");
  value = std::clamp(value, 0.f, 1.f);
  if (_strokeStart == value)
    return;
  onWillSet("strokeStart");
  _strokeStart = value;
}
void CAShapeLayer::setStrokeEnd(NXFloat value) {
  if (!std::isfinite(value))
    throw std::invalid_argument("Invalid stroke end");
  value = std::clamp(value, 0.f, 1.f);
  if (_strokeEnd == value)
    return;
  onWillSet("strokeEnd");
  _strokeEnd = value;
}
void CAShapeLayer::setLineCap(CAShapeLayerLineCap value) {
  if (value != CAShapeLayerLineCap::butt &&
      value != CAShapeLayerLineCap::round &&
      value != CAShapeLayerLineCap::square)
    throw std::invalid_argument("Invalid shape line cap");
  if (_lineCap == value)
    return;
  _lineCap = value;
  setNeedsDisplay();
}
void CAShapeLayer::draw(SkCanvas *canvas) {
  if (!_path)
    return;
  SkPaint paint;
  paint.setAntiAlias(true);
  if (_fill) {
    paint.setColor(_fill->raw());
    canvas->drawPath(_path->storage->path, paint);
  }
  if (!_stroke || _lineWidth <= 0 || _strokeEnd <= _strokeStart)
    return;
  paint.setColor(_stroke->raw());
  paint.setStyle(SkPaint::kStroke_Style);
  paint.setStrokeWidth(_lineWidth);
  paint.setStrokeCap(
      _lineCap == CAShapeLayerLineCap::round    ? SkPaint::kRound_Cap
      : _lineCap == CAShapeLayerLineCap::square ? SkPaint::kSquare_Cap
                                                : SkPaint::kButt_Cap);
  if (_strokeStart == 0 && _strokeEnd == 1) {
    canvas->drawPath(_path->storage->path, paint);
    return;
  }
  SkContourMeasureIter iterator(_path->storage->path, false);
  std::vector<sk_sp<SkContourMeasure>> contours;
  NXFloat length = 0;
  while (auto contour = iterator.next()) {
    length += contour->length();
    contours.push_back(contour);
  }
  SkPathBuilder builder;
  NXFloat offset = 0;
  for (const auto &contour : contours) {
    auto start = std::max(0.f, length * _strokeStart - offset),
         end = std::min(contour->length(), length * _strokeEnd - offset);
    if (end > start)
      (void)contour->getSegment(start, end, &builder, true);
    offset += contour->length();
  }
  canvas->drawPath(builder.detach(), paint);
}
std::optional<AnimatableProperty> CAShapeLayer::value(std::string key) {
  if (key == "fillColor")
    return _fill;
  if (key == "strokeColor")
    return _stroke;
  if (key == "lineWidth")
    return _lineWidth;
  if (key == "strokeStart")
    return _strokeStart;
  if (key == "strokeEnd")
    return _strokeEnd;
  return CALayer::value(key);
}
void CAShapeLayer::update(std::shared_ptr<CALayer> presentation,
                          std::shared_ptr<CABasicAnimation> animation,
                          float progress) {
  if (animation->keyPath && animation->fromValue) {
    auto target = std::static_pointer_cast<CAShapeLayer>(presentation);
    const auto &key = *animation->keyPath;
    if (key == "lineWidth" || key == "strokeStart" || key == "strokeEnd") {
      if (auto start = std::any_cast<NXFloat>(&*animation->fromValue)) {
        const auto end = animation->toValue
                             ? std::any_cast<NXFloat>(&*animation->toValue)
                             : nullptr;
        const auto model = key == "lineWidth"     ? _lineWidth
                           : key == "strokeStart" ? _strokeStart
                                                  : _strokeEnd;
        const auto value = *start + ((end ? *end : model) - *start) * progress;
        if (key == "lineWidth")
          target->setLineWidth(value);
        else if (key == "strokeStart")
          target->setStrokeStart(value);
        else
          target->setStrokeEnd(value);
      }
    } else if (key == "fillColor" || key == "strokeColor") {
      if (auto start =
              std::any_cast<std::optional<UIColor>>(&*animation->fromValue)) {
        const auto end =
            animation->toValue
                ? std::any_cast<std::optional<UIColor>>(&*animation->toValue)
                : nullptr;
        const auto color = end ? *end : (key == "fillColor" ? _fill : _stroke);
        const auto value =
            start->value_or(UIColor::clear)
                .interpolationTo(color.value_or(UIColor::clear), progress);
        if (key == "fillColor")
          target->setFillColor(value);
        else
          target->setStrokeColor(value);
      }
    }
  }
  CALayer::update(std::move(presentation), std::move(animation), progress);
}
} // namespace NXKit
