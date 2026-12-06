#pragma once

#include <Geometry.h>
#include <NXAffineTransform.h>
#include <UIColor.h>
#include <CAMediaTimingFunction.h>

#include <functional>
#include <memory>
#include <utility>

namespace NXKit {

class UIPresentationController;
class UIBarButtonItem;
class UIView;
class UIViewController;

enum class UIModalPresentationStyle {
    fullScreen,
    custom,
    overFullScreen,
    automatic,
    pageSheet,
    formSheet,
    currentContext,
    overCurrentContext,
    popover,
    blurOverFullScreen,
    none,
};

enum class UIModalTransitionStyle {
    coverVertical,
    flipHorizontal,
    crossDissolve,
    partialCurl,
};

enum class UIViewAnimationCurve { easeInOut, easeIn, easeOut, linear };

struct UIZoomTransitionSourceViewProviderContext {
    std::shared_ptr<UIViewController> zoomedViewController;
    std::shared_ptr<UIViewController> sourceViewController;
};

struct UIZoomTransitionAlignmentRectContext {
    std::shared_ptr<UIView> sourceView;
    std::shared_ptr<UIViewController> zoomedViewController;
};

struct UIZoomTransitionInteractionContext {
    NXPoint location;
    NXPoint velocity;
    bool willBegin;
};

struct UIZoomTransitionOptions {
    std::function<bool(const UIZoomTransitionInteractionContext&)> interactiveDismissShouldBegin;
    std::function<NXRect(const UIZoomTransitionAlignmentRectContext&)> alignmentRectProvider;
    std::optional<UIColor> dimmingColor;
};

class UIViewControllerTransition {
public:
    using ZoomSourceViewProviderContext = UIZoomTransitionSourceViewProviderContext;
    using SourceViewProvider = std::function<std::shared_ptr<UIView>(const ZoomSourceViewProviderContext&)>;
    using SourceBarButtonItemProvider =
        std::function<std::shared_ptr<UIBarButtonItem>(const ZoomSourceViewProviderContext&)>;

    static UIViewControllerTransition zoom(SourceViewProvider provider) {
        return zoom({}, std::move(provider));
    }
    static UIViewControllerTransition zoom(UIZoomTransitionOptions options, SourceViewProvider provider);
    static UIViewControllerTransition zoom(UIZoomTransitionOptions options, SourceBarButtonItemProvider provider);
    static UIViewControllerTransition coverVertical() { return UIViewControllerTransition(UIModalTransitionStyle::coverVertical); }
    static UIViewControllerTransition flipHorizontal() { return UIViewControllerTransition(UIModalTransitionStyle::flipHorizontal); }
    static UIViewControllerTransition crossDissolve() { return UIViewControllerTransition(UIModalTransitionStyle::crossDissolve); }
    static UIViewControllerTransition partialCurl() { return UIViewControllerTransition(UIModalTransitionStyle::partialCurl); }

    [[nodiscard]] UIModalTransitionStyle fallbackStyle() const { return _style; }
    [[nodiscard]] const SourceViewProvider& sourceViewProvider() const { return _sourceViewProvider; }
    [[nodiscard]] const UIZoomTransitionOptions& zoomOptions() const { return _zoomOptions; }

private:
    explicit UIViewControllerTransition(UIModalTransitionStyle style) : _style(style) {}
    UIModalTransitionStyle _style;
    SourceViewProvider _sourceViewProvider;
    UIZoomTransitionOptions _zoomOptions;
};

enum class UITransitionContextViewControllerKey {
    from,
    to,
};

enum class UITransitionContextViewKey {
    from,
    to,
};

class UIViewControllerContextTransitioning {
public:
    virtual ~UIViewControllerContextTransitioning() = default;

    [[nodiscard]] virtual std::shared_ptr<UIView> containerView() const = 0;
    [[nodiscard]] virtual std::shared_ptr<UIViewController> viewControllerForKey(
        UITransitionContextViewControllerKey key
    ) const = 0;
    [[nodiscard]] virtual std::shared_ptr<UIView> viewForKey(
        UITransitionContextViewKey key
    ) const = 0;

    [[nodiscard]] virtual NXRect initialFrameForViewController(
        const std::shared_ptr<UIViewController>& viewController
    ) const = 0;
    [[nodiscard]] virtual NXRect finalFrameForViewController(
        const std::shared_ptr<UIViewController>& viewController
    ) const = 0;

    [[nodiscard]] virtual bool isAnimated() const = 0;
    [[nodiscard]] virtual bool isInteractive() const { return false; }
    [[nodiscard]] virtual UIModalPresentationStyle presentationStyle() const = 0;
    [[nodiscard]] virtual bool transitionWasCancelled() const = 0;
    [[nodiscard]] virtual NXAffineTransform targetTransform() const { return NXAffineTransform::identity; }

