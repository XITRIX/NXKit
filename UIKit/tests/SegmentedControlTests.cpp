#include <DispatchQueue.h>
#include <LensView.h>
#include <UIImage.h>
#include <UILabel.h>
#include <UIScrollView.h>
#include <UISegmentedControl.h>
#include <UITouch.h>
#include <UIWindow.h>
#include <UIEvent.h>

#include "RasterTestContext.hpp"
#include <include/core/SkBitmap.h>
#include <include/core/SkCanvas.h>
#include <include/core/SkSurface.h>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <thread>

using namespace NXKit;

namespace NXKit {
class DispatchQueueTestHarness {
public:
  static void drain() { DispatchQueue::main()->performAll(); }
};
class LensViewTestHarness {
public:
  static void advance(const std::shared_ptr<LensView> &view, double seconds) {
    view->advance(seconds);
  }
};
class UIGestureRecognizerTestHarness {
public:
  static void send(const std::shared_ptr<UIWindow> &window, const std::shared_ptr<UITouch> &touch,
                   UITouchPhase phase, NXPoint location) {
    touch->_window = window;
    touch->_phase = phase;
    touch->updateAbsoluteLocation(location);
    auto event = new_shared<UIEvent>();
    event->_allTouches.insert(touch);
    window->sendEvent(event);
  }
};
} // namespace NXKit

namespace {

int failures = 0;
void expect(bool condition, const char *description) {
  if (!condition) {
    ++failures;
    std::cerr << "FAIL: " << description << '\n';
  }
}

std::vector<std::shared_ptr<UIControl>> focusItems(const std::shared_ptr<UISegmentedControl> &control) {
  std::vector<std::shared_ptr<UIControl>> items;
  for (const auto &row : control->subviews())
    for (const auto &view : row->subviews())
      if (const auto item = std::dynamic_pointer_cast<UIControl>(view))
        items.push_back(item);
  return items;
}

std::shared_ptr<LensView> lens(const std::shared_ptr<UISegmentedControl> &control) {
  for (const auto &view : control->subviews())
    if (const auto selection = std::dynamic_pointer_cast<LensView>(view))
      return selection;
  return {};
}

std::shared_ptr<UIImage> artwork(int width = 10, int height = 8, SkColor color = SK_ColorRED) {
  auto surface = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(width, height));
  surface->getCanvas()->clear(color);
  return std::make_shared<UIImage>(std::make_shared<NXKit::CGImage>(surface->makeImageSnapshot()), 1);
}

