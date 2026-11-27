#pragma once
#include <CALayer.h>
#include <UIBezierPath.h>
namespace NXKit {
enum class CAShapeLayerLineCap { butt, round, square };
/** Minimum shape layer with path fill/stroke, line caps and trimmed strokes.
    Stroke/color/width animations work; path morphing, dash patterns, winding
    rules and line joins beyond the renderer's default remain pending. */
class CAShapeLayer : public CALayer {
public:
  CAShapeLayer() = default;
  explicit CAShapeLayer(CAShapeLayer *);
  std::shared_ptr<CALayer> copy() override;
  std::shared_ptr<CGPath> path() const { return _path; }
  void setPath(std::shared_ptr<CGPath>);
  std::optional<UIColor> fillColor() const { return _fill; }
  void setFillColor(std::optional<UIColor>);
  std::optional<UIColor> strokeColor() const { return _stroke; }
  void setStrokeColor(std::optional<UIColor>);
  NXFloat lineWidth() const { return _lineWidth; }
  void setLineWidth(NXFloat);
  NXFloat strokeStart() const { return _strokeStart; }
  void setStrokeStart(NXFloat);
  NXFloat strokeEnd() const { return _strokeEnd; }
  void setStrokeEnd(NXFloat);
  CAShapeLayerLineCap lineCap() const { return _lineCap; }
  void setLineCap(CAShapeLayerLineCap);
  void draw(SkCanvas *) override;
  std::optional<AnimatableProperty> value(std::string) override;

protected:
  void update(std::shared_ptr<CALayer>, std::shared_ptr<CABasicAnimation>,
              float) override;

private:
  std::shared_ptr<CGPath> _path;
  std::optional<UIColor> _fill = UIColor::black, _stroke;
  NXFloat _lineWidth = 1, _strokeStart = 0, _strokeEnd = 1;
  CAShapeLayerLineCap _lineCap = CAShapeLayerLineCap::butt;
};
} // namespace NXKit
