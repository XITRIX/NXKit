#pragma once
#include <SkiaCtx.h>

namespace NXKit::Internal {
// Frozen together with the window bounds. Keyboard and safe-area updates
// between display callbacks must see the same pose as the last render.
struct WindowResize {
    NXSize destination;
    NXFloat horizontalInsets = 0;
    NXFloat progress = 0;
    double start = 0;

    bool operator==(const WindowResize&) const = default;
    static const WindowResize* current() {
        const auto& context = SkiaCtx::_main;
        return context ? context->windowResize() : nullptr;
    }
};
} // namespace NXKit::Internal