void itemModelsAndAppearance() {
  const auto image = artwork();
  UIAction action("Ignored when image is set", "symbol", [](const UIAction &) {});
  action.setImage(image);
  auto control = new_shared<UISegmentedControl>(
      std::vector<UISegmentedControl::Item>{std::string("One"), action, std::monostate{}});
  expect(control->numberOfSegments() == 3 && control->selectedSegmentIndex() == UISegmentedControlNoSegment,
         "mixed items start without a selection");
  expect(control->titleForSegmentAtIndex(0) == "One" && !control->imageForSegmentAtIndex(0) &&
             !control->titleForSegmentAtIndex(1) && control->imageForSegmentAtIndex(1) == image &&
             !control->titleForSegmentAtIndex(2),
         "titles, action images and absent content retain distinct semantics");
  expect(!control->isMomentary() && !control->apportionsSegmentWidthsByContent() &&
             !control->selectedSegmentTintColor() && control->widthForSegmentAtIndex(1) == 0 &&
             control->contentOffsetForSegmentAtIndex(1) == NXKit::NXSize{} && control->isEnabledForSegmentAtIndex(1),
         "public defaults match the observed UIKit values");
  expect(control->segmentIndexForActionIdentifier("symbol") == 1 &&
             control->segmentIndexForActionIdentifier("missing") == UISegmentedControl::actionIdentifierNotFound,
         "indexed actions locate stable identifiers and report absence");
  control->setTitleForSegmentAtIndex(std::string{}, 1);
  expect(control->titleForSegmentAtIndex(1) == "" && !control->imageForSegmentAtIndex(1) &&
             control->actionForSegmentAtIndex(1)->identifier() == "symbol",
         "changing presentation leaves the action attached and distinguishes empty from absent");
  control->setImageForSegmentAtIndex(image, 1);
  expect(control->imageForSegmentAtIndex(1) == image && !control->titleForSegmentAtIndex(1),
         "an image replaces the segment title");
  control->insertSegmentWithAction(action, 0);
  expect(control->numberOfSegments() == 3 && control->segmentIndexForActionIdentifier("symbol") == 0,
         "inserting an existing action identifier at another index moves the segment");
  control->setSelectedSegmentIndex(0);
  control->insertSegmentWithTitle("New", 0);
  expect(control->selectedSegmentIndex() == 1 && control->segmentIndexForActionIdentifier("symbol") == 1,
         "insertion carries the selected segment to its new index");
  control->removeSegmentAtIndex(1);
  expect(control->selectedSegmentIndex() == UISegmentedControlNoSegment,
         "removal of the selected segment clears selection");
  control->insertSegmentWithTitle("End", 99);
  control->removeSegmentAtIndex(100);
  expect(control->titleForSegmentAtIndex(control->numberOfSegments()-1) == "End",
         "positive out-of-range insertion appends and removal ignores absent segments");
  control->setSelectedSegmentIndex(99);
  expect(control->selectedSegmentIndex() == UISegmentedControlNoSegment,
         "assigning an unavailable selection leaves the control unselected");

  const auto normal = UIControlState::normal;
  const auto selected = UIControlState::selected;
  const auto metric = UIBarMetrics::defaultMetrics;
  UITextAttributes text;
  text.fontSize = 17;
  text.foregroundColor = UIColor::blue;
  control->setTitleTextAttributes(text, selected);
  control->setSelectedSegmentTintColor(UIColor::blue);
  control->setBackgroundImage(image, selected, metric);
  control->setDividerImage(image, normal, selected, metric);
  control->setContentPositionAdjustment({3, -2}, UISegmentedControlSegment::left, metric);
  expect(control->titleTextAttributesForState(selected) == text &&
             control->selectedSegmentTintColor() == UIColor::blue &&
             control->backgroundImageForState(selected, metric) == image &&
             control->dividerImageForLeftSegmentState(normal, selected, metric) == image &&
             control->contentPositionAdjustmentForSegmentType(UISegmentedControlSegment::left, metric) == UIOffset{3, -2},
         "typed public appearance properties round-trip by state and metric");
  control->setTitleTextAttributes(std::nullopt, selected);
  control->setSelectedSegmentTintColor(std::nullopt);
  control->setBackgroundImage(nullptr, selected, metric);
  control->setDividerImage(nullptr, normal, selected, metric);
  expect(!control->titleTextAttributesForState(selected) && !control->selectedSegmentTintColor() &&
             !control->backgroundImageForState(selected, metric) &&
             !control->dividerImageForLeftSegmentState(normal, selected, metric),
         "nullable overrides clear without disturbing unrelated settings");
}

