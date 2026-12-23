#pragma once
#include <Timer.h>
#include <set>

#include "UIView.h"
#include <UIFocusSystem.h>

namespace NXKit {

namespace Internal { class PresentationViewAccess; }

enum class UIWindowInputType {
    touch,
    focus
};

class UIViewController;
class UIHoverGestureRecognizer;
class UIHoverEvent;
class UIWindow: public UIView {
public:
    UIWindow();
    ~UIWindow() override;

    bool isHierarchyRoot() override { return true; }

    std::shared_ptr<UIWindow> window() override;
    std::shared_ptr<UIFocusSystem> focusSystem() { return _focusSystem; }

    void setRootViewController(std::shared_ptr<UIViewController> controller);
    std::shared_ptr<UIViewController> rootViewController() { return _rootViewController; }

    /// Space reserved for floating overlays beyond the window's safe area.
    [[nodiscard]] UIEdgeInsets overlayInsets();

    void makeKeyAndVisible();
    // Portable host event. Returns true if the top-edge scroll action started.
    bool handleStatusBarTap();
    void sendEvent(const std::shared_ptr<UIEvent>& event);

    void layoutSubviews() override;
    void updateFocus();

    void pressesBegan(std::set<std::shared_ptr<UIPress>> pressees, std::shared_ptr<UIPressesEvent> event) override;
    void pressesChanged(std::set<std::shared_ptr<UIPress>> pressees, std::shared_ptr<UIPressesEvent> event) override;
    void pressesEnded(std::set<std::shared_ptr<UIPress>> pressees, std::shared_ptr<UIPressesEvent> event) override;
    void pressesCancelled(std::set<std::shared_ptr<UIPress>> pressees, std::shared_ptr<UIPressesEvent> event) override;

    void traitCollectionDidChange(std::shared_ptr<UITraitCollection> previousTraitCollection) override;

    UIWindowInputType currentUserInputType() { return _inputType; }
private:
    friend bool applicationRunLoop();
    friend void renderApplicationFrame();
    friend class SizeClassTestHarness;
    friend class SkiaCtx_switch;
    void updateTraitsFromPlatform();
    bool _overlayInsetsNeedUpdate = true;
    UIEdgeInsets _lastOverlayInsets;

    std::shared_ptr<UIViewController> _rootViewController;
    std::vector<std::shared_ptr<UIViewController>> _presentedViewControllers;

    friend class UIViewController;
    friend class UIFocusSystem;
    friend class UIPress;
    friend class Internal::PresentationViewAccess;
    std::weak_ptr<UIView> _transientFocusRoot;
    std::shared_ptr<UIView> focusRootView();
    void addPresentedViewController(const std::shared_ptr<UIViewController>& controller);
    void removePresentedViewController(const std::shared_ptr<UIViewController>& controller);

    void sendTouchEvent(std::shared_ptr<UIEvent> event);
    void sendHoverEvent(const std::shared_ptr<UIHoverEvent>& event);
    std::vector<std::weak_ptr<UIHoverGestureRecognizer>> _hoverRecognizers;
    struct ResponderTouchDelivery;
    std::vector<std::shared_ptr<ResponderTouchDelivery>> _responderTouchDeliveries;
    unsigned _touchDispatchDepth = 0;
    bool _flushingResponderTouches = false;
    bool _responderTouchFlushRequested = false;
    void queueResponderTouch(const std::shared_ptr<UITouch>& touch,
                             const std::shared_ptr<UIEvent>& event,
                             const std::shared_ptr<UIView>& target);
    void flushResponderTouches();
    bool transferResponderTouch(const std::shared_ptr<UITouch>& touch, const std::shared_ptr<UIView>& receiver);
    void beginPansBehindPresentation(const UIView& presentation, const std::shared_ptr<UITouch>& touch,
                                     const std::shared_ptr<UIEvent>& event);
    bool hasRecognizedPan(const std::shared_ptr<UITouch>& touch) const;
    void invalidateResponderTouchesForView(const UIView* view);
    bool hasDeliveredResponderTouch(const std::shared_ptr<UITouch>& touch) const;
    friend class UIGestureRecognizer;
    friend class UIView;
    friend class UIScrollView;
    void sendPressEvent(const std::shared_ptr<UIPressesEvent>& event);

    std::shared_ptr<UIFocusSystem> _focusSystem;
    UIWindowInputType _inputType = UIWindowInputType::focus;
    // SDL finger events have no native tap count. This portable fallback is
    // independent of component styling; see docs/controls/README.md.
    std::weak_ptr<UIView> _lastTapView;
    Timer _lastTapTime;
    NXPoint _lastTapPoint;
    unsigned int _lastTapCount = 0;
    bool _tapContactIsolated = true;
    std::set<unsigned long> _activeTouchIds;
};

}
