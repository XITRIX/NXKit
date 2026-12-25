#include <DispatchQueue.h>
#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkSurface.h"
#include <SkiaCtx.h>
#include <UIEvent.h>
#include <UIKit.h>
#include <UITouch.h>
#include <UIWindow.h>
#include "../../UIKitCore/lib/BarItemAccess.hpp"
#include "../../UIKitCore/lib/PresentationViewAccess.hpp"
#include "../../UIKitCore/lib/PreferredZoomTransition.hpp"
#ifdef __APPLE__
#include "include/ports/SkFontMgr_mac_ct.h"
#endif
#include <cmath>
#include <chrono>
#include <iostream>
#include <thread>
namespace NXKit {
class DispatchQueueTestHarness {
public:
  static void drain() { DispatchQueue::main()->performAll(); }
};
class SizeClassTestHarness {
public:
  static void refresh(const std::shared_ptr<UIWindow>& window) { window->updateTraitsFromPlatform(); }
};
class KeyboardGuideTestHarness {
public:
  static void setOverlap(const std::shared_ptr<UIWindow>& window, NXFloat height) {
    window->keyboardLayoutGuide()->updateKeyboard(height, 0);
  }
};
class SheetContext : public SkiaCtx {
public:
  SheetContext() {
#ifdef __APPLE__
    fontMgr = SkFontMgr_New_CoreText(nullptr);
#endif
  }
  NXKit::NXSize size{402, 874};
  UIEdgeInsets safe{62, 0, 34, 0};
  NXKit::NXSize getSize() override { return size; }
  UIEdgeInsets deviceSafeAreaInsets() override { return safe; }
  std::array<NXFloat, 4> windowCornerRadii() override { return {61, 61, 62, 54}; }
  sk_sp<SkSurface> getBackbufferSurface() override { return nullptr; }
  void swapBuffers() override {}
  bool platformRunLoop(std::function<bool()>) override { return false; }

protected:
  skgpu::graphite::Context *graphiteContext() override { return nullptr; }
  skgpu::graphite::Recorder *graphiteRecorder() override { return nullptr; }
};
class UIGestureRecognizerTestHarness {
public:
  static void send(const std::shared_ptr<UIWindow> &window,
                   const std::shared_ptr<UITouch> &touch, UITouchPhase phase,
                   NXKit::NXPoint point, Timer timestamp = Timer()) {
    touch->_window = window;
    touch->_phase = phase;
    touch->_timestamp = timestamp;
    touch->updateAbsoluteLocation(point);
    auto event = new_shared<UIEvent>();
    event->_allTouches.insert(touch);
    window->sendEvent(event);
  }
};
} // namespace NXKit
using namespace NXKit;
int main() {
  auto context = std::make_shared<SheetContext>();
  SkiaCtx::_main = context;
  registerUIKitViews();
  int failures = 0;
  const auto expect = [&](bool value, const char *message) {
    if (!value) {
      ++failures;
      std::cerr << "FAIL: " << message << '\n';
    }
  };
  const auto close = [](NXFloat a, NXFloat b) {
    return std::abs(a - b) < .01f;
  };
  const auto pullOffset = [](const std::shared_ptr<UIView>& view) {
    return std::any_cast<NXFloat>(*view->layer()->value("presentationOffsetY"));
  };
  const auto backdropOpacity = [](const std::shared_ptr<CALayer>& layer) {
    return std::any_cast<NXFloat>(*layer->value("backdropOpacity"));
  };
  {
    auto dimmer = new_shared<UIView>(NXKit::NXRect{0, 0, 16, 16});
    dimmer->setBackgroundColor(UIColor::black);
    dimmer->setAlpha(.2f);
    auto surface = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(16, 16));
    auto pixel = [&] {
      surface->getCanvas()->clear(SK_ColorWHITE);
      dimmer->layer()->skiaRender(surface->getCanvas());
      SkBitmap bitmap;
      bitmap.allocN32Pixels(16, 16);
      surface->readPixels(bitmap, 0, 0);
      return SkColorGetR(bitmap.getColor(8, 8));
    };
    expect(pixel() == 204, "a flat sheet dimmer applies its opacity once");
    auto child = new_shared<UIView>(dimmer->bounds());
    child->setBackgroundColor(UIColor::black);
    dimmer->addSubview(child);
    // Skia rounds the offscreen restore and direct blend one byte apart.
    expect(std::abs(int(pixel()) - 204) <= 1, "overlapping fills retain group opacity");
  }
  class Content : public UIViewController {
  public:
    bool blocked = false;
    bool isModalInPresentation() const override { return blocked; }
  };
  auto window = new_shared<UIWindow>();
  window->setFrame({{}, context->size});
  auto root = new_shared<UIViewController>();
  window->setRootViewController(root);
  window->addSubview(root->view());
  window->layoutIfNeeded();
  auto content = new_shared<Content>();
  auto navigation = new_shared<UINavigationController>(content);
  auto sheet = navigation->sheetPresentationController();
  sheet->setPrefersGrabberVisible(true);
  NXFloat height = 404;
  sheet->setDetents({UISheetPresentationController::Detent::custom(
      [&](const auto &) { return height; })});
  const auto windowChildren = window->subviews().size();
  root->present(navigation, false);
  window->layoutIfNeeded();
  expect(sheet == navigation->presentationController() &&
             sheet->presentationStyle() == UIModalPresentationStyle::formSheet,
         "UIKit automatic uses the preconfigured form sheet");
  expect(sheet->frameOfPresentedViewInContainerView() ==
                 NXKit::NXRect{0, 436, 402, 438} &&
             navigation->view()->bounds().size == NXKit::NXSize{402, 438},
         "styled sheet retains native logical root geometry");
  const auto sheetView = sheet->presentedView();
  expect(navigation->view()->superview().lock() == sheetView &&
             close(sheetView->transform().m11, 386.f / 402) &&
             close(sheetView->transform().tY,
                   438.f * (1 - 386.f / 402) / 2 - 8),
         "the glass hosts the controller root and derives its floating pose from current bounds");
  const auto scale = sheetView->transform().m11;
  expect(close(sheetView->effectiveRadius(UIRectCorner::topLeft), 36) &&
             close(sheetView->effectiveRadius(UIRectCorner::bottomLeft) * scale, 62 - 8) &&
             close(sheetView->effectiveRadius(UIRectCorner::bottomRight) * scale, 54 - 8),
         "floating bottom corners are concentric with each screen corner after scaling");
  sheet->setPreferredCornerRadius(28);
  window->layoutIfNeeded();
  expect(close(sheetView->effectiveRadius(UIRectCorner::topLeft), 28) &&
             close(sheetView->effectiveRadius(UIRectCorner::bottomLeft), 28),
         "an explicit sheet radius applies to every corner");
  sheet->setPreferredCornerRadius(std::nullopt);
  window->layoutIfNeeded();
  {
    const auto surface = sheet->presentedView();
    const auto factor = surface->transform().m11;
    const auto guide = content->view()->keyboardLayoutGuide();
    const auto resting = guide->layoutFrame();
    struct Editor : UIView { bool canBecomeFirstResponder() const override { return true; } };
    auto editor = new_shared<Editor>();
    content->view()->addSubview(editor);
    expect(editor->becomeFirstResponder(), "sheet editor receives focus");
    KeyboardGuideTestHarness::setOverlap(window, 334);
    expect(close(surface->bounds().height(), 738) &&
               close(guide->layoutFrame().height() * factor, 334 - 8),
           "floating sheet lifts by keyboard overlap beyond safe area and maps the guide through scale");
    for (NXFloat overlap : {304.f, 206.f, 118.f, 176.f, 294.f, 334.f}) {
      KeyboardGuideTestHarness::setOverlap(window, overlap);
      expect(close(surface->bounds().height(), 404 + overlap) &&
                 close(guide->layoutFrame().height() * factor, overlap - 8) &&
                 !surface->layer()->presentation(),
             "dragging down and reversing keeps the sheet and guide on the same live keyboard edge");
    }
    KeyboardGuideTestHarness::setOverlap(window, 520);
    expect(close(surface->bounds().height(), 812), "keyboard lift stops at the large frame");
    editor->resignFirstResponder();
    KeyboardGuideTestHarness::setOverlap(window, 0);
    expect(close(surface->bounds().height(), 438) && guide->layoutFrame() == resting,
           "keyboard dismissal restores the original detent and guide");
    editor->removeFromSuperview();
  }
  expect(navigation->view()->safeAreaInsets() == UIEdgeInsets{0, 0, 34, 0},
         "floating visual transform preserves logical safe-area APIs");
  expect(
      navigation->navigationBar()->frame().minY() == 16 &&
          navigation->navigationBar()->frame().height() == 54 &&
          content->view()->layoutMargins().top == 70,
      "grabber chrome reserves sixteen points above native navigation content");
  bool grabber = false;
  for (auto child : sheetView->subviews())
    if (child->frame() == NXKit::NXRect{171, 6, 60, 4})
      grabber = true;
  expect(grabber, "native grabber metrics follow current root width");
  bool dimming = false;
  for (auto child : window->subviews())
    if (child->backgroundColor() == UIColor::black &&
        close(child->alpha(), .20f))
      dimming = true;
  expect(dimming && window->subviews().size() == windowChildren + 2,
         "sheet installs kit-owned dimming below content");
  std::shared_ptr<UIPanGestureRecognizer> pan;
  for (auto recognizer : *sheetView->gestureRecognizers())
    if (std::dynamic_pointer_cast<UISheetPresentationController>(
            recognizer->delegate.lock()) == sheet)
      pan = std::dynamic_pointer_cast<UIPanGestureRecognizer>(recognizer);
  expect(bool(pan), "sheet installs a pan on the presented root");
  const auto headerPoint = [&] {
    const auto frame = sheet->presentedView()->frame();
    return NXKit::NXPoint{frame.midX(), frame.minY() + 8};
  };
  // All samples deliberately share a timestamp: admission must use travel,
  // since Core consumes pan translation at recognition and velocity may be
  // zero.
  const auto timestamp = Timer();
  auto point = headerPoint();
  auto headerTap = new_shared<UITouch>(15001, point, timestamp);
  UIGestureRecognizerTestHarness::send(window, headerTap, UITouchPhase::began,
                                       point, timestamp);
  UIGestureRecognizerTestHarness::send(window, headerTap, UITouchPhase::ended,
                                       point, timestamp);
  expect(!sheetView->layer()->presentation(),
         "an unrecognized header tap does not schedule detent animations");
  point.y += 120;
  auto drag = new_shared<UITouch>(15002, point, timestamp);
  UIGestureRecognizerTestHarness::send(window, drag, UITouchPhase::began, point,
                                       timestamp);
  UIGestureRecognizerTestHarness::send(window, drag, UITouchPhase::moved,
                                       point + NXKit::NXPoint{0, 12},
                                       timestamp);
  expect(pan && pan->state() == UIGestureRecognizerState::began,
         "vertical body travel is admitted even with zero velocity and "
         "consumed translation");
  UIGestureRecognizerTestHarness::send(window, drag, UITouchPhase::moved,
                                       point + NXKit::NXPoint{0, 72},
                                       timestamp);
  expect(sheet->frameOfPresentedViewInContainerView().height() == 438 &&
             pullOffset(sheetView) > 0,
         "a body pull translates the card below its only detent at fixed height");
  UIGestureRecognizerTestHarness::send(window, drag, UITouchPhase::cancelled,
                                       point + NXKit::NXPoint{0, 72},
                                       timestamp);
  std::this_thread::sleep_for(std::chrono::milliseconds(120));
  DispatchQueueTestHarness::drain();
  expect(sheet->frameOfPresentedViewInContainerView().height() == 438 &&
             pullOffset(sheetView) == 0,
         "a cancelled body pull restores the resting card position");
  sheetView->layer()->removeAllAnimations();
  point = headerPoint();
  auto horizontal = new_shared<UITouch>(15003, point, timestamp);
  UIGestureRecognizerTestHarness::send(window, horizontal, UITouchPhase::began,
                                       point, timestamp);
  UIGestureRecognizerTestHarness::send(window, horizontal, UITouchPhase::moved,
                                       point + NXKit::NXPoint{40, 0},
                                       timestamp);
  expect(
      pan && pan->state() == UIGestureRecognizerState::failed &&
          sheet->frameOfPresentedViewInContainerView().height() == 438 &&
          !sheetView->layer()->presentation(),
      "horizontal header travel fails without moving or animating the sheet");
  UIGestureRecognizerTestHarness::send(window, horizontal, UITouchPhase::ended,
                                       point + NXKit::NXPoint{40, 0},
                                       timestamp);
  content->blocked = true;
  auto touch = new_shared<UITouch>(15000, NXKit::NXPoint{20, 100}, Timer());
  UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::began,
                                       {20, 100});
  UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::ended,
                                       {20, 100});
  expect(root->presentedViewController() == navigation &&
             !navigation->isBeingDismissed(),
         "navigation top child's modal-in-presentation flag vetoes outside-tap "
         "dismissal");
  std::shared_ptr<UIView> opaqueBackground;
  const auto sheetGlass = std::dynamic_pointer_cast<BackdropEffectView>(sheetView);
  for (const auto &child : sheetView->subviews()) {
    if (child->backgroundColor() == UIColor::secondarySystemGroupedBackground)
      opaqueBackground = child;
  }
  const auto rootBackground = navigation->view()->backgroundColor();
  expect(opaqueBackground && close(opaqueBackground->alpha(), 0) && sheetGlass &&
             close(backdropOpacity(sheetGlass->layer()), 1),
         "a smaller detent retains floating glass with transparent solid chrome");
  height = 5000;
  sheet->animateChanges([&] { sheet->invalidateDetents(); });
  expect(close(sheet->presentedView()->effectiveRadius(UIRectCorner::bottomLeft), 62) &&
             close(sheet->presentedView()->effectiveRadius(UIRectCorner::bottomRight), 54) &&
             close(sheet->presentedView()->effectiveRadius(UIRectCorner::topLeft), 36),
         "large sheet matches asymmetric display corners without changing the top corners");
  expect(sheet->frameOfPresentedViewInContainerView() ==
             NXKit::NXRect{0, 62, 402, 812},
         "custom changes reach large logical geometry through animateChanges");
  expect(sheetView->transform().isIdentity() &&
             sheetView->frame() == NXKit::NXRect{0, 62, 402, 812} &&
             opaqueBackground && close(opaqueBackground->alpha(), 1) &&
             opaqueBackground->frame() == sheetView->bounds() &&
             sheetGlass && close(backdropOpacity(sheetGlass->layer()), 0) &&
             navigation->view()->superview().lock() == sheetGlass &&
             navigation->view()->backgroundColor() == rootBackground,
         "maximum detent becomes full-width opaque grouped chrome without "
         "changing root background API");
  context->size = {600, 700};
  context->safe = {20, 0, 10, 0};
  window->setFrame({{}, context->size});
  window->layoutIfNeeded();
  expect(
      navigation->view()->bounds().size == NXKit::NXSize{600, 680} &&
          sheetView->transform().isIdentity() && opaqueBackground &&
          close(opaqueBackground->alpha(), 1) &&
          opaqueBackground->frame() == NXKit::NXRect{0, 0, 600, 680},
      "maximum-detent opaque chrome follows live resize and safe-area changes");
  height = 300;
  sheet->animateChanges([&] { sheet->invalidateDetents(); });
  expect(navigation->view()->bounds().size == NXKit::NXSize{600, 310} &&
             close(sheetView->transform().m11, 584.f / 600) &&
             opaqueBackground && close(opaqueBackground->alpha(), 0) && sheetGlass &&
             close(backdropOpacity(sheetGlass->layer()), 1) &&
             navigation->view()->backgroundColor() == rootBackground,
         "reducing the detent restores floating glass and preserves root "
         "background API");
  navigation->dismiss(false);
  window->layoutIfNeeded();
  expect(window->subviews().size() == windowChildren &&
             navigation->view()->transform().isIdentity(),
         "dismissal removes chrome and restores the root model transform");
  expect(opaqueBackground && opaqueBackground->superview().expired() &&
             sheetGlass && sheetGlass->superview().expired(),
         "dismissal removes both alternative sheet background surfaces");
  expect(!sheet->containerView() && !root->presentedViewController(),
         "dismissal clears presentation ownership");
  navigation->view()->layer()->removeAllAnimations();
  height = 300;
  content->blocked = false;
  root->present(navigation, false);
  window->layoutIfNeeded();
  point = headerPoint();
  auto removingDrag = new_shared<UITouch>(15004, point, timestamp);
  UIGestureRecognizerTestHarness::send(window, removingDrag,
                                       UITouchPhase::began, point, timestamp);
  UIGestureRecognizerTestHarness::send(
      window, removingDrag, UITouchPhase::moved, point + NXKit::NXPoint{0, 12},
      timestamp);
  UIGestureRecognizerTestHarness::send(
      window, removingDrag, UITouchPhase::moved, point + NXKit::NXPoint{0, 60},
      timestamp);
  navigation->dismiss(false);
  expect(!root->presentedViewController() && !sheet->containerView() &&
             !navigation->view()->layer()->presentation() &&
             navigation->view()->transform().isIdentity(),
         "programmatic dismissal during a header drag does not start a "
         "settling animation");
  UIGestureRecognizerTestHarness::send(
      window, removingDrag, UITouchPhase::ended, point + NXKit::NXPoint{0, 60},
      timestamp);
  root->present(navigation, false);
  window->layoutIfNeeded();
  expect(sheet->frameOfPresentedViewInContainerView().height() == 310 &&
             navigation->view()->bounds().height() == 310,
         "immediate re-presentation has no stale interactive detent");
  navigation->dismiss(false);
  class LiveDetentController : public UIViewController {
  public:
    NXFloat requestedHeight = 220;
    void viewDidLoad() override {
      auto weak = weak_from_base<LiveDetentController>();
      sheetPresentationController()->setDetents(
          {UISheetPresentationController::Detent::custom(
              [weak](const auto &resolution) {
                auto target = weak.lock();
                return target ? std::min(target->requestedHeight,
                                         resolution.maximumDetentValue)
                              : 0.f;
              })});
    }
  };
  auto live = new_shared<LiveDetentController>();
  auto liveSheet = live->sheetPresentationController();
  int presentationCompletions = 0;
  root->present(live, true, [&] { ++presentationCompletions; });
  expect(root->presentedViewController() == live && live->isBeingPresented() &&
             live->view()->bounds().height() == 230,
         "animated presentation uses detents configured during viewDidLoad");
  DispatchQueue::main()->async([live, liveSheet] {
    live->requestedHeight = 340;
    liveSheet->animateChanges([liveSheet] { liveSheet->invalidateDetents(); });
  });
  DispatchQueueTestHarness::drain();
  expect(root->presentedViewController() == live &&
             live->view()->superview().lock() && live->isBeingPresented() &&
             presentationCompletions == 0,
         "main-queue detent changes cannot cancel an in-flight sheet "
         "presentation");
  const auto advance = [&](Timer time) {
    std::function<void(const std::shared_ptr<CALayer> &)> visit =
        [&](const auto &layer) {
          const auto children = layer->sublayers();
          layer->animateAt(time);
          for (const auto &child : children)
            visit(child);
        };
    visit(window->layer());
  };
  advance(Timer(800));
  expect(root->presentedViewController() == live && !live->isBeingPresented() &&
             presentationCompletions == 1 &&
             live->view()->bounds().height() == 350,
         "sheet presentation completes once and retains the updated custom "
         "detent");
  DispatchQueue::main()->async([live, liveSheet] {
    live->requestedHeight = 410;
    liveSheet->animateChanges([liveSheet] { liveSheet->invalidateDetents(); });
  });
  DispatchQueueTestHarness::drain();
  advance(Timer(800));
  expect(root->presentedViewController() == live &&
             presentationCompletions == 1 &&
             live->view()->bounds().height() == 420,
         "subsequent content-size updates preserve the presented sheet");
  live->dismiss(false);
  // The Filters case is shorter than its viewport. Automatic inset adjustment
  // still needs the navigation container association with an inline-only bar.
  context->size = {402, 874};
  context->safe = {62, 0, 34, 0};
  window->setFrame({{}, context->size});
  window->layoutIfNeeded();
  using SheetDetent = UISheetPresentationController::Detent;
  const auto materialCard = new_shared<UIViewController>();
  materialCard->view()->setBackgroundColor(UIColor::systemBackground);
  const auto materialSheet = materialCard->sheetPresentationController();
  materialSheet->setDetents({SheetDetent::medium(), SheetDetent::large()});
  root->present(materialCard, false);
  const auto contents = materialCard->view();
  const auto glass = std::dynamic_pointer_cast<BackdropEffectView>(materialSheet->presentedView());
  const auto solid = materialSheet->presentedView()->subviews()[0];
  const auto glassOpacity = [&] {
    return glass ? backdropOpacity(glass->layer()->presentationOrSelf()) : 0.f;
  };
  expect(glass && glass->glassEffect()->isInteractive() && close(glassOpacity(), 1) && close(solid->alpha(), 0),
         "a medium sheet renders interactive glass behind content even if the root has an opaque background");
  expect(glass && glass->clipsToBounds() && contents->superview().lock() == glass &&
             glass->effectiveRadius(UIRectCorner::bottomLeft) > glass->effectiveRadius(UIRectCorner::topLeft),
         "the moving glass clips its hosted content with its concentric outline");
  expect(glass && glass->traitCollection()->userInterfaceLevel() == UIUserInterfaceLevel::elevated &&
             solid->traitCollection()->userInterfaceLevel() == UIUserInterfaceLevel::elevated,
         "both glass and solid fill inherit the presented controller's elevated traits");
  const NXKit::NXPoint contact{180, 540};
  const auto glassTouch = new_shared<UITouch>(15020, contact, timestamp);
  UIGestureRecognizerTestHarness::send(window, glassTouch, UITouchPhase::began, contact, timestamp);
  DispatchQueueTestHarness::drain();
  std::this_thread::sleep_for(std::chrono::milliseconds(30));
  DispatchQueueTestHarness::drain();
  expect(glass && !glass->interactionTransform().isIdentity(), "a stationary sheet receives the glass press");
  const auto mediumHeight = contents->bounds().height();
  materialSheet->animateChanges([&] { materialSheet->setSelectedDetentIdentifier("large"); });
  expect(glass && !glass->interactionTransform().isIdentity(), "beginning the detent change keeps the live spring displacement");
  UIGestureRecognizerTestHarness::send(window, glassTouch, UITouchPhase::ended, contact, timestamp);
  window->layoutIfNeeded();
  const auto largeHeight = contents->bounds().height();
  advance(Timer(135));
  const auto growing = glass->layer()->presentationOrSelf();
  expect(growing->bounds().height() > mediumHeight && growing->bounds().height() < largeHeight &&
             growing->affineTransform().m11 > 386.f / 402 && growing->affineTransform().m11 < 1 &&
             solid->layer()->presentationOrSelf()->opacity() > 0 && solid->layer()->presentationOrSelf()->opacity() < 1 &&
             glassOpacity() > 0 && glassOpacity() < 1,
         "resizing through window layout animates height, inset and material together");
  advance(Timer(800));
  expect(close(glassOpacity(), 0) && close(solid->alpha(), 1) &&
             contents->superview().lock() == glass && !glass->interactionTransform().isIdentity(),
         "the same glass hosts the large detent and keeps releasing its spring after its optical pass fades out");
  const auto releaseStart = glass->interactionTransform();
  std::this_thread::sleep_for(std::chrono::milliseconds(42));
  DispatchQueueTestHarness::drain();
  expect(glass->interactionTransform() != releaseStart && !glass->interactionTransform().isIdentity(),
         "the released spring advances while the glass backdrop is off");
  for (int tick = 0; tick < 72 && !glass->interactionTransform().isIdentity(); ++tick) {
    std::this_thread::sleep_for(std::chrono::milliseconds(16));
    DispatchQueueTestHarness::drain();
  }
  expect(glass->interactionTransform().isIdentity(), "the press spring returns to rest at large");
  const auto solidTouch = new_shared<UITouch>(15024, contact, timestamp);
  UIGestureRecognizerTestHarness::send(window, solidTouch, UITouchPhase::began, contact, timestamp);
  std::this_thread::sleep_for(std::chrono::milliseconds(30));
  DispatchQueueTestHarness::drain();
  expect(glass->interactionTransform().isIdentity(), "a new touch does not deform the large sheet");
  UIGestureRecognizerTestHarness::send(window, solidTouch, UITouchPhase::ended, contact, timestamp);
  materialSheet->animateChanges([&] { materialSheet->setSelectedDetentIdentifier("medium"); });
  advance(Timer(135));
  const auto shrinking = glass->layer()->presentationOrSelf()->bounds().height();
  expect(shrinking > mediumHeight && shrinking < largeHeight && glassOpacity() > 0 && glassOpacity() < 1,
         "returning to medium interpolates height and restores glass through the same transition");
  advance(Timer(800));
  expect(close(glassOpacity(), 1) && close(solid->alpha(), 0), "medium restores the interactive material");
  const auto cover = new_shared<UIViewController>();
  cover->setModalPresentationStyle(UIModalPresentationStyle::fullScreen);
  materialCard->present(cover, false);
  expect(glass->superview().expired() && contents->superview().lock() == glass,
         "a full-screen cover detaches the sheet as a unit");
  cover->dismiss(false);
  expect(glass->superview().lock() == window && contents->superview().lock() == glass &&
             close(contents->bounds().height(), mediumHeight),
         "dismissing the cover restores the glass and its content in the original detent");

  const auto glassFrame = Internal::boundsInView(*glass, window);
  const NXKit::NXPoint topContact{glassFrame.midX(), glassFrame.minY() + 8};
  const auto bodyPull = new_shared<UITouch>(15027, topContact, timestamp);
  UIGestureRecognizerTestHarness::send(window, bodyPull, UITouchPhase::began, topContact, timestamp);
  for (const NXFloat distance : {12, 45, 130})
    UIGestureRecognizerTestHarness::send(window, bodyPull, UITouchPhase::moved,
        topContact + NXKit::NXPoint{0, -distance}, timestamp);
  std::this_thread::sleep_for(std::chrono::milliseconds(42));
  DispatchQueueTestHarness::drain();
  const auto flex = glass->interactionTransform();
  expect(contents->bounds().height() > mediumHeight && contents->bounds().height() < largeHeight &&
             flex.m22 - flex.m11 > .006f,
         "a direct body pan stretches the moving glass while it expands the medium detent");
  UIGestureRecognizerTestHarness::send(window, bodyPull, UITouchPhase::cancelled,
      topContact + NXKit::NXPoint{0, -130}, timestamp);
  materialCard->dismiss(false);

  const auto scrollingCard = new_shared<UIViewController>();
  const auto scrollingCardContent = new_shared<UIScrollView>();
  scrollingCardContent->setContentInsetAdjustmentBehavior(UIScrollViewContentInsetAdjustmentBehavior::never);
  scrollingCardContent->panGestureRecognizer()->setCancelsTouchesInView(true);
  scrollingCardContent->setContentSize({402, 1200});
  scrollingCard->setView(scrollingCardContent);
  const auto scrollingSheet = scrollingCard->sheetPresentationController();
  scrollingSheet->setDetents({SheetDetent::medium()});
  root->present(scrollingCard, false);
  window->layoutIfNeeded();
  const auto scrollingGlass = std::dynamic_pointer_cast<BackdropEffectView>(scrollingSheet->presentedView());
  const auto scrollTouch = new_shared<UITouch>(15025, contact, timestamp);
  UIGestureRecognizerTestHarness::send(window, scrollTouch, UITouchPhase::began, contact, timestamp);
  for (const NXFloat distance : {12, 24, 80}) {
    UIGestureRecognizerTestHarness::send(window, scrollTouch, UITouchPhase::moved,
        contact + NXKit::NXPoint{0, -distance}, timestamp);
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(35));
  DispatchQueueTestHarness::drain();
  expect(scrollingCardContent->isDragging() && scrollingCardContent->contentOffset().y > 0 &&
             scrollTouch->hasBeenCancelledByAGestureRecognizer() &&
             scrollingGlass && !scrollingGlass->interactionTransform().isIdentity(),
         "scroll recognition cancels responder delivery while the glass still follows the touch");
  UIGestureRecognizerTestHarness::send(window, scrollTouch, UITouchPhase::ended,
      contact + NXKit::NXPoint{0, -80}, timestamp);
  scrollingCard->dismiss(false);

  scrollingSheet->setDetents({SheetDetent::medium(), SheetDetent::large()});
  root->present(scrollingCard, false);
  window->layoutIfNeeded();
  scrollingCardContent->setContentOffset({0, 0}, false);
  const auto expandingGlass = std::dynamic_pointer_cast<BackdropEffectView>(scrollingSheet->presentedView());
  const auto expansion = new_shared<UITouch>(15026, contact, timestamp);
  const auto moveExpansion = [&](UITouchPhase phase, NXFloat distance) {
    UIGestureRecognizerTestHarness::send(window, expansion, phase,
        contact + NXKit::NXPoint{0, -distance}, timestamp);
  };
  moveExpansion(UITouchPhase::began, 0);
  for (const NXFloat distance : {12, 24, 80}) moveExpansion(UITouchPhase::moved, distance);
  const auto expandedHeight = scrollingCardContent->bounds().height();
  std::this_thread::sleep_for(std::chrono::milliseconds(42));
  DispatchQueueTestHarness::drain();
  expect(expandedHeight > mediumHeight && expandedHeight < largeHeight &&
             close(scrollingCardContent->contentOffset().y, 0) &&
             expansion->hasBeenCancelledByAGestureRecognizer() &&
             expandingGlass && expandingGlass->interactionTransform().m22 > 1.001f &&
             expandingGlass->interactionTransform().m22 > expandingGlass->interactionTransform().m11,
         "the same scroll touch keeps pressing the glass as its travel resizes the sheet");

  const auto almostLarge = 80 + (largeHeight - expandedHeight - 4) * expandingGlass->transform().m22;
  moveExpansion(UITouchPhase::moved, almostLarge);
  std::this_thread::sleep_for(std::chrono::milliseconds(42));
  DispatchQueueTestHarness::drain();
  const auto liveScale = expandingGlass->transform().m11;
  const auto liveGap = expandingGlass->bounds().width() * (1 - liveScale) / 2;
  expect(close(expandingGlass->effectiveRadius(UIRectCorner::bottomLeft) * liveScale + liveGap, 62) &&
             close(expandingGlass->effectiveRadius(UIRectCorner::bottomRight) * liveScale + liveGap, 54),
         "both bottom corners remain concentric during the interactive approach to large");
  const auto opacityNearLarge = backdropOpacity(expandingGlass->layer());
  expect(close(scrollingCardContent->bounds().height(), largeHeight - 4) &&
             opacityNearLarge > 0 && opacityNearLarge < .01f &&
             expandingGlass->interactionTransform().m22 > expandingGlass->interactionTransform().m11,
         "the live contact continues even when the remaining glass backdrop is almost transparent");
  moveExpansion(UITouchPhase::moved, almostLarge + 40);
  expect(close(scrollingCardContent->bounds().height(), largeHeight) &&
             scrollingCardContent->contentOffset().y > 0 &&
             !expandingGlass->interactionTransform().isIdentity(),
         "the scroll resumes at large and the glass retains its spring displacement at the handoff");
  const auto expansionRelease = expandingGlass->interactionTransform();
  std::this_thread::sleep_for(std::chrono::milliseconds(42));
  DispatchQueueTestHarness::drain();
  expect(expandingGlass->interactionTransform() != expansionRelease,
         "reaching large releases the glass spring while the scroll touch is still down");
  moveExpansion(UITouchPhase::ended, almostLarge + 40);
  scrollingCard->dismiss(false);

  scrollingSheet->setSelectedDetentIdentifier("medium");
  root->present(scrollingCard, false);
  window->layoutIfNeeded();
  scrollingCardContent->setContentOffset({0, 0}, false);
  const auto reversal = new_shared<UITouch>(15027, contact, timestamp);
  const auto moveReversal = [&](UITouchPhase phase, NXKit::NXPoint travel) {
    UIGestureRecognizerTestHarness::send(window, reversal, phase, contact + travel, timestamp);
  };
  moveReversal(UITouchPhase::began, {0, 0});
  moveReversal(UITouchPhase::moved, {0, 12});
  moveReversal(UITouchPhase::moved, {0, 24});
  moveReversal(UITouchPhase::moved, {35, 145});
  const auto pulledHeight = pullOffset(scrollingSheet->presentedView());
  expect(pulledHeight > 50 && close(scrollingCardContent->bounds().height(), mediumHeight),
         "the scroll pan pulls the medium sheet partly offscreen at fixed height");
  moveReversal(UITouchPhase::moved, {35, 13});
  expect(pullOffset(scrollingSheet->presentedView()) == 0 &&
             scrollingCardContent->bounds().height() >= mediumHeight &&
             close(scrollingCardContent->contentOffset().y, 0),
         "a reversal with lateral drift brings the card back before moving scroll content");
  moveReversal(UITouchPhase::moved, {35, -155});
  expect(scrollingCardContent->bounds().height() > mediumHeight &&
             scrollingCardContent->bounds().height() < largeHeight &&
             close(scrollingCardContent->contentOffset().y, 0),
         "the same reversed pan expands the sheet while its list stays at the top");
  moveReversal(UITouchPhase::moved, {35, -415});
  expect(close(scrollingCardContent->bounds().height(), largeHeight) &&
             scrollingCardContent->contentOffset().y > 0,
         "reversing past large releases only the remaining travel to scroll content");
  moveReversal(UITouchPhase::ended, {35, -415});
  scrollingCard->dismiss(false);

  auto fixed = new_shared<UIViewController>();
  const auto contentScroll = new_shared<UIScrollView>();
  auto scrollContent = new_shared<UIView>(NXRect{0, 0, 402, 1500});
  contentScroll->addSubview(scrollContent);
  contentScroll->setContentInsetAdjustmentBehavior(UIScrollViewContentInsetAdjustmentBehavior::never);
  contentScroll->setContentInset({20, 0, 0, 0});
  contentScroll->setContentSize({402, 1500});
  fixed->setView(contentScroll);
  const auto fixedSheet = fixed->sheetPresentationController();
  root->present(fixed, false);
  window->layoutIfNeeded();
  const auto originalHeight = fixed->view()->bounds().height();
  contentScroll->setContentOffset({0, 105}, false);
  const NXKit::NXPoint body{200, 200};
  auto scrollingPull = new_shared<UITouch>(15010, body, timestamp);
  const auto sendPull = [&](UITouchPhase phase, NXFloat distance) {
    UIGestureRecognizerTestHarness::send(window, scrollingPull, phase, body + NXKit::NXPoint{0, distance}, timestamp);
  };
  sendPull(UITouchPhase::began, 0);
  sendPull(UITouchPhase::moved, 12);
  sendPull(UITouchPhase::moved, 25);
  sendPull(UITouchPhase::moved, 85);
  expect(contentScroll->contentOffset().y > -20 && contentScroll->contentOffset().y < 105 &&
             pullOffset(fixedSheet->presentedView()) == 0,
         "a downward pull still scrolls the content while its inset-adjusted top is out of view");
  sendPull(UITouchPhase::moved, 260);
  expect(close(contentScroll->contentOffset().y, -20) && pullOffset(fixedSheet->presentedView()) > 0 &&
             fixed->view()->bounds().height() == originalHeight,
         "the same touch pulls the fixed-height card after reaching the scroll's top offset");
  sendPull(UITouchPhase::cancelled, 260);
  fixed->dismiss(false);

  auto resizable = new_shared<UIViewController>();
  const auto resizeSheet = resizable->sheetPresentationController();
  resizeSheet->setDetents({SheetDetent::medium(), SheetDetent::large()});
  resizeSheet->setSelectedDetentIdentifier("large");
  root->present(resizable, false);
  window->layoutIfNeeded();
  auto resizingPull = new_shared<UITouch>(15011, body, timestamp);
  const auto sendResize = [&](UITouchPhase phase, NXFloat distance) {
    UIGestureRecognizerTestHarness::send(window, resizingPull, phase, body + NXKit::NXPoint{0, distance}, timestamp);
  };
  sendResize(UITouchPhase::began, 0);
  sendResize(UITouchPhase::moved, 12);
  sendResize(UITouchPhase::moved, 155);
  expect(resizable->view()->bounds().height() < originalHeight && pullOffset(resizeSheet->presentedView()) == 0,
         "the card resizes in the interval between detents before it translates");
  sendResize(UITouchPhase::moved, 475);
  expect(close(resizable->view()->bounds().height(), 778 * .56f + 34) &&
             pullOffset(resizeSheet->presentedView()) > 0,
         "dragging below medium keeps the measured minimum content height");
  sendResize(UITouchPhase::cancelled, 475);
  resizable->dismiss(false);

  const auto catchCard = new_shared<UIViewController>();
  const auto catchSheet = catchCard->sheetPresentationController();
  catchSheet->setDetents({SheetDetent::medium(), SheetDetent::large()});
  const auto catchScroll = new_shared<UIScrollView>(NXRect{0, 80, 402, 320});
  catchScroll->setContentInsetAdjustmentBehavior(UIScrollViewContentInsetAdjustmentBehavior::never);
  catchScroll->setContentSize({402, 1000});
  catchCard->view()->addSubview(catchScroll);
  root->present(catchCard, false);
  window->layoutIfNeeded();
  const auto liveHeight = [&] { return catchCard->view()->bounds().height(); };
  const auto moveTouch = [&](const auto& touch, UITouchPhase phase, NXKit::NXPoint origin, NXFloat distance) {
    UIGestureRecognizerTestHarness::send(window, touch, phase, origin + NXKit::NXPoint{0, distance}, timestamp);
  };
  const auto swipeOrigin = catchCard->view()->convertToView({200, 45}, window);
  const auto swipe = new_shared<UITouch>(15021, swipeOrigin, timestamp);
  moveTouch(swipe, UITouchPhase::began, swipeOrigin, 0);
  moveTouch(swipe, UITouchPhase::moved, swipeOrigin, -12);
  moveTouch(swipe, UITouchPhase::moved, swipeOrigin, -210);
  const auto releasedHeight = liveHeight();
  moveTouch(swipe, UITouchPhase::ended, swipeOrigin, -210);
  expect(catchSheet->selectedDetentIdentifier() == "large" && close(liveHeight(), releasedHeight),
         "a release selects the destination while retaining the visible height");
  std::this_thread::sleep_for(std::chrono::milliseconds(20));
  DispatchQueueTestHarness::drain();
  const auto caughtHeight = liveHeight();
  expect(caughtHeight > releasedHeight && caughtHeight < largeHeight,
         "a swipe settles through a live intermediate height");

  const auto reverseOrigin = catchScroll->convertToView({200, 45}, window);
  const auto reverse = new_shared<UITouch>(15022, reverseOrigin, timestamp);
  moveTouch(reverse, UITouchPhase::began, reverseOrigin, 0);
  moveTouch(reverse, UITouchPhase::moved, reverseOrigin, 12);
  moveTouch(reverse, UITouchPhase::moved, reverseOrigin, 24);
  moveTouch(reverse, UITouchPhase::moved, reverseOrigin, 44);
  expect(liveHeight() < caughtHeight && liveHeight() > caughtHeight - 45 &&
             close(catchScroll->contentOffset().y, 0),
         "a new pan inside the scroll view catches the moving card without jumping to the selected detent");
  const auto reversedHeight = liveHeight();
  DispatchQueueTestHarness::drain();
  expect(close(liveHeight(), reversedHeight), "the interrupted release no longer drives the card during the next drag");
  moveTouch(reverse, UITouchPhase::moved, reverseOrigin, 175);
  moveTouch(reverse, UITouchPhase::ended, reverseOrigin, 175);
  expect(catchSheet->selectedDetentIdentifier() == "medium", "the second swipe reverses the selection");
  std::this_thread::sleep_for(std::chrono::milliseconds(230));
  DispatchQueueTestHarness::drain();
  expect(close(liveHeight(), mediumHeight) && close(pullOffset(catchSheet->presentedView()), 0),
         "the reversed swipe settles within a quarter second and clears the pull offset");

  const auto pendingOrigin = catchCard->view()->convertToView({200, 45}, window);
  const auto pending = new_shared<UITouch>(15023, pendingOrigin, timestamp);
  moveTouch(pending, UITouchPhase::began, pendingOrigin, 0);
  moveTouch(pending, UITouchPhase::moved, pendingOrigin, -12);
  moveTouch(pending, UITouchPhase::moved, pendingOrigin, -210);
  moveTouch(pending, UITouchPhase::ended, pendingOrigin, -210);
  catchSheet->animateChanges([&] { catchSheet->setSelectedDetentIdentifier("medium"); });
  advance(Timer(800));
  DispatchQueueTestHarness::drain();
  expect(catchSheet->selectedDetentIdentifier() == "medium" && close(liveHeight(), mediumHeight),
         "programmatic changes take over cleanly from a pending swipe settle");
  catchCard->dismiss(false);

  class ShortCollectionController : public UIViewController {
  public:
    using Source = UICollectionViewDiffableDataSource<int, int>;
    std::shared_ptr<UICollectionView> collection;
    std::shared_ptr<Source> source;
    void loadView() override {
      auto flow = std::make_shared<UICollectionViewFlowLayout>();
      flow->setItemSize({370, 44});
      flow->setMinimumLineSpacing(0);
      collection = new_shared<UICollectionView>(NXKit::NXRect{}, flow);
      collection->setContentInset({0, 0, 64, 0});
      collection->registerClass(
          [] { return new_shared<UICollectionViewCell>(); }, "Cell");
      source = std::make_shared<Source>(
          collection, [](auto view, auto path, const int &) {
            return view->dequeueReusableCellWithReuseIdentifier("Cell", path);
          });
      collection->dataSource = source;
      Source::Snapshot snapshot;
      snapshot.appendSections({0});
      snapshot.appendItems({0, 1, 2, 3, 4, 5});
      source->apply(snapshot, false);
      setView(collection);
      setContentScrollView(collection);
    }
  };
  auto shortContent = new_shared<ShortCollectionController>();
  auto shortNavigation = new_shared<UINavigationController>(shortContent);
  auto shortSheet = shortNavigation->sheetPresentationController();
  shortSheet->setPrefersGrabberVisible(true);
  shortSheet->setDetents({UISheetPresentationController::Detent::custom(
      [](const auto &) { return 404.f; })});
  root->present(shortNavigation, false);
  window->layoutIfNeeded();
  expect(shortContent->collection->contentSize().height == 264 &&
             shortContent->collection->bounds().height() == 438,
         "inline navigation regression keeps collection content shorter than "
         "its sheet");
  expect(shortContent->collection->safeAreaInsets() ==
                 UIEdgeInsets{70, 0, 34, 0} &&
             shortContent->collection->adjustedContentInset() ==
                 UIEdgeInsets{70, 0, 98, 0} &&
             shortContent->collection->contentOffset().y == -70,
         "inline-only navigation associates a short collection and reserves "
         "both safe edges");
  shortNavigation->setNavigationBarHidden(true, false);
  window->layoutIfNeeded();
  expect(shortContent->collection->adjustedContentInset() ==
                 UIEdgeInsets{16, 0, 98, 0} &&
             shortContent->collection->contentOffset().y == -16,
         "hidden navigation retains the short collection association and live "
         "grabber/bottom insets");
  shortNavigation->setNavigationBarHidden(false, false);
  window->layoutIfNeeded();
  expect(shortContent->collection->adjustedContentInset() ==
                 UIEdgeInsets{70, 0, 98, 0} &&
             shortContent->collection->contentOffset().y == -70,
         "restoring inline navigation preserves the collection's resting top "
         "boundary");
  shortNavigation->dismiss(false);

  auto presenter = new_shared<UIViewController>();
  const auto leading = std::make_shared<UIBarButtonItem>(new_shared<UIView>(NXKit::NXRect{0, 0, 36, 44}));
  const auto trailing = std::make_shared<UIBarButtonItem>(new_shared<UIView>(NXKit::NXRect{0, 0, 36, 44}));
  leading->setPrimaryAction(UIAction("First", [] {}));
  trailing->setPrimaryAction(UIAction("Second", [] {}));
  presenter->navigationItem()->setRightBarButtonItems({leading, trailing});
  const auto barNavigation = new_shared<UINavigationController>(presenter);
  barNavigation->setModalPresentationStyle(UIModalPresentationStyle::formSheet);
  barNavigation->sheetPresentationController()->setDetents({SheetDetent::medium()});
  root->present(barNavigation, false);
  window->layoutIfNeeded();
  const auto anchor = Internal::BarItemAccess::presentationSource(*leading);
  const auto carrier = anchor ? Internal::PresentationViewAccess::presentationGlassSurface(*anchor) : nullptr;
  expect(carrier && carrier != anchor && anchor->isDescendantOf(carrier),
         "a multi-item navigation button registers its complete shared glass platter");
  if (carrier) {
    const auto group = carrier->superview().lock();
    const auto surfaceCount = group->subviews().size();
    const auto hit = NXKit::NXPoint{anchor->frame().midX(), anchor->frame().midY()};
    const auto panel = new_shared<UIViewController>();
    panel->setPreferredTransition(UIViewController::Transition::zoom({}, [leading](const auto&) { return leading; }));
    panel->sheetPresentationController()->setDetents({SheetDetent::medium()});
    presenter->present(panel, true);
    expect(group->subviews().size() == surfaceCount + 1 && !carrier->hitTest(hit, nullptr),
           "navigation zoom adds its growing glass to the original shared container and hides the source");
    DispatchQueueTestHarness::drain();
    std::this_thread::sleep_for(std::chrono::milliseconds(560));
    DispatchQueueTestHarness::drain();
    expect(!panel->isBeingPresented() && group->subviews().size() == surfaceCount &&
               !carrier->hitTest(hit, nullptr),
           "settled navigation zoom removes the temporary pane and leaves the shared source hidden");
    panel->dismiss(true);
    expect(group->subviews().size() == surfaceCount + 1,
           "navigation zoom dismissal recreates the glass pair in the same container");
    DispatchQueueTestHarness::drain();
    std::this_thread::sleep_for(std::chrono::milliseconds(370));
    DispatchQueueTestHarness::drain();
    expect(!panel->presentingViewController() && group->subviews().size() == surfaceCount &&
               carrier->hitTest(hit, nullptr),
           "dismissing the zoom restores the original navigation platter");

    const auto popover = new_shared<UIViewController>();
    popover->view()->setBackgroundColor(UIColor::systemBackground);
    popover->setModalPresentationStyle(UIModalPresentationStyle::popover);
    popover->setPreferredContentSize({210, 180});
    popover->setPreferredTransition(UIViewController::Transition::zoom({}, [leading](const auto&) { return leading; }));
    const auto controller = popover->popoverPresentationController();
    controller->setSourceItem(leading);
    class KeepPopover final : public UIPopoverPresentationControllerDelegate {
    public:
      std::optional<UIModalPresentationStyle> adaptivePresentationStyle(
          UIPresentationController&, const UITraitCollection&) override { return UIModalPresentationStyle::none; }
    };
    const auto delegate = std::make_shared<KeepPopover>();
    controller->setDelegate(delegate);
    presenter->present(popover, true);
    const auto popoverBackdrop = popover->view()->subviews().empty() ? nullptr
        : std::dynamic_pointer_cast<BackdropEffectView>(popover->view()->subviews().front());
    expect(popoverBackdrop && close(backdropOpacity(popoverBackdrop->layer()), 0) &&
               !popover->view()->backgroundColor(),
           "the growing pane temporarily owns the popover material without capturing an opaque fill");
    const auto endpoint = controller->frameOfPresentedViewInContainerView();
    const auto pane = group->subviews().back();
    const auto projected = Internal::boundsInView(*pane, window);
    const auto origin = Internal::boundsInView(*anchor, window);
    expect(group->subviews().size() == surfaceCount + 1 && close(projected.midX(), origin.midX()) &&
               close(projected.midY(), origin.midY()),
           "navigation popover glass begins at the button inside a scaled presenting sheet");
    Internal::PresentationViewAccess::setTransitionVisualTransform(*anchor, NXAffineTransform::translationBy(8, 24));
    expect(controller->frameOfPresentedViewInContainerView() == endpoint,
           "a transient source pose cannot move the final popover frame");
    Internal::PresentationViewAccess::setTransitionVisualTransform(*anchor, NXAffineTransform::identity);
    DispatchQueueTestHarness::drain();
    std::this_thread::sleep_for(std::chrono::milliseconds(560));
    DispatchQueueTestHarness::drain();
    expect(!popover->isBeingPresented() && popover->view()->frame() == endpoint &&
               group->subviews().size() == surfaceCount,
           "the zoom popover hands off to the same live endpoint without a layout jump");
    expect(popoverBackdrop && close(backdropOpacity(popoverBackdrop->layer()), 1),
           "the live popover takes over the glass at the end of the morph");
    popover->dismiss(false);
    expect(popoverBackdrop && popoverBackdrop->superview().expired() &&
               popover->view()->backgroundColor() == UIColor::systemBackground,
           "dismissal removes the presentation glass and restores the controller background");

    const auto customColor = UIColor(46, 83, 132);
    controller->setBackgroundColor(customColor);
    presenter->present(popover, false);
    expect(popover->view()->backgroundColor() == customColor && popover->view()->subviews().empty(),
           "an explicit popover background remains the resting chrome");
    popover->dismiss(false);
  }
  barNavigation->dismiss(false);
  context->size = {844, 390};
  context->safe = {0, 47, 20, 47};
  window->setFrame({{}, context->size});
  SizeClassTestHarness::refresh(window);
  auto compactPage = new_shared<UIViewController>();
  compactPage->setModalPresentationStyle(UIModalPresentationStyle::pageSheet);
  root->present(compactPage, false);
  window->layoutIfNeeded();
  const auto pageSheet = compactPage->sheetPresentationController();
  expect(pageSheet->shouldPresentInFullscreen() &&
             pageSheet->presentationStyle() == UIModalPresentationStyle::pageSheet &&
             compactPage->traitCollection()->userInterfaceLevel() == UIUserInterfaceLevel::base,
         "compact page sheet keeps its style while using base colors");
  pageSheet->setPrefersEdgeAttachedInCompactHeight(true);
  window->layoutIfNeeded();
  expect(pageSheet->shouldPresentInFullscreen() &&
             compactPage->view()->traitCollection()->userInterfaceLevel() == UIUserInterfaceLevel::elevated,
         "edge attachment restores elevated colors inside the same presentation context");
  pageSheet->setPrefersEdgeAttachedInCompactHeight(false);
  expect(compactPage->traitCollection()->userInterfaceLevel() == UIUserInterfaceLevel::base,
         "removing edge attachment restores base colors");
  pageSheet->setOverrideTraitCollection(
      UITraitCollection::traitCollectionWithUserInterfaceLevel(UIUserInterfaceLevel::elevated));
  expect(compactPage->traitCollection()->userInterfaceLevel() == UIUserInterfaceLevel::elevated,
         "explicit interface level takes precedence over compact adaptation");
  pageSheet->setOverrideTraitCollection(nullptr);
  expect(compactPage->traitCollection()->userInterfaceLevel() == UIUserInterfaceLevel::base,
         "clearing the override restores the adapted level");
  compactPage->dismiss(false);

  auto picker = new_shared<UIColorPickerViewController>();
  root->present(picker, false);
  window->layoutIfNeeded();
  const auto pickerLevelIs = [&](UIUserInterfaceLevel level) {
    return picker->traitCollection()->userInterfaceLevel() == level &&
           picker->view()->traitCollection()->userInterfaceLevel() == level &&
           !picker->children().empty() && picker->children().front()->traitCollection()->userInterfaceLevel() == level;
  };
  expect(pickerLevelIs(UIUserInterfaceLevel::base), "compact picker and navigation stack use base colors");
  auto surface = picker->presentationController()->presentedView();
  expect(surface->frame() == window->bounds() && surface->layer()->cornerRadius() == 0,
         "full-screen compact sheet does not expose dimming at the window corners");
  context->size = {390, 844};
  context->safe = {47, 0, 34, 0};
  window->setFrame({{}, context->size});
  SizeClassTestHarness::refresh(window);
  window->layoutIfNeeded();
  expect(surface->layer()->cornerRadius() > 0, "portrait restores the sheet corners");
  expect(pickerLevelIs(UIUserInterfaceLevel::elevated), "portrait restores elevated picker colors");
  context->size = {844, 390};
  context->safe = {0, 47, 20, 47};
  window->setFrame({{}, context->size});
  SizeClassTestHarness::refresh(window);
  window->layoutIfNeeded();
  expect(pickerLevelIs(UIUserInterfaceLevel::base), "rotating the open picker back clears elevation");
  picker->dismiss(false);
  if (!failures)
    std::cout << "UIKit sheet presentation tests passed\n";
  return failures ? 1 : 0;
}