void layoutAndMotion() {
  auto control = new_shared<UISegmentedControl>(
      std::vector<std::string>{"One", "Long segment", "Three"});
  expect(control->frame().origin == NXKit::NXPoint{} && control->frame().size == control->sizeThatFits({}) &&
             control->frame().height() == 32,
         "unmounted item construction initializes at the fitting size and preserves the zero origin");
  control->setFrame({0, 0, 302, 42});
  control->setSelectedSegmentIndex(1);
  control->layoutSubviews();
  auto items = focusItems(control);
  expect(items.size() == 3 && items[0]->frame() == NXRect{0, 0, 100, 42} &&
             items[1]->frame() == NXRect{100, 0, 101, 42} && items[2]->frame() == NXRect{201, 0, 101, 42},
         "remaining pixels are distributed without gaps across equal segments");
  const auto selection = lens(control);
  expect(selection && !selection->isHidden() && !selection->isLifted() &&
             selection->frame() == NXRect{102, 2, 97, 38} && selection->style() == LensView::Style::selection &&
             !selection->restingBorderColor(),
         "selected segment rests in the shared selection lens without a heavy border");
  const auto regularTitle = std::dynamic_pointer_cast<UILabel>(items[0]->subviews()[0]);
  const auto middleRegularTitle = std::dynamic_pointer_cast<UILabel>(items[1]->subviews()[0]);
  const auto selectedTitle = std::dynamic_pointer_cast<UILabel>(
      selection->liftedContentView()->subviews()[1]->subviews()[0]);
  expect(regularTitle && selectedTitle && regularTitle->fontSize() == 13 && selectedTitle->fontSize() == 13 &&
             regularTitle->fontWeight() == UIFontWeightRegular && selectedTitle->fontWeight() == UIFontWeightMedium &&
             middleRegularTitle->fontWeight() == UIFontWeightRegular &&
             !regularTitle->attributedText() && !selectedTitle->attributedText(),
         "both rows retain independently styled titles at the same default size");
  UITextAttributes customTitle;
  customTitle.fontSize = 17;
  customTitle.foregroundColor = UIColor::red;
  control->setTitleTextAttributes(customTitle, UIControlState::selected);
  control->layoutSubviews();
  expect(selectedTitle->fontSize() == 17 && selectedTitle->attributedText() &&
             selectedTitle->attributedText()->attributesAtByteIndex(0).foregroundColor == UIColor::red,
         "custom title styling preserves run attributes while using its actual font metrics");
  control->setTitleTextAttributes(std::nullopt, UIControlState::selected);
  control->setApportionsSegmentWidthsByContent(true);
  control->setWidthForSegmentAtIndex(64, 0);
  control->layoutSubviews();
  expect(items[0]->frame().width() == 64 && items[1]->frame().width() > items[2]->frame().width() &&
             items[2]->frame().maxX() == 302,
         "fixed widths survive while autosized segments divide the remainder by content weight");
  control->setContentOffsetForSegmentAtIndex({5, -2}, 1);
  control->setContentPositionAdjustment({2, 1}, UISegmentedControlSegment::center, UIBarMetrics::defaultMetrics);
  control->layoutSubviews();
  auto label = items[1]->subviews()[0];
  expect(label->frame().origin == NXKit::NXPoint{9, -1}, "content offset combines with position adjustment");
  control->insertSegmentWithTitle("Animated", 1, true);
  expect(control->selectedSegmentIndex() == 2 && focusItems(control)[1]->frame().width() > 0,
         "animated insertion installs its target layout and retains logical selection");
  control->removeSegmentAtIndex(1, true);
  UIView::completePendingAnimations();
  expect(control->selectedSegmentIndex() == 1 && focusItems(control).size() == 3,
         "animated removal retires its focus view at completion");

  auto window = new_shared<UIWindow>();
  window->setFrame({0, 0, 400, 200});
  auto scroll = new_shared<UIScrollView>(window->bounds());
  scroll->setContentSize({400, 600});
  window->addSubview(scroll);
  scroll->addSubview(control);
  control->setApportionsSegmentWidthsByContent(false);
  control->setWidthForSegmentAtIndex(0, 0);
  control->layoutSubviews();
  std::vector<int> selections;
  int primaries = 0;
  control->addAction(UIAction("Changed", [&] { selections.push_back(control->selectedSegmentIndex()); }),
                     UIControlEvent::valueChanged);
  control->addAction(UIAction("Primary", [&] { ++primaries; }), UIControlEvent::primaryActionTriggered);
  auto touch = new_shared<UITouch>(1, NXKit::NXPoint{}, Timer());
  auto send = [&](UITouchPhase phase, NXKit::NXPoint location) {
    UIGestureRecognizerTestHarness::send(window, touch, phase, location);
  };
  const auto restingSize = selection->frame().size;
  send(UITouchPhase::began, {145, 21});
  const auto pressedCenter = selection->frame().midX();
  expect(!selection->isLifted() && !control->isTracking() && control->selectedSegmentIndex() == 1 &&
             pressedCenter == 150.5f && selection->frame().size == restingSize,
         "touch-down does not lift the lens during the scroll delay");
  send(UITouchPhase::moved, {151, 21});
  LensViewTestHarness::advance(selection, .032);
  expect(!selection->isLifted() && selection->frame().size == restingSize,
         "sub-threshold horizontal motion keeps the lens flat");
  send(UITouchPhase::moved, {171, 21});
  expect(control->isTracking() && selection->isLifted() &&
             selection->frame().midX() == pressedCenter &&
             selection->frame().size == restingSize && control->selectedSegmentIndex() == 1 && selections.empty(),
         "recognized horizontal motion claims the drag without changing its initial pose");
  LensViewTestHarness::advance(selection, .032);
  const auto earlySize = selection->frame().size;
  const auto widthProgress = (earlySize.width - restingSize.width) / 24;
  const auto heightProgress = (earlySize.height - restingSize.height) / 16;
  expect(widthProgress > 0 && widthProgress < 1 &&
             std::abs(widthProgress - heightProgress) < .001f &&
             selection->frame().midX() > pressedCenter &&
             selection->frame().midX() < pressedCenter + 26 &&
             selection->frame().midY() == control->bounds().midY(),
         "both axes start scaling while the lens moves toward the captured offset");
  LensViewTestHarness::advance(selection, .65);
  expect(selection->frame().size == restingSize + NXKit::NXSize{24, 16} &&
             selection->frame().midX() == pressedCenter + 26,
         "the lens reaches its full size and catches the finger on the shared lift clock");
  send(UITouchPhase::moved, {166, -14});
  expect(selection->frame().midX() == pressedCenter + 21 && selection->isLifted(),
         "the lens keeps following when the finger leaves the top of the row");
  send(UITouchPhase::moved, {209, 80});
  expect(selection->frame().midX() == pressedCenter + 64 && selection->isLifted() &&
             control->selectedSegmentIndex() == 1,
         "the raised lens crosses segment boundaries while the finger stays outside");
  expect(middleRegularTitle->fontWeight() == UIFontWeightRegular &&
             selectedTitle->fontWeight() == UIFontWeightMedium,
         "dragging the lens past a segment never changes either source label's weight");
  send(UITouchPhase::moved, {354, 80});
  expect(selection->frame().midX() == items[2]->frame().midX() &&
             control->selectedSegmentIndex() == 1 && selections.empty() &&
             !scroll->isDragging(),
         "tracking clamps at the last segment and does not hand the gesture to the collection");
  send(UITouchPhase::ended, {354, 80});
  expect(control->selectedSegmentIndex() == 2 && selections == std::vector<int>{2} && primaries == 1,
         "release outside commits the destination and dispatches value and primary events");
  LensViewTestHarness::advance(selection, .65);
  expect(selection->frame().size == items[2]->frame().size - NXKit::NXSize{4, 4},
         "the selection returns to its inset resting geometry after release");
  touch = new_shared<UITouch>(2, NXKit::NXPoint{}, Timer());
  send(UITouchPhase::began, {247, 21});
  send(UITouchPhase::moved, {-70, 80});
  LensViewTestHarness::advance(selection, .65);
  expect(selection->frame().midX() == items[0]->frame().midX() && selection->isLifted(),
         "the lens also clamps at the first segment during an outside drag");
  send(UITouchPhase::cancelled, {-70, 80});
  expect(control->selectedSegmentIndex() == 2 && selections.size() == 1 &&
             selection->frame().midX() == items[2]->frame().midX(),
         "cancellation restores the former selection and centers the lens without additional events");

  control->setEnabledForSegmentAtIndex(false, 0);
  items = focusItems(control);
  items[0]->performPrimaryAction();
  expect(control->selectedSegmentIndex() == 2 && selections.size() == 1 &&
             !items[0]->canBecomeFocused(), "disabled segments reject controller activation and focus");
  touch = new_shared<UITouch>(3, NXKit::NXPoint{}, Timer());
  send(UITouchPhase::began, {247, 21});
  send(UITouchPhase::moved, {-70, 80});
  LensViewTestHarness::advance(selection, .65);
  expect(selection->frame().midX() == items[0]->frame().midX() && selection->isLifted(),
         "a disabled destination does not interrupt the active lens");
  send(UITouchPhase::ended, {-70, 80});
  expect(control->selectedSegmentIndex() == 2 && selections.size() == 1 && primaries == 1,
         "an outside release projected onto a disabled segment dispatches no selection");
  LensViewTestHarness::advance(selection, 1);
  touch = new_shared<UITouch>(5, NXKit::NXPoint{}, Timer());
  send(UITouchPhase::began, {247, 21});
  const auto heightBeforeScroll = selection->frame().height();
  send(UITouchPhase::moved, {247, 55});
  expect(!control->isTracking() && scroll->isDragging() && !selection->isLifted(),
         "initial vertical travel still belongs to the enclosing scroll view");
  LensViewTestHarness::advance(selection, .032);
  expect(heightBeforeScroll == restingSize.height && selection->frame().height() == heightBeforeScroll,
         "a vertical swipe never begins a lift");
  send(UITouchPhase::ended, {247, 55});
  expect(control->selectedSegmentIndex() == 2 && selections.size() == 1,
         "a vertical swipe cancels lens feedback without selecting");
  LensViewTestHarness::advance(selection, .65);
  control->setMomentary(true);
  control->layoutSubviews();
  expect(!selection->isHidden() && control->selectedSegmentIndex() == 2,
         "enabling momentary mode preserves an explicitly assigned selection and its appearance");
  control->setSelectedSegmentIndex(UISegmentedControlNoSegment);
  control->layoutSubviews();
  items[1]->performPrimaryAction();
  items[1]->performPrimaryAction();
  expect(control->selectedSegmentIndex() == UISegmentedControlNoSegment &&
             selections == std::vector<int>({2, 1, 1}) && selection->isHidden(),
         "repeated momentary actions expose their transient index and never leave a selection");
  control->setEnabled(false);
  control->layoutSubviews();
  items[1]->performPrimaryAction();
  expect(selections.size() == 3 && primaries == 3, "disabled control rejects all segment activations");
  expect(control->subviews().front()->alpha() < 1.f, "the disabled control dims its default track");
}

