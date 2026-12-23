#pragma once

#include <UIView.h>
#include <UITabBarItem.h>
#include <UINavigationItem.h>
#include <UINavigationControllerInterface.h>
#include <UITabBarControllerInterface.h>
#include <UIViewControllerTransitioning.h>
#include <NSDirectionalRectEdge.h>

#include <array>
#include <deque>
#include <utility>

namespace NXKit {

class UIPresentationController;
class UIPopoverPresentationController;
class UISheetPresentationController;
class UIScrollView;
namespace Internal {
class PresentationSourceVisibility;
class ViewControllerContainerAccess;
class ViewControllerContentScrollAccess;
}

class UIViewController: public UIResponder, public UITraitEnvironment, public UIFocusEnvironment, public enable_shared_from_this<UIViewController> {
public:
    UIViewController();

    std::map<std::string, std::shared_ptr<UIView>> idStorage;

    bool allowsActionDispatch() const override;

    void setView(std::shared_ptr<UIView> view);
    std::shared_ptr<UIView> view();
    bool viewIsLoaded();
    void loadViewIfNeeded();

    std::shared_ptr<UIResponder> next() override;

    // Most of these methods are designed to be overriden in `UIViewController` subclasses
    virtual void loadView();
    virtual void viewDidLoad() {}
    virtual void viewWillAppear(bool animated);
    virtual void viewDidAppear(bool animated);
    virtual void viewWillDisappear(bool animated);
    virtual void viewDidDisappear(bool animated);

    virtual void viewSafeAreaInsetsDidChange() {}
    virtual void viewLayoutMarginsDidChange() {}
    virtual void viewWillLayoutSubviews() {}
    virtual void viewDidLayoutSubviews() {}

    std::vector<std::shared_ptr<UIViewController>> children() { return _children; }
    std::weak_ptr<UIViewController> parent() { return _parent; }

    /** Nearest enclosing container implementing the capability. These accessors
        follow actual containment, exclude self, and do not retain ancestors. */
    [[nodiscard]] std::shared_ptr<UINavigationControllerInterface> navigationController() const;
    [[nodiscard]] std::shared_ptr<UITabBarControllerInterface> tabBarController() const;

    /** Selects the scroll view observed by containing bars for one or more edges.
        A null value restores automatic discovery. This reference is non-owning. */
    void setContentScrollView(const std::shared_ptr<UIScrollView>& scrollView,
                              NSDirectionalRectEdge edge = NSDirectionalRectEdge::all);
    /** Returns the explicit selection for a single edge, or null for automatic
        discovery. Override and return nullptr directly to disable observation
        for an edge; return the base result to preserve its automatic fallback. */
    [[nodiscard]] virtual std::shared_ptr<UIScrollView> contentScrollViewForEdge(
        NSDirectionalRectEdge edge);


    std::string title() { return _title; }
    virtual void setTitle(std::string title);
    [[nodiscard]] std::shared_ptr<UINavigationItem> navigationItem();
    [[nodiscard]] std::shared_ptr<UITabBarItem> tabBarItem();
    void setTabBarItem(const std::shared_ptr<UITabBarItem>& item);

    void addChild(const std::shared_ptr<UIViewController>& child);
    void setOverrideTraitCollection(std::shared_ptr<UITraitCollection>,const std::shared_ptr<UIViewController>& child);
    std::shared_ptr<UITraitCollection> overrideTraitCollectionForChild(const std::shared_ptr<UIViewController>& child)const;
    virtual void willMoveToParent(const std::shared_ptr<UIViewController>& parent);
    virtual void didMoveToParent(std::shared_ptr<UIViewController> parent);
    void removeFromParent();

    UIEdgeInsets additionalSafeAreaInsets() { return _additionalSafeAreaInsets; }
    void setAdditionalSafeAreaInsets(UIEdgeInsets additionalSafeAreaInsets);

    /// Depth of chrome to avoid measured inward from this controller's view bounds.
    /// The base implementation reports the view's top and bottom safe area.
    [[nodiscard]] virtual UIEdgeInsets avoidanceInsets();
    /// Signed overlay adjustments in logical points. Override to reserve space
    /// for custom chrome independently of content layout. Contributions from
    /// visible controllers add together. The default is zero.
    [[nodiscard]] virtual UIEdgeInsets overlayInsetsAdjustment() { return {}; }
    /// Requests an overlay update after a change to an avoidance hook.
    void setAvoidanceInsetsNeedsUpdate();


    UIEdgeInsets systemMinimumLayoutMargins() { return _systemMinimumLayoutMargins; }

