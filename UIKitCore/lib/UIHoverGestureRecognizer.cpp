#include <UIHoverGestureRecognizer.h>
#include <UIEvent.h>
#include <UIView.h>
#include <UIWindow.h>

namespace NXKit {

NXPoint UIHoverGestureRecognizer::locationInView(const std::shared_ptr<UIView>& target) const {
    const auto owner = _window.lock();
    return owner && target ? owner->convertToView(_location, target) : _location;
}

void UIHoverGestureRecognizer::reset() { _hovering = false; }

void UIHoverGestureRecognizer::didBecomeUnavailable() {
    if (!_hovering) return;
    _hovering = false;
    setState(UIGestureRecognizerState::cancelled);
    // Complete this independent pointer attempt before a later reattachment.
    // The application callback above observes the terminal state.
    if (!_hovering) finishAttempt();
}

void UIHoverGestureRecognizer::updateHover(bool inside, NXPoint point,
                                         const std::shared_ptr<UIWindow>& owner,
                                         const std::shared_ptr<UIEvent>& event) {
    _location = point;
    _window = owner;
    if (!inside || !isEnabled() || view().expired()) {
        if (!_hovering) return;
        _hovering = false;
        setState(UIGestureRecognizerState::ended);
        if (!_hovering) finishAttempt();
        return;
    }
    if (!_hovering) {
        const auto originalView = view().lock();
        if (const auto observer = delegate.lock(); observer
            && !observer->gestureRecognizerShouldReceiveEvent(shared_from_this(), event)) return;
        if (!isEnabled() || view().lock() != originalView) return;
        finishAttempt();
        _hovering = true;
        setState(UIGestureRecognizerState::began);
        if (state() != UIGestureRecognizerState::began) _hovering = false;
    } else if (state() == UIGestureRecognizerState::changed) {
        // Continuous recognizers deliver each sample even when the state enum
        // remains changed; UIGestureRecognizer::setState suppresses duplicates.
        notifyStateChanged();
    } else {
        setState(UIGestureRecognizerState::changed);
    }
}

}