void tapTravelAndStationaryHold() {
  const auto window = new_shared<UIWindow>();
  window->setFrame({0, 0, 320, 200});
  const auto scroll = new_shared<UIScrollView>(window->bounds());
  scroll->setContentSize({320, 600});
  window->addSubview(scroll);
  const auto control = new_shared<UISegmentedControl>(std::vector<std::string>{"One", "Two", "Three"});
  control->setFrame({0, 40, 300, 32});
  control->setSelectedSegmentIndex(0);
  scroll->addSubview(control);
  control->layoutIfNeeded();
  const auto selection = lens(control);
  const auto rest = selection->bounds().size;

  int changes = 0;
  control->addAction(UIAction("", [&] { ++changes; }), UIControlEvent::valueChanged);
  const auto tap = new_shared<UITouch>(6, NXKit::NXPoint{}, Timer());
  UIGestureRecognizerTestHarness::send(window, tap, UITouchPhase::began, {250, 56});
  expect(!selection->isLifted(), "a tap waits flat until release confirms the intent");
  UIGestureRecognizerTestHarness::send(window, tap, UITouchPhase::ended, {250, 56});
  expect(control->selectedSegmentIndex() == 2 && changes == 1 && selection->isLifted(),
         "a confirmed tap on another segment starts one lifted transition");
  LensViewTestHarness::advance(selection, .12);
  selection->layer()->animateAt(Timer(120));
  const auto inFlight = selection->layer()->presentationOrSelf()->getFrame();
  expect(inFlight.midX() > 50 && inFlight.midX() < 242 && inFlight.height() > rest.height &&
             selection->isLifted(),
         "the lens travels raised before it reaches its destination");
  selection->layer()->animateAt(Timer(650));
  LensViewTestHarness::advance(selection, .55);
  expect(!selection->isLifted(), "the lens starts landing after the selection arrives");
  LensViewTestHarness::advance(selection, .55);
  expect(selection->frame().midX() == 250 && selection->bounds().size == rest,
         "landing restores the resting size at the new segment center");
  UIView::completePendingAnimations();

  const auto sameTap = new_shared<UITouch>(8, NXKit::NXPoint{}, Timer());
  UIGestureRecognizerTestHarness::send(window, sameTap, UITouchPhase::began, {250, 56});
  UIGestureRecognizerTestHarness::send(window, sameTap, UITouchPhase::ended, {250, 56});
  expect(!selection->isLifted() && changes == 1, "tapping the selected segment does not lift again");

  const auto hold = new_shared<UITouch>(9, NXKit::NXPoint{}, Timer());
  UIGestureRecognizerTestHarness::send(window, hold, UITouchPhase::began, {50, 56});
  expect(!selection->isLifted(), "a stationary touch leaves the lens flat until the hold timeout");
  std::this_thread::sleep_for(std::chrono::milliseconds(200));
  DispatchQueueTestHarness::drain();
  expect(control->isTracking() && selection->isLifted() && selection->frame().midX() == 250,
         "a remote hold starts lifting from the visible selection center");
  LensViewTestHarness::advance(selection, .08);
  const auto approachX = selection->frame().midX();
  expect(approachX > 50 && approachX < 250 && selection->frame().height() > rest.height,
         "the held lens lifts and travels toward the remote finger");
  UIGestureRecognizerTestHarness::send(window, hold, UITouchPhase::moved, {150, 92});
  expect(selection->frame().midX() == approachX && !scroll->isDragging(),
         "a captured hold retargets without jumping even after leaving the row");
  LensViewTestHarness::advance(selection, .008);
  const auto releasedX = selection->frame().midX();
  expect(releasedX < approachX && releasedX > 150,
         "the approach retains momentum when the target changes");
  UIGestureRecognizerTestHarness::send(window, hold, UITouchPhase::ended, {150, 92});
  expect(control->selectedSegmentIndex() == 1 && changes == 2 &&
             selection->frame().midX() == releasedX && selection->isLifted(),
         "releasing during the approach commits once without changing the displayed pose");
  LensViewTestHarness::advance(selection, 1);
  LensViewTestHarness::advance(selection, 1);
  expect(!selection->isLifted() && changes == 2 && selection->frame().midX() == 150 &&
             selection->bounds().size == rest,
         "the interrupted approach completes at the selected segment and returns to rest");

  // An admitted touch can still yield to a vertical pan before the hold wins.
  scroll->setDelaysContentTouches(false);
  const auto swipe = new_shared<UITouch>(7, NXKit::NXPoint{}, Timer());
  UIGestureRecognizerTestHarness::send(window, swipe, UITouchPhase::began, {250, 56});
  expect(control->isTracking() && !selection->isLifted(),
         "an admitted stationary contact keeps the lens flat");
  UIGestureRecognizerTestHarness::send(window, swipe, UITouchPhase::moved, {250, 92});
  expect(scroll->isDragging() && !control->isTracking() && !selection->isLifted(),
         "the scroll view can take a vertical pan after responder admission");
  UIGestureRecognizerTestHarness::send(window, swipe, UITouchPhase::ended, {250, 92});
  expect(control->selectedSegmentIndex() == 1 && changes == 2 && selection->bounds().size == rest,
         "the admitted vertical swipe does not resize or select");
}

