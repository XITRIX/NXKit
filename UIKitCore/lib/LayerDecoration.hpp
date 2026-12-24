#pragma once
#include <Geometry.h>
class SkCanvas;

namespace NXKit::Internal {
// Paints above the layer's border in its own coordinate system. The parent
// clip, transforms and explicit masks remain in effect.
struct LayerDecoration {
    virtual ~LayerDecoration() = default;
    virtual void draw(SkCanvas&, NXRect viewport, NXFloat opacity) const = 0;
};
}
