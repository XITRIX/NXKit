#pragma once
#include <CALayer.h>
namespace NXKit {
enum class CAGradientLayerType { axial, radial };
/** Axial/elliptical-radial gradients with unit-space endpoints and color stops.
    Color/endpoint presentation animations are supported for equal stop counts.
    Conic gradients and color-space selection remain pending. */
class CAGradientLayer : public CALayer {
public:
  CAGradientLayer() = default;
  explicit CAGradientLayer(CAGradientLayer *);
  std::shared_ptr<CALayer> copy() override;
  const std::vector<UIColor> &colors() const { return _colors; }
  void setColors(std::vector<UIColor>);
  const std::optional<std::vector<NXFloat>> &locations() const {
    return _locations;
  }
  void setLocations(std::optional<std::vector<NXFloat>>);
  NXPoint startPoint() const { return _start; }
  void setStartPoint(NXPoint);
  NXPoint endPoint() const { return _end; }
  void setEndPoint(NXPoint);
  CAGradientLayerType type() const { return _type; }
  void setType(CAGradientLayerType);
  void draw(SkCanvas *) override;
  std::optional<AnimatableProperty> value(std::string) override;

protected:
  void update(std::shared_ptr<CALayer>, std::shared_ptr<CABasicAnimation>,
              float) override;

private:
  std::vector<UIColor> _colors;
  std::optional<std::vector<NXFloat>> _locations;
  NXPoint _start{.5f, 0}, _end{.5f, 1};
  CAGradientLayerType _type = CAGradientLayerType::axial;
};
} // namespace NXKit