void restingSelectionColor() {
  const auto light = UITraitCollection::traitCollectionWithUserInterfaceStyle(UIUserInterfaceStyle::light);
  const auto dark = UITraitCollection::traitCollectionWithUserInterfaceStyle(UIUserInterfaceStyle::dark);
  const auto high = UITraitCollection::traitCollectionWithAccessibilityContrast(UIAccessibilityContrast::high);
  const auto darkHigh = dark->traitsByApplyingTraits(high)->copy();
  const auto &color = UIColor::_controlForegroundColor;
  expect(color.resolvedColorWithTraitCollection(light).raw() == 0xffffffffu &&
             color.resolvedColorWithTraitCollection(light->traitsByApplyingTraits(high)).raw() == 0xffffffffu &&
             color.resolvedColorWithTraitCollection(dark).raw() == 0x4debebf5u &&
             color.resolvedColorWithTraitCollection(darkHigh).raw() == 0x61ebebf5u,
         "the semantic color resolves across style and contrast and preserves traits through copying");

  const auto control = new_shared<UISegmentedControl>(NXRect{0, 0, 120, 32});
  control->insertSegmentWithTitle(std::nullopt, 0);
  control->insertSegmentWithTitle(std::nullopt, 1);
  control->setSelectedSegmentIndex(1);
  control->setOverrideUserInterfaceStyle(UIUserInterfaceStyle::dark);
  control->layoutIfNeeded();
  const auto selection = lens(control);
  expect(!control->selectedSegmentTintColor() && selection->restingBackgroundColor() == color,
         "the resting lens uses the dynamic default while its public tint override is unset");

  const auto surface = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(120, 32));
  SkBitmap bitmap;
  bitmap.allocN32Pixels(120, 32);
  const auto render = [&](SkColor backdrop) {
    surface->getCanvas()->clear(backdrop);
    control->layer()->skiaRender(surface->getCanvas());
    expect(surface->readPixels(bitmap, 0, 0), "the segment fixture can read the resting fill");
    return bitmap.getColor(90, 16);
  };
  const auto onBlack = render(SK_ColorBLACK);
  const auto onWhite = render(SK_ColorWHITE);
  expect(SkColorGetR(onBlack) < 150 && SkColorGetR(onWhite) > 200,
         "the default dark lens composites over different backgrounds");

  control->setSelectedSegmentTintColor(UIColor::red);
  expect(render(SK_ColorBLACK) == SK_ColorRED, "an explicit tint replaces the semantic color");
  control->setSelectedSegmentTintColor(std::nullopt);
  expect(render(SK_ColorBLACK) == onBlack, "clearing an explicit tint restores the dynamic default");
}

