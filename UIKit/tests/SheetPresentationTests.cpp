#include <DispatchQueue.h>
#include <SkiaCtx.h>
#include <UIEvent.h>
#include <UIKit.h>
#include <UITouch.h>
#include <UIWindow.h>
#ifdef __APPLE__
#include "include/ports/SkFontMgr_mac_ct.h"
#endif
#include <cmath>
#include <iostream>
namespace NXKit {
class DispatchQueueTestHarness {
public:
  static void drain() { DispatchQueue::main()->performAll(); }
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
  expect(close(navigation->view()->transform().m11, 386.f / 402) &&
             close(navigation->view()->transform().tY,
                   438.f * (1 - 386.f / 402) / 2 - 8),
         "floating sheet derives its pose from current bounds");
  expect(navigation->view()->safeAreaInsets() == UIEdgeInsets{0, 0, 34, 0},
         "floating visual transform preserves logical safe-area APIs");
  expect(
      navigation->navigationBar()->frame().minY() == 16 &&
          navigation->navigationBar()->frame().height() == 54 &&
          content->view()->layoutMargins().top == 70,
      "grabber chrome reserves sixteen points above native navigation content");
  bool grabber = false;
  for (auto child : navigation->view()->subviews())
    if (child->frame() == NXKit::NXRect{171, 6, 60, 4})
      grabber = true;
  expect(grabber, "native grabber metrics follow current root width");
  bool dimming = false;
  for (auto child : window->subviews())
    if (child->backgroundColor() == UIColor::black &&
        close(child->alpha(), .48f))
      dimming = true;
  expect(dimming && window->subviews().size() == windowChildren + 2,
         "sheet installs kit-owned dimming below content");
  std::shared_ptr<UIPanGestureRecognizer> pan;
  for (auto recognizer : *navigation->view()->gestureRecognizers())
    if (std::dynamic_pointer_cast<UISheetPresentationController>(
            recognizer->delegate.lock()) == sheet)
      pan = std::dynamic_pointer_cast<UIPanGestureRecognizer>(recognizer);
  expect(bool(pan), "sheet installs a private header pan");
  const auto headerPoint = [&] {
    const auto frame = navigation->view()->frame();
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
  expect(!navigation->view()->layer()->presentation(),
         "an unrecognized header tap does not schedule detent animations");
  auto drag = new_shared<UITouch>(15002, point, timestamp);
  UIGestureRecognizerTestHarness::send(window, drag, UITouchPhase::began, point,
                                       timestamp);
  UIGestureRecognizerTestHarness::send(window, drag, UITouchPhase::moved,
                                       point + NXKit::NXPoint{0, 12},
                                       timestamp);
  expect(pan && pan->state() == UIGestureRecognizerState::began,
         "vertical header travel is admitted even with zero velocity and "
         "consumed translation");
  UIGestureRecognizerTestHarness::send(window, drag, UITouchPhase::moved,
                                       point + NXKit::NXPoint{0, 72},
                                       timestamp);
  expect(sheet->frameOfPresentedViewInContainerView().height() < 438,
         "routed header drag updates the interactive detent");
  UIGestureRecognizerTestHarness::send(window, drag, UITouchPhase::cancelled,
                                       point + NXKit::NXPoint{0, 72},
                                       timestamp);
  expect(sheet->frameOfPresentedViewInContainerView().height() == 438,
         "cancelled header drag restores a resting detent");
  navigation->view()->layer()->removeAllAnimations();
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
          !navigation->view()->layer()->presentation(),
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
  std::shared_ptr<BackdropEffectView> sheetGlass;
  for (const auto &child : navigation->view()->subviews()) {
    if (child->backgroundColor() == UIColor::secondarySystemGroupedBackground)
      opaqueBackground = child;
    if (auto glass = std::dynamic_pointer_cast<BackdropEffectView>(child))
      sheetGlass = glass;
  }
  const auto rootBackground = navigation->view()->backgroundColor();
  expect(opaqueBackground && opaqueBackground->isHidden() && sheetGlass &&
             !sheetGlass->isHidden(),
         "a smaller detent retains floating glass with opaque chrome hidden");
  height = 5000;
  sheet->animateChanges([&] { sheet->invalidateDetents(); });
  expect(sheet->frameOfPresentedViewInContainerView() ==
             NXKit::NXRect{0, 62, 402, 812},
         "custom changes reach large logical geometry through animateChanges");
  expect(navigation->view()->transform().isIdentity() &&
             navigation->view()->frame() == NXKit::NXRect{0, 62, 402, 812} &&
             opaqueBackground && !opaqueBackground->isHidden() &&
             opaqueBackground->frame() == navigation->view()->bounds() &&
             sheetGlass && sheetGlass->isHidden() &&
             navigation->view()->backgroundColor() == rootBackground,
         "maximum detent becomes full-width opaque grouped chrome without "
         "changing root background API");
  context->size = {600, 700};
  context->safe = {20, 0, 10, 0};
  window->setFrame({{}, context->size});
  window->layoutIfNeeded();
  expect(
      navigation->view()->bounds().size == NXKit::NXSize{600, 680} &&
          navigation->view()->transform().isIdentity() && opaqueBackground &&
          !opaqueBackground->isHidden() &&
          opaqueBackground->frame() == NXKit::NXRect{0, 0, 600, 680},
      "maximum-detent opaque chrome follows live resize and safe-area changes");
  height = 300;
  sheet->animateChanges([&] { sheet->invalidateDetents(); });
  expect(navigation->view()->bounds().size == NXKit::NXSize{600, 310} &&
             close(navigation->view()->transform().m11, 584.f / 600) &&
             opaqueBackground && opaqueBackground->isHidden() && sheetGlass &&
             !sheetGlass->isHidden() &&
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
  if (!failures)
    std::cout << "UIKit sheet presentation tests passed\n";
  return failures ? 1 : 0;
}