    bool viewRespectsSystemMinimumLayoutMargins() const { return _viewRespectsSystemMinimumLayoutMargins; }
    void setViewRespectsSystemMinimumLayoutMargins(bool viewRespectsSystemMinimumLayoutMargins);

    void present(const std::shared_ptr<UIViewController>& otherViewController, bool animated, const std::function<void()>& completion = [](){});
    void dismiss(bool animated, const std::function<void()>& completion = [](){});
    void presentModalViewController(const std::shared_ptr<UIViewController>& controller, bool animated) {
        present(controller, animated);
    }
    void dismissModalViewControllerAnimated(bool animated) { dismiss(animated); }

    [[nodiscard]] std::shared_ptr<UIViewController> presentedViewController();
    [[nodiscard]] std::shared_ptr<UIViewController> presentingViewController();

    [[nodiscard]] UIModalPresentationStyle modalPresentationStyle() const {
        return _modalPresentationStyle;
    }
    void setModalPresentationStyle(UIModalPresentationStyle presentationStyle) {
        _modalPresentationStyle = presentationStyle;
    }
    virtual bool isModalInPresentation() const {return _modalInPresentation;}
    void setModalInPresentation(bool value) {_modalInPresentation=value;}
    [[nodiscard]] bool definesPresentationContext() const { return _definesPresentationContext; }
    void setDefinesPresentationContext(bool value) { _definesPresentationContext = value; }
    [[nodiscard]] bool providesPresentationContextTransitionStyle() const { return _providesContextTransitionStyle; }
    void setProvidesPresentationContextTransitionStyle(bool value) { _providesContextTransitionStyle = value; }
    [[nodiscard]] bool modalPresentationCapturesStatusBarAppearance() const { return _capturesStatusBarAppearance; }
    void setModalPresentationCapturesStatusBarAppearance(bool value) { _capturesStatusBarAppearance = value; }
    [[nodiscard]] NXSize preferredContentSize() const { return _preferredContentSize; }
    void setPreferredContentSize(NXSize size);

    using Transition = UIViewControllerTransition;
    [[nodiscard]] const std::optional<Transition>& preferredTransition() const { return _preferredTransition; }
    void setPreferredTransition(std::optional<Transition> transition) { _preferredTransition = std::move(transition); }

    [[nodiscard]] UIModalTransitionStyle modalTransitionStyle() const {
        return _modalTransitionStyle;
    }
    void setModalTransitionStyle(UIModalTransitionStyle transitionStyle) {
        _modalTransitionStyle = transitionStyle;
    }

    [[nodiscard]] std::shared_ptr<UIViewControllerTransitioningDelegate>
    transitioningDelegate() const {
        return _transitioningDelegate.lock();
    }
    void setTransitioningDelegate(
        const std::shared_ptr<UIViewControllerTransitioningDelegate>& transitioningDelegate
    ) {
        _transitioningDelegate = transitioningDelegate;
    }

    [[nodiscard]] std::shared_ptr<UIPresentationController> presentationController();
    [[nodiscard]] std::shared_ptr<UIPresentationController> activePresentationController();
    [[nodiscard]] std::shared_ptr<UIViewController> modalViewController() { return presentedViewController(); }
    [[nodiscard]] std::shared_ptr<UISheetPresentationController> sheetPresentationController();
    [[nodiscard]] std::shared_ptr<UIPopoverPresentationController> popoverPresentationController();
    [[nodiscard]] bool isBeingPresented();
    [[nodiscard]] bool isBeingDismissed();
    [[nodiscard]] std::shared_ptr<UIViewControllerTransitionCoordinator> transitionCoordinator();
    [[nodiscard]] virtual bool performsActionsWhilePresentingModally() const { return true; }

    virtual void show(
        const std::shared_ptr<UIViewController>& viewController,
        const std::shared_ptr<UIResponder>& sender = nullptr
    );
    virtual void showDetailViewController(
        const std::shared_ptr<UIViewController>& viewController,
        const std::shared_ptr<UIResponder>& sender = nullptr
    );


    void traitCollectionDidChange(std::shared_ptr<UITraitCollection> previousTraitCollection) override;

