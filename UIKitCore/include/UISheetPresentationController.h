#pragma once

#include <UIPresentationController.h>
#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace NXKit {

inline constexpr NXFloat UISheetPresentationControllerDetentInactive = -std::numeric_limits<NXFloat>::infinity();
enum class UISheetPresentationControllerPlacement { automatic, leading, center, trailing };

class UISheetPresentationController;
class UISheetPresentationControllerDelegate : public UIAdaptivePresentationControllerDelegate {
public:
  virtual void sheetPresentationControllerDidChangeSelectedDetentIdentifier(
      UISheetPresentationController &) {}
};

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
    NXFloat resolvedValueInContext(const ResolutionContext &context) const { return _resolver(context); }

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
  const std::optional<std::string> &largestUndimmedDetentIdentifier() const { return _largestUndimmed; }
  void setLargestUndimmedDetentIdentifier(std::optional<std::string> value);
  bool prefersScrollingExpandsWhenScrolledToEdge() const { return _scrollingExpands; }
  void setPrefersScrollingExpandsWhenScrolledToEdge(bool value) { _scrollingExpands = value; }
  std::optional<NXFloat> preferredCornerRadius() const { return _cornerRadius; }
  void setPreferredCornerRadius(std::optional<NXFloat> value);
  bool prefersPageSizing() const { return _prefersPageSizing.value_or(presentationStyle() == UIModalPresentationStyle::pageSheet); }
  void setPrefersPageSizing(bool value) { _prefersPageSizing = value; invalidateDetents(); }
  bool prefersEdgeAttachedInCompactHeight() const { return _edgeAttached; }
  void setPrefersEdgeAttachedInCompactHeight(bool value);
  bool widthFollowsPreferredContentSizeWhenEdgeAttached() const { return _preferredEdgeWidth; }
  void setWidthFollowsPreferredContentSizeWhenEdgeAttached(bool value) { _preferredEdgeWidth = value; invalidateDetents(); }
  std::shared_ptr<UIView> sourceView() const { return _sourceView; }
  void setSourceView(std::shared_ptr<UIView> view) { _sourceView = std::move(view); invalidateDetents(); }
  UISheetPresentationControllerPlacement preferredPlacement() const { return _placement; }
  void setPreferredPlacement(UISheetPresentationControllerPlacement value) { _placement = value; invalidateDetents(); }
  void invalidateDetents();
  void animateChanges(const std::function<void()> &changes);
  UIModalPresentationStyle presentationStyle() const override;
  bool shouldPresentInFullscreen() const override { return true; }
  NXRect frameOfPresentedViewInContainerView() const override;
  void containerViewWillLayoutSubviews() override;
  void presentationTransitionDidEnd(bool completed) override;
  void dismissalTransitionDidEnd(bool completed) override;

protected:
  bool fillsCompactHeight() const;
  UIUserInterfaceLevel presentedInterfaceLevel() const override;
  void applyPresentedFrame(UIView& view, NXRect frame) override;
  NXFloat maximumDetentValue() const;
  std::vector<NXFloat> resolvedDetentValues() const;
  NXFloat selectedDetentValue() const;
  NXFloat restingDetentValue(const std::vector<NXFloat>& values) const;
  void selectDetentAtIndex(std::size_t);
  bool hasInteractiveDetentValue() const { return _interactive.has_value(); }
  void setInteractiveDetentValue(std::optional<NXFloat>);
  virtual void prepareForAnimatedDetentChanges() {}
  bool allowsInteractiveDismissal() const;
  bool permitsInteractiveDismissal() const override { return allowsInteractiveDismissal(); }
  bool dimsPresenter() const;
  void layoutPresentedView();

private:
  std::vector<std::shared_ptr<Detent>> _detents;
  std::optional<std::string> _selected;
  std::optional<std::string> _largestUndimmed;
  std::optional<NXFloat> _cornerRadius;
  std::optional<bool> _prefersPageSizing;
  std::shared_ptr<UIView> _sourceView;
  UISheetPresentationControllerPlacement _placement = UISheetPresentationControllerPlacement::automatic;
  std::optional<NXFloat> _interactive;
  bool _scrollingExpands = true, _edgeAttached = false, _preferredEdgeWidth = false;
  bool _grabberVisible = false, _layingOutSheet = false;
  mutable bool _resolving = false;
  mutable std::vector<NXFloat> _lastResolved;
};
} // namespace NXKit