void stateArtworkRenders() {
  const auto control = new_shared<UISegmentedControl>(NXRect{0, 0, 120, 42});
  control->insertSegmentWithTitle(std::nullopt, 0);
  control->insertSegmentWithTitle(std::nullopt, 1);
  control->setSelectedSegmentIndex(1);

  constexpr auto normal = UIControlState::normal;
  constexpr auto selected = UIControlState::selected;
  constexpr auto metrics = UIBarMetrics::defaultMetrics;
  control->setBackgroundImage(artwork(9, 8, SK_ColorGREEN), normal, metrics);
  control->setBackgroundImage(artwork(9, 8, SK_ColorRED), selected, metrics);
  control->setDividerImage(artwork(4, 8, SK_ColorBLUE), normal, selected, metrics);
  control->layoutSubviews();
  expect(lens(control)->isHidden(), "selected artwork takes precedence over the shared resting lens");
  const auto surface = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(120, 42));
  surface->getCanvas()->clear(SK_ColorTRANSPARENT);
  control->layer()->skiaRender(surface->getCanvas());
  SkBitmap bitmap;
  bitmap.allocN32Pixels(120, 42);
  const bool read = surface->readPixels(bitmap, 0, 0);
  expect(read && bitmap.getColor(30, 21) == SK_ColorGREEN && bitmap.getColor(90, 21) == SK_ColorRED &&
             bitmap.getColor(59, 21) == SK_ColorBLUE && bitmap.getColor(60, 21) == SK_ColorBLUE,
         "backgrounds and state-pair divider render across their live segment bounds");
}