    [[nodiscard]] bool restoresFocusAfterTransition() const { return _restoresFocusAfterTransition; }
    void setRestoresFocusAfterTransition(bool value) { _restoresFocusAfterTransition = value; }
    std::vector<std::shared_ptr<UIFocusEnvironment>> preferredFocusEnvironments() override;
    void didUpdateFocusIn(UIFocusUpdateContext, UIFocusAnimationCoordinator*) override;
    // Focus
    std::shared_ptr<UIFocusEnvironment> parentFocusEnvironment() override;

protected:
    std::shared_ptr<UIResponder> responderSharedOwner() override {return shared_from_this();}
private:
    friend class UIPresentationController;
    friend class UIWindow;
    struct ChildTraitOverride{std::weak_ptr<UIViewController> child;std::shared_ptr<UITraitCollection> traits;};
    std::vector<ChildTraitOverride> _childTraitOverrides;
    std::shared_ptr<UITraitCollection> traitsForChild(const std::shared_ptr<UIViewController>&)const;
    friend class UIView;
    friend class Internal::ViewControllerContainerAccess;
    friend class Internal::ViewControllerContentScrollAccess;
    friend class Internal::PresentationViewAccess;
    std::array<std::weak_ptr<UIScrollView>, 4> _contentScrollViews;
    std::array<std::uint64_t, 4> _contentScrollViewGetterGeneration {};
    struct TabBarItemObserver { std::weak_ptr<void> owner; std::function<void()> changed; };
    std::vector<TabBarItemObserver> _tabBarItemObservers;
    std::vector<TabBarItemObserver> _contentScrollObservers;
    std::shared_ptr<UITabBarItem> _tabBarItem;
    std::shared_ptr<UINavigationItem> _navigationItem;
    bool _ownsDefaultTabBarItem = false;
    UIEdgeInsets _containerSafeAreaInsets;
    void invalidateContainerSafeAreaInsets();

    enum class PendingModalOperationKind {
        present,
        dismiss,
    };

    struct PendingModalOperation {
        PendingModalOperationKind kind;
        std::weak_ptr<UIViewController> source;
        std::shared_ptr<UIViewController> presentedViewController;
        bool animated;
        std::function<void()> completion;
    };

    std::shared_ptr<UIView> _view;
    std::weak_ptr<UIViewController> _parent;
    std::vector<std::shared_ptr<UIViewController>> _children;
    UIEdgeInsets _additionalSafeAreaInsets;
    UIEdgeInsets _systemMinimumLayoutMargins = UIEdgeInsets(0, 16, 0, 16);
    bool _viewRespectsSystemMinimumLayoutMargins = true;
    std::string _title = "";

    bool _restoresFocusAfterTransition = true;
    std::weak_ptr<UIFocusItem> _lastFocusedItem, _focusBeforePresentation;
    std::shared_ptr<UIViewController> _presentedViewController;
    std::weak_ptr<UIViewController> _presentingViewController;
    std::weak_ptr<UIViewController> _presentationSourceViewController;
    std::weak_ptr<UIViewControllerTransitioningDelegate> _transitioningDelegate;
    std::shared_ptr<UIPresentationController> _presentationController;
    std::shared_ptr<UITraitCollection> _traitsBeforePresentation;
    std::shared_ptr<UISheetPresentationController> _configuredSheetPresentationController;
    std::shared_ptr<UIPopoverPresentationController> _configuredPopoverPresentationController;
    std::shared_ptr<UITraitCollection> _popoverAdaptationTraits;
    std::shared_ptr<UIViewControllerContextTransitioning> _activeTransitionContext;
    std::shared_ptr<UIGestureRecognizer> _zoomDismissGesture;
    std::shared_ptr<Internal::PresentationSourceVisibility> _modalSourceVisibility;
    UIModalPresentationStyle _modalPresentationStyle = UIModalPresentationStyle::automatic;
    bool _modalInPresentation = false;
    bool _definesPresentationContext = false;
    bool _providesContextTransitionStyle = false;
    bool _capturesStatusBarAppearance = false;
    NXSize _preferredContentSize;
    std::optional<Transition> _preferredTransition;
    UIModalTransitionStyle _modalTransitionStyle = UIModalTransitionStyle::coverVertical;
    bool _isBeingPresented = false;
    bool _isBeingDismissed = false;
    bool _isPerformingModalTransition = false;
    bool _activePresentationCanBeInterrupted = false;
    bool _isReversingModalPresentation = false;
    bool _isModalTransitionInFlight = false;
    bool _isDrainingModalOperations = false;
    std::deque<PendingModalOperation> _pendingModalOperations;

    std::shared_ptr<UIViewController> rootVC();
    std::shared_ptr<UIViewController> modalTransitionCoordinator();
    void updatePopoverAdaptation(const std::shared_ptr<UIView>& container);
    void restoreTraitsAfterPresentation();
    void enqueueModalOperation(PendingModalOperation operation);
    void completeModalTransition();
    void drainPendingModalOperations();
};

}
