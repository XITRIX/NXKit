#include <UIActivityIndicatorView.h>
#include <UIKitRegistration.h>
#include <UINib.h>

#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkSurface.h"

#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <thread>

using namespace NXKit;

namespace {

int failures = 0;

void expect(bool passed, const char* message) {
  if (passed) return;
  ++failures;
  std::cerr << "FAIL: " << message << '\n';
}

SkBitmap render(const std::shared_ptr<UIActivityIndicatorView>& view, int scale) {
  const auto surface = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(64 * scale, 64 * scale));
  auto* canvas = surface->getCanvas();
  canvas->clear(SK_ColorTRANSPARENT);
  canvas->scale(scale, scale);
  view->layer()->presentationOrSelf()->skiaRender(canvas);
  SkBitmap bitmap;
  bitmap.allocN32Pixels(surface->width(), surface->height());
  expect(surface->readPixels(bitmap, 0, 0), "spinner raster is readable");
  return bitmap;
}

SkIRect inkBounds(const SkBitmap& bitmap) {
  auto rect = SkIRect::MakeEmpty();
  for (int y = 0; y < bitmap.height(); ++y)
    for (int x = 0; x < bitmap.width(); ++x)
      if (SkColorGetA(bitmap.getColor(x, y)) > 8)
        rect.join(SkIRect::MakeXYWH(x, y, 1, 1));
  return rect;
}

bool sameRaster(const SkBitmap& bitmap, const SkBitmap& other) {
  for (int y = 0; y < bitmap.height(); ++y)
    for (int x = 0; x < bitmap.width(); ++x)
      if (bitmap.getColor(x, y) != other.getColor(x, y)) return false;
  return true;
}

int bladeWidthAt(const SkBitmap& bitmap, int distance, int threshold = 30) {
  const auto center = bitmap.width() / 2;
  int width = 0;
  for (int x = center - 10; x < center + 10; ++x)
    if (SkColorGetA(bitmap.getColor(x, center - distance)) > threshold)
      ++width;
  return width;
}

void expectSeparatedSpokes(const SkBitmap& bitmap) {
  const auto center = bitmap.width() / 2;
  constexpr auto radius = 21;
  const auto alphaAt = [&](double angle) {
    const int x = center + static_cast<int>(std::floor(radius * std::sin(angle)));
    const int y = center + static_cast<int>(std::floor(-radius * std::cos(angle)));
    return SkColorGetA(bitmap.getColor(x, y));
  };
  constexpr double step = std::numbers::pi / 4;
  for (int spoke = 0; spoke < 8; ++spoke) {
    expect(alphaAt(spoke * step) > 20, "spinner draws each radial spoke");
    expect(alphaAt((spoke + .5) * step) == 0, "spinner leaves an open gap between spokes");
  }
  const auto innerWidth = bladeWidthAt(bitmap, 17);
  const auto outerWidth = bladeWidthAt(bitmap, 24);
  expect(innerWidth == outerWidth && innerWidth >= 7,
         "medium blade has an even width through both ends of its body");
  expect(SkColorGetA(bitmap.getColor(center, center)) == 0, "spinner leaves its center clear");
}

void styleAndColor() {
  using Style = UIActivityIndicatorViewStyle;
  auto view = new_shared<UIActivityIndicatorView>();
  expect(view->frame() == NXRect{}, "default initializer preserves the empty frame");
  expect(view->activityIndicatorViewStyle() == Style::medium, "default appearance is medium");
  expect(view->isUserInteractionEnabled(), "inherits the UIView interaction default");
  expect(view->hidesWhenStopped() && view->isHidden() && !view->isAnimating(),
         "initial view is stopped and uses automatic hiding");

  for (const auto& pair : std::array{std::pair{Style::medium, 20.f}, std::pair{Style::large, 37.f},
                                    std::pair{Style::white, 20.f}, std::pair{Style::whiteLarge, 37.f},
                                    std::pair{Style::gray, 20.f}}) {
    auto styled = new_shared<UIActivityIndicatorView>(pair.first);
    const auto expected = NXSize(pair.second, pair.second);
    expect(styled->activityIndicatorViewStyle() == pair.first, "style initializer preserves the requested enum");
    expect(styled->frame().size == expected && styled->intrinsicContentSize() == expected
        && styled->sizeThatFits({1, 1}) == expected && styled->sizeThatFits({500, 300}) == expected,
        "style initializer and fitting size use the platform-defined diameter");
  }

  const auto explicitFrame = NXRect(7, 9, 49, 51);
  auto framed = new_shared<UIActivityIndicatorView>(explicitFrame);
  framed->setColor(UIColor::red);
  framed->setActivityIndicatorViewStyle(Style::whiteLarge);
  expect(framed->frame() == explicitFrame && framed->style() == Style::whiteLarge
      && framed->intrinsicContentSize() == NXSize(37, 37), "changing style preserves a caller's frame");
  expect(framed->color() == UIColor::red, "style changes preserve a custom color");
  framed->setColor(std::nullopt);
  expect(framed->color() == UIColor::white, "null color restores the current style default");
  framed->setStyle(Style::gray);
  expect(framed->color() == UIColor::black.withAlphaComponent(.45f), "legacy gray uses its fixed neutral color");
  framed->setStyle(Style::medium);
  expect(framed->color() == UIColor::secondaryLabel, "modern default resolves semantically by appearance");

  bool rejected = false;
  try {
    framed->setActivityIndicatorViewStyle(static_cast<Style>(255));
  } catch (const std::invalid_argument&) {
    rejected = true;
  }
  expect(rejected && framed->style() == Style::medium, "invalid style leaves the previous state intact");

  registerUIKitViews();
  auto xml = UINib::fromString("<UIActivityIndicatorView activityIndicatorViewStyle=\"whiteLarge\" color=\"#ff0000\" hidesWhenStopped=\"false\"/>")
      ->instantiate<UIActivityIndicatorView>();
  expect(xml && xml->style() == Style::whiteLarge && !xml->isHidden()
      && xml->color().raw() == UIColor::red.raw(), "XML exposes the activity indicator's portable properties");
  expect(!framed->applyXMLAttribute("activityIndicatorViewStyle", "invalid")
      && !framed->applyXMLAttribute("hidesWhenStopped", "invalid"),
      "malformed XML values report failure");
}

