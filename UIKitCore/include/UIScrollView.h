//
//  UIScrollView.hpp
//  SDLTest
//
//  Created by Даниил Виноградов on 12.03.2023.
//

#pragma once

#include <UIView.h>
#include <CADisplayLink.h>
#include <UIPanGestureRecognizer.h>
#include <UIScrollEdgeEffect.h>
#include <UIScrollViewExtensions/DecelerationTimingParameters.h>
#include <UIScrollViewExtensions/TimerAnimation.h>
#include <UIScrollViewExtensions/UIScrollViewDecelerationRate.h>
#include <cstdint>
#include <array>
#include <functional>
#include <optional>
#include <tools/DragSmoother.hpp>

namespace NXKit {
namespace Internal { struct ScrollMotion; class ScrollViewContainerAccess; }

class UIScrollView;
class UIScrollViewDelegate {
public:
    virtual bool scrollViewShouldScrollToTop(std::shared_ptr<UIScrollView>) { return true; }
    virtual void scrollViewDidScrollToTop(std::shared_ptr<UIScrollView>) {}
    virtual void scrollViewWillBeginDragging(std::shared_ptr<UIScrollView> scrollView) {}
    virtual void scrollViewDidScroll(std::shared_ptr<UIScrollView> scrollView) {}
    // Velocity is in points per millisecond, matching UIKit. The mutable
    // destination is in content coordinates; applications may adjust either axis.
    virtual void scrollViewWillEndDragging(std::shared_ptr<UIScrollView> scrollView, NXPoint velocity, NXPoint* targetContentOffset) {}
    virtual void scrollViewDidEndDragging(std::shared_ptr<UIScrollView> scrollView, bool willDecelerate) {}
};

enum class UIScrollViewKeyboardDismissMode {
    none, onDrag, interactive, onDragWithAccessory, interactiveWithAccessory
};

enum class UIScrollViewContentInsetAdjustmentBehavior {
    automatic=0,
    scrollableAxes=1,
    never=2,
    always=3
};

enum class UIScrollViewIndicatorStyle {
    // C++ cannot use UIKit's `default` case name because it is a keyword.
    defaultStyle,
    black,
    white
};

// A portable extension controlling how controller/keyboard focus tracks
// scrollable content. UIKit does not expose an equivalent three-mode API.
enum class UIScrollViewFocusTrackingMode {
    // Visit fully visible items first, then scroll at a constant rate and move
    // focus whenever the next item becomes fully visible.
    natural,
    // Update focus normally and keep the focused item as close to the viewport
    // center as the scroll limits allow.
    centered,
    // Update focus normally and scroll only when needed to make the focused
    // item fully visible.
    focused
};

class UIScrollViewFocusTestHarness;
class UIScrollViewIndicatorTestHarness;

class UIScrollView: public UIView {
public:
    static std::shared_ptr<UIView> init() { return new_shared<UIScrollView>(); }

    std::weak_ptr<UIScrollViewDelegate> delegate;

    UIScrollView(NXRect frame = NXRect());
    ~UIScrollView() override;

    [[nodiscard]] std::shared_ptr<UIScrollEdgeEffect> topEdgeEffect() const { return _edgeEffects[0]; }
    [[nodiscard]] std::shared_ptr<UIScrollEdgeEffect> leftEdgeEffect() const { return _edgeEffects[1]; }
    [[nodiscard]] std::shared_ptr<UIScrollEdgeEffect> bottomEdgeEffect() const { return _edgeEffects[2]; }
    [[nodiscard]] std::shared_ptr<UIScrollEdgeEffect> rightEdgeEffect() const { return _edgeEffects[3]; }

    void addSubview(const std::shared_ptr<UIView> &view) override;
    bool applyXMLAttribute(const std::string& name, const std::string& value) override;
    void layoutSubviews() override;

    bool canBecomeFocused() override;
    bool shouldUpdateFocusIn(UIFocusUpdateContext context) override;
    void didUpdateFocusIn(
        UIFocusUpdateContext context,
        UIFocusAnimationCoordinator* coordinator
    ) override;

    void safeAreaInsetsDidChange() override;

    NXPoint contentOffset() { return bounds().origin; }
    virtual void setContentOffset(NXPoint offset, bool animated);

