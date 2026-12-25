#include "../lib/ColorPickerControls.hpp"
#include "../lib/CABackdropEffectLayer.hpp"
#include "RasterTestContext.hpp"
#include "../lib/UIScrollPocket.hpp"
#include <UINavigationController.h>
#include <UINavigationItem.h>
#include <UINavigationBar.h>
#include "../../UIKitCore/lib/WindowResize.hpp"
#include <BackdropEffectView.h>
#include <LensView.h>
#include <UIButton.h>
#include <UIColorPickerViewController.h>
#include <UILayoutGuide.h>
#include <UIScrollView.h>
#include <UIStackView.h>
#include <UITextField.h>
#include <UIWindow.h>
#include <UISlider.h>
#include <iostream>

namespace NXKit {
class KeyboardGuideTestHarness {
public:
  static void setOverlap(const std::shared_ptr<UIWindow>& window, NXFloat height) {
    window->keyboardLayoutGuide()->updateKeyboard(height, 0);
  }
};
class LensViewTestHarness {
public:
  static float backdropOpacity(const std::shared_ptr<LensView> &lens) {
    return std::static_pointer_cast<CABackdropEffectLayer>(lens->_warpBackdrop->layer())
        ->backdropOpacity();
  }
  static auto backdrop(const std::shared_ptr<LensView> &lens) {
    return lens->_warpBackdrop->effect();
  }
};
class UISliderTestHarness {
public:
  static auto lens(const std::shared_ptr<UISlider> &s) { return s->_lens; }
  static auto rail(const std::shared_ptr<UISlider> &s) { return s->_track->frame(); }
  static void advance(const std::shared_ptr<UISlider> &s, double seconds) {
    s->advanceThumb(seconds);
  }
};
} // namespace NXKit

