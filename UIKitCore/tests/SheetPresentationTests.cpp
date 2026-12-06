#include <DispatchQueue.h>
#include <SkiaCtx.h>
#include <UIKitCore.h>
#include <UIWindow.h>
#include "../lib/PreferredZoomTransition.hpp"
#include <include/core/SkPixmap.h>
#include <include/core/SkSurface.h>
#include <chrono>
#include <iostream>
#include <thread>
namespace NXKit {
class DispatchQueueTestHarness {
public:
  static void drain() { DispatchQueue::main()->performAll(); }
};
class SheetContext : public SkiaCtx {
public:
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
} // namespace NXKit
using namespace NXKit;
int main() {
  auto context = std::make_shared<SheetContext>();
  SkiaCtx::_main = context;
  int failures = 0;
  const auto expect = [&](bool value, const char *message) {
    if (!value) {
      ++failures;
      std::cerr << "FAIL: " << message << '\n';
    }
  };
  auto window = new_shared<UIWindow>();
  window->setFrame({{}, context->size});
  auto root = new_shared<UIViewController>();
  window->setRootViewController(root);
  window->addSubview(root->view());
  window->layoutIfNeeded();
  auto plain = new_shared<UIViewController>();
  const auto base = UIUserInterfaceLevel::base;
  const auto elevated = UIUserInterfaceLevel::elevated;
  const auto level = [base](const auto& environment) {
    const auto traits = environment->traitCollection();
    return traits ? traits->userInterfaceLevel() : base;
  };
  expect(level(root) == base, "presenter starts at the base level");
  root->present(plain, false);
  expect(plain->view()->frame() == NXRect{0, 62, 402, 812} &&
             !root->view()->superview().expired(),
         "Core automatic presentation resolves to a large form sheet");
  expect(plain->traitCollection()->userInterfaceLevel() == elevated &&
             plain->view()->traitCollection()->userInterfaceLevel() == elevated &&
             level(root) == base,
         "elevation applies to the card and its view without changing the presenter");
  auto full = new_shared<UIViewController>();
  full->setModalPresentationStyle(UIModalPresentationStyle::fullScreen);
  plain->present(full, false);
  expect(full->traitCollection()->userInterfaceLevel() == base, "full-screen presentation uses the base level");
  full->dismiss(false);
  auto controller = plain->sheetPresentationController();
  controller->setOverrideTraitCollection(UITraitCollection::traitCollectionWithUserInterfaceLevel(base));
  expect(plain->traitCollection()->userInterfaceLevel() == base, "an explicit interface level overrides the card default");
  controller->setOverrideTraitCollection(nullptr);
  expect(plain->traitCollection()->userInterfaceLevel() == elevated, "clearing an override restores card elevation");
  plain->dismiss(false);
  expect(level(plain) == base, "dismissal restores the previous trait level");
  const auto dark = UITraitCollection::traitCollectionWithUserInterfaceStyle(UIUserInterfaceStyle::dark);
  const auto darkCard = dark->traitsByApplyingTraits(UITraitCollection::traitCollectionWithUserInterfaceLevel(elevated));
  const auto darkHigh = darkCard->traitsByApplyingTraits(
      UITraitCollection::traitCollectionWithAccessibilityContrast(UIAccessibilityContrast::high));
  expect(UIColor::systemGroupedBackground.resolvedColorWithTraitCollection(dark) == UIColor(0, 0, 0) &&
             UIColor::systemGroupedBackground.resolvedColorWithTraitCollection(darkCard) == UIColor(28, 28, 30) &&
             UIColor::secondarySystemGroupedBackground.resolvedColorWithTraitCollection(darkCard) == UIColor(44, 44, 46) &&
             UIColor::tertiarySystemBackground.resolvedColorWithTraitCollection(darkCard) == UIColor(58, 58, 60) &&
             UIColor::tertiarySystemGroupedBackground.resolvedColorWithTraitCollection(darkHigh) == UIColor(68, 68, 70) &&
             UIColor::secondarySystemBackground.resolvedColorWithTraitCollection(
                 UITraitCollection::traitCollectionWithUserInterfaceStyle(UIUserInterfaceStyle::light)) == UIColor(242, 242, 247),
         "plain and grouped backgrounds resolve the measured style, level and contrast palette");
  auto child = new_shared<UIViewController>();
  root->addChild(child);
  root->view()->addSubview(child->view());
  child->view()->setFrame({20, 100, 250, 300});
  child->setDefinesPresentationContext(true);
  auto overlay = new_shared<UIViewController>();
  overlay->setModalPresentationStyle(UIModalPresentationStyle::overCurrentContext);
  child->present(overlay, false);
  expect(overlay->presentingViewController() == child &&
             overlay->view()->frame() == NXRect{20, 100, 250, 300} &&
             child->view()->superview().lock() == root->view(),
         "contextual presentation uses the defining descendant's window geometry");
  child->dismiss(false);
  expect(!child->presentedViewController() && !overlay->presentingViewController(),
         "dismissing from a context clears both sides");
  auto popover = new_shared<UIViewController>();
  popover->setModalPresentationStyle(UIModalPresentationStyle::popover);
  popover->setPreferredContentSize({120, 80});
  const auto popoverController = popover->popoverPresentationController();
  popoverController->setSourceView(child->view());
  popoverController->setSourceRect({100, 10, 20, 20});
  popoverController->setPermittedArrowDirections(UIPopoverArrowDirection::up);
  root->present(popover, false);
  expect(popoverController->arrowDirection() == UIPopoverArrowDirection::up &&
             popover->view()->frame() == NXRect{70, 142, 120, 80},
         "a requested popover arrow and source rect determine the panel frame");
  popover->dismiss(false);
  root->present(popover, true);
  const auto opening = Internal::boundsInView(*popover->view(), window);
  expect(std::abs(opening.midX() - 130) < .1f && std::abs(opening.midY() - 120) < .1f &&
             opening.height() < 10 && popoverController->arrowDirection() == UIPopoverArrowDirection::up,
         "a plain popover begins at its source rect with its chosen arrow direction");
  DispatchQueueTestHarness::drain();
  std::this_thread::sleep_for(std::chrono::milliseconds(360));
  DispatchQueueTestHarness::drain();
  expect(!popover->isBeingPresented() && Internal::boundsInView(*popover->view(), window) == NXRect{70, 142, 120, 80},
         "the anchored transition settles at the logical popover frame");
  popover->dismiss(false);
  root->present(popover, true);
  popover->dismiss(false);
  expect(popover->isBeingPresented(), "a dismissal waits for an active anchored popover handoff");
  DispatchQueueTestHarness::drain();
  std::this_thread::sleep_for(std::chrono::milliseconds(360));
  DispatchQueueTestHarness::drain();
  expect(!root->presentedViewController(), "queued popover dismissal clears the presentation");
  child->view()->removeFromSuperview();
  child->removeFromParent();
  auto target = new_shared<UIViewController>();
  auto sheet = target->sheetPresentationController();
  auto anonymousFirst = UISheetPresentationController::Detent::custom([](const auto&) { return 100.f; });
  auto anonymousSecond = UISheetPresentationController::Detent::custom([](const auto& context) {
    return context.containerTraitCollection ? 200.f : 0.f;
  });
  sheet->setDetents({anonymousFirst, anonymousSecond});
  expect(anonymousFirst->identifier() != anonymousSecond->identifier(),
         "anonymous custom detents receive independent identifiers");
  NXFloat requested = 404, maximum = 0;
  sheet->setDetents({UISheetPresentationController::Detent::custom(
      [&](const auto &resolution) {
        maximum = resolution.maximumDetentValue;
        return requested;
      })});
  sheet->setPrefersGrabberVisible(true);
  expect(target->sheetPresentationController() == sheet &&
             !sheet->containerView(),
         "sheet configuration is lazy and stable before presentation");
  root->present(target, false);
  window->layoutIfNeeded();
  expect(target->presentationController() == sheet &&
             sheet->presentingViewController() == root,
         "presentation attaches the configured sheet and presenter");
  expect(maximum == 778 && sheet->frameOfPresentedViewInContainerView() ==
                               NXKit::NXRect{0, 436, 402, 438},
         "custom detents exclude safe areas and append the live bottom inset");
  expect(target->view()->safeAreaInsets() == UIEdgeInsets{0, 0, 34, 0},
         "sheet content exposes the logical bottom safe area");
  expect(!root->view()->superview().expired(),
         "sheet keeps the presenter attached");
  requested = 5000;
  sheet->animateChanges([&] { sheet->invalidateDetents(); });
  expect(sheet->frameOfPresentedViewInContainerView() ==
             NXKit::NXRect{0, 62, 402, 812},
         "custom detent clamps to the safe available height");
  context->size = {600, 700};
  context->safe = {20, 0, 10, 0};
  window->setFrame({{}, context->size});
  window->layoutIfNeeded();
  expect(maximum == 670 && sheet->frameOfPresentedViewInContainerView() ==
                               NXKit::NXRect{0, 20, 600, 680},
         "live resize and safe-area changes resolve detents again");
  target->setModalInPresentation(true);
  target->dismiss(false);
  expect(!root->presentedViewController() && !sheet->containerView(),
         "programmatic dismissal remains allowed and detaches the sheet "
         "container");
  expect(target->sheetPresentationController() == sheet &&
             sheet->prefersGrabberVisible(),
         "sheet configuration survives dismissal for controller reuse");
  requested = 200;
  root->present(target, false);
  window->layoutIfNeeded();
  expect(sheet->frameOfPresentedViewInContainerView() ==
             NXKit::NXRect{0, 490, 600, 210},
         "re-presented sheet retains its resolver and uses the new container");
  target->dismiss(false);
  class CancelAnimator : public UIViewControllerAnimatedTransitioning {
  public:
    double transitionDuration(
        const std::shared_ptr<UIViewControllerContextTransitioning> &)
        const override {
      return 0;
    }
    void animateTransition(
        const std::shared_ptr<UIViewControllerContextTransitioning> &transition)
        override {
      transition->completeTransition(false);
    }
  };
  class CancelDelegate : public UIViewControllerTransitioningDelegate {
  public:
    std::shared_ptr<UISheetPresentationController> sheet;
    std::shared_ptr<UIPresentationController>
    presentationControllerForPresented(
        const std::shared_ptr<UIViewController> &,
        const std::shared_ptr<UIViewController> &,
        const std::shared_ptr<UIViewController> &) override {
      return sheet;
    }
    std::shared_ptr<UIViewControllerAnimatedTransitioning>
    animationControllerForPresented(
        const std::shared_ptr<UIViewController> &,
        const std::shared_ptr<UIViewController> &,
        const std::shared_ptr<UIViewController> &) override {
      return std::make_shared<CancelAnimator>();
    }
  };
  auto cancelled = new_shared<UIViewController>();
  cancelled->setModalPresentationStyle(UIModalPresentationStyle::custom);
  auto cancellation = std::make_shared<CancelDelegate>();
  cancellation->sheet =
      std::make_shared<UISheetPresentationController>(cancelled);
  cancellation->sheet->setDetents(
      {UISheetPresentationController::Detent::custom(
          [](const auto &) { return 200.f; })});
  cancelled->setTransitioningDelegate(cancellation);
  root->present(cancelled, false);
  expect(!root->presentedViewController() &&
             !cancellation->sheet->containerView(),
         "cancelled Core sheet presentation clears modal ownership");
  auto ordinaryParent = new_shared<UIView>(NXKit::NXRect{0, 0, 300, 300});
  ordinaryParent->addSubview(cancelled->view());
  cancelled->view()->setFrame({0, 0, 300, 300});
  ordinaryParent->layoutIfNeeded();
  expect(cancelled->view()->safeAreaInsets() == UIEdgeInsets::zero,
         "cancelled Core sheet releases its safe-area override before "
         "reparenting");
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
  class InteractiveAnimator final : public UIViewControllerAnimatedTransitioning {
  public:
    double transitionDuration(const std::shared_ptr<UIViewControllerContextTransitioning>&) const override { return .4; }
    void animateTransition(const std::shared_ptr<UIViewControllerContextTransitioning>& transition) override {
      const auto view = transition->viewForKey(UITransitionContextViewKey::to);
      view->setAlpha(0);
      UIView::animate(.4, [view] { view->setAlpha(1); },
          [transition](bool completed) { transition->completeTransition(completed); });
    }
  };
  class InteractiveDelegate final : public UIViewControllerTransitioningDelegate {
  public:
    std::shared_ptr<UIPercentDrivenInteractiveTransition> driver = std::make_shared<UIPercentDrivenInteractiveTransition>();
    std::shared_ptr<UIViewControllerAnimatedTransitioning> animationControllerForPresented(
        const std::shared_ptr<UIViewController>&, const std::shared_ptr<UIViewController>&,
        const std::shared_ptr<UIViewController>&) override {
      return std::make_shared<InteractiveAnimator>();
    }
    std::shared_ptr<UIViewControllerInteractiveTransitioning> interactionControllerForPresentation(
        const std::shared_ptr<UIViewControllerAnimatedTransitioning>&) override { return driver; }
  };
  auto interactive = new_shared<UIViewController>();
  const auto driver = std::make_shared<InteractiveDelegate>();
  interactive->setModalPresentationStyle(UIModalPresentationStyle::overFullScreen);
  interactive->setTransitioningDelegate(driver);
  int interactiveCompletions = 0;
  root->present(interactive, true, [&] { ++interactiveCompletions; });
  const auto coordinator = interactive->transitionCoordinator();
  expect(coordinator && coordinator->initiallyInteractive() && root->transitionCoordinator() == coordinator,
         "both controllers expose the same live interactive coordinator");
  driver->driver->update(.5);
  expect(coordinator && coordinator->percentComplete() == .5 &&
             interactive->view()->layer()->presentationOrSelf()->opacity() > 0 &&
             interactive->view()->layer()->presentationOrSelf()->opacity() < 1,
         "percent-driven transitions advance rendered properties without committing relationships");
  driver->driver->update(0);
  driver->driver->cancel();
  expect(!root->presentedViewController() && !root->transitionCoordinator() && interactiveCompletions == 0,
         "interactive cancellation clears relationships and skips the success callback");
  root->present(interactive, true, [&] { ++interactiveCompletions; });
  driver->driver->update(1);
  driver->driver->finish();
  expect(root->presentedViewController() == interactive && !interactive->isBeingPresented() && interactiveCompletions == 1,
         "finishing commits the interactive transition exactly once");
  interactive->dismiss(false);

  auto zoomSource = new_shared<UIView>(NXRect{24, 110, 110, 48});
  zoomSource->setBackgroundColor(UIColor::green);
  root->view()->addSubview(zoomSource);
  auto zoomed = new_shared<UIViewController>();
  zoomed->view()->setBackgroundColor(UIColor::magenta);
  zoomed->setModalPresentationStyle(UIModalPresentationStyle::fullScreen);
  zoomed->setPreferredTransition(UIViewController::Transition::zoom(
      [weak = std::weak_ptr<UIView>(zoomSource)](const auto&) { return weak.lock(); }));
  root->present(zoomed, true);
  const auto surface = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(
      static_cast<int>(window->bounds().width()), static_cast<int>(window->bounds().height())));
  expect(bool(surface), "the zoom snapshot test can render the layer tree");
  if (surface) {
    const auto canvas = surface->getCanvas();
    const auto pixel = [&] {
      SkPixmap pixmap;
      return surface->peekPixels(&pixmap) ? pixmap.getColor(44, 134) : SK_ColorTRANSPARENT;
    };
    canvas->clear(SK_ColorTRANSPARENT);
    zoomSource->layer()->skiaRender(canvas);
    expect(pixel() == SK_ColorTRANSPARENT && !zoomSource->superview().expired(),
           "the live zoom source is suppressed without removing it from its layout");
    window->layer()->skiaRender(canvas);
    expect(pixel() == SK_ColorGREEN, "the first frame shows the captured source at its original location");
    zoomSource->setBackgroundColor(UIColor::red);
    canvas->clear(SK_ColorTRANSPARENT);
    window->layer()->skiaRender(canvas);
    expect(pixel() == SK_ColorGREEN, "the moving source image remains frozen after its live content changes");
    DispatchQueueTestHarness::drain();
    std::this_thread::sleep_for(std::chrono::milliseconds(510));
    DispatchQueueTestHarness::drain();
    canvas->clear(SK_ColorTRANSPARENT);
    zoomSource->layer()->skiaRender(canvas);
    expect(pixel() == SK_ColorTRANSPARENT && !zoomed->isBeingPresented(),
           "zoom completion releases the snapshot and keeps the original hidden");
    zoomed->dismiss(false);
    canvas->clear(SK_ColorTRANSPARENT);
    zoomSource->layer()->skiaRender(canvas);
    expect(pixel() == SK_ColorRED, "dismissal restores the original at its live location");
  }
  if (!failures)
    std::cout << "Core sheet presentation tests passed\n";
  return failures ? 1 : 0;
}
