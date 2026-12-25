#pragma once

#include <UIFocus.h>
#include <UITraitCollection.h>
#include <UIViewControllerTransitioning.h>

#include <memory>

namespace NXKit {

class UIView;
class UIViewController;
class UIPresentationController;

class UIAdaptivePresentationControllerDelegate {
public:
  virtual ~UIAdaptivePresentationControllerDelegate() = default;
  virtual std::optional<UIModalPresentationStyle> adaptivePresentationStyle(
      UIPresentationController &, const UITraitCollection &) { return std::nullopt; }
  virtual void prepareAdaptivePresentationController(UIPresentationController &, UIPresentationController &) {}
  virtual void willPresentWithAdaptiveStyle(
      UIPresentationController &, UIModalPresentationStyle,
      const std::shared_ptr<UIViewControllerTransitionCoordinator> &) {}
  virtual bool presentationControllerShouldDismiss(UIPresentationController &) { return true; }
  virtual void presentationControllerWillDismiss(UIPresentationController &) {}
  virtual void presentationControllerDidDismiss(UIPresentationController &) {}
  virtual void presentationControllerDidAttemptToDismiss(UIPresentationController &) {}
};

class UIPresentationController : public UIFocusEnvironment {
public:
  UIPresentationController(
      const std::shared_ptr<UIViewController> &presentedViewController,
      const std::shared_ptr<UIViewController> &presentingViewController);
  virtual ~UIPresentationController() = default;

  [[nodiscard]] std::shared_ptr<UIViewController>
  presentedViewController() const;
  [[nodiscard]] std::shared_ptr<UIViewController>
  presentingViewController() const;
  [[nodiscard]] std::shared_ptr<UIView> containerView() const;
  [[nodiscard]] virtual std::shared_ptr<UIView> presentedView() const;

  [[nodiscard]] virtual UIModalPresentationStyle presentationStyle() const;
  [[nodiscard]] virtual UIModalPresentationStyle adaptivePresentationStyle(
      const std::shared_ptr<UITraitCollection> &traits);
  [[nodiscard]] UIModalPresentationStyle adaptivePresentationStyle();
  [[nodiscard]] virtual bool shouldPresentInFullscreen() const;
  [[nodiscard]] virtual NXRect frameOfPresentedViewInContainerView() const;
  [[nodiscard]] virtual bool shouldRemovePresentersView() const;
  void setDelegate(const std::shared_ptr<UIAdaptivePresentationControllerDelegate> &delegate) { _delegate = delegate; }
  [[nodiscard]] std::shared_ptr<UIAdaptivePresentationControllerDelegate> delegate() const { return _delegate.lock(); }
  std::shared_ptr<UITraitCollection> overrideTraitCollection() const {
    return _overrideTraits;
  }
  void setOverrideTraitCollection(std::shared_ptr<UITraitCollection>);

  std::vector<std::shared_ptr<UIFocusEnvironment>>
  preferredFocusEnvironments() override;
  std::shared_ptr<UIFocusEnvironment> parentFocusEnvironment() override;

  virtual void presentationTransitionWillBegin() {}
  virtual void presentationTransitionDidEnd(bool completed) {}
  virtual void dismissalTransitionWillBegin() {}
  virtual void dismissalTransitionDidEnd(bool completed) {}
  virtual void containerViewWillLayoutSubviews() {}
  virtual void containerViewDidLayoutSubviews() {}

protected:
  virtual UIUserInterfaceLevel presentedInterfaceLevel() const;
  void refreshPresentedTraits();
  virtual void applyPresentedFrame(UIView& view, NXRect frame);
  [[nodiscard]] virtual bool permitsInteractiveDismissal() const;
  bool requestInteractiveDismissal(std::function<void()> completion = {});

private:
  friend class UIViewController;
  friend class UIWindow;

  void setContainerView(const std::shared_ptr<UIView> &containerView);
  std::shared_ptr<UITraitCollection> traitsForPresentedController(
      const std::shared_ptr<UITraitCollection> &inherited) const;
  void setPresentingViewController(
      const std::shared_ptr<UIViewController> &controller) {
    _presentingViewController = controller;
  }

  std::weak_ptr<UIViewController> _presentedViewController;
  std::weak_ptr<UIViewController> _presentingViewController;
  std::weak_ptr<UIView> _containerView;
  std::shared_ptr<UITraitCollection> _overrideTraits;
  std::weak_ptr<UIAdaptivePresentationControllerDelegate> _delegate;
};

} // namespace NXKit