    [[nodiscard]] bool isScrollEnabled() const { return _isScrollEnabled; }
    void setScrollEnabled(bool scrollEnabled);
    [[nodiscard]] UIScrollViewKeyboardDismissMode keyboardDismissMode() const { return _keyboardDismissMode; }
    void setKeyboardDismissMode(UIScrollViewKeyboardDismissMode mode) { _keyboardDismissMode = mode; }
    [[nodiscard]] bool scrollsToTop() const { return _scrollsToTop; }
    void setScrollsToTop(bool enabled) { _scrollsToTop = enabled; }
    [[nodiscard]] bool delaysContentTouches() const { return _delaysContentTouches; }
    void setDelaysContentTouches(bool delaysContentTouches);
    [[nodiscard]] bool canCancelContentTouches() const { return _canCancelContentTouches; }
    void setCanCancelContentTouches(bool canCancelContentTouches);
    virtual bool touchesShouldBegin(std::set<std::shared_ptr<UITouch>> touches,
                                   std::shared_ptr<UIEvent> event, std::shared_ptr<UIView> contentView);
    virtual bool touchesShouldCancelInContentView(std::shared_ptr<UIView> contentView);

    UIEdgeInsets contentInset() { return _contentInset; }
    void setContentInset(UIEdgeInsets contentInset);

    bool bounces() const { return bouncesHorizontally() && bouncesVertically(); }
    void setBounces(bool value);
    bool bouncesHorizontally() const { return _bouncesHorizontally; }
    void setBouncesHorizontally(bool value);
    bool bouncesVertically() const { return _bouncesVertically; }
    void setBouncesVertically(bool value);

    bool alwaysBounceHorizontal() const { return _alwaysBounceHorizontal; }
    void setAlwaysBounceHorizontal(bool value);
    bool alwaysBounceVertical() const { return _alwaysBounceVertical.value_or(_defaultAlwaysBounceVertical); }
    void setAlwaysBounceVertical(bool value);

    // NXKit's original switches combine edge bounce and short-content dragging.
    bool bounceHorizontally() const { return bouncesHorizontally() && alwaysBounceHorizontal(); }
    void setBounceHorizontally(bool bounceHorizontally);
    bool bounceVertically() const { return bouncesVertically() && alwaysBounceVertical(); }
    void setBounceVertically(bool bounceVertically);

    UIScrollViewDecelerationRate decelerationRate() const { return _decelerationRate; }
    void setDecelerationRate(UIScrollViewDecelerationRate decelerationRate) { _decelerationRate = decelerationRate; }
    [[nodiscard]] bool isDecelerating() const { return _isDecelerating; }
    [[nodiscard]] bool isDragging() const { return _isDragging; }
    [[nodiscard]] bool isTracking() const { return _isTracking; }
    [[nodiscard]] std::shared_ptr<UIPanGestureRecognizer> panGestureRecognizer() const { return _panGestureRecognizer; }

    // Portable extension: frame-based visual following for coarse touch input.
    // Defaults on for Switch, off elsewhere. Pan translation/velocity stay raw.
    [[nodiscard]] bool isDragSmoothingEnabled() const { return _dragSmoothingEnabled; }
    void setDragSmoothingEnabled(bool enabled);

    [[nodiscard]] bool showsVerticalScrollIndicator() const {
        return _showsVerticalScrollIndicator;
    }
    void setShowsVerticalScrollIndicator(bool showsVerticalScrollIndicator);

    [[nodiscard]] bool showsHorizontalScrollIndicator() const {
        return _showsHorizontalScrollIndicator;
    }
    void setShowsHorizontalScrollIndicator(bool showsHorizontalScrollIndicator);

    [[nodiscard]] bool automaticallyAdjustsScrollIndicatorInsets() const {
        return _automaticallyAdjustsScrollIndicatorInsets;
    }
    void setAutomaticallyAdjustsScrollIndicatorInsets(bool adjusts);

    [[nodiscard]] UIScrollViewIndicatorStyle indicatorStyle() const {
        return _indicatorStyle;
    }
    void setIndicatorStyle(UIScrollViewIndicatorStyle indicatorStyle);

    [[nodiscard]] UIEdgeInsets verticalScrollIndicatorInsets() const {
        return _verticalScrollIndicatorInsets;
    }
    void setVerticalScrollIndicatorInsets(UIEdgeInsets insets);

    [[nodiscard]] UIEdgeInsets horizontalScrollIndicatorInsets() const {
        return _horizontalScrollIndicatorInsets;
    }
    void setHorizontalScrollIndicatorInsets(UIEdgeInsets insets);

