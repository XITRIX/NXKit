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
    const std::shared_ptr<UIViewController> &presenting) {
  return defaultFactory ? defaultFactory(presented, presenting) : nullptr;
}
void UIPresentationController::setOverrideTraitCollection(
    std::shared_ptr<UITraitCollection> traits) {
  _overrideTraits = traits ? traits->copy() : nullptr;
  if (!containerView())
    return;
  if (auto target = presentedViewController())
    if (auto source = presentingViewController()) {
      auto base = source->traitCollection();
      if (!base)
        base = UITraitCollection::current();
      auto previous = target->_traitCollection;
      target->_traitCollection =
          _overrideTraits ? base->traitsByApplyingTraits(_overrideTraits)
                          : base;
      target->traitCollectionDidChange(previous);
    }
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

bool UIPresentationController::shouldRemovePresentersView() const {
  return false;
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
