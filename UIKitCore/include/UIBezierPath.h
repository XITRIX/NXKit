#pragma once
#include <Geometry.h>
#include <NXAffineTransform.h>
#include <memory>
namespace NXKit {
class UIBezierPath;
class CAShapeLayer;
class CGPath {
public:
  CGPath(const CGPath &);
  ~CGPath();

private:
  friend class UIBezierPath;
  friend class CAShapeLayer;
  struct Storage;
  std::unique_ptr<Storage> storage;
  CGPath();
};
/** Portable path subset used by shape layers: oval, move/line/cubic, close,
    and affine transforms. Hit testing, dash/stroke/fill helpers are pending. */
class UIBezierPath {
public:
  UIBezierPath();
  ~UIBezierPath();
  static std::shared_ptr<UIBezierPath> bezierPathWithOvalInRect(NXRect);
  void moveToPoint(NXPoint);
  void addLineToPoint(NXPoint);
  void addCurveToPoint(NXPoint end, NXPoint control1, NXPoint control2);
  void closePath();
  void applyTransform(NXAffineTransform);
  std::shared_ptr<CGPath> cgPath() const;

private:
  std::shared_ptr<CGPath> _path;
};
} // namespace NXKit