void visibilityAndAnimation() {
  auto view = new_shared<UIActivityIndicatorView>(NXRect(12, 12, 40, 40));
  expect(inkBounds(render(view, 1)).isEmpty(), "default stopped indicator does not paint");

  view->setHidesWhenStopped(false);
  expect(!view->isHidden() && !view->isAnimating(), "disabling auto-hiding reveals the stopped indicator");
  for (int scale : {1, 2, 3}) {
    const auto raster = render(view, scale);
    const auto ink = inkBounds(raster);
    expect(ink.width() == 20 * scale && ink.height() == 20 * scale
        && ink.left() + ink.right() == 64 * scale && ink.top() + ink.bottom() == 64 * scale,
        "spinner stays centered and at its logical size at 1x, 2x and 3x");
    if (scale == 3) expectSeparatedSpokes(raster);
  }

  view->setStyle(UIActivityIndicatorViewStyle::large);
  const auto largeRaster = render(view, 3);
  const auto largeInk = inkBounds(largeRaster);
  expect(std::abs(largeInk.width() - 105) <= 1 && std::abs(largeInk.height() - 105) <= 1
      && largeInk.left() + largeInk.right() == 192 && largeInk.top() + largeInk.bottom() == 192,
         "large style centers a 35-point drawing in its 37-point fitting size");
  const auto innerWidth = bladeWidthAt(largeRaster, 27);
  const auto outerWidth = bladeWidthAt(largeRaster, 42);
  expect(innerWidth == outerWidth && innerWidth >= 14,
         "large blade has an even width through both ends of its body");
  view->setStyle(UIActivityIndicatorViewStyle::medium);

  view->setOverrideUserInterfaceStyle(UIUserInterfaceStyle::light);
  const auto light = render(view, 2);
  view->setOverrideUserInterfaceStyle(UIUserInterfaceStyle::dark);
  const auto dark = render(view, 2);
  expect(!sameRaster(light, dark), "default stroke responds to appearance changes");

  view->startAnimating();
  expect(view->isAnimating() && !view->isHidden(), "starting reveals the indicator");
  view->setHidden(true);
  view->startAnimating();
  view->setHidesWhenStopped(true);
  expect(view->isAnimating() && view->isHidden(), "redundant start and hide-policy changes preserve active visibility");

  view->setHidden(false);
  auto first = render(view, 2);
  std::this_thread::sleep_for(std::chrono::milliseconds(80));
  expect(!sameRaster(first, render(view, 2)), "running indicator visibly advances independently of layout");

  view->stopAnimating();
  expect(view->isHidden() && !view->isAnimating(), "stopping hides by default");
  view->setHidden(false);
  view->stopAnimating();
  expect(view->isHidden(), "stopping again reapplies automatic hiding");
  view->setHidesWhenStopped(false);
  const auto stopped = render(view, 2);
  expect(!inkBounds(stopped).isEmpty(), "an explicitly visible stopped indicator has a resting appearance");
  std::this_thread::sleep_for(std::chrono::milliseconds(40));
  expect(sameRaster(stopped, render(view, 2)), "stopping returns to a fixed drawing");
}

} // namespace

int main() {
  styleAndColor();
  visibilityAndAnimation();
  if (failures == 0) std::cout << "Activity indicator tests passed\n";
  return failures ? 1 : 0;
}