    [[deprecated(
        "Use verticalScrollIndicatorInsets() and "
        "horizontalScrollIndicatorInsets() instead"
    )]]
    [[nodiscard]] UIEdgeInsets scrollIndicatorInsets() const {
        return _verticalScrollIndicatorInsets;
    }
    void setScrollIndicatorInsets(UIEdgeInsets insets);

    void flashScrollIndicators();
    void withScrollIndicatorsShownForContentOffsetChanges(
        const std::function<void()>& changes
    );

    UIScrollViewContentInsetAdjustmentBehavior contentInsetAdjustmentBehavior() { return _contentInsetAdjustmentBehavior; }
    void setContentInsetAdjustmentBehavior(UIScrollViewContentInsetAdjustmentBehavior contentInsetAdjustmentBehavior);

    NXSize contentSize() const;
    void setContentSize(NXSize contentSize);

    UIEdgeInsets adjustedContentInset();

    [[nodiscard]] UIScrollViewFocusTrackingMode focusTrackingMode() const {
        return _focusTrackingMode;
    }
    void setFocusTrackingMode(UIScrollViewFocusTrackingMode mode);

protected:
    void setDefaultAlwaysBounceVertical(bool value);
    virtual bool contentOverflowsHorizontally(NXFloat visibleWidth) const;

private:
    friend class Internal::ScrollViewContainerAccess;
    struct ContainerObserver {
        std::weak_ptr<void> owner;
        std::function<void()> changed;
        std::function<void(NXPoint,NXPoint&,NXPoint&)> willEndDragging;
        std::function<void(NXRect&)> motionBounds;
    };
    std::vector<ContainerObserver> _containerObservers;
    struct PresentationPan {
        std::weak_ptr<void> owner;
        std::function<NXFloat(NXFloat proposed, NXFloat top)> consumeVerticalOffset;
        std::function<void(UIGestureRecognizerState state, NXFloat velocity)> end;
        bool hasConsumedTravel = false;
    };
    PresentationPan _presentationPan;
    bool _presentationConsumedLastSample = false;
    unsigned _coordinatedInsetChanges=0;
    void notifyContainers();
    void synchronizeContainerInsets();
    std::shared_ptr<UIPanGestureRecognizer> _panGestureRecognizer;
    std::shared_ptr<UIGestureRecognizer> _contentTouchDelayRecognizer;
    bool _delaysContentTouches = true;
    bool _canCancelContentTouches = true;
#ifdef __SWITCH__
    bool _dragSmoothingEnabled = true;
#else
    bool _dragSmoothingEnabled = false;
#endif
    DragSmoother _dragSmoother;
    std::unique_ptr<CADisplayLink> _dragDisplayLink;
    Timer _dragFrameTime;
    std::uint64_t _dragGeneration = 0;
    void followDragOffset(NXPoint offset, NXPoint velocity);
    void advanceDragSmoothing(double seconds);
    void stopDragSmoothing(bool keepIndicatorsVisible = false);
    bool _isDecelerating = false;
    bool _isDragging = false, _isTracking = false;
    bool _caughtDeceleration = false;
    bool _consumePanActivationMovement = false;
    bool _rebaseElasticPanTranslation = false;
    NXPoint weightedAverageVelocity;
    NXPoint _previousPanVelocity;
    NXPoint _initialContentOffset;
    UIScrollViewDecelerationRate _decelerationRate = UIScrollViewDecelerationRate::normal;

    bool _bouncesHorizontally = true;
    bool _bouncesVertically = true;
    bool _alwaysBounceHorizontal = false;
    std::optional<bool> _alwaysBounceVertical;
    bool _defaultAlwaysBounceVertical = false;
    bool _isScrollEnabled = true;
    UIScrollViewKeyboardDismissMode _keyboardDismissMode = UIScrollViewKeyboardDismissMode::none;
    bool _scrollsToTop = true;
    friend class UIWindow;
    bool beginScrollToTop();
    std::array<std::shared_ptr<UIScrollEdgeEffect>,4> _edgeEffects;

    bool shouldBounceHorizontally(NXFloat scrollableWidth) const;
    bool shouldBounceVertically(NXFloat scrollableHeight) const;

    UIScrollViewContentInsetAdjustmentBehavior _contentInsetAdjustmentBehavior = UIScrollViewContentInsetAdjustmentBehavior::automatic;

    std::shared_ptr<TimerAnimation> _timerAnimation;
    std::unique_ptr<Internal::ScrollMotion> _scrollMotion;
    std::uint64_t _scrollAnimationGeneration=0;
    NXRect _lastScrollLimits;
    NXSize _lastScrollViewport, _lastScrollContentSize;
    bool _hasScrollGeometry=false;
    UIEdgeInsets _lastSafeAreaInsets;
    UIEdgeInsets _contentInset;
    NXSize _contentSize;
    bool _hasExplicitContentSize = false;

