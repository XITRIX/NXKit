#include "PresentationControllerFactory.hpp"
#include <UIPresentationController.h>

#include <UIView.h>
#include <UIViewController.h>

using namespace NXKit;
namespace {
Internal::PresentationControllerFactory defaultFactory;
}
void NXKit::Internal::setPresentationControllerFactory(
    PresentationControllerFactory factory) {
  defaultFactory = std::move(factory);
}
std::shared_ptr<UIPresentationController>
NXKit::Internal::makePresentationController(
    const std::shared_ptr<UIViewController> &presented,
    const std::shared_ptr<UIViewController> &presenting, UIModalPresentationStyle style) {
  return defaultFactory ? defaultFactory(presented, presenting, style) : nullptr;
}
void UIPresentationController::setOverrideTraitCollection(
    std::shared_ptr<UITraitCollection> traits) {
  _overrideTraits = traits ? traits->copy() : nullptr;
  refreshPresentedTraits();
}

void UIPresentationController::refreshPresentedTraits() {
  if (!containerView())
    return;
  if (auto target = presentedViewController())
    if (auto source = presentingViewController()) {
      auto previous = target->_traitCollection;
      target->_traitCollection = traitsForPresentedController(source->traitCollection());
      target->traitCollectionDidChange(previous);
    }
}

std::shared_ptr<UITraitCollection> UIPresentationController::traitsForPresentedController(
    const std::shared_ptr<UITraitCollection> &inherited) const {
  auto traits = inherited ? inherited : UITraitCollection::current();
  const auto level = presentedInterfaceLevel();
  if (traits->userInterfaceLevel() != level)
    traits = traits->traitsByApplyingTraits(UITraitCollection::traitCollectionWithUserInterfaceLevel(level));
  if (_overrideTraits) traits = traits->traitsByApplyingTraits(_overrideTraits);
  return traits;
}

UIPresentationController::UIPresentationController(
    const std::shared_ptr<UIViewController> &presentedViewController,
    const std::shared_ptr<UIViewController> &presentingViewController)
    : _presentedViewController(presentedViewController),
      _presentingViewController(presentingViewController) {}

std::shared_ptr<UIViewController>
UIPresentationController::presentedViewController() const {
  return _presentedViewController.lock();
}

std::shared_ptr<UIViewController>
UIPresentationController::presentingViewController() const {
  return _presentingViewController.lock();
}

std::shared_ptr<UIView> UIPresentationController::containerView() const {
  return _containerView.lock();
}

std::shared_ptr<UIView> UIPresentationController::presentedView() const {
  const auto controller = presentedViewController();
  return controller ? controller->view() : nullptr;
}

UIModalPresentationStyle UIPresentationController::presentationStyle() const {
  const auto controller = presentedViewController();
  return controller ? controller->modalPresentationStyle()
                    : UIModalPresentationStyle::fullScreen;
}

NXRect UIPresentationController::frameOfPresentedViewInContainerView() const {
  const auto container = containerView();
  return container ? container->bounds() : NXRect();
}

void UIPresentationController::applyPresentedFrame(UIView& view, NXRect frame) {
  view.setFrame(frame);
}

bool UIPresentationController::shouldRemovePresentersView() const {
  return false;
}

UIUserInterfaceLevel UIPresentationController::presentedInterfaceLevel() const {
  return shouldPresentInFullscreen() ? UIUserInterfaceLevel::base : UIUserInterfaceLevel::elevated;
}

bool UIPresentationController::shouldPresentInFullscreen() const {
  const auto style = presentationStyle();
  return style == UIModalPresentationStyle::fullScreen || style == UIModalPresentationStyle::overFullScreen ||
         style == UIModalPresentationStyle::blurOverFullScreen;
}

UIModalPresentationStyle UIPresentationController::adaptivePresentationStyle(
    const std::shared_ptr<UITraitCollection> &traits) {
  if (const auto observer = delegate(); observer && traits)
    if (const auto style = observer->adaptivePresentationStyle(*this, *traits)) return *style;
  return UIModalPresentationStyle::none;
}

UIModalPresentationStyle UIPresentationController::adaptivePresentationStyle() {
  const auto container = containerView();
  return adaptivePresentationStyle(container ? container->traitCollection() : UITraitCollection::current());
}

bool UIPresentationController::permitsInteractiveDismissal() const {
  const auto target = presentedViewController();
  return target && !target->isModalInPresentation() && !target->isBeingPresented() && !target->isBeingDismissed();
}

bool UIPresentationController::requestInteractiveDismissal(std::function<void()> completion) {
  const auto target = presentedViewController();
  if (!target || target->isBeingPresented() || target->isBeingDismissed()) return false;
  const auto observer = delegate();
  if (!permitsInteractiveDismissal() || (observer && !observer->presentationControllerShouldDismiss(*this))) {
    if (observer) observer->presentationControllerDidAttemptToDismiss(*this);
    return false;
  }
  if (observer) observer->presentationControllerWillDismiss(*this);
  const auto controller = std::weak_ptr<UIPresentationController>(target->activePresentationController());
  const auto weakObserver = std::weak_ptr<UIAdaptivePresentationControllerDelegate>(observer);
  target->dismiss(true, [controller, weakObserver, completion = std::move(completion)] {
    if (completion) completion();
    if (const auto presentation = controller.lock())
      if (const auto observer = weakObserver.lock()) observer->presentationControllerDidDismiss(*presentation);
  });
  return true;
}

std::vector<std::shared_ptr<UIFocusEnvironment>>
UIPresentationController::preferredFocusEnvironments() {
  const auto controller = presentedViewController();
  if (!controller) {
    return {};
  }
  return {std::static_pointer_cast<UIFocusEnvironment>(controller)};
}

std::shared_ptr<UIFocusEnvironment>
UIPresentationController::parentFocusEnvironment() {
  return std::dynamic_pointer_cast<UIFocusEnvironment>(containerView());
}

void UIPresentationController::setContainerView(
    const std::shared_ptr<UIView> &containerView) {
  _containerView = containerView;
}
