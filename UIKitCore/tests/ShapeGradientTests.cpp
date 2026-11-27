#include "include/core/SkBitmap.h"
#include "include/core/SkSurface.h"
#include <CAGradientLayer.h>
#include <CAShapeLayer.h>
#include <CATransaction.h>
#include <iostream>
using namespace NXKit;
namespace {
int failures = 0;
void expect(bool value, const char *message) {
  if (!value) {
    ++failures;
    std::cerr << "FAIL: " << message << '\n';
  }
}
SkBitmap render(const std::shared_ptr<CALayer> &layer, int width, int height) {
  auto surface = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(width, height));
  surface->getCanvas()->clear(SK_ColorTRANSPARENT);
  layer->skiaRender(surface->getCanvas());
  SkBitmap result;
  result.allocN32Pixels(width, height);
  surface->readPixels(result, 0, 0);
  return result;
}
Timer after(Timer origin, int ms) {
  origin.startTime.tv_usec += ms * 1000;
  origin.startTime.tv_sec += origin.startTime.tv_usec / 1000000;
  origin.startTime.tv_usec %= 1000000;
  return origin;
}
void gradients() {
  auto gradient = new_shared<CAGradientLayer>();
  gradient->setFrame({0, 0, 40, 40});
  gradient->setColors({UIColor::black.withAlphaComponent(0), UIColor::black});
  auto pixels = render(gradient, 40, 40);
  expect(SkColorGetA(pixels.getColor(20, 1)) < 20 &&
             SkColorGetA(pixels.getColor(20, 38)) > 240,
         "axial gradient paints transparent-to-black stops");
  expect(SkColorGetA(pixels.getColor(20, 20)) > 115 &&
             SkColorGetA(pixels.getColor(20, 20)) < 145,
         "axial midpoint interpolates alpha");
  gradient->setColors({UIColor::white, UIColor::black});
  gradient->setType(CAGradientLayerType::radial);
  gradient->setStartPoint({.5, .5});
  gradient->setEndPoint({1, 1});
  pixels = render(gradient, 40, 40);
  expect(SkColorGetR(pixels.getColor(20, 20)) > 230 &&
             SkColorGetR(pixels.getColor(0, 0)) < 10,
         "radial gradient uses unit endpoints and elliptic radii");
  auto animation = new_shared<CABasicAnimation>("startPoint");
  animation->duration = 1;
  animation->fromValue = NXPoint{0, 0};
  animation->toValue = NXPoint{1, 1};
  animation->timingFunction =
      new_shared<CAMediaTimingFunction>(kCAMediaTimingFunctionLinear);
  const auto origin = animation->creationTime;
  gradient->add(animation, "startPoint");
  gradient->animateAt(after(origin, 500));
  auto presentation =
      std::dynamic_pointer_cast<CAGradientLayer>(gradient->presentation());
  expect(presentation && std::abs(presentation->startPoint().x - .5f) < .01f,
         "gradient endpoint animation preserves subclass presentation state");
}
void shapes() {
  auto path = UIBezierPath::bezierPathWithOvalInRect({2, 2, 36, 36});
  path->applyTransform(NXAffineTransform::rotationBy(-90));
  path->applyTransform(NXAffineTransform::translationBy(0, 40));
  auto shape = new_shared<CAShapeLayer>();
  shape->setFrame({0, 0, 40, 40});
  shape->setPath(path->cgPath());
  shape->setFillColor({});
  shape->setStrokeColor(UIColor::white);
  shape->setLineWidth(3);
  shape->setLineCap(CAShapeLayerLineCap::round);
  shape->setStrokeEnd(.25f);
  auto pixels = render(shape, 40, 40);
  expect(SkColorGetA(pixels.getColor(20, 2)) > 200 &&
             SkColorGetA(pixels.getColor(38, 20)) > 200,
         "quarter oval stroke starts at the transformed twelve-o'clock point");
  expect(SkColorGetA(pixels.getColor(20, 38)) == 0 &&
             SkColorGetA(pixels.getColor(2, 20)) == 0,
         "strokeEnd trims remaining path contours");
  auto saved = shape->path();
  path->addLineToPoint({0, 0});
  expect(shape->path() == saved, "published CGPath is an immutable snapshot");
  auto animation = new_shared<CABasicAnimation>("strokeEnd");
  animation->duration = 1;
  animation->fromValue = 0.f;
  animation->toValue = 1.f;
  animation->timingFunction =
      new_shared<CAMediaTimingFunction>(kCAMediaTimingFunctionLinear);
  const auto origin = animation->creationTime;
  shape->add(animation, "strokeEnd");
  shape->animateAt(after(origin, 500));
  auto presentation =
      std::dynamic_pointer_cast<CAShapeLayer>(shape->presentation());
  expect(presentation && std::abs(presentation->strokeEnd() - .5f) < .01f,
         "trimmed stroke animations update the shape presentation");
}
} // namespace
int main() {
  CATransaction::setDisableActions(true);
  gradients();
  shapes();
  if (!failures)
    std::cout << "Shape and gradient raster/presentation tests passed\n";
  return failures ? 1 : 0;
}
