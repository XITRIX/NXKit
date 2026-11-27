#pragma once
#include <Geometry.h>
#include <Timer.h>
#include <UIGestureRecognizer.h>
namespace NXKit {
/** Initial two-touch pinch: scale, centroid, velocity, reset and arena
   delegates. Pair replacement and Apple's exact recognition thresholds are
   unverified. */
class UIPinchGestureRecognizer : public UIGestureRecognizer {
public:
  using UIGestureRecognizer::UIGestureRecognizer;
  NXFloat scale() const { return _scale; }
  void setScale(NXFloat);
  NXFloat velocity() const { return _velocity; }
  NXPoint locationInView(const std::shared_ptr<UIView> &);
  size_t numberOfTouches() const override;
  void touchesBegan(std::vector<std::shared_ptr<UITouch>>,
                    std::shared_ptr<UIEvent>) override;
  void touchesMoved(std::vector<std::shared_ptr<UITouch>>,
                    std::shared_ptr<UIEvent>) override;
  void touchesEnded(std::vector<std::shared_ptr<UITouch>>,
                    std::shared_ptr<UIEvent>) override;
  void touchesCancelled(std::vector<std::shared_ptr<UITouch>>,
                        std::shared_ptr<UIEvent>) override;

protected:
  void reset() override;

private:
  std::vector<std::shared_ptr<UITouch>> _touches;
  NXFloat _scale = 1, _velocity = 0, _baseline = 0;
  Timer _sampleTime;
  NXFloat distance() const;
};
} // namespace NXKit
