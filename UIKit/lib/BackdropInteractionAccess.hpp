#pragma once

#include <BackdropEffectView.h>

namespace NXKit::Internal {

// Controls forward only contacts admitted by UIControl's gesture arbitration.
// Rendering and spring ownership remain with the shared interactive material.
class BackdropInteractionAccess {
public:
    static void setBackdropOpacity(BackdropEffectView& view, NXFloat opacity) {
        view._setBackdropOpacity(opacity);
    }
    static void setControlManaged(BackdropEffectView& view, bool managed) {
        view._setControlManagedInteraction(managed);
    }
    static void useMenuPanelInteraction(BackdropEffectView& view, bool trailing);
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
