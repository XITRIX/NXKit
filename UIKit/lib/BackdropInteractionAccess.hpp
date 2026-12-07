#pragma once

#include <BackdropEffectView.h>
#include <functional>

namespace NXKit::Internal {

// Rendering and spring ownership remain with the shared interactive material.
class BackdropInteractionAccess {
public:
    static std::shared_ptr<UIGestureRecognizer> makeTouchObserver(
        std::function<void(UITouchPhase, const std::shared_ptr<UITouch>&)> observe);
    static void setBackdropOpacity(BackdropEffectView& view, NXFloat opacity) {
        view._setBackdropOpacity(opacity);
    }
    static void setControlManaged(BackdropEffectView& view, bool managed) {
        view._setControlManagedInteraction(managed);
    }
    static void useMenuPanelInteraction(BackdropEffectView& view, bool trailing);
    static void useSheetInteraction(BackdropEffectView& view);
    static void handleTouch(BackdropEffectView& view, UITouchPhase phase,
                            const std::shared_ptr<UITouch>& touch) {
        view._handleGlassTouch(phase, touch);
    }
    static void cancelTouch(BackdropEffectView& view);
    static void setInputEnabled(BackdropEffectView& view, bool enabled);
    static void setPressed(BackdropEffectView& view, bool pressed) {
        view._setInteractionPressed(pressed);
    }
    static void reset(BackdropEffectView& view) { view._resetInteraction(); }
};

}