    bool _showsVerticalScrollIndicator = true;
    bool _showsHorizontalScrollIndicator = true;
    bool _automaticallyAdjustsScrollIndicatorInsets = true;
    UIScrollViewIndicatorStyle _indicatorStyle =
        UIScrollViewIndicatorStyle::defaultStyle;
    UIEdgeInsets _verticalScrollIndicatorInsets;
    UIEdgeInsets _horizontalScrollIndicatorInsets;
    std::shared_ptr<CALayer> _verticalScrollIndicatorLayer;
    std::shared_ptr<CALayer> _horizontalScrollIndicatorLayer;
    bool _scrollIndicatorsShown = false;
    std::uint64_t _scrollIndicatorVisibilityGeneration = 0;

    UIScrollViewFocusTrackingMode _focusTrackingMode =
        UIScrollViewFocusTrackingMode::natural;
    std::unique_ptr<CADisplayLink> _naturalFocusDisplayLink;
    Timer _lastNaturalFocusScrollTimestamp;
    UIFocusHeading _naturalFocusHeading = UIFocusHeading::none;
    std::weak_ptr<UIView> _naturalPendingFocusView;
    std::optional<NXPoint> _naturalFocusOrigin;
    bool _naturalFocusScrollRequested = false;
    bool _naturalFocusScrollActive = false;
    std::shared_ptr<TimerAnimation> _focusScrollAnimation;
    void animateFocusScroll(NXPoint target);

    UIEdgeInsets effectiveContentInsets(std::optional<UIEdgeInsets> safeArea = {});

    std::shared_ptr<UIFocusItem> searchForFocus() override;
    std::shared_ptr<UIView> findFocusableDescendant(
        bool visibleOnly, const std::function<bool(const std::shared_ptr<UIView>&)>& filter = {});
    std::shared_ptr<UIView> nextFocusableDescendant(
        const std::shared_ptr<UIView>& current,
        UIFocusHeading heading
    );
    NXRect focusRectInContent(const std::shared_ptr<UIView>& view);
    NXRect focusViewport(NXPoint offset);
    bool isFullyVisibleForFocus(const std::shared_ptr<UIView>& view);
    NXPoint focusTrackingTargetOffset(
        const std::shared_ptr<UIView>& view,
        UIScrollViewFocusTrackingMode mode
    );
    bool containsFocusView(const std::shared_ptr<UIView>& view);
    bool canScrollForFocusHeading(UIFocusHeading heading);
    bool isFocusHeadingPressed(UIFocusHeading heading);
    void startNaturalFocusScrollIfNeeded(UIFocusHeading heading);
    void stopNaturalFocusScroll();
    void naturalFocusScrollTick();
    void advanceNaturalFocusScroll(double elapsedSeconds);
    void handOffNaturalFocusIfPossible(bool findNewlyVisible = false);
    void onPan();
    void onPanGestureStateChanged();

    NXPoint visibleContentOffset() const;
    NXPoint getBoundsCheckedContentOffset(NXPoint newContentOffset);

    NXRect contentOffsetBounds();

    void layoutScrollIndicatorsIfNeeded();
    void applyScrollIndicatorStyle();
    void showScrollIndicators();
    void showScrollIndicators(bool horizontal, bool vertical);
    void hideScrollIndicators();
    void scheduleScrollIndicatorHide(double delay);

    void startDeceleratingIfNecessary();
    void cancelDeceleratingIfNeccessary();
    void cancelDecelerationAnimations();

    void bounceWithVelocity(NXPoint velocity);
    void startScrollMotion(NXPoint velocity, bool predictInitialFrame = false, std::optional<NXPoint> destination = std::nullopt, NXPoint settlingRate = {});
    void applyContentOffset(NXPoint offset,bool animated=false);
    void applyMotionOffset(NXPoint offset);
    friend class UICollectionView;
    void layoutScrollGeometry(std::optional<NXPoint> anchor = {});
    void reconcileScrollGeometry(std::optional<NXPoint> anchor = {});
    NXPoint uncompressedOffset(NXPoint offset);

    friend class UIScrollViewFocusTestHarness;
    friend class UIScrollViewIndicatorTestHarness;
    friend class UIScrollViewPhysicsTestHarness;
};

}
