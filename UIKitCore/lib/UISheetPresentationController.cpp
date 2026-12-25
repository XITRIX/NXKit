#include "PresentationViewAccess.hpp"
#include "PreferredZoomTransition.hpp"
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
    if (context.containerTraitCollection &&
        context.containerTraitCollection->verticalSizeClass() == UIUserInterfaceSizeClass::compact)
      return UISheetPresentationControllerDetentInactive;
    return context.maximumDetentValue * .56f;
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
bool UISheetPresentationController::fillsCompactHeight() const {
  const auto container = containerView();
  const auto traits = container ? container->traitCollection() : nullptr;
  return !_edgeAttached && traits && traits->verticalSizeClass() == UIUserInterfaceSizeClass::compact;
}

UIUserInterfaceLevel UISheetPresentationController::presentedInterfaceLevel() const {
  // The presentation context stays full-screen even for an elevated card.
  // Only a sheet adapted to fill compact height loses the card elevation.
  return fillsCompactHeight() ? UIUserInterfaceLevel::base : UIUserInterfaceLevel::elevated;
}

void UISheetPresentationController::setPrefersEdgeAttachedInCompactHeight(bool value) {
  if (_edgeAttached == value)
    return;
  const bool wasFull = fillsCompactHeight();
  _edgeAttached = value;
  if (wasFull != fillsCompactHeight())
    refreshPresentedTraits();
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
  _selected = std::move(value);
  _interactive.reset();
  invalidateDetents();
}
void UISheetPresentationController::setLargestUndimmedDetentIdentifier(std::optional<std::string> value) {
  _largestUndimmed = std::move(value);
  invalidateDetents();
}

void UISheetPresentationController::setPreferredCornerRadius(std::optional<NXFloat> value) {
  if (value && (!std::isfinite(*value) || *value < 0)) return;
  _cornerRadius = value;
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
      UIViewAnimationOptions(beginFromCurrentState | allowUserInteraction | preferredFramesPerSecond120),
      [&] {
        prepareForAnimatedDetentChanges();
        if (changes)
          changes();
        layoutPresentedView();
      });
}
void UISheetPresentationController::applyPresentedFrame(UIView& view, NXRect frame) {
  // The styled sheet owns a separate visual pose. Repeated layout must not
  // reset that pose or apply its inverse to the new logical viewport.
  Internal::PresentationViewAccess::setLogicalFrame(view, frame);
}
UIModalPresentationStyle
UISheetPresentationController::presentationStyle() const {
  const auto style = UIPresentationController::presentationStyle();
  return style == UIModalPresentationStyle::automatic || style == UIModalPresentationStyle::popover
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
    const auto value = detent->resolvedValueInContext(context);
    result.push_back(value == UISheetPresentationControllerDetentInactive ? value : std::isfinite(value)
                         ? std::clamp(value, 0.f, context.maximumDetentValue)
                         : context.maximumDetentValue);
  }
  _lastResolved = result;
  return result;
}
NXFloat UISheetPresentationController::selectedDetentValue() const {
  if (_interactive)
    return *_interactive;
  return restingDetentValue(resolvedDetentValues());
}

NXFloat UISheetPresentationController::restingDetentValue(const std::vector<NXFloat>& values) const {
  if (values.empty())
    return maximumDetentValue();
  if (_selected)
    for (std::size_t i = 0; i < _detents.size() && i < values.size(); ++i)
      if (_detents[i]->identifier() == *_selected && std::isfinite(values[i]))
        return values[i];
  const auto active = std::find_if(values.begin(), values.end(), [](NXFloat value) { return std::isfinite(value); });
  return active == values.end() ? maximumDetentValue() : *active;
}

bool UISheetPresentationController::dimsPresenter() const {
  if (!_largestUndimmed) return true;
  const auto values = resolvedDetentValues();
  for (std::size_t i = 0; i < _detents.size() && i < values.size(); ++i)
    if (_detents[i]->identifier() == *_largestUndimmed)
      return selectedDetentValue() > values[i];
  return true;
}

NXRect
UISheetPresentationController::frameOfPresentedViewInContainerView() const {
  auto container = containerView();
  if (!container)
    return {};
  const auto bounds = container->bounds();
  const auto safe = container->safeAreaInsets();
  const auto traits = container->traitCollection();
  const bool compactHeight = traits && traits->verticalSizeClass() == UIUserInterfaceSizeClass::compact;
  const bool regularWidth = traits && traits->horizontalSizeClass() == UIUserInterfaceSizeClass::regular;
  if (fillsCompactHeight()) return bounds;
  const auto usable = bounds.insetBy(UIEdgeInsets::zero - safe);
  const auto target = presentedViewController();
  const auto preferred = target ? target->preferredContentSize() : NXSize{};
  const auto bottom = container->safeAreaInsets().bottom;
  auto height = std::clamp(selectedDetentValue() + bottom, 0.f, bounds.height());
  // Keep the selected detent and its visible content height while editing.
  // Large sheets already occupy the available space above the keyboard.
  const auto keyboard = container->keyboardLayoutGuide()->layoutFrame().height();
  if (keyboard > bottom && height < maximumDetentValue() + bottom) {
    const auto responder = std::dynamic_pointer_cast<UIView>(UIResponder::currentFirstResponder());
    if (responder && responder->isDescendantOf(presentedView()))
      height = std::min(maximumDetentValue() + bottom, height + keyboard - bottom);
  }
  if (regularWidth || compactHeight) {
    const auto width = compactHeight && !_preferredEdgeWidth ? usable.width()
        : std::min(usable.width(), !prefersPageSizing() && preferred.width > 0 ? preferred.width : 540.f);
    auto x = usable.midX() - width / 2;
    if (_sourceView && _sourceView->window())
      x = Internal::boundsInView(*_sourceView, container).midX() - width / 2;
    else if (_placement == UISheetPresentationControllerPlacement::leading)
      x = usable.minX();
    else if (_placement == UISheetPresentationControllerPlacement::trailing)
      x = usable.maxX() - width;
    x = std::clamp(x, usable.minX(), usable.maxX() - width);
    if (regularWidth && !compactHeight && !prefersPageSizing()) {
      const auto sizedHeight = _detents.size() == 1 && preferred.height > 0
          ? std::min(preferred.height, usable.height()) : std::min(height, usable.height());
      return {x, usable.midY() - sizedHeight / 2, width, sizedHeight};
    }
    return {x, bounds.maxY() - height, width, height};
  }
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
  if (index >= _detents.size()) return;
  const auto previous = _selected;
  // Commit a gesture's destination while its transient height still drives layout.
  _selected = _detents[index]->identifier();
  invalidateDetents();
  if (previous != _selected)
    if (const auto observer = std::dynamic_pointer_cast<UISheetPresentationControllerDelegate>(delegate()))
      observer->sheetPresentationControllerDidChangeSelectedDetentIdentifier(*this);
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
  const auto surface = presentedView();
  if (auto target = presentedViewController(); target && surface) {
    containerViewWillLayoutSubviews();
    applyPresentedFrame(*surface, frameOfPresentedViewInContainerView());
    containerViewDidLayoutSubviews();
    target->view()->layoutIfNeeded();
  }
}
} // namespace NXKit