    // Custom animators must call this exactly once when their animation ends.
    virtual void completeTransition(bool didComplete) = 0;
    virtual void updateInteractiveTransition(double) {}
    virtual void finishInteractiveTransition() {}
    virtual void cancelInteractiveTransition() {}
    virtual void pauseInteractiveTransition() {}
};

class UIViewControllerTransitionCoordinator {
public:
    using Animation = std::function<void(const UIViewControllerContextTransitioning&)>;
    virtual ~UIViewControllerTransitionCoordinator() = default;
    [[nodiscard]] virtual double transitionDuration() const = 0;
    [[nodiscard]] virtual double percentComplete() const = 0;
    [[nodiscard]] virtual bool initiallyInteractive() const = 0;
    virtual bool animateAlongsideTransition(Animation animations, Animation completion = {}) = 0;
    virtual bool animateAlongsideTransitionInView(const std::shared_ptr<UIView>& view,
                                                 Animation animations, Animation completion = {}) = 0;
    virtual void notifyWhenInteractionChanges(Animation callback) = 0;
};

class UIViewControllerAnimatedTransitioning {
public:
    virtual ~UIViewControllerAnimatedTransitioning() = default;

    [[nodiscard]] virtual double transitionDuration(
        const std::shared_ptr<UIViewControllerContextTransitioning>& transitionContext
    ) const = 0;
    virtual void animateTransition(
        const std::shared_ptr<UIViewControllerContextTransitioning>& transitionContext
    ) = 0;
    virtual void animationEnded(bool transitionCompleted) {}
};

class UIViewControllerInteractiveTransitioning {
public:
    virtual ~UIViewControllerInteractiveTransitioning() = default;
    virtual void startInteractiveTransition(const std::shared_ptr<UIViewControllerContextTransitioning>& context) = 0;
    [[nodiscard]] virtual bool wantsInteractiveStart() const { return true; }
    [[nodiscard]] virtual double completionSpeed() const { return 1; }
    [[nodiscard]] virtual UIViewAnimationCurve completionCurve() const { return UIViewAnimationCurve::easeInOut; }
    [[nodiscard]] virtual std::shared_ptr<CAMediaTimingFunction> timingCurve() const { return nullptr; }
};

class UIPercentDrivenInteractiveTransition : public UIViewControllerInteractiveTransitioning {
public:
    void startInteractiveTransition(const std::shared_ptr<UIViewControllerContextTransitioning>& context) override {
        _context = context;
    }
    [[nodiscard]] bool wantsInteractiveStart() const override { return _wantsInteractiveStart; }
    void setWantsInteractiveStart(bool value) { _wantsInteractiveStart = value; }
    [[nodiscard]] double duration() const {
        const auto coordinator = std::dynamic_pointer_cast<UIViewControllerTransitionCoordinator>(_context.lock());
        return coordinator ? coordinator->transitionDuration() : 0;
    }
    [[nodiscard]] double percentComplete() const {
        const auto coordinator = std::dynamic_pointer_cast<UIViewControllerTransitionCoordinator>(_context.lock());
        return coordinator ? coordinator->percentComplete() : 0;
    }
    [[nodiscard]] double completionSpeed() const override { return _completionSpeed; }
    void setCompletionSpeed(double value);
    [[nodiscard]] UIViewAnimationCurve completionCurve() const override { return _completionCurve; }
    void setCompletionCurve(UIViewAnimationCurve curve) { _completionCurve = curve; }
    [[nodiscard]] std::shared_ptr<CAMediaTimingFunction> timingCurve() const override { return _timingCurve; }
    void setTimingCurve(std::shared_ptr<CAMediaTimingFunction> timing) { _timingCurve = std::move(timing); }
    void update(double percentComplete) {
        if (const auto context = _context.lock()) context->updateInteractiveTransition(percentComplete);
    }
    void finish() {
        if (const auto context = _context.lock()) context->finishInteractiveTransition();
    }
    void cancel() {
        if (const auto context = _context.lock()) context->cancelInteractiveTransition();
    }
    void pauseInteractiveTransition() {
        if (const auto context = _context.lock()) context->pauseInteractiveTransition();
    }

private:
    std::weak_ptr<UIViewControllerContextTransitioning> _context;
    bool _wantsInteractiveStart = true;
    double _completionSpeed = 1;
    UIViewAnimationCurve _completionCurve = UIViewAnimationCurve::easeInOut;
    std::shared_ptr<CAMediaTimingFunction> _timingCurve;
};

class UIViewControllerTransitioningDelegate {
public:
    virtual ~UIViewControllerTransitioningDelegate() = default;

    virtual std::shared_ptr<UIViewControllerAnimatedTransitioning>
    animationControllerForPresented(
        const std::shared_ptr<UIViewController>& presented,
        const std::shared_ptr<UIViewController>& presenting,
        const std::shared_ptr<UIViewController>& source
    ) {
        return nullptr;
    }

    virtual std::shared_ptr<UIViewControllerAnimatedTransitioning>
    animationControllerForDismissed(
        const std::shared_ptr<UIViewController>& dismissed
    ) {
        return nullptr;
    }

    virtual std::shared_ptr<UIViewControllerInteractiveTransitioning> interactionControllerForPresentation(
        const std::shared_ptr<UIViewControllerAnimatedTransitioning>& animator) { return nullptr; }
    virtual std::shared_ptr<UIViewControllerInteractiveTransitioning> interactionControllerForDismissal(
        const std::shared_ptr<UIViewControllerAnimatedTransitioning>& animator) { return nullptr; }

    virtual std::shared_ptr<UIPresentationController>
    presentationControllerForPresented(
        const std::shared_ptr<UIViewController>& presented,
        const std::shared_ptr<UIViewController>& presenting,
        const std::shared_ptr<UIViewController>& source
    ) {
        return nullptr;
    }
};

} // namespace NXKit