void lensMasksAndRefractsTitles() {
  auto window = new_shared<UIWindow>();
  window->setFrame({0, 0, 340, 90});
  const auto control = new_shared<UISegmentedControl>(std::vector<std::string>{"One", "MMMMMMMM", "Three"});
  control->setFrame({10, 15, 302, 42});
  control->setSelectedSegmentIndex(1);
  UITextAttributes regular;
  regular.foregroundColor = UIColor::blue;
  control->setTitleTextAttributes(regular, UIControlState::normal);
  UITextAttributes selected;
  selected.foregroundColor = UIColor::red;
  control->setTitleTextAttributes(selected, UIControlState::selected);
  window->addSubview(control);
  control->layoutIfNeeded();

  auto touch = new_shared<UITouch>(4, NXKit::NXPoint{}, Timer());
  UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::began, {160, 36});
  UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::moved, {210, 36});
  UIView::completePendingAnimations();
  const auto selection = lens(control);
  LensViewTestHarness::advance(selection, .65);
  window->drawAndLayoutTreeIfNeeded();
  const auto aperture = selection->frame();
  selection->setLifted(false);
  selection->setFrame(aperture);

  const auto render = [&] {
    auto surface = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(340, 90));
    surface->getCanvas()->clear(SK_ColorWHITE);
    window->drawAndLayoutTreeIfNeeded();
    window->layer()->skiaRender(surface->getCanvas());
    SkBitmap image;
    image.allocN32Pixels(340, 90);
    expect(surface->readPixels(image, 0, 0), "the segment title fixture can read rendered pixels");
    return image;
  };
  const auto flat = render();
  selection->setLifted(true);
  const auto warped = render();
  const auto redInk = [](SkColor color) { return SkColorGetR(color) > SkColorGetB(color) + 60; };
  const auto blueInk = [](SkColor color) { return SkColorGetB(color) > SkColorGetR(color) + 60; };
  int outsideRegular = 0, outsideSelected = 0, insideRegular = 0, insideSelected = 0;
  int refractedInk = 0;
  for (int y = 31; y < 43; ++y) {
    for (int x = 119; x < 198; ++x) {
      const auto ink = flat.getColor(x, y);
      if (x < 146) {
        outsideRegular += blueInk(ink);
        outsideSelected += redInk(ink);
      } else if (x > 153) {
        insideRegular += blueInk(ink);
        insideSelected += redInk(ink);
      }
      if (x > 150 && x < 166)
        refractedInk += redInk(ink) != redInk(warped.getColor(x, y));
    }
  }
  const bool cleanAperture = outsideRegular > 20 && insideSelected > 20 && !outsideSelected && !insideRegular;
  if (!cleanAperture)
    std::cerr << "Title pixels outside (regular, selected): " << outsideRegular << ", " << outsideSelected
              << ". Inside: " << insideRegular << ", " << insideSelected << '\n';
  expect(cleanAperture,
         "one title shows regular ink only outside and selected ink only inside the aperture");
  expect(refractedInk > 5, "lifting the lens refracts the selected title at its edge");
  UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::cancelled, {210, 36});
}

