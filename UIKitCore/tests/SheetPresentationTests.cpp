#include <DispatchQueue.h>
#include <SkiaCtx.h>
#include <UIKitCore.h>
#include <UIWindow.h>
#include <iostream>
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
  root->present(plain, false);
  expect(plain->view()->bounds().size == context->size &&
             root->view()->superview().expired(),
         "Core automatic presentation retains the full-window fallback without "
         "a kit");
  plain->dismiss(false);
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
  if (!failures)
    std::cout << "Core sheet presentation tests passed\n";
  return failures ? 1 : 0;
}
