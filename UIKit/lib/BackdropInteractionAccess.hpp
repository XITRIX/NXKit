#pragma once

#include <BackdropEffectView.h>

namespace NXKit::Internal {

// Controls forward only contacts admitted by UIControl's gesture arbitration.
// Rendering and spring ownership remain with the shared interactive material.
class BackdropInteractionAccess {
public:
    // An ink sibling can receive touches while the material participates in
    // a shared backdrop pass outside the ink's clipping boundary.
    static void observeTouchesWithin(BackdropEffectView& material, UIView& host) {
        material._observeTouchesWithin(host);
    }
    static void setControlManaged(BackdropEffectView& view, bool managed) {
        view._setControlManagedInteraction(managed);
    }
    static void handleTouch(BackdropEffectView& view, UITouchPhase phase,
                            const std::shared_ptr<UITouch>& touch) {
        view._handleGlassTouch(phase, touch);
    }
    static void setPressed(BackdropEffectView& view, bool pressed) {
        view._setInteractionPressed(pressed);
    }
    static void reset(BackdropEffectView& view) { view._resetInteraction(); }
};

}
