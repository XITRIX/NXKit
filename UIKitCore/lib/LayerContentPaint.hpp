#pragma once
#include <UIColor.h>
#include "include/core/SkPaint.h"

namespace NXKit::Internal {
// Optional rendering policy for a subtree. The component owning the surface
// supplies the color treatment. Nested surfaces restore their parent on exit.
struct LayerContentPaint {
    using Apply = void (*)(SkPaint&, const UIColor&, bool, NXFloat);
    inline static thread_local const LayerContentPaint* current = nullptr;
    const LayerContentPaint* previous = current;
    Apply apply;
    bool dark;
    NXFloat strength;
    LayerContentPaint(Apply policy, bool dark, NXFloat strength)
        : apply(policy), dark(dark), strength(strength) { current = policy ? this : nullptr; }
    ~LayerContentPaint() { current = previous; }
    LayerContentPaint(const LayerContentPaint&) = delete;
    LayerContentPaint& operator=(const LayerContentPaint&) = delete;
    static void configure(SkPaint& paint, const UIColor& color) {
        if (current) current->apply(paint, color, current->dark, current->strength);
    }
};
}
