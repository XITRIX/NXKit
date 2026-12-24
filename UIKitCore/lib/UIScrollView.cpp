//
// Created by Даниил Виноградов on 24.01.2025.
//
//
//  UIScrollView.cpp
//  SDLTest
//
//  Created by Даниил Виноградов on 12.03.2023.
//

#include <UIScrollView.h>
#include <UITextInput.h>
#include "FocusGeometry.hpp"
#include "ScrollDynamics.hpp"
#include <CATransaction.h>
#include <DispatchQueue.h>
#include <UIWindow.h>
#include <UIControl.h>
#include <UITouch.h>
#include <tools/IBTools.h>
#include <UIScrollViewExtensions/SpringTimingParameters.h>
#include <UIScrollViewExtensions/RubberBand.h>
#include "ScrollViewContainerAccess.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <stdexcept>
#include <unordered_set>

namespace NXKit {

namespace {

constexpr NXFloat kFocusVisibilityTolerance = 0.5f;
constexpr NXFloat kNaturalFocusScrollSpeed = 1000.0f;
constexpr NXFloat kScrollIndicatorThickness = 3.0f;
constexpr NXFloat kScrollIndicatorEdgePadding = 2.0f;
constexpr NXFloat kScrollIndicatorMinimumLength = 36.0f;
constexpr NXFloat kScrollIndicatorZPosition = 1000000.0f;
constexpr double kScrollIndicatorFlashDuration = 0.5;
constexpr double kScrollIndicatorFadeDuration = 0.25;

std::pair<bool, bool> scrollableTouchAxes(UIScrollView& scroll) {
    if (!scroll.isScrollEnabled() || !scroll.panGestureRecognizer()->isEnabled()) return {false, false};
    const auto limits = Internal::ScrollViewContainerAccess::motionBounds(scroll);
    return {(scroll.bouncesHorizontally() && scroll.alwaysBounceHorizontal()) ||
                limits.width() > 0,
            (scroll.bouncesVertically() && scroll.alwaysBounceVertical()) ||
                limits.height() > 0};
}

// UIKit uses a separate delayed-began recognizer rather than making its pan
// recognizer delay content. This gate never recognizes or prevents another
// gesture; failure releases responder delivery after the finite ambiguity
// interval, or immediately when an independent gesture wins or the tap ends.
class ScrollContentTouchDelayRecognizer final : public UIGestureRecognizer {
public:
    explicit ScrollContentTouchDelayRecognizer(std::weak_ptr<UIScrollView> owner) : _owner(std::move(owner)) {
        setCancelsTouchesInView(false);
        setDelaysTouchesBegan(true);
        setDelaysTouchesEnded(false);
    }
    bool canPrevent(const std::shared_ptr<UIGestureRecognizer>&) const override { return false; }
    void touchesBegan(std::vector<std::shared_ptr<UITouch>> touches, std::shared_ptr<UIEvent>) override {
        const auto owner = _owner.lock();
        const auto target = touches.empty() ? nullptr : touches.front()->view().lock();
        if (!owner || !owner->isScrollEnabled() || !owner->delaysContentTouches()
            || !target || target == owner || !target->isDescendantOf(owner)) {
            setState(UIGestureRecognizerState::failed);
            return;
        }
        const auto [horizontal, vertical] = scrollableTouchAxes(*owner);
        // A delay is useful only when an ancestor pan could actually compete.
        // Bounds, content, insets, bounce and recognizer availability are live.
        if ((!horizontal && !vertical) || owner->panGestureRecognizer()->numberOfTouches()==0) {
            // The pan is dispatched first; a delegate-rejected contact cannot
            // compete either, even when the scroll view has movable content.
            setState(UIGestureRecognizerState::failed);return;
        }
        if (_scheduled) return;
        _scheduled = true;
        const auto generation = ++_generation;
        const auto weak = weak_from_base<ScrollContentTouchDelayRecognizer>();
        DispatchQueue::main()->asyncAfter(0.150, [weak, generation] {
            if (const auto recognizer = weak.lock(); recognizer && recognizer->_generation == generation
                && recognizer->isEnabled() && recognizer->state() == UIGestureRecognizerState::possible)
                recognizer->setState(UIGestureRecognizerState::failed);
        });
    }
    void touchesEnded(std::vector<std::shared_ptr<UITouch>>, std::shared_ptr<UIEvent>) override {
        setState(UIGestureRecognizerState::failed);
    }
    void touchesCancelled(std::vector<std::shared_ptr<UITouch>>, std::shared_ptr<UIEvent>) override {
        setState(UIGestureRecognizerState::failed);
    }
protected:
    void reset() override { ++_generation; _scheduled = false; }
private:
    std::weak_ptr<UIScrollView> _owner;
    std::uint64_t _generation = 0;
    bool _scheduled = false;
};

struct ScrollIndicatorAxisGeometry {
    NXFloat origin = 0;
    NXFloat length = 0;
    bool visible = false;
};

bool finiteInsets(const UIEdgeInsets& insets) {
    return std::isfinite(insets.top)
        && std::isfinite(insets.left)
        && std::isfinite(insets.bottom)
        && std::isfinite(insets.right);
}

ScrollIndicatorAxisGeometry scrollIndicatorAxisGeometry(
    NXFloat trackOrigin,
    NXFloat trackLength,
    NXFloat viewportLength,
    NXFloat scrollRange,
    NXFloat relativeContentOffset
) {
    if (trackLength <= 0 || viewportLength <= 0 || scrollRange <= 0) {
        return {};
    }

    const auto totalScrollableLength = viewportLength + scrollRange;
    const auto proportionalLength =
        trackLength * viewportLength / totalScrollableLength;
    const auto normalLength = std::min(
        trackLength,
        std::max(
            std::min(kScrollIndicatorMinimumLength, trackLength),
            proportionalLength
        )
    );

    const auto leadingOverscroll = std::max<NXFloat>(
        0,
        -relativeContentOffset
    );
    const auto trailingOverscroll = std::max<NXFloat>(
        0,
        relativeContentOffset - scrollRange
    );
    const auto overscroll = leadingOverscroll + trailingOverscroll;
    const auto minimumCompressedLength = std::min(
        kScrollIndicatorThickness,
        normalLength
    );
    const auto indicatorLength = std::max(
        minimumCompressedLength,
        normalLength - overscroll
    );

    NXFloat indicatorOrigin;
    if (leadingOverscroll > 0) {
        indicatorOrigin = trackOrigin;
    } else if (trailingOverscroll > 0) {
        indicatorOrigin = trackOrigin + trackLength - indicatorLength;
    } else {
        const auto progress = std::clamp(
            relativeContentOffset / scrollRange,
            NXFloat(0),
            NXFloat(1)
        );
        indicatorOrigin = trackOrigin
            + (trackLength - normalLength) * progress;
    }

    return {indicatorOrigin, indicatorLength, true};
}

UIColor scrollIndicatorColor(UIScrollViewIndicatorStyle style) {
    switch (style) {
        case UIScrollViewIndicatorStyle::defaultStyle:
            return UIColor::label.withAlphaComponent(0.5f);
        case UIScrollViewIndicatorStyle::black:
            return UIColor::black.withAlphaComponent(0.5f);
        case UIScrollViewIndicatorStyle::white:
            return UIColor::white.withAlphaComponent(0.6f);
    }
    return UIColor::label.withAlphaComponent(0.5f);
}

bool isDirectionalFocusHeading(UIFocusHeading heading) {
    return heading == UIFocusHeading::up
        || heading == UIFocusHeading::down
        || heading == UIFocusHeading::left
        || heading == UIFocusHeading::right;
}

} // namespace

UIScrollView::UIScrollView(const NXRect frame): UIView(frame) {
    const auto invalidate=[weak=weak_from_base<UIScrollView>()]{if(const auto scroll=weak.lock())scroll->layer()->setNeedsDisplay();};
    for(auto& edge:_edgeEffects)edge=std::shared_ptr<UIScrollEdgeEffect>(new UIScrollEdgeEffect(invalidate));
    _panGestureRecognizer = new_shared<UIPanGestureRecognizer>();
    // The scroll detector has its own content gate; its pan does not delay
    // responder endings (native UIScrollViewPanGestureRecognizer defaults).
    _panGestureRecognizer->setDelaysTouchesEnded(false);
    _panGestureRecognizer->_shouldBegin = [weak = weak_from_base<UIScrollView>()](NXPoint travel) {
        const auto self = weak.lock();
        if (!self || !self->isScrollEnabled()) return false;
        const auto [horizontal, vertical] = scrollableTouchAxes(*self);
        if (!(std::abs(travel.x) > std::abs(travel.y) ? horizontal : vertical)) return false;
        const auto containingWindow = self->window();
        for (const auto& touch : self->_panGestureRecognizer->_touches) {
            const auto contentView = touch->view().lock();
            // A presentation can admit the pan while keeping responder delivery.
            if (!containingWindow || !contentView || contentView.get() == self.get()
                || !contentView->isDescendantOf(self)
                || !containingWindow->hasDeliveredResponderTouch(touch)) continue;
            // Receiving responder touches does not imply a UIControl accepted
            // tracking (for example a slider hit outside its thumb). There is
            // no active control interaction for the pan to cancel in that case.
            if (const auto control = std::dynamic_pointer_cast<UIControl>(contentView);
                control && !control->hasTrackingContact()) continue;
            if (!self->_canCancelContentTouches || !self->touchesShouldCancelInContentView(contentView)) return false;
            // The override may disable scrolling or remove/reparent content.
            if (!self->isScrollEnabled() || self->window() != containingWindow
                || !contentView->isDescendantOf(self)) return false;
        }
        return true;
    };
    _panGestureRecognizer->onStateChanged = [this](auto){ onPanGestureStateChanged(); };
    addGestureRecognizer(_panGestureRecognizer);
    _contentTouchDelayRecognizer = new_shared<ScrollContentTouchDelayRecognizer>(weak_from_base<UIScrollView>());
    addGestureRecognizer(_contentTouchDelayRecognizer);
    setClipsToBounds(true);

    _horizontalScrollIndicatorLayer = new_shared<CALayer>();
    _verticalScrollIndicatorLayer = new_shared<CALayer>();
    for (const auto& indicatorLayer : {
        _horizontalScrollIndicatorLayer,
        _verticalScrollIndicatorLayer
    }) {
        indicatorLayer->setZPosition(kScrollIndicatorZPosition);
        indicatorLayer->setMasksToBounds(true);
        indicatorLayer->setOpacity(0);
        indicatorLayer->setHidden(true);
        layer()->addSublayer(indicatorLayer);
    }
    applyScrollIndicatorStyle();
}

UIScrollView::~UIScrollView() {
    if (_naturalFocusDisplayLink) {
        _naturalFocusDisplayLink->invalidate();
    }
}

bool UIScrollView::canBecomeFocused() {
    const auto travel = contentOffsetBounds();
    return _isScrollEnabled && (travel.width() > 0 || travel.height() > 0)
        && !isHidden()
        && alpha() > 0
        && isUserInteractionEnabled();
}

std::shared_ptr<UIFocusItem> UIScrollView::searchForFocus() {
    const auto descendant = findFocusableDescendant(
        _focusTrackingMode == UIScrollViewFocusTrackingMode::natural
    );
    if (descendant) {
        return descendant;
    }
    return canBecomeFocused()
        ? shared_from_base<UIFocusItem>()
        : nullptr;
}

std::shared_ptr<UIView> UIScrollView::findFocusableDescendant(
    bool visibleOnly,
    const std::function<bool(const std::shared_ptr<UIView>&)>& filter
) {
    const auto scrollView = shared_from_base<UIScrollView>();
    std::unordered_set<const UIFocusEnvironment*> visited;
    std::function<std::shared_ptr<UIView>(
        const std::shared_ptr<UIFocusEnvironment>&
    )> visit;
    visit = [this, &scrollView, visibleOnly, &filter, &visited, &visit](
        const std::shared_ptr<UIFocusEnvironment>& environment
    ) -> std::shared_ptr<UIView> {
        if (!environment || !visited.insert(environment.get()).second) {
            return nullptr;
        }

        const auto view = std::dynamic_pointer_cast<UIView>(environment);
        if (view && view.get() != this) {
            if (!view->isDescendantOf(scrollView) || !Internal::isFocusVisible(*view)) {
                return nullptr;
            }
            if (view->canBecomeFocused() && Internal::hasFocusArea(view->bounds())
                && (!visibleOnly || isFullyVisibleForFocus(view))
                && Internal::hasFocusArea(Internal::clippedFocusRect(*view, scrollView))
                && (!filter || filter(view))) {
                return view;
            }
        }

        for (const auto& preferred : environment->preferredFocusEnvironments()) {
            if (const auto result = visit(preferred)) {
                return result;
            }
        }
        if (!view) {
            return nullptr;
        }
        for (const auto& child : view->subviews()) {
            if (const auto result = visit(child)) {
                return result;
            }
        }
        return nullptr;
    };

    for (const auto& preferred : preferredFocusEnvironments()) {
        if (const auto result = visit(preferred)) {
            return result;
        }
    }
    for (const auto& child : subviews()) {
        if (const auto result = visit(child)) {
            return result;
        }
    }
    return nullptr;
}

std::shared_ptr<UIView> UIScrollView::nextFocusableDescendant(
    const std::shared_ptr<UIView>& current,
    UIFocusHeading heading
) {
    if (!current || !containsFocusView(current) || current.get() == this) {
        return nullptr;
    }

    return std::dynamic_pointer_cast<UIView>(getNextFocusItem(current, heading));
}

NXRect UIScrollView::focusRectInContent(
    const std::shared_ptr<UIView>& view
) {
    if (!view || view.get() == this || !containsFocusView(view)) {
        return NXRect();
    }
    return {
        view->convertToView(
            view->bounds().origin,
            shared_from_base<UIScrollView>()
        ),
        view->bounds().size
    };
}

NXRect UIScrollView::focusViewport(NXPoint offset) {
    auto insets = effectiveContentInsets();
    const auto safeArea = safeAreaInsets();
    insets.top = std::max(insets.top, safeArea.top);
    insets.left = std::max(insets.left, safeArea.left);
    insets.bottom = std::max(insets.bottom, safeArea.bottom);
    insets.right = std::max(insets.right, safeArea.right);
    return {
        offset.x + insets.left,
        offset.y + insets.top,
        std::max<NXFloat>(
            0,
            bounds().width() - insets.left - insets.right
        ),
        std::max<NXFloat>(
            0,
            bounds().height() - insets.top - insets.bottom
        )
    };
}

bool UIScrollView::isFullyVisibleForFocus(
    const std::shared_ptr<UIView>& view
) {
    const auto item = focusRectInContent(view);
    const auto viewport = focusViewport(contentOffset());
    return item.width() <= viewport.width() + kFocusVisibilityTolerance
        && item.height() <= viewport.height() + kFocusVisibilityTolerance
        && item.minX() >= viewport.minX() - kFocusVisibilityTolerance
        && item.maxX() <= viewport.maxX() + kFocusVisibilityTolerance
        && item.minY() >= viewport.minY() - kFocusVisibilityTolerance
        && item.maxY() <= viewport.maxY() + kFocusVisibilityTolerance;
}

NXPoint UIScrollView::focusTrackingTargetOffset(
    const std::shared_ptr<UIView>& view,
    UIScrollViewFocusTrackingMode mode
) {
    auto target = contentOffset();
    if (!view || view.get() == this || !containsFocusView(view)) {
        return getBoundsCheckedContentOffset(target);
    }

    const auto item = focusRectInContent(view);
    const auto viewport = focusViewport(target);
    if (mode == UIScrollViewFocusTrackingMode::centered) {
        target.x += item.midX() - viewport.midX();
        target.y += item.midY() - viewport.midY();
    } else if (mode == UIScrollViewFocusTrackingMode::focused) {
        if (item.minX() < viewport.minX()) {
            target.x += item.minX() - viewport.minX();
        } else if (item.maxX() > viewport.maxX()) {
            target.x += item.maxX() - viewport.maxX();
        }
        if (item.minY() < viewport.minY()) {
            target.y += item.minY() - viewport.minY();
        } else if (item.maxY() > viewport.maxY()) {
            target.y += item.maxY() - viewport.maxY();
        }
    }
    return getBoundsCheckedContentOffset(target);
}

bool UIScrollView::containsFocusView(const std::shared_ptr<UIView>& view) {
    if (!view) {
        return false;
    }
    return view.get() == this
        || view->isDescendantOf(shared_from_base<UIScrollView>());
}

bool UIScrollView::canScrollForFocusHeading(UIFocusHeading heading) {
    if (!_isScrollEnabled) {
        return false;
    }
    const auto limits = contentOffsetBounds();
    const auto offset = contentOffset();
    switch (heading) {
        case UIFocusHeading::up:
            return offset.y > limits.minY() + kFocusVisibilityTolerance;
        case UIFocusHeading::down:
            return offset.y < limits.maxY() - kFocusVisibilityTolerance;
        case UIFocusHeading::left:
            return offset.x > limits.minX() + kFocusVisibilityTolerance;
        case UIFocusHeading::right:
            return offset.x < limits.maxX() - kFocusVisibilityTolerance;
        default:
            return false;
    }
}

bool UIScrollView::shouldUpdateFocusIn(UIFocusUpdateContext context) {
    const auto previous = std::dynamic_pointer_cast<UIView>(
        context.previouslyFocusedItem().lock()
    );
    const auto next = std::dynamic_pointer_cast<UIView>(
        context.nextFocusedItem().lock()
    );
    const auto heading = context.focusHeading();
    if (!isDirectionalFocusHeading(heading) || !containsFocusView(previous)) {
        return true;
    }

    const bool scrollViewIsFocused = previous.get() == this;
    if (!scrollViewIsFocused
        && _focusTrackingMode != UIScrollViewFocusTrackingMode::natural) {
        return true;
    }

    if (next && next != previous && containsFocusView(next)
        && next.get() != this) {
        if (isFullyVisibleForFocus(next)) {
            _naturalPendingFocusView.reset();
            _naturalFocusScrollRequested = false;
            return true;
        }
        _naturalPendingFocusView = next;
    } else {
        _naturalPendingFocusView.reset();
    }

    if (!canScrollForFocusHeading(heading)) {
        _naturalFocusScrollRequested = false;
        return true;
    }

    _naturalFocusScrollRequested = true;
    if (isFocusHeadingPressed(heading)) {
        startNaturalFocusScrollIfNeeded(heading);
    }
    return false;
}

void UIScrollView::didUpdateFocusIn(
    UIFocusUpdateContext context,
    UIFocusAnimationCoordinator* coordinator
) {
    UIView::didUpdateFocusIn(context, coordinator);

    const auto previous = std::dynamic_pointer_cast<UIView>(
        context.previouslyFocusedItem().lock()
    );
    const auto next = std::dynamic_pointer_cast<UIView>(
        context.nextFocusedItem().lock()
    );
    if (containsFocusView(previous) && !containsFocusView(next)) {
        stopNaturalFocusScroll();
        if (_focusScrollAnimation) cancelDecelerationAnimations();
        return;
    }
    const bool directional = isDirectionalFocusHeading(context.focusHeading());
    if (!next || (next == previous && directional) || next.get() == this || !containsFocusView(next)
        || _focusTrackingMode == UIScrollViewFocusTrackingMode::natural) {
        return;
    }

    const auto target = focusTrackingTargetOffset(next, _focusTrackingMode);
    const auto weakSelf = weak_from_base<UIScrollView>();
    const auto updateOffset = [weakSelf, target, directional]() {
        if (const auto self = weakSelf.lock()) {
            if (directional) self->animateFocusScroll(target);
            else if (target != self->contentOffset() || self->_focusScrollAnimation)
                self->setContentOffset(target, false);
        }
    };
    if (coordinator) {
        coordinator->addCoordinatedAnimations(updateOffset);
    } else {
        updateOffset();
    }
}

void UIScrollView::animateFocusScroll(NXPoint target) {
    if (!_isScrollEnabled || _isTracking || _isDragging) return;
    const auto start = contentOffset();
    if (_focusScrollAnimation || target != start) cancelDecelerationAnimations();
    if (target == start) return;

    // Sample the scroll offset itself so layout, virtualization and scroll
    // delegates all see the same viewport throughout the move.
    constexpr double duration = .24;
    const auto generation = _scrollAnimationGeneration;
    const auto weak = weak_from_base<UIScrollView>();
    _focusScrollAnimation = std::make_shared<TimerAnimation>(duration, [weak, generation, start, target](float t, double) {
        const auto self = weak.lock();
        if (!self || self->_scrollAnimationGeneration != generation) return;
        const auto rest = 1.f - t;
        const auto destination = self->getBoundsCheckedContentOffset(target);
        const auto position = t >= 1 ? destination : start + (destination - start) * (1.f - rest * rest * rest);
        self->applyContentOffset(self->getBoundsCheckedContentOffset(position));
        if (t >= 1 && self->_scrollAnimationGeneration == generation)
            self->_focusScrollAnimation.reset();
    });
    CALayer::requestFramerate(120);
}

bool UIScrollView::isFocusHeadingPressed(UIFocusHeading heading) {
    const auto containingWindow = window();
    return containingWindow && containingWindow->focusSystem()
        && containingWindow->focusSystem()->isFocusHeadingPressed(heading);
}

void UIScrollView::startNaturalFocusScrollIfNeeded(UIFocusHeading heading) {
    const auto focusedView = window() && window()->focusSystem()
        ? std::dynamic_pointer_cast<UIView>(
            window()->focusSystem()->focusedItem().lock()
        )
        : nullptr;
    const bool scrollViewItselfIsFocused = focusedView.get() == this;
    if (!_naturalFocusScrollRequested
        || !isFocusHeadingPressed(heading)
        || (_focusTrackingMode != UIScrollViewFocusTrackingMode::natural
            && !scrollViewItselfIsFocused)
        || !canScrollForFocusHeading(heading)) {
        return;
    }
    if (_naturalFocusScrollActive && _naturalFocusDisplayLink
        && _naturalFocusHeading == heading) {
        return;
    }

    if (_naturalFocusDisplayLink) {
        _naturalFocusDisplayLink->invalidate();
        _naturalFocusDisplayLink.reset();
    }
    const auto visibleOffset = visibleContentOffset();
    cancelDeceleratingIfNeccessary();
    cancelDecelerationAnimations();
    setContentOffset(
        getBoundsCheckedContentOffset(visibleOffset),
        false
    );
    _naturalFocusHeading = heading;
    _naturalFocusOrigin.reset();
    if (focusedView && !scrollViewItselfIsFocused) {
        const auto item = focusRectInContent(focusedView);
        _naturalFocusOrigin = NXPoint{item.midX(), item.midY()};
    }
    _naturalFocusScrollActive = true;
    showScrollIndicators();
    _lastNaturalFocusScrollTimestamp = Timer();
    _naturalFocusDisplayLink = std::make_unique<CADisplayLink>([this]() {
        naturalFocusScrollTick();
    });
}

void UIScrollView::stopNaturalFocusScroll() {
    const bool wasActive = _naturalFocusScrollActive;
    if (_naturalFocusDisplayLink) {
        _naturalFocusDisplayLink->invalidate();
    }
    _naturalFocusScrollActive = false;
    _naturalFocusHeading = UIFocusHeading::none;
    _naturalFocusScrollRequested = false;
    _naturalPendingFocusView.reset();
    _naturalFocusOrigin.reset();
    if (wasActive) {
        hideScrollIndicators();
    }
}

void UIScrollView::naturalFocusScrollTick() {
    const auto now = Timer();
    const auto elapsedSeconds =
        (now - _lastNaturalFocusScrollTimestamp) / 1000.0;
    _lastNaturalFocusScrollTimestamp = now;
    advanceNaturalFocusScroll(elapsedSeconds);
}

void UIScrollView::advanceNaturalFocusScroll(double elapsedSeconds) {
    if (_naturalFocusHeading == UIFocusHeading::none) {
        return;
    }
    if (!isFocusHeadingPressed(_naturalFocusHeading)
        || !canScrollForFocusHeading(_naturalFocusHeading)) {
        stopNaturalFocusScroll();
        return;
    }
    if (elapsedSeconds <= 0) {
        return;
    }

    CALayer::requestFramerate(120);
    auto remaining = elapsedSeconds;
    constexpr double maximumStep = 1.0 / 120.0;
    while (remaining > 0
        && canScrollForFocusHeading(_naturalFocusHeading)) {
        const auto step = std::min(remaining, maximumStep);
        auto target = contentOffset();
        const auto distance = static_cast<NXFloat>(
            kNaturalFocusScrollSpeed * step
        );
        switch (_naturalFocusHeading) {
            case UIFocusHeading::up:
                target.y -= distance;
                break;
            case UIFocusHeading::down:
                target.y += distance;
                break;
            case UIFocusHeading::left:
                target.x -= distance;
                break;
            case UIFocusHeading::right:
                target.x += distance;
                break;
            default:
                return;
        }
        setContentOffset(getBoundsCheckedContentOffset(target), false);
        handOffNaturalFocusIfPossible();
        remaining -= step;
    }

    // Virtualized descendants can enter the viewport after the original
    // focused item has scrolled out and focus has moved to the scroll view.
    if (_naturalFocusScrollActive && _naturalPendingFocusView.expired()) handOffNaturalFocusIfPossible(true);
    if (!canScrollForFocusHeading(_naturalFocusHeading)) {
        stopNaturalFocusScroll();
    }
}

void UIScrollView::handOffNaturalFocusIfPossible(bool findNewlyVisible) {
    const auto containingWindow = window();
    if (!containingWindow || !containingWindow->focusSystem()) {
        stopNaturalFocusScroll();
        return;
    }
    auto current = std::dynamic_pointer_cast<UIView>(
        containingWindow->focusSystem()->focusedItem().lock()
    );
    if (!containsFocusView(current)) {
        stopNaturalFocusScroll();
        return;
    }

    auto pending = _naturalPendingFocusView.lock();
    if (pending && (!containsFocusView(pending) || !pending->canBecomeFocused() || !Internal::isFocusVisible(*pending))) {
        _naturalPendingFocusView.reset();
        pending.reset();
    }
    if (!pending && current.get() != this) {
        pending = nextFocusableDescendant(current, _naturalFocusHeading);
        _naturalPendingFocusView = pending;
    } else if (!pending && findNewlyVisible) {
        pending = findFocusableDescendant(true, [this](const auto& candidate) {
            if (!_naturalFocusOrigin) return true;
            const auto rect = focusRectInContent(candidate);
            switch (_naturalFocusHeading) {
                case UIFocusHeading::up: return rect.midY() < _naturalFocusOrigin->y;
                case UIFocusHeading::down: return rect.midY() > _naturalFocusOrigin->y;
                case UIFocusHeading::left: return rect.midX() < _naturalFocusOrigin->x;
                case UIFocusHeading::right: return rect.midX() > _naturalFocusOrigin->x;
                default: return false;
            }
        });
    }
    if (pending && isFullyVisibleForFocus(pending)) {
        _naturalPendingFocusView.reset();
        if (containingWindow->focusSystem()->requestFocusUpdate(pending)) stopNaturalFocusScroll();
    } else if (current.get() != this && !isFullyVisibleForFocus(current)) {
        containingWindow->focusSystem()->requestExactFocusUpdate(
            shared_from_base<UIScrollView>()
        );
    }

}

void UIScrollView::setFocusTrackingMode(
    UIScrollViewFocusTrackingMode mode
) {
    switch (mode) {
        case UIScrollViewFocusTrackingMode::natural:
        case UIScrollViewFocusTrackingMode::centered:
        case UIScrollViewFocusTrackingMode::focused:
            break;
        default:
            throw std::invalid_argument(
                "UIScrollView focus tracking mode is invalid"
            );
    }
    if (_focusTrackingMode == mode) {
        return;
    }

    stopNaturalFocusScroll();
    if (_focusScrollAnimation) cancelDecelerationAnimations();
    _focusTrackingMode = mode;
    if (mode == UIScrollViewFocusTrackingMode::natural) {
        return;
    }

    const auto containingWindow = window();
    const auto focusedView = containingWindow && containingWindow->focusSystem()
        ? std::dynamic_pointer_cast<UIView>(
            containingWindow->focusSystem()->focusedItem().lock()
        )
        : nullptr;
    if (!focusedView || focusedView.get() == this
        || !containsFocusView(focusedView)) {
        return;
    }
    const auto target = focusTrackingTargetOffset(focusedView, mode);
    const auto weakSelf = weak_from_base<UIScrollView>();
    UIView::animate(
        0.2,
        0,
        UIViewAnimationOptions(
            beginFromCurrentState | curveEaseOut | allowUserInteraction
        ),
        [weakSelf, target]() {
            if (const auto self = weakSelf.lock()) {
                self->setContentOffset(target, false);
            }
        }
    );
}

void UIScrollView::addSubview(const std::shared_ptr<UIView> &view) {
    // UIView's indexed layer insertion assumes that view-backed layers occupy
    // the leading positions in the backing layer. Keep private overlays after
    // them so UIScrollView does not disturb ordinary subview ordering.
    _horizontalScrollIndicatorLayer->removeFromSuperlayer();
    _verticalScrollIndicatorLayer->removeFromSuperlayer();
    UIView::addSubview(view);
    layer()->addSublayer(_horizontalScrollIndicatorLayer);
    layer()->addSublayer(_verticalScrollIndicatorLayer);
}

bool UIScrollView::beginScrollToTop() {
    if (!_scrollsToTop || !_isScrollEnabled || _isDragging || _isTracking ||
        (_timerAnimation && !_isDecelerating)) return false;
    const auto owner = window();
    if (!owner || contentOffset().y <= contentOffsetBounds().minY()) return false;
    const auto before = _scrollAnimationGeneration;
    const auto scroll = shared_from_base<UIScrollView>();
    if (const auto target = delegate.lock(); target && !target->scrollViewShouldScrollToTop(scroll))
        return false;
    if (before != _scrollAnimationGeneration || window() != owner || !_scrollsToTop || !_isScrollEnabled)
        return false;

    stopDragSmoothing();
    if (_isDecelerating) hideScrollIndicators();
    cancelDecelerationAnimations();
    const auto generation = _scrollAnimationGeneration;
    const auto start = contentOffset();
    // Container motion bounds include collapsed title and search rows. The
    // current adjusted inset alone would stop at the collapsed bar.
    _timerAnimation = std::make_shared<TimerAnimation>(.36,
        [weak = weak_from_base<UIScrollView>(), window = std::weak_ptr(owner), generation, start](float t, double) {
            const auto self = weak.lock();
            if (!self || generation != self->_scrollAnimationGeneration) return;
            if (window.expired() || self->window() != window.lock() || self->_isTracking || self->_isDragging) {
                self->cancelDecelerationAnimations();
                return;
            }
            const auto top = self->contentOffsetBounds().minY();
            const auto remaining = 1.f - t;
            self->applyContentOffset({start.x, std::lerp(top, start.y, remaining * remaining * remaining)});
            if (t < 1 || generation != self->_scrollAnimationGeneration) return;
            self->_timerAnimation.reset();
            if (self->window() == window.lock() && !window.expired())
                if (const auto target = self->delegate.lock()) target->scrollViewDidScrollToTop(self);
        });
    CALayer::requestFramerate(120);
    return true;
}

void UIScrollView::setContentOffset(NXPoint offset, bool animated) {
    if(!std::isfinite(offset.x)||!std::isfinite(offset.y))throw std::invalid_argument("Scroll offset must be finite");
    // Programmatic changes cancel the old physics even when the value is equal.
    stopDragSmoothing();
    cancelDecelerationAnimations();
    applyContentOffset(offset,animated);
    if(_isDragging||_isTracking)
        _initialContentOffset=uncompressedOffset(contentOffset())+_panGestureRecognizer->translationInView(shared_from_this());
}
void UIScrollView::synchronizeContainerInsets() {
    // A container can change insets from inside an active layout callback.
    // Resolve the ancestor chain now, while offset preservation is scoped,
    // even if that layout walk cannot re-enter the controller's root view.
    const auto resolve=[](auto&& self,const std::shared_ptr<UIView>& view)->void {
        if(const auto parent=view->superview().lock())self(self,parent);
        view->updateSafeAreaInsetsIfNeeded();
    };
    resolve(resolve,shared_from_this());
}
void UIScrollView::notifyContainers() {
    std::erase_if(_containerObservers,[](const auto& entry){return entry.owner.expired();});
    const auto observers=_containerObservers;
    for(const auto& entry:observers)if(const auto owner=entry.owner.lock())if(entry.changed)entry.changed();
}
void UIScrollView::applyContentOffset(NXPoint offset,bool animated) {
    if(offset==contentOffset())return;
    setBounds(NXRect(offset,bounds().size));
    layoutScrollIndicatorsIfNeeded();
    notifyContainers();
    CATransaction::begin();CATransaction::setDisableActions(!animated);
    if(const auto target=delegate.lock())target->scrollViewDidScroll(shared_from_base<UIScrollView>());
    CATransaction::commit();
}
void UIScrollView::applyMotionOffset(NXPoint offset) {
    const auto traits=traitCollection();const auto scale=traits?std::max(1.f,traits->displayScale()):1.f;
    offset={std::round(offset.x*scale)/scale,std::round(offset.y*scale)/scale};
    applyContentOffset(offset);
}

void UIScrollView::setDragSmoothingEnabled(bool enabled) {
    if (_dragSmoothingEnabled == enabled) return;
    _dragSmoothingEnabled = enabled;
    // Keep the visible position when changing policy during a drag.
    stopDragSmoothing();
    if (_isDragging || _isTracking)
        _initialContentOffset = uncompressedOffset(contentOffset()) +
                               _panGestureRecognizer->translationInView(shared_from_this());
}

void UIScrollView::stopDragSmoothing(bool keepIndicatorsVisible) {
    const bool wasFollowing = bool(_dragDisplayLink);
    ++_dragGeneration;
    _dragDisplayLink.reset();
    if (wasFollowing && !keepIndicatorsVisible && !_isDragging && !_isTracking && !_isDecelerating)
        hideScrollIndicators();
}

void UIScrollView::followDragOffset(NXPoint offset, NXPoint velocity) {
    if (!_dragDisplayLink) {
        _dragSmoother.reset(contentOffset());
        _dragFrameTime = Timer();
        _dragDisplayLink = std::make_unique<CADisplayLink>([weak = weak_from_base<UIScrollView>()] {
            if (const auto self = weak.lock()) {
                const Timer now;
                const auto seconds = std::max(0.0, (now - self->_dragFrameTime) / 1000);
                self->_dragFrameTime = now;
                self->advanceDragSmoothing(seconds);
            }
        });
    }
    _dragSmoother.setTarget(offset, velocity);
    CALayer::requestFramerate(120);
}

void UIScrollView::advanceDragSmoothing(double seconds) {
    if (!_dragDisplayLink) return;
    if (!window() || isHidden() || !_isScrollEnabled) {
        stopDragSmoothing();
        return;
    }
    // A slow release may keep following the final measured position after
    // the touch ends. Keep the same cadence through that settling interval.
    CALayer::requestFramerate(120);
    const auto generation = _dragGeneration;
    const auto offset = _dragSmoother.advance(seconds);
    const bool settled = _dragSmoother.isSettled();
    // Retain fractional positions; pixel snapping would reintroduce stepping.
    applyContentOffset(offset);
    // A didScroll callback may replace this drag with another operation.
    if (_dragGeneration == generation && settled) {
        stopDragSmoothing();
    }
}

void UIScrollView::setScrollEnabled(bool scrollEnabled) {
    if (_isScrollEnabled == scrollEnabled) return;

    _isScrollEnabled = scrollEnabled;
    if (!scrollEnabled) stopDragSmoothing();
    _panGestureRecognizer->setEnabled(scrollEnabled);
    _contentTouchDelayRecognizer->setEnabled(scrollEnabled);
    if (scrollEnabled) return;

    if (_timerAnimation) {
        _timerAnimation->invalidate();
    }
    stopNaturalFocusScroll();
    cancelDecelerationAnimations();
    _isDecelerating = false;
    weightedAverageVelocity = NXPoint();
    hideScrollIndicators();
}

void UIScrollView::setDelaysContentTouches(bool delays) {
    if (_delaysContentTouches == delays) return;
    _delaysContentTouches = delays;
    _contentTouchDelayRecognizer->setDelaysTouchesBegan(delays);
}

void UIScrollView::setCanCancelContentTouches(bool canCancel) {
    _canCancelContentTouches = canCancel;
}

bool UIScrollView::touchesShouldBegin(std::set<std::shared_ptr<UITouch>>, std::shared_ptr<UIEvent>, std::shared_ptr<UIView>) {
    return true;
}

bool UIScrollView::touchesShouldCancelInContentView(std::shared_ptr<UIView> contentView) {
    const auto control = std::dynamic_pointer_cast<UIControl>(contentView);
    return !control || control->allowsScrollViewCancellation();
}

void UIScrollView::setContentInset(UIEdgeInsets contentInset) {
    if (!finiteInsets(contentInset)) {
        throw std::invalid_argument(
            "UIScrollView content inset must be finite"
        );
    }
    if (_contentInset == contentInset) return;

    const auto previous=effectiveContentInsets();const auto offset=contentOffset();
    const auto scale=traitCollection()?std::max(1.f,traitCollection()->displayScale()):1.f;
    const bool atLeading=std::abs(offset.x+previous.left)<.5f/scale;
    const bool atTop=std::abs(offset.y+previous.top)<.5f/scale;
    _contentInset = contentInset;
    const auto next=effectiveContentInsets();
    applyContentOffset({atLeading?-next.left:offset.x,atTop?-next.top:offset.y});
    setNeedsLayout();
}

void UIScrollView::setShowsVerticalScrollIndicator(
    bool showsVerticalScrollIndicator
) {
    if (_showsVerticalScrollIndicator == showsVerticalScrollIndicator) {
        return;
    }
    _showsVerticalScrollIndicator = showsVerticalScrollIndicator;
    layoutScrollIndicatorsIfNeeded();
}

void UIScrollView::setShowsHorizontalScrollIndicator(
    bool showsHorizontalScrollIndicator
) {
    if (_showsHorizontalScrollIndicator == showsHorizontalScrollIndicator) {
        return;
    }
    _showsHorizontalScrollIndicator = showsHorizontalScrollIndicator;
    layoutScrollIndicatorsIfNeeded();
}

void UIScrollView::setIndicatorStyle(
    UIScrollViewIndicatorStyle indicatorStyle
) {
    switch (indicatorStyle) {
        case UIScrollViewIndicatorStyle::defaultStyle:
        case UIScrollViewIndicatorStyle::black:
        case UIScrollViewIndicatorStyle::white:
            break;
        default:
            throw std::invalid_argument(
                "UIScrollView indicator style is invalid"
            );
    }
    if (_indicatorStyle == indicatorStyle) return;

    _indicatorStyle = indicatorStyle;
    applyScrollIndicatorStyle();
}

void UIScrollView::setVerticalScrollIndicatorInsets(UIEdgeInsets insets) {
    if (!finiteInsets(insets)) {
        throw std::invalid_argument(
            "UIScrollView vertical scroll indicator insets must be finite"
        );
    }
    if (_verticalScrollIndicatorInsets == insets) return;

    _verticalScrollIndicatorInsets = insets;
    layoutScrollIndicatorsIfNeeded();
}

void UIScrollView::setHorizontalScrollIndicatorInsets(UIEdgeInsets insets) {
    if (!finiteInsets(insets)) {
        throw std::invalid_argument(
            "UIScrollView horizontal scroll indicator insets must be finite"
        );
    }
    if (_horizontalScrollIndicatorInsets == insets) return;

    _horizontalScrollIndicatorInsets = insets;
    layoutScrollIndicatorsIfNeeded();
}

void UIScrollView::setScrollIndicatorInsets(UIEdgeInsets insets) {
    if (!finiteInsets(insets)) {
        throw std::invalid_argument(
            "UIScrollView scroll indicator insets must be finite"
        );
    }
    if (_verticalScrollIndicatorInsets == insets
        && _horizontalScrollIndicatorInsets == insets) {
        return;
    }

    _verticalScrollIndicatorInsets = insets;
    _horizontalScrollIndicatorInsets = insets;
    layoutScrollIndicatorsIfNeeded();
}

void UIScrollView::setAutomaticallyAdjustsScrollIndicatorInsets(bool adjusts) {
    if (_automaticallyAdjustsScrollIndicatorInsets == adjusts) return;
    _automaticallyAdjustsScrollIndicatorInsets = adjusts;
    layoutScrollIndicatorsIfNeeded();
}

void UIScrollView::flashScrollIndicators() {
    showScrollIndicators();
    scheduleScrollIndicatorHide(kScrollIndicatorFlashDuration);
}

void UIScrollView::withScrollIndicatorsShownForContentOffsetChanges(
    const std::function<void()>& changes
) {
    if (!changes) {
        throw std::invalid_argument(
            "UIScrollView content-offset changes block must not be empty"
        );
    }

    const auto initialOffset = contentOffset();
    changes();
    const auto finalOffset = contentOffset();
    const bool changedHorizontally = initialOffset.x != finalOffset.x;
    const bool changedVertically = initialOffset.y != finalOffset.y;
    if (!changedHorizontally && !changedVertically) return;

    showScrollIndicators(changedHorizontally, changedVertically);
    scheduleScrollIndicatorHide(kScrollIndicatorFlashDuration);
}

void UIScrollView::setContentInsetAdjustmentBehavior(UIScrollViewContentInsetAdjustmentBehavior contentInsetAdjustmentBehavior) {
    if(contentInsetAdjustmentBehavior!=UIScrollViewContentInsetAdjustmentBehavior::automatic&&contentInsetAdjustmentBehavior!=UIScrollViewContentInsetAdjustmentBehavior::scrollableAxes&&contentInsetAdjustmentBehavior!=UIScrollViewContentInsetAdjustmentBehavior::always&&contentInsetAdjustmentBehavior!=UIScrollViewContentInsetAdjustmentBehavior::never)throw std::invalid_argument("Unknown content inset adjustment behavior");
    if (_contentInsetAdjustmentBehavior == contentInsetAdjustmentBehavior) return;
    _contentInsetAdjustmentBehavior = contentInsetAdjustmentBehavior;
    setNeedsLayout();
}

void UIScrollView::setBounces(bool value) {
    setBouncesHorizontally(value);
    setBouncesVertically(value);
}

void UIScrollView::setBouncesHorizontally(bool value) {
    _bouncesHorizontally = value;
}

void UIScrollView::setBouncesVertically(bool value) {
    _bouncesVertically = value;
}

void UIScrollView::setAlwaysBounceHorizontal(bool value) {
    if (_alwaysBounceHorizontal == value) return;
    _alwaysBounceHorizontal = value;
    setNeedsLayout();
}

void UIScrollView::setAlwaysBounceVertical(bool value) {
    const bool changed = alwaysBounceVertical() != value;
    _alwaysBounceVertical = value;
    if (changed) setNeedsLayout();
}

void UIScrollView::setDefaultAlwaysBounceVertical(bool value) {
    if (_defaultAlwaysBounceVertical == value) return;
    _defaultAlwaysBounceVertical = value;
    if (!_alwaysBounceVertical.has_value()) setNeedsLayout();
}

void UIScrollView::setBounceHorizontally(bool value) {
    setBouncesHorizontally(value);
    setAlwaysBounceHorizontal(value);
}

void UIScrollView::setBounceVertically(bool value) {
    setBouncesVertically(value);
    setAlwaysBounceVertical(value);
}

void UIScrollView::safeAreaInsetsDidChange() {
    // Move only on axes where this scroll view actually applies the inset.
    // A vertical list can receive new side safe areas without horizontal scroll.
    const auto delta = effectiveContentInsets(_lastSafeAreaInsets) - effectiveContentInsets();
    _lastSafeAreaInsets = safeAreaInsets();
    if (!_coordinatedInsetChanges && (delta.left != 0 || delta.top != 0))
        applyContentOffset(contentOffset()+NXPoint(delta.left,delta.top));
    // The resized viewport may still contain the previous layout's content.
    // Wait for layout before clamping against either extent.
    if (_hasScrollGeometry && bounds().size != _lastScrollViewport) {
        setNeedsLayout();
        return;
    }
    reconcileScrollGeometry();
    layoutScrollIndicatorsIfNeeded();
}

NXPoint UIScrollView::visibleContentOffset() const {
    return (layer()->presentationOrSelf())->bounds().origin;
}

NXSize UIScrollView::contentSize() const {
    if (_hasExplicitContentSize) return _contentSize;

    // Preserve the historical inferred behavior for existing NXKit callers.
    // New code should set contentSize explicitly, matching UIKit.
    if (subviews().empty()) return {};
    return subviews().front()->bounds().size;
}

void UIScrollView::setContentSize(NXSize contentSize) {
    if (!std::isfinite(contentSize.width)
        || !std::isfinite(contentSize.height)
        || contentSize.width < 0
        || contentSize.height < 0) {
        throw std::invalid_argument(
            "UIScrollView content size must be finite and non-negative"
        );
    }
    if (_hasExplicitContentSize && _contentSize == contentSize) return;

    _contentSize = contentSize;
    _hasExplicitContentSize = true;
    setNeedsLayout();
}

UIEdgeInsets UIScrollView::adjustedContentInset() {
    return effectiveContentInsets();
}

bool UIScrollView::contentOverflowsHorizontally(NXFloat visibleWidth) const {
    return contentSize().width > visibleWidth;
}

UIEdgeInsets UIScrollView::effectiveContentInsets(std::optional<UIEdgeInsets> safeArea) {
    auto allInsets = _contentInset;
    const auto automaticInsets = safeArea.value_or(safeAreaInsets());

    const bool contentWidthGreaterThanScrollBounds = contentOverflowsHorizontally(
        bounds().width() - _contentInset.left - _contentInset.right);
    const bool contentHeightGreaterThanScrollBounds = contentSize().height > bounds().height() - _contentInset.top - _contentInset.bottom;

    switch (_contentInsetAdjustmentBehavior) {
        case UIScrollViewContentInsetAdjustmentBehavior::automatic: {
            // Container observation is style-neutral. Navigation/tab containers
            // reserve their vertical edges even for a short/empty list, while
            // an unassociated scroll view follows its scrollable axes.
            const bool contained=std::any_of(_containerObservers.begin(),_containerObservers.end(),[](const auto& entry){return !entry.owner.expired();});
            if(contentWidthGreaterThanScrollBounds||alwaysBounceHorizontal())allInsets+=UIEdgeInsets(0,automaticInsets.left,0,automaticInsets.right);
            if(contained||contentHeightGreaterThanScrollBounds||alwaysBounceVertical())allInsets+=UIEdgeInsets(automaticInsets.top,0,automaticInsets.bottom,0);
            break;
        }
        case UIScrollViewContentInsetAdjustmentBehavior::scrollableAxes: {
            if (contentWidthGreaterThanScrollBounds || alwaysBounceHorizontal()) {
                allInsets += UIEdgeInsets(0, automaticInsets.left, 0, automaticInsets.right);
            }
            if (contentHeightGreaterThanScrollBounds || alwaysBounceVertical()) {
                allInsets += UIEdgeInsets(automaticInsets.top, 0, automaticInsets.bottom, 0);
            }
            break;
        }
        case UIScrollViewContentInsetAdjustmentBehavior::always: {
            allInsets += automaticInsets;
            break;
        }
        case UIScrollViewContentInsetAdjustmentBehavior::never: {
            break;
        }
    }

    return allInsets;
}

NXPoint UIScrollView::getBoundsCheckedContentOffset(NXPoint newContentOffset) {
    auto contentNXSize = this->contentSize();
    auto contentHeight = contentNXSize.height;// fmaxf(contentNXSize.height, bounds().height());
    auto contentWidth = contentNXSize.width;// fmaxf(contentNXSize.width, bounds().width());

    auto allInsects = effectiveContentInsets();

    bool contentWidthGreaterThenScrollSafeArea = contentWidth > bounds().width() -allInsects.left - allInsects.right;
    bool contentHeightGreaterThenScrollSafeArea = contentHeight > bounds().height() - allInsects.top - allInsects.bottom;

    NXPoint target;
    if (!contentWidthGreaterThenScrollSafeArea) {
        target.x = - allInsects.left;
    } else {
        target.x = fminf(fmaxf(newContentOffset.x, -allInsects.left), (contentWidth + allInsects.right) - bounds().width());
    }

    if (!contentHeightGreaterThenScrollSafeArea) {
        target.y = - allInsects.top;
    } else {
        target.y = fminf(fmaxf(newContentOffset.y, -allInsects.top), (contentHeight + allInsects.bottom) - bounds().height());
    }

    return target;
}

NXRect UIScrollView::contentOffsetBounds() {
    auto contentNXSize = this->contentSize();
    auto contentHeight = contentNXSize.height;// fmaxf(contentNXSize.height, bounds().height());
    auto contentWidth = contentNXSize.width;// fmaxf(contentNXSize.width, bounds().width());

    auto allInsects = effectiveContentInsets();

    bool contentWidthGreaterThenScrollSafeArea = contentWidth > bounds().width() -allInsects.left - allInsects.right;
    bool contentHeightGreaterThenScrollSafeArea = contentHeight > bounds().height() - allInsects.top - allInsects.bottom;

    NXRect resBounds;
    if (!contentWidthGreaterThenScrollSafeArea) {
        resBounds.origin.x = - allInsects.left;
        resBounds.size.width = 0;
    } else {
        resBounds.origin.x = - allInsects.left;
        resBounds.size.width = (contentWidth + allInsects.left + allInsects.right) - bounds().width();
    }

    if (!contentHeightGreaterThenScrollSafeArea) {
        resBounds.origin.y = - allInsects.top;
        resBounds.size.height = 0;
    } else {
        resBounds.origin.y = - allInsects.top;
        resBounds.size.height = (contentHeight + allInsects.top + allInsects.bottom) - bounds().height();
    }

    // A collapsible container reserves a changing visible safe area while its
    // full accessory range remains ordinary (uncompressed) scroll travel.
    for(const auto& entry:_containerObservers)if(const auto owner=entry.owner.lock())if(entry.motionBounds)entry.motionBounds(resBounds);
    return resBounds;
}

bool UIScrollView::shouldBounceHorizontally(NXFloat scrollableWidth) const {
    return bouncesHorizontally() && (scrollableWidth > 0 || alwaysBounceHorizontal());
}

bool UIScrollView::shouldBounceVertically(NXFloat scrollableHeight) const {
    return bouncesVertically() && (scrollableHeight > 0 || alwaysBounceVertical());
}

NXPoint UIScrollView::uncompressedOffset(NXPoint offset) {
    const auto limits=contentOffsetBounds();const auto size=bounds().size;
    const auto invert=[](NXFloat value,NXFloat low,NXFloat high,NXFloat dimension) {
        const auto bound=std::clamp(value,low,high);const auto delta=value-bound;
        if(delta==0||dimension<=0)return value;
        const double distance=std::min<double>(std::abs(delta),dimension*.9999);
        return NXFloat(bound+std::copysign(distance*dimension/(.55*(dimension-distance)),delta));
    };
    return {invert(offset.x,limits.minX(),limits.maxX(),size.width),invert(offset.y,limits.minY(),limits.maxY(),size.height)};
}
void UIScrollView::onPan() {
    auto translation=_panGestureRecognizer->translationInView(shared_from_this());
    if(_rebaseElasticPanTranslation) {
        const auto anchor=getBoundsCheckedContentOffset(_initialContentOffset);
        translation+=anchor-_initialContentOffset;
        _panGestureRecognizer->setTranslation(translation,shared_from_this());
        _initialContentOffset=anchor;
        _rebaseElasticPanTranslation=false;
    }
    const auto velocity=_panGestureRecognizer->velocityIn(shared_from_this());
    weightedAverageVelocity=_previousPanVelocity*.75f+velocity*.25f;
    _previousPanVelocity=velocity;
    if(_consumePanActivationMovement) {
        // UIKit consumes the activation packet before moving scroll content.
        _consumePanActivationMovement=false;
        _panGestureRecognizer->setTranslation({},shared_from_this());
        _initialContentOffset=uncompressedOffset(contentOffset());
        return;
    }
    auto raw = _initialContentOffset - translation;
    auto limits = contentOffsetBounds();
    if (const auto owner = _presentationPan.owner.lock();
        owner && _presentationPan.consumeVerticalOffset &&
        (_presentationPan.hasConsumedTravel || std::abs(translation.y) >= std::abs(translation.x))) {
        const auto consume = _presentationPan.consumeVerticalOffset;
        const auto proposed = raw.y;
        const auto top = limits.minY();
        const auto adjusted = consume(proposed, top);
        if (adjusted != proposed) {
            // A reversal can cross zero cumulative vertical travel while the
            // same pan still owns the sheet's vertical movement.
            if (_presentationPan.owner.lock() == owner) _presentationPan.hasConsumedTravel = true;
            // Card layout can change scroll bounds and rebase this pan.
            limits = contentOffsetBounds();
            raw.y = limits.minY() + (adjusted - top);
            _initialContentOffset.y = raw.y + _panGestureRecognizer->translationInView(shared_from_this()).y;
            weightedAverageVelocity.y = 0;
        }
        _presentationConsumedLastSample = adjusted != proposed;
    }
    auto target=RubberBand(.55f,bounds().size,limits).clamp(raw);
    if(!shouldBounceHorizontally(limits.width()))target.x=std::clamp(raw.x,limits.minX(),limits.maxX());
    if(!shouldBounceVertically(limits.height()))target.y=std::clamp(raw.y,limits.minY(),limits.maxY());
    if (_dragSmoothingEnabled) followDragOffset(target, velocity);
    else applyMotionOffset(target);
}
void UIScrollView::onPanGestureStateChanged() {
    switch(_panGestureRecognizer->state()) {
    case UIGestureRecognizerState::possible: {
        stopDragSmoothing();
        _isTracking=true;weightedAverageVelocity={};_previousPanVelocity={};
        const bool wasDecelerating=_isDecelerating;_caughtDeceleration=wasDecelerating;
        cancelDeceleratingIfNeccessary();
        if(wasDecelerating)_panGestureRecognizer->setState(UIGestureRecognizerState::began);
        break;
    }
    case UIGestureRecognizerState::began: {
        _presentationPan.hasConsumedTravel = false;
        _presentationConsumedLastSample = false;
        _isDragging=true;_consumePanActivationMovement=!_caughtDeceleration;
        _initialContentOffset=uncompressedOffset(contentOffset())+_panGestureRecognizer->translationInView(shared_from_this());
        _rebaseElasticPanTranslation=_caughtDeceleration&&contentOffset()!=getBoundsCheckedContentOffset(contentOffset());
        weightedAverageVelocity=_panGestureRecognizer->velocityIn(shared_from_this());_previousPanVelocity=weightedAverageVelocity;showScrollIndicators();
        using Mode = UIScrollViewKeyboardDismissMode;
        if (_keyboardDismissMode == Mode::onDrag || _keyboardDismissMode == Mode::onDragWithAccessory) {
            auto editor = std::dynamic_pointer_cast<UIView>(UIResponder::currentFirstResponder());
            if (editor && dynamic_cast<UITextInput*>(editor.get()) && editor->window() == window())
                editor->resignFirstResponder();
        }
        if(const auto target=delegate.lock())target->scrollViewWillBeginDragging(shared_from_base<UIScrollView>());
        break;
    }
    case UIGestureRecognizerState::changed:onPan();break;
    case UIGestureRecognizerState::ended: {
        const bool wasDragging=_isDragging;_isDragging=false;_isTracking=false;
        const auto velocity = _panGestureRecognizer->velocityIn(shared_from_this());
        if (const auto owner = _presentationPan.owner.lock(); owner && _presentationPan.end) {
            const auto end = _presentationPan.end;
            end(UIGestureRecognizerState::ended, _presentationConsumedLastSample ? velocity.y : 0);
        }
        const bool settle = _dragDisplayLink && std::abs(velocity.x) < 250 &&
            std::abs(velocity.y) < 250 &&
            contentOffset() == getBoundsCheckedContentOffset(contentOffset()) &&
            _dragSmoother.target() == getBoundsCheckedContentOffset(_dragSmoother.target());
        if (!settle) {
            if (wasDragging) startDeceleratingIfNecessary();
            else if (contentOffset() != getBoundsCheckedContentOffset(contentOffset())) bounceWithVelocity({});
            else stopDragSmoothing();
        }
        weightedAverageVelocity={};
        if(wasDragging)if(const auto target=delegate.lock())target->scrollViewDidEndDragging(shared_from_base<UIScrollView>(),_isDecelerating);
        break;
    }
    case UIGestureRecognizerState::cancelled:
    case UIGestureRecognizerState::failed: {
        // A routed button release can fail a pan recognizer that never
        // tracked a touch. It has no scroll interaction to end.
        if (!_isTracking && !_isDragging) break;
        stopDragSmoothing();
        const bool wasDragging=_isDragging;_isDragging=false;_isTracking=false;weightedAverageVelocity={};
        if (const auto owner = _presentationPan.owner.lock(); owner && _presentationPan.end) {
            const auto end = _presentationPan.end;
            end(_panGestureRecognizer->state(), 0);
        }
        if(contentOffset()!=getBoundsCheckedContentOffset(contentOffset()))bounceWithVelocity({});
        else {cancelDecelerationAnimations();hideScrollIndicators();}
        if(wasDragging)if(const auto target=delegate.lock())target->scrollViewDidEndDragging(shared_from_base<UIScrollView>(),_isDecelerating);
        break;
    }
    }
}

void UIScrollView::layoutScrollIndicatorsIfNeeded() {
    const auto viewport = bounds();
    const auto offsetBounds = contentOffsetBounds();
    const bool horizontalScrollable = offsetBounds.width() > 0;
    const bool verticalScrollable = offsetBounds.height() > 0;
    auto horizontalInsets = _horizontalScrollIndicatorInsets;
    auto verticalInsets = _verticalScrollIndicatorInsets;
    if (_automaticallyAdjustsScrollIndicatorInsets) {
        // Project window obstructions into the viewport. A content safe area
        // can be larger because a controller reserves space for floating bars.
        UIEdgeInsets screenInsets;
        const auto containingWindow = window();
        if (containingWindow && (horizontalScrollable || verticalScrollable)) {
            const auto windowBounds = containingWindow->bounds();
            const auto device = containingWindow->safeAreaInsets();
            const auto origin = convertToView(viewport.origin, containingWindow);
            const auto overlap = [](NXFloat inset, NXFloat distanceFromEdge) {
                return std::max(0.f, inset - std::max(0.f, distanceFromEdge));
            };
            screenInsets = {
                overlap(device.top, origin.y - windowBounds.minY()),
                overlap(device.left, origin.x - windowBounds.minX()),
                overlap(device.bottom, windowBounds.maxY() - origin.y - viewport.height()),
                overlap(device.right, windowBounds.maxX() - origin.x - viewport.width())
            };
        }
        // The horizontal thumb belongs to its own viewport, including in
        // carousels that scroll behind a floating tab bar. The vertical track
        // can still end at the top and bottom chrome of its containing screen.
        horizontalInsets += screenInsets;
        const auto safe = safeAreaInsets();
        verticalInsets += {std::max(safe.top, screenInsets.top), screenInsets.left,
                           std::max(safe.bottom, screenInsets.bottom), screenInsets.right};
    }
    const bool horizontalHasVisibleCrossAxisSpace =
        viewport.height()
            - horizontalInsets.top
            - horizontalInsets.bottom
        >= kScrollIndicatorThickness + kScrollIndicatorEdgePadding * 2;
    const bool verticalHasVisibleCrossAxisSpace =
        viewport.width()
            - verticalInsets.left
            - verticalInsets.right
        >= kScrollIndicatorThickness + kScrollIndicatorEdgePadding * 2;
    const bool laysOutHorizontal = _showsHorizontalScrollIndicator
        && horizontalScrollable
        && horizontalHasVisibleCrossAxisSpace;
    const bool laysOutVertical = _showsVerticalScrollIndicator
        && verticalScrollable
        && verticalHasVisibleCrossAxisSpace;

    auto horizontalTrackOrigin = horizontalInsets.left
        + kScrollIndicatorEdgePadding;
    auto horizontalTrackLength = viewport.width()
        - horizontalInsets.left
        - horizontalInsets.right
        - kScrollIndicatorEdgePadding * 2;
    if (laysOutVertical) {
        horizontalTrackLength -=
            kScrollIndicatorThickness + kScrollIndicatorEdgePadding;
    }

    auto verticalTrackOrigin = verticalInsets.top
        + kScrollIndicatorEdgePadding;
    auto verticalTrackLength = viewport.height()
        - verticalInsets.top
        - verticalInsets.bottom
        - kScrollIndicatorEdgePadding * 2;
    if (laysOutHorizontal) {
        verticalTrackLength -=
            kScrollIndicatorThickness + kScrollIndicatorEdgePadding;
    }

    const auto horizontalGeometry = scrollIndicatorAxisGeometry(
        horizontalTrackOrigin,
        horizontalTrackLength,
        viewport.width(),
        offsetBounds.width(),
        contentOffset().x - offsetBounds.origin.x
    );
    const auto verticalGeometry = scrollIndicatorAxisGeometry(
        verticalTrackOrigin,
        verticalTrackLength,
        viewport.height(),
        offsetBounds.height(),
        contentOffset().y - offsetBounds.origin.y
    );

    const bool horizontalVisible = laysOutHorizontal
        && horizontalGeometry.visible;
    const bool verticalVisible = laysOutVertical
        && verticalGeometry.visible;

    CATransaction::begin();
    CATransaction::setDisableActions(true);

    _horizontalScrollIndicatorLayer->setFrame({
        viewport.origin.x + horizontalGeometry.origin,
        viewport.origin.y + viewport.height()
            - horizontalInsets.bottom
            - kScrollIndicatorEdgePadding
            - kScrollIndicatorThickness,
        horizontalGeometry.length,
        kScrollIndicatorThickness
    });
    _horizontalScrollIndicatorLayer->setCornerRadius(
        kScrollIndicatorThickness / 2
    );
    if (_horizontalScrollIndicatorLayer->isHidden() == horizontalVisible) {
        _horizontalScrollIndicatorLayer->setHidden(!horizontalVisible);
    }

    _verticalScrollIndicatorLayer->setFrame({
        viewport.origin.x + viewport.width()
            - verticalInsets.right
            - kScrollIndicatorEdgePadding
            - kScrollIndicatorThickness,
        viewport.origin.y + verticalGeometry.origin,
        kScrollIndicatorThickness,
        verticalGeometry.length
    });
    _verticalScrollIndicatorLayer->setCornerRadius(
        kScrollIndicatorThickness / 2
    );
    if (_verticalScrollIndicatorLayer->isHidden() == verticalVisible) {
        _verticalScrollIndicatorLayer->setHidden(!verticalVisible);
    }

    CATransaction::commit();
}

void UIScrollView::applyScrollIndicatorStyle() {
    CATransaction::begin();
    CATransaction::setDisableActions(true);
    const auto color = scrollIndicatorColor(_indicatorStyle);
    _horizontalScrollIndicatorLayer->setBackgroundColor(color);
    _verticalScrollIndicatorLayer->setBackgroundColor(color);
    CATransaction::commit();
}

void UIScrollView::showScrollIndicators() {
    showScrollIndicators(true, true);
}

void UIScrollView::showScrollIndicators(bool horizontal, bool vertical) {
    if (!horizontal && !vertical) return;

    ++_scrollIndicatorVisibilityGeneration;
    _scrollIndicatorsShown = true;
    layoutScrollIndicatorsIfNeeded();

    CATransaction::begin();
    CATransaction::setDisableActions(true);
    if (horizontal) {
        _horizontalScrollIndicatorLayer->removeAnimation("opacity");
        _horizontalScrollIndicatorLayer->setOpacity(1);
    }
    if (vertical) {
        _verticalScrollIndicatorLayer->removeAnimation("opacity");
        _verticalScrollIndicatorLayer->setOpacity(1);
    }
    CATransaction::commit();
}

void UIScrollView::hideScrollIndicators() {
    ++_scrollIndicatorVisibilityGeneration;
    _scrollIndicatorsShown = false;

    for (const auto& indicatorLayer : {
        _horizontalScrollIndicatorLayer,
        _verticalScrollIndicatorLayer
    }) {
        if (indicatorLayer->isHidden()
            || indicatorLayer->presentationOrSelf()->opacity() <= 0) {
            continue;
        }
        auto fade = new_shared<CABasicAnimation>("opacity");
        fade->duration = kScrollIndicatorFadeDuration;
        indicatorLayer->add(fade, "opacity");
    }

    CATransaction::begin();
    CATransaction::setDisableActions(true);
    _horizontalScrollIndicatorLayer->setOpacity(0);
    _verticalScrollIndicatorLayer->setOpacity(0);
    CATransaction::commit();
}

void UIScrollView::scheduleScrollIndicatorHide(double delay) {
    const auto generation = _scrollIndicatorVisibilityGeneration;
    const auto weakSelf = weak_from_base<UIScrollView>();
    DispatchQueue::main()->asyncAfter(delay, [weakSelf, generation]() {
        if (const auto self = weakSelf.lock(); self
            && self->_scrollIndicatorVisibilityGeneration == generation
            && self->_scrollIndicatorsShown) {
            self->hideScrollIndicators();
        }
    });
}

void UIScrollView::startDeceleratingIfNecessary() {
    auto velocity=weightedAverageVelocity*-1.f;
    // Native willEndDragging reports zero below its fling threshold. A slow
    // release should not resurrect an old high-speed sample.
    const auto releaseVelocity=_panGestureRecognizer->velocityIn(shared_from_this());
    if(std::abs(releaseVelocity.x)<250)velocity.x=0;
    if(std::abs(releaseVelocity.y)<250)velocity.y=0;
    const auto limits=contentOffsetBounds();const auto offset=contentOffset();
    // A stretched edge already has a return component. Native outward releases
    // retain the excess momentum: the spring's t*exp(-omega*t) coefficient is
    // max(omega*stretch, releaseSpeed), rather than always losing that speed.
    // This also keeps ordinary held pulls passive, without expiring the cached
    // velocity of a strong fling. Inward releases retain their original speed.
    const auto outward=[](NXFloat speed,NXFloat position,NXFloat low,NXFloat high,bool bounces) {
        if(!bounces&&((position<=low&&speed<0)||(position>=high&&speed>0)))return 0.f;
        const auto stretch=position-std::clamp(position,low,high);
        if(stretch*speed<=0)return speed;
        return NXFloat(std::copysign(std::max(0.,std::abs(double(speed))-
            Internal::ScrollAxisMotion::impactFrequency*std::abs(double(stretch))),speed));
    };
    velocity={outward(velocity.x,offset.x,limits.minX(),limits.maxX(),shouldBounceHorizontally(limits.width())),
              outward(velocity.y,offset.y,limits.minY(),limits.maxY(),shouldBounceVertically(limits.height()))};
    const auto rate=-1000*std::log(std::clamp(double(_decelerationRate.rawValue()),.001,.999999));
    const auto project=[&](NXFloat p,NXFloat v,NXFloat low,NXFloat high){
        return NXFloat(std::clamp(double(p)+(std::abs(v)>=10?std::copysign((std::abs(v)-10)/rate,v):0.),double(low),double(high)));
    };
    const NXPoint projected{project(offset.x,velocity.x,limits.minX(),limits.maxX()),project(offset.y,velocity.y,limits.minY(),limits.maxY())};
    auto destination=projected;NXPoint settlingRate;const auto generation=_scrollAnimationGeneration;
    const auto observers=_containerObservers;
    for(const auto& entry:observers)if(const auto owner=entry.owner.lock())if(entry.willEndDragging)entry.willEndDragging(velocity/1000.f,destination,settlingRate);
    const auto containerDestination=destination;
    if(const auto target=delegate.lock())target->scrollViewWillEndDragging(shared_from_base<UIScrollView>(),velocity/1000.f,&destination);
    // Application callbacks may start a different scroll or remove the view.
    if(generation!=_scrollAnimationGeneration)return;
    if(!std::isfinite(destination.x)||!std::isfinite(destination.y))destination=projected;
    if(destination!=containerDestination)settlingRate={};
    startScrollMotion(velocity,true,destination==projected?std::nullopt:std::optional(destination),settlingRate);
}
void UIScrollView::startScrollMotion(NXPoint velocity,bool predictInitialFrame,std::optional<NXPoint> destination,NXPoint settlingRate) {
    // The motion below owns the indicator fade once the drag stops following touch input.
    stopDragSmoothing(true);
    cancelDecelerationAnimations();
    const auto limits=contentOffsetBounds();const auto offset=contentOffset();
    const auto scale=traitCollection()?std::max(1.f,traitCollection()->displayScale()):1.f;
    const auto k=-1000*std::log(std::clamp(double(_decelerationRate.rawValue()),.001,.999999));
    const bool horizontalBounce = shouldBounceHorizontally(limits.width());
    const bool verticalBounce = shouldBounceVertically(limits.height());
    if(limits.width()<=0&&!horizontalBounce)velocity.x=0;
    if(limits.height()<=0&&!verticalBounce)velocity.y=0;
    auto motion=std::make_unique<Internal::ScrollMotion>();
    motion->x.begin(offset.x,std::clamp(velocity.x,-12000.f,12000.f),limits.minX(),limits.maxX(),horizontalBounce,k,.5/scale);
    motion->y.begin(offset.y,std::clamp(velocity.y,-12000.f,12000.f),limits.minY(),limits.maxY(),verticalBounce,k,.5/scale);
    if(destination) {
        const auto retarget=[](Internal::ScrollAxisMotion& axis,NXFloat target,NXFloat rate) {
            const auto projected=std::clamp(axis.position+(std::abs(axis.velocity)>=10?std::copysign((std::abs(axis.velocity)-10)/axis.rate,axis.velocity):0.),axis.minimum,axis.maximum);
            if(std::abs(double(target)-projected)<.0001)return;
            axis.target=std::clamp(double(target),axis.minimum,axis.maximum);
            axis.spring=true;axis.fixedTarget=true;axis.omega=12.1;
            if(std::isfinite(rate)&&rate>0&&rate<100){axis.omega=rate;axis.velocity=(axis.target-axis.position)*rate;}
            axis.damping=2*axis.omega;
            axis.active=std::abs(axis.position-axis.target)>axis.threshold||std::abs(axis.velocity)>10;
            if(!axis.active){axis.position=axis.target;axis.velocity=0;}
        };
        retarget(motion->x,destination->x,settlingRate.x);retarget(motion->y,destination->y,settlingRate.y);
    }
    if(!motion->active()){applyContentOffset(motion->position());hideScrollIndicators();return;}
    if(predictInitialFrame&&offset==getBoundsCheckedContentOffset(offset)) {
        // UIKit exposes the next display frame immediately at lift-off. Keep
        // the physical clock unchanged, including if another finger catches it.
        const auto context=SkiaCtx::main();
        motion->initialFrame=1.0/std::max(1,context?context->screenFrameRate():60);
    }
    _scrollMotion=std::move(motion);_isDecelerating=true;
    const auto generation=_scrollAnimationGeneration;const auto weak=weak_from_base<UIScrollView>();
    _timerAnimation=std::make_shared<TimerAnimation>(60,[weak,generation](float,double elapsed) {
        const auto self=weak.lock();if(!self||self->_scrollAnimationGeneration!=generation||!self->_scrollMotion)return;
        self->_scrollMotion->advanceTo(elapsed);const auto point=self->_scrollMotion->presentationPosition();const bool finished=!self->_scrollMotion->active();
        if(finished)self->applyContentOffset(point);
        else self->applyMotionOffset(point);
        // didScroll may replace/remove the animation. Never complete its replacement.
        if(self->_scrollAnimationGeneration!=generation)return;
        if(finished){self->cancelDecelerationAnimations();self->hideScrollIndicators();}
    });
    if(_scrollMotion->initialFrame>0)applyMotionOffset(_scrollMotion->presentationPosition());
}
void UIScrollView::bounceWithVelocity(NXPoint velocity) {startScrollMotion(velocity);}
void UIScrollView::cancelDeceleratingIfNeccessary() {
    if (_timerAnimation && !_isDecelerating) cancelDecelerationAnimations();
    if (_focusScrollAnimation) cancelDecelerationAnimations();
    if(!_isDecelerating)return;
    const auto point=visibleContentOffset();cancelDecelerationAnimations();applyContentOffset(point);
}
void UIScrollView::cancelDecelerationAnimations() {
    ++_scrollAnimationGeneration;
    if(_timerAnimation)_timerAnimation->invalidate();
    if (_focusScrollAnimation) _focusScrollAnimation->invalidate();
    _focusScrollAnimation.reset();
    _timerAnimation.reset();_scrollMotion.reset();_isDecelerating=false;
    layer()->removeAnimation("bounds");
}
void UIScrollView::reconcileScrollGeometry(std::optional<NXPoint> anchor) {
    const auto limits=contentOffsetBounds();const auto size=bounds().size;
    const auto previousContent = _lastScrollContentSize;
    const auto content = contentSize();
    _lastScrollContentSize = content;
    if(_hasScrollGeometry&&limits==_lastScrollLimits&&size==_lastScrollViewport)return;
    if(_coordinatedInsetChanges) {
        _lastScrollLimits=limits;_lastScrollViewport=size;_hasScrollGeometry=true;
        if(_scrollMotion) {
            _scrollMotion->x.minimum=limits.minX();_scrollMotion->x.maximum=limits.maxX();
            _scrollMotion->y.minimum=limits.minY();_scrollMotion->y.maximum=limits.maxY();
        }
        return;
    }
    const bool resized=_hasScrollGeometry&&size!=_lastScrollViewport;
    auto target = contentOffset();
    if (resized && _lastScrollViewport.width > 0 && _lastScrollViewport.height > 0 &&
        size.width > 0 && size.height > 0 && (!_timerAnimation || _isDecelerating)) {
        // Only reflow changes the scale of content coordinates. Appending
        // content without resizing must leave the current reading position alone.
        const auto inset = adjustedContentInset();
        const auto item = anchor.value_or(NXPoint{});
        const auto resolve = [&](NXFloat offset, NXFloat leading, NXFloat oldLength, NXFloat length,
                                 NXFloat oldEnd, NXFloat end, NXFloat projected) {
            const auto position = offset + leading;
            if (position <= 0 || oldLength <= 0 || length <= 0) return offset;
            if (oldEnd > -leading && offset >= oldEnd) return end;
            if (anchor) return projected - leading;
            return oldLength == length ? offset : position / oldLength * length - leading;
        };
        target.x = resolve(target.x, inset.left, previousContent.width, content.width,
                           _lastScrollLimits.maxX(), limits.maxX(), item.x);
        target.y = resolve(target.y, inset.top, previousContent.height, content.height,
                           _lastScrollLimits.maxY(), limits.maxY(), item.y);
    }
    stopDragSmoothing();
    _lastScrollLimits=limits;_lastScrollViewport=size;_hasScrollGeometry=true;
    if(_isDragging||_isTracking) {
        // UIKit clamps an elastic offset when its viewport geometry changes.
        // Rebase the raw gesture anchor too, so subsequent movement is continuous.
        // The clamped/rebased content has no remaining drag velocity. A hold
        // followed by lift must not fling using a pre-resize movement sample.
        weightedAverageVelocity={};_previousPanVelocity={};
        applyContentOffset(getBoundsCheckedContentOffset(target));
        _initialContentOffset=uncompressedOffset(contentOffset())+_panGestureRecognizer->translationInView(shared_from_this());
    } else if(_isDecelerating) {
        if(resized&&contentOffset()!=getBoundsCheckedContentOffset(target)) {
            cancelDecelerationAnimations();
            applyContentOffset(getBoundsCheckedContentOffset(target));
            hideScrollIndicators();return;
        }
        const auto velocity=_scrollMotion?_scrollMotion->velocity():NXPoint();startScrollMotion(velocity);
    } else applyContentOffset(getBoundsCheckedContentOffset(target));
}

bool UIScrollView::applyXMLAttribute(const std::string& name, const std::string& value) {
    if (name == "keyboardDismissMode") {
        using Mode = UIScrollViewKeyboardDismissMode;
        if (value == "none") setKeyboardDismissMode(Mode::none);
        else if (value == "onDrag") setKeyboardDismissMode(Mode::onDrag);
        else if (value == "interactive") setKeyboardDismissMode(Mode::interactive);
        else if (value == "onDragWithAccessory") setKeyboardDismissMode(Mode::onDragWithAccessory);
        else if (value == "interactiveWithAccessory") setKeyboardDismissMode(Mode::interactiveWithAccessory);
        else return false;
        return true;
    }
    if (UIView::applyXMLAttribute(name, value)) return true;

    if (name == "focusTrackingMode") {
        if (value == "natural") {
            setFocusTrackingMode(UIScrollViewFocusTrackingMode::natural);
            return true;
        }
        if (value == "centered") {
            setFocusTrackingMode(UIScrollViewFocusTrackingMode::centered);
            return true;
        }
        if (value == "focused") {
            setFocusTrackingMode(UIScrollViewFocusTrackingMode::focused);
            return true;
        }
        return false;
    }

    if (name == "indicatorStyle") {
        if (value == "default") {
            setIndicatorStyle(UIScrollViewIndicatorStyle::defaultStyle);
            return true;
        }
        if (value == "black") {
            setIndicatorStyle(UIScrollViewIndicatorStyle::black);
            return true;
        }
        if (value == "white") {
            setIndicatorStyle(UIScrollViewIndicatorStyle::white);
            return true;
        }
        return false;
    }

    REGISTER_XIB_ATTRIBUTE(scrollEnabled, valueToBool, setScrollEnabled)
    REGISTER_XIB_ATTRIBUTE(scrollsToTop, valueToBool, setScrollsToTop)
    REGISTER_XIB_ATTRIBUTE(delaysContentTouches, valueToBool, setDelaysContentTouches)
    REGISTER_XIB_ATTRIBUTE(canCancelContentTouches, valueToBool, setCanCancelContentTouches)
    REGISTER_XIB_ATTRIBUTE(dragSmoothingEnabled, valueToBool, setDragSmoothingEnabled)
    REGISTER_XIB_ATTRIBUTE(bounces, valueToBool, setBounces)
    REGISTER_XIB_ATTRIBUTE(bouncesHorizontally, valueToBool, setBouncesHorizontally)
    REGISTER_XIB_ATTRIBUTE(bouncesVertically, valueToBool, setBouncesVertically)
    REGISTER_XIB_ATTRIBUTE(alwaysBounceHorizontal, valueToBool, setAlwaysBounceHorizontal)
    REGISTER_XIB_ATTRIBUTE(alwaysBounceVertical, valueToBool, setAlwaysBounceVertical)
    REGISTER_XIB_ATTRIBUTE(bounceVertically, valueToBool, setBounceVertically)
    REGISTER_XIB_ATTRIBUTE(bounceHorizontally, valueToBool, setBounceHorizontally)
    REGISTER_XIB_ATTRIBUTE(
        showsVerticalScrollIndicator,
        valueToBool,
        setShowsVerticalScrollIndicator
    )
    REGISTER_XIB_ATTRIBUTE(
        showsHorizontalScrollIndicator,
        valueToBool,
        setShowsHorizontalScrollIndicator
    )
    REGISTER_XIB_ATTRIBUTE(
        automaticallyAdjustsScrollIndicatorInsets,
        valueToBool,
        setAutomaticallyAdjustsScrollIndicatorInsets
    )

    return false;
}

void UIScrollView::layoutSubviews() {
    UIView::layoutSubviews();
    layoutScrollGeometry();
}

void UIScrollView::layoutScrollGeometry(std::optional<NXPoint> anchor) {
    reconcileScrollGeometry(anchor);
    layoutScrollIndicatorsIfNeeded();
    notifyContainers();

    // Applying a focus-animation sample can trigger collection layout.
    // The animation owns the offset until its final sample.
    if (_focusScrollAnimation || _focusTrackingMode == UIScrollViewFocusTrackingMode::natural) {
        return;
    }
    const auto containingWindow = window();
    const auto focusedView = containingWindow && containingWindow->focusSystem()
        ? std::dynamic_pointer_cast<UIView>(
            containingWindow->focusSystem()->focusedItem().lock()
        )
        : nullptr;
    if (focusedView && focusedView.get() != this
        && containsFocusView(focusedView)) {
        setContentOffset(
            focusTrackingTargetOffset(focusedView, _focusTrackingMode),
            false
        );
    }
}

}