void segmentActions() {
  std::vector<std::string> events;
  std::weak_ptr<UISegmentedControl> weakControl;
  const UIAction action("Run", "run", [&](const UIAction &invocation) {
    if (const auto control = weakControl.lock()) {
      expect(invocation.sender() == control, "action sender is the segmented control");
      if (control->numberOfSegments() > 0)
        expect(control->selectedSegmentIndex() == 0, "selection is coherent when its action runs");
    }
    events.emplace_back("action");
  });
  auto control = new_shared<UISegmentedControl>(NXRect{0, 0, 90, 32}, std::vector<UIAction>{action});
  weakControl = control;
  control->addAction(UIAction("Changed", [&] { events.emplace_back("value"); }), UIControlEvent::valueChanged);
  control->addAction(UIAction("Primary", [&] { events.emplace_back("primary"); }),
                     UIControlEvent::primaryActionTriggered);
  focusItems(control)[0]->performPrimaryAction();
  expect(events == std::vector<std::string>({"value", "action", "primary"}),
         "one activation dispatches all three public handlers");
  const auto sameActivation = focusItems(control)[0];
  control->addAction(UIAction("Clear", [&] { control->removeAllSegments(); }), UIControlEvent::valueChanged);
  control->setSelectedSegmentIndex(UISegmentedControlNoSegment);
  sameActivation->performPrimaryAction();
  expect(control->numberOfSegments() == 0 && control->selectedSegmentIndex() == UISegmentedControlNoSegment,
         "a handler may mutate the segment collection during activation");
}

} // namespace

int main() {
  SkiaCtx::_main = std::make_shared<Internal::RasterTestContext>();
  itemModelsAndAppearance();
  layoutAndMotion();
  tapTravelAndStationaryHold();
  restingSelectionColor();
  stateArtworkRenders();
  lensMasksAndRefractsTitles();
  segmentActions();
  UIView::completePendingAnimations();
  SkiaCtx::_main.reset();
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