using namespace NXKit;
using namespace NXKit::Internal::Picker;
namespace {
int failures = 0;
void expect(bool success, const char *label) {
  if (!success) {
    std::cerr << "FAIL " << label << "\n";
    ++failures;
  }
}
struct Observer : UIColorPickerViewControllerDelegate {
  std::vector<bool> events;
  void
  colorPickerViewControllerDidSelectColor(const std::shared_ptr<UIColorPickerViewController> &p,
                                          UIColor c, bool continuous) override {
    expect(c == p->selectedColor(), "delegate reads updated selection");
    events.push_back(continuous);
  }
};
struct Legacy : UIColorPickerViewControllerDelegate {
  int count = 0;
  void colorPickerViewControllerDidSelectColor(
      const std::shared_ptr<UIColorPickerViewController> &) override {
    ++count;
  }
};
void colors() {
  expect(gridColor(-1, -1) == 0xffffff && gridColor(1, 1) == 0xdfeed4, "grid clamps edge touches");
  expect(gridColor(119.f / 408, 142.f / 340) == 0x7a219e, "UIKit grid selection");
  expect(parseHex("#3cF") == 0x33ccff && parseHex("0073D7") == 0x0073d7, "hex input");
  expect(!parseHex("00") && !parseHex("fff.zz") && !parseHex("fff00000"),
         "reject partial and invalid hex");
  auto c = components(spectrum(259.f / 408, 194.f / 340));
  expect(c[0] == 0 && std::abs(c[1] - 115) <= 1 && std::abs(c[2] - 215) <= 1,
         "UIKit spectrum selection");
  auto projected = spectrumPoint(0x33cc66);
  expect(projected && std::abs(projected->at(0) - .658f) < .005f &&
             std::abs(projected->at(1) - .409f) < .005f,
         "UIKit positions an interior selection by hue and brightness");
  for (int i = 0; i <= 40; i++)
    for (int j = 0; j <= 60; j++) {
      auto rgb = spectrum(i / 40.f, j / 60.f);
      auto point = spectrumPoint(rgb);
      expect(point && spectrum(point->at(0), point->at(1)) == rgb,
             "spectrum projection round trip");
    }
  auto p3 = convert({255, 0, 0}, true);
  expect(p3 == RGB{234, 51, 35} && convert({255, 0, 0}, false) == RGB{255, 0, 0},
         "D65 primaries with gamut clipping");
  auto base = UIColor(55, 128, 255, 42);
  auto hdr = UIColor::colorWithLinearExposure(base, 4);
  expect(hdr.linearExposure() == 4 && hdr.standardDynamicRangeColor() == base &&
             hdr.r() > base.r() && hdr.b() == 255,
         "HDR retains the SDR source");
  expect(hdr.withAlphaComponent(1).linearExposure() == 4 && hdr.withAlphaComponent(1).a() == 255,
         "changing alpha retains exposure");
}
void picker() {
  auto p = new_shared<UIColorPickerViewController>();
  expect(p->supportsAlpha() && p->supportsEyedropper() && p->maximumLinearExposure() == 1 &&
             p->selectedColor().raw() == 0xff000000,
         "SDK defaults");
  auto observer = std::make_shared<Observer>();
  p->delegate = observer;
  auto color = UIColor(51, 204, 102, 166);
  p->setMaximumLinearExposure(3);
  p->setSelectedColor(UIColor::colorWithLinearExposure(color, 4));
  expect(p->selectedColor().linearExposure() == 3, "maximum exposure clamps selection");
  p->setMaximumLinearExposure(1);
  p->setSupportsAlpha(false);
  p->setSupportsEyedropper(false);
  expect(p->selectedColor() == color && observer->events.empty(),
         "configuration leaves initial alpha and sends no event");
  auto root = p->view();
  root->setFrame({0, 0, 440, 956});
  root->layoutIfNeeded();
  const auto children = p->children();
  auto nav = children.size() == 1 ? std::dynamic_pointer_cast<UINavigationController>(children[0])
                                  : nullptr;
  expect(nav && nav->topViewController(), "picker embeds a navigation controller");
  if (!nav || !nav->topViewController())
    return;
  auto screen = nav->topViewController();
  const auto item = screen->navigationItem();
  expect(item->title() == "Colors" && item->leftBarButtonItem() && !item->rightBarButtonItem(),
         "close remains available when the eyedropper is disabled");
  p->setSupportsEyedropper(true);
  expect(item->rightBarButtonItem() != nullptr, "eyedropper bar item can be enabled live");
  auto body = screen->contentScrollViewForEdge(NSDirectionalRectEdge::top);
  expect(body && body->frame().minY() == 0 && body->contentInset().top >= nav->navigationBar()->bounds().height(),
         "scrolling content extends under the navigation bar with a resting inset");
  if (!body)
    return;
  std::shared_ptr<UIButton> space;
  std::shared_ptr<UISlider> track;
  int sliders = 0;
  std::shared_ptr<UIStackView> stack;
  for (const auto &v : body->subviews())
    if (auto candidate = std::dynamic_pointer_cast<UIStackView>(v))
      stack = candidate;
  expect(stack && stack->arrangedSubviews().size() == 2, "one stack contains both picker sections");
  if (!stack || stack->arrangedSubviews().size() != 2)
    return;
  auto editor = stack->arrangedSubviews()[0];
  auto accessories = stack->arrangedSubviews()[1];
  expect(stack->axis() == UILayoutConstraintAxis::vertical &&
             accessories->frame().minY() == editor->frame().maxY() + stack->spacing(),
         "portrait places the palette below the editor");
  for (const auto &section : stack->arrangedSubviews()) {
    for (auto &v : section->subviews()) {
      if (auto button = std::dynamic_pointer_cast<UIButton>(v))
        if (button->currentTitle().ends_with("Hex Color #"))
          space = button;
      auto slider = std::dynamic_pointer_cast<UISlider>(v);
      if (!slider)
        continue;
      ++sliders;
      auto lens = UISliderTestHarness::lens(slider);
      expect(lens->restingBorderColor() == UIColor::white && !lens->warpsContentBelow(),
             "every channel uses a glass lens with a resting ring");
      bool hidden = slider->isHidden();
      p->setSupportsAlpha(true);
      if (hidden && !slider->isHidden())
        track = slider;
      p->setSupportsAlpha(false);
    }
  }
  expect(space != nullptr, "color space menu present");
  if (space) {
    for (auto tint : {UIColor(48, 213, 108), UIColor(192, 69, 193)}) {
      root->setTintColor(tint);
      space->updateConfiguration();
      expect(space->currentTitleColor() == tint, "color space menu follows changing app tint");
    }
  }
  expect(sliders == 5, "RGB, exposure, and opacity are standard UISliders");
  p->setSupportsAlpha(true);
  root->layoutIfNeeded();
  expect(track && !track->isHidden(), "opacity track shown");
  if (!track)
    return;
  auto lens = UISliderTestHarness::lens(track);
  auto rest = UISliderTestHarness::rail(track);
  expect(rest.height() == 34 && lens->bounds().size == NXSize{34, 34},
         "picker track and ring geometry");
  auto t = new_shared<UITouch>(1, NXPoint{30, 17}, Timer());
  track->touchesBegan({t}, nullptr);
  expect(!track->isTracking() && observer->events.empty(),
         "a distant rail tap does not jump the value");
  auto start = lens->frame().midX();
  t->updateAbsoluteLocation({start, 17});
  track->touchesBegan({t}, nullptr);
  UISliderTestHarness::advance(track, .55);
  expect(lens->isLifted() && lens->bounds().size == NXSize{59.5, 59.5},
         "color lens lifts to 175 percent");
  t->updateAbsoluteLocation({start + 60, 17});
  track->touchesMoved({t}, nullptr);
  t->updateAbsoluteLocation({start + 201, 17});
  track->touchesMoved({t}, nullptr);
  auto pulled = UISliderTestHarness::rail(track);
  expect(std::abs(pulled.width() - 333.13) < .3 && std::abs(pulled.height() - 32.12) < .1 &&
             std::abs(lens->frame().midX() - 325.63) < .35,
         "native right edge overdrag at 316pt width");
  track->touchesEnded({t}, nullptr);
  expect(observer->events == std::vector<bool>{true, true, false} &&
             p->selectedColor().raw() == 0xff33cc66,
         "drag events and final opaque output");
  expect(lens->layer()->borderWidth() == 0, "release starts without a full white ring");
  UISliderTestHarness::advance(track, .0999);
  const auto effect = LensViewTestHarness::backdrop(lens);
  expect(effect.uniform("displacement")->front() == 0 &&
             std::abs(effect.outputBlurRadius() - 3.088f) < .03f &&
             std::abs(lens->layer()->borderWidth() - 1.544f) < .03f,
         "picker lowers with native blur and ring width and no backdrop displacement");
  // Presentation widths relative to the start of the native rail rebound.
  UISliderTestHarness::advance(track, .1001);
  expect(std::abs(UISliderTestHarness::rail(track).width() - 320.98) < .3,
         "track rebound at 200ms");
  UISliderTestHarness::advance(track, .2);
  expect(LensViewTestHarness::backdropOpacity(lens) > 0 &&
             LensViewTestHarness::backdropOpacity(lens) < .15f,
         "the transparent thumb fades out the last blur before hiding the backdrop");
  expect(std::abs(UISliderTestHarness::rail(track).width() - 316.43) < .3,
         "track rebound at 400ms");
  UISliderTestHarness::advance(track, .2);
  expect(UISliderTestHarness::rail(track) == rest && !lens->isLifted(), "release restores track");
  p->setSupportsAlpha(false);
  expect(track->isHidden(), "alpha disabled after loading");
  auto legacy = std::make_shared<Legacy>();
  p->delegate = legacy;
  p->setSupportsAlpha(true);
  t->updateAbsoluteLocation({lens->frame().midX(), 17});
  track->touchesBegan({t}, nullptr);
  track->cancelTracking();
  expect(legacy->count == 1, "legacy delegate receives terminal update");
  p->delegate.reset();
  p->setSelectedColor(UIColor(51, 204, 102, 0));
  t->updateAbsoluteLocation({17, 17});
  track->touchesBegan({t}, nullptr);
  t->updateAbsoluteLocation({-73.4f, 17});
  track->touchesMoved({t}, nullptr);
  expect(std::abs(UISliderTestHarness::rail(track).minX() + 26.63) < .3 && track->value() == 0,
         "left pull is symmetric and bounded");
  track->cancelTracking();
  expect(UISliderTestHarness::rail(track) == rest, "cancellation clears overdrag");
  root->setFrame({0, 0, 844, 390});
  root->layoutIfNeeded();
  expect(stack->axis() == UILayoutConstraintAxis::horizontal &&
             accessories->frame().minX() == editor->frame().maxX() + stack->spacing() &&
             editor->bounds().width() == accessories->bounds().width() &&
             track->superview().lock() == accessories && space->superview().lock() == editor,
         "landscape reuses both sections side by side");
  expect(track->bounds().width() == accessories->bounds().width() - 86,
         "landscape opacity uses the width of one column");
  root->setFrame({0, 0, 320, 380});
  root->layoutIfNeeded();
  expect(body->isScrollEnabled() && body->contentSize().height > body->bounds().height(),
         "compact height keeps palette reachable");
  expect(stack->axis() == UILayoutConstraintAxis::vertical && editor == stack->arrangedSubviews()[0],
         "rotation preserves the editor");
  auto window = new_shared<UIWindow>();
  window->addSubview(root);
  auto context = std::static_pointer_cast<Internal::RasterTestContext>(SkiaCtx::_main);
  auto resize = [&](float t) {
    window->setFrame({0, 0, std::lerp(440.f, 832.f, t), std::lerp(894.f, 440.f, t)});
    root->setFrame(window->bounds());
    root->setNeedsLayout();
    window->layoutIfNeeded();
  };
  resize(0);
  Internal::WindowResize turn{{956, 440}, 124, 0, 1};
  context->resize = &turn;
  NXPoint previous = accessories->frame().origin;
  for (int i = 1; i <= 20; ++i) {
    turn.progress = i / 20.f;
    resize(turn.progress);
    const auto position = accessories->frame().origin;
    expect(position.x >= previous.x && position.y <= previous.y &&
               position.x - previous.x < 80 && previous.y - position.y < 80,
           "palette advances continuously through the axis crossover");
    expect(position.x >= editor->frame().maxX() || position.y >= editor->frame().maxY(),
           "palette avoids the editor during rotation");
    expect(nearbyint(position.x + accessories->bounds().width()) ==
               nearbyint(body->bounds().width() - 2 * stack->frame().minX()),
           "transition follows the available viewport");
    previous = position;
  }
  expect(accessories->frame().origin == NXPoint{405, 0} && editor->bounds().width() == 387,
         "rotation finishes at the measured two-column layout");
  auto host = screen->view()->superview().lock();
  expect(!Internal::scrollPocketSnapshot(*screen, host, 0).visible,
         "picker has no pocket at the resting offset");
  body->setContentOffset({0, 20 - body->contentInset().top}, false);
  auto pocket = Internal::scrollPocketSnapshot(*screen, host, 0);
  expect(pocket.visible && pocket.scroll == body && pocket.style == UIScrollEdgeEffectStyle::soft &&
             pocket.safeExtent == body->contentInset().top, "native soft pocket follows the top bar");
  body->setContentOffset({0, -body->contentInset().top}, false);
  const auto dark = UITraitCollection::traitCollectionWithUserInterfaceStyle(UIUserInterfaceStyle::dark);
  const auto canvas = root->backgroundColor()->resolvedColorWithTraitCollection(dark);
  expect(root->backgroundColor() == UIColor::systemBackground && canvas.raw() == UIColor::black.raw(),
         "full-screen picker resolves the system background at the presentation level");
  int fields = 0;
  for (const auto &section : stack->arrangedSubviews()) {
    for (const auto &entry : section->subviews()) {
      for (const auto &child : entry->subviews()) {
        if (!std::dynamic_pointer_cast<UITextField>(child))
          continue;
        ++fields;
        auto color = entry->backgroundColor();
        expect(color && *color == UIColor::secondarySystemBackground &&
                   color->resolvedColorWithTraitCollection(dark).raw() != canvas.raw(),
               "landscape field remains visible in dark mode");
      }
    }
  }
  expect(fields == 6, "RGB, opacity, HDR and hex fields have landscape backgrounds");
  turn = {{440, 956}, 0, .35f, 2};
  resize(.65f);
  const auto interrupted = accessories->frame();
  turn = {{956, 440}, 124, 0, 3};
  resize(.65f);
  expect(interrupted == accessories->frame(), "reversal starts at the displayed pose");
  turn.progress = .5f;
  resize(.825f);
  const auto resumed = accessories->frame();
  KeyboardGuideTestHarness::setOverlap(window, 180);
  expect(accessories->frame() == resumed && resumed.minY() < interrupted.minY(),
         "a keyboard update between display ticks retains the same rotation pose");
  KeyboardGuideTestHarness::setOverlap(window, 0);
  context->resize = nullptr;
  window->setFrame({0, 0, 800, 600});
  root->setFrame(window->bounds());
  window->layoutIfNeeded();
  const auto content = body->contentSize();
  KeyboardGuideTestHarness::setOverlap(window, 300);
  expect(body->contentInset().bottom == 300 && body->verticalScrollIndicatorInsets().bottom == 300 &&
             body->isScrollEnabled() && body->contentSize() == content,
         "keyboard increases the scroll range without changing content geometry");
  body->setContentOffset({0, 75}, false);
  KeyboardGuideTestHarness::setOverlap(window, 220);
  expect(body->contentInset().bottom == 220, "live keyboard frame changes replace the inset");
  KeyboardGuideTestHarness::setOverlap(window, 0);
  expect(body->contentInset().bottom == 0 && body->contentOffset().y == -body->contentInset().top &&
             !body->isScrollEnabled(), "dismissal restores the original scroll range");
  root->removeFromSuperview();
  std::weak_ptr<UIColorPickerViewController> weak = p;
  p.reset();
  expect(weak.expired(), "no retained picker in callback graph");
}
} // namespace
int main() {
  SkiaCtx::_main = std::make_shared<Internal::RasterTestContext>();
  colors();
  picker();
  SkiaCtx::_main.reset();
  if (!failures)
    std::cout << "UIColorPickerViewController tests passed\n";
  return failures ? 1 : 0;
}
