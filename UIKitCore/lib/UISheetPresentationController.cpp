#include "PresentationViewAccess.hpp"
#include <UINavigationControllerInterface.h>
#include <UISheetPresentationController.h>
#include <UIView.h>
#include <UIViewController.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <stdexcept>

namespace NXKit {
std::shared_ptr<UISheetPresentationController::Detent>
UISheetPresentationController::Detent::medium() {
  return custom("medium", [](const ResolutionContext &context) {
    return context.maximumDetentValue / 2;
  });
}
std::shared_ptr<UISheetPresentationController::Detent>
UISheetPresentationController::Detent::large() {
  return custom("large", [](const ResolutionContext &context) {
    return context.maximumDetentValue;
  });
}
std::shared_ptr<UISheetPresentationController::Detent>
UISheetPresentationController::Detent::custom(Resolver resolver) {
  static std::uint64_t nextIdentifier = 0;
  return custom("custom-" + std::to_string(++nextIdentifier), std::move(resolver));
}
std::shared_ptr<UISheetPresentationController::Detent>
UISheetPresentationController::Detent::custom(std::string identifier,
                                              Resolver resolver) {
  if (identifier.empty() || !resolver)
    throw std::invalid_argument("A detent requires an identifier and resolver");
  return std::shared_ptr<Detent>(
      new Detent(std::move(identifier), std::move(resolver)));
}
UISheetPresentationController::UISheetPresentationController(
    const std::shared_ptr<UIViewController> &presented,
    const std::shared_ptr<UIViewController> &presenting)
    : UIPresentationController(presented, presenting),
      _detents{Detent::large()} {}
void UISheetPresentationController::setDetents(
    std::vector<std::shared_ptr<Detent>> values) {
  if (values.empty())
    throw std::invalid_argument("A sheet requires at least one detent");
  std::set<std::string> identifiers;
  for (const auto &value : values)
    if (!value || !identifiers.insert(value->identifier()).second)
      throw std::invalid_argument(
          "Detents require unique non-null identifiers");
  _detents = std::move(values);
  if (_selected && !identifiers.contains(*_selected))
    _selected.reset();
  _interactive.reset();
  invalidateDetents();
}
void UISheetPresentationController::setPrefersGrabberVisible(bool value) {
  if (_grabberVisible == value)
    return;
  _grabberVisible = value;
  invalidateDetents();
}
void UISheetPresentationController::setSelectedDetentIdentifier(
    std::optional<std::string> value) {
  if (value &&
      std::none_of(_detents.begin(), _detents.end(), [&](const auto &detent) {
        return detent->identifier() == *value;
      }))
    throw std::invalid_argument("Unknown sheet detent identifier");
  _selected = std::move(value);
  _interactive.reset();
  invalidateDetents();
}
void UISheetPresentationController::invalidateDetents() {
  if (auto container = containerView())
    container->setNeedsLayout();
  if (auto target = presentedViewController(); target && target->viewIsLoaded())
    target->view()->setNeedsLayout();
}
void UISheetPresentationController::animateChanges(
    const std::function<void()> &changes) {
  UIView::animate(
      .35, 0,
      UIViewAnimationOptions(beginFromCurrentState | allowUserInteraction),
      [&] {
        if (changes)
          changes();
        layoutPresentedView();
      });
}
UIModalPresentationStyle
UISheetPresentationController::presentationStyle() const {
  const auto style = UIPresentationController::presentationStyle();
  return style == UIModalPresentationStyle::automatic
             ? UIModalPresentationStyle::formSheet
             : style;
}
NXFloat UISheetPresentationController::maximumDetentValue() const {
  auto container = containerView();
  if (!container)
    return 0;
  const auto safe = container->safeAreaInsets();
  return std::max(0.f, container->bounds().height() - safe.top - safe.bottom);
}
std::vector<NXFloat>
UISheetPresentationController::resolvedDetentValues() const {
  if (_resolving)
    return _lastResolved.empty()
               ? std::vector<NXFloat>(_detents.size(), maximumDetentValue())
               : _lastResolved;
  _resolving = true;
  struct Restore {
    bool &flag;
    ~Restore() { flag = false; }
  } restore{_resolving};
  auto container = containerView();
  const ResolutionContext context{maximumDetentValue(),
                                  container ? container->traitCollection()
                                            : UITraitCollection::current()};
  const auto detents = _detents;
  std::vector<NXFloat> result;
  for (const auto &detent : detents) {
    const auto value = detent->_resolver(context);
    result.push_back(std::isfinite(value)
                         ? std::clamp(value, 0.f, context.maximumDetentValue)
                         : context.maximumDetentValue);
  }
  _lastResolved = result;
  return result;
}
NXFloat UISheetPresentationController::selectedDetentValue() const {
  if (_interactive)
    return *_interactive;
  const auto values = resolvedDetentValues();
  if (values.empty())
    return maximumDetentValue();
  if (_selected)
    for (std::size_t i = 0; i < _detents.size() && i < values.size(); ++i)
      if (_detents[i]->identifier() == *_selected)
        return values[i];
  return values.front();
}
NXRect
UISheetPresentationController::frameOfPresentedViewInContainerView() const {
  auto container = containerView();
  if (!container)
    return {};
  const auto bounds = container->bounds();
  const auto height =
      std::clamp(selectedDetentValue() + container->safeAreaInsets().bottom,
                 0.f, bounds.height());
  return {bounds.minX(), bounds.maxY() - height, bounds.width(), height};
}
void UISheetPresentationController::containerViewWillLayoutSubviews() {
  auto container = containerView();
  auto target = presentedViewController();
  if (!container || !target)
    return;
  const auto frame = frameOfPresentedViewInContainerView();
  const auto bounds = container->bounds();
  const auto safe = container->safeAreaInsets();
  Internal::PresentationViewAccess::setSafeAreaOverride(
      *target->view(),
      UIEdgeInsets{std::max(0.f, safe.top - (frame.minY() - bounds.minY())),
                   std::max(0.f, safe.left - (frame.minX() - bounds.minX())),
                   std::max(0.f, safe.bottom - (bounds.maxY() - frame.maxY())),
                   std::max(0.f, safe.right - (bounds.maxX() - frame.maxX()))});
}
void UISheetPresentationController::presentationTransitionDidEnd(
    bool completed) {
  if (!completed)
    dismissalTransitionDidEnd(true);
}
void UISheetPresentationController::dismissalTransitionDidEnd(bool completed) {
  if (completed) {
    _interactive.reset();
    if (auto target = presentedViewController();
        target && target->viewIsLoaded())
      Internal::PresentationViewAccess::setSafeAreaOverride(*target->view(),
                                                            std::nullopt);
  }
}
void UISheetPresentationController::selectDetentAtIndex(std::size_t index) {
  if (index < _detents.size())
    setSelectedDetentIdentifier(_detents[index]->identifier());
}
void UISheetPresentationController::setInteractiveDetentValue(
    std::optional<NXFloat> value) {
  _interactive = value ? std::optional<NXFloat>(
                             std::clamp(*value, 0.f, maximumDetentValue()))
                       : std::nullopt;
  invalidateDetents();
}
bool UISheetPresentationController::allowsInteractiveDismissal() const {
  auto target = presentedViewController();
  if (!target || target->isModalInPresentation())
    return false;
  if (auto navigation =
          std::dynamic_pointer_cast<UINavigationControllerInterface>(target))
    if (auto top = navigation->topViewController();
        top && top->isModalInPresentation())
      return false;
  return !target->isBeingPresented() && !target->isBeingDismissed();
}
void UISheetPresentationController::layoutPresentedView() {
  if (_layingOutSheet || !containerView())
    return;
  _layingOutSheet = true;
  struct Restore {
    bool &flag;
    ~Restore() { flag = false; }
  } restore{_layingOutSheet};
  if (auto target = presentedViewController()) {
    containerViewWillLayoutSubviews();
    target->view()->setFrame(frameOfPresentedViewInContainerView());
    target->view()->layoutIfNeeded();
    containerViewDidLayoutSubviews();
  }
}
} // namespace NXKit
