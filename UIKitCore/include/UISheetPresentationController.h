#pragma once

#include <UIPresentationController.h>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace NXKit {

struct UISheetPresentationControllerDetentResolutionContext {
  NXFloat maximumDetentValue;
  std::shared_ptr<UITraitCollection> containerTraitCollection;
};

/** Portable detent/state path. Component kits supply sheet chrome and gestures.
    Keyboard avoidance, adaptive tablet placement and scroll handoff are
   partial. */
class UISheetPresentationController : public UIPresentationController {
public:
  using ResolutionContext =
      UISheetPresentationControllerDetentResolutionContext;
  class Detent {
  public:
    using Resolver = std::function<NXFloat(const ResolutionContext &)>;
    static std::shared_ptr<Detent> medium();
    static std::shared_ptr<Detent> large();
    static std::shared_ptr<Detent> custom(Resolver resolver);
    static std::shared_ptr<Detent> custom(std::string identifier,
                                          Resolver resolver);
    const std::string &identifier() const { return _identifier; }

  private:
    friend class UISheetPresentationController;
    Detent(std::string identifier, Resolver resolver)
        : _identifier(std::move(identifier)), _resolver(std::move(resolver)) {}
    std::string _identifier;
    Resolver _resolver;
  };
  UISheetPresentationController(
      const std::shared_ptr<UIViewController> &presented,
      const std::shared_ptr<UIViewController> &presenting = nullptr);
  const std::vector<std::shared_ptr<Detent>> &detents() const {
    return _detents;
  }
  void setDetents(std::vector<std::shared_ptr<Detent>>);
  bool prefersGrabberVisible() const { return _grabberVisible; }
  void setPrefersGrabberVisible(bool);
  std::optional<std::string> selectedDetentIdentifier() const {
    return _selected;
  }
  void setSelectedDetentIdentifier(std::optional<std::string>);
  void invalidateDetents();
  void animateChanges(const std::function<void()> &changes);
  UIModalPresentationStyle presentationStyle() const override;
  NXRect frameOfPresentedViewInContainerView() const override;
  void containerViewWillLayoutSubviews() override;
  void presentationTransitionDidEnd(bool completed) override;
  void dismissalTransitionDidEnd(bool completed) override;

protected:
  NXFloat maximumDetentValue() const;
  std::vector<NXFloat> resolvedDetentValues() const;
  NXFloat selectedDetentValue() const;
  void selectDetentAtIndex(std::size_t);
  void setInteractiveDetentValue(std::optional<NXFloat>);
  bool allowsInteractiveDismissal() const;
  void layoutPresentedView();

private:
  std::vector<std::shared_ptr<Detent>> _detents;
  std::optional<std::string> _selected;
  std::optional<NXFloat> _interactive;
  bool _grabberVisible = false, _layingOutSheet = false;
  mutable bool _resolving = false;
  mutable std::vector<NXFloat> _lastResolved;
};
} // namespace NXKit
