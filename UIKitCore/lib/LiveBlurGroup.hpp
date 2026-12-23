#pragma once

#include "include/core/SkRefCnt.h"
#include <memory>
#include <span>

class SkCanvas;
class SkSurface;
struct SkRect;

namespace NXKit {
class CALayer;

namespace Internal {
class LayerContentMask;

// A frame-local, lower-resolution copy of the composited backdrop. Each
// child draws into both targets in its original painter order. Blur can read
// the current reduced target without interrupting the full-size render pass.
// A proven uniform prefix permits raster filtering for small groups whose
// inputs can all draw on a raster canvas.
class LiveBlurGroup {
public:
    static void enable(CALayer& layer);
    static std::unique_ptr<LiveBlurGroup> create(CALayer& layer, SkCanvas* target,
        std::span<const std::shared_ptr<LayerContentMask>> masks);
    static bool drawBlur(SkCanvas* target, const SkRect& bounds, float radius);

    ~LiveBlurGroup();
    SkCanvas* canvas() const { return _canvas.get(); }

private:
    LiveBlurGroup(std::unique_ptr<SkCanvas> canvas, sk_sp<SkSurface> backdrop);
    static bool isCollectionCellLayer(const CALayer& layer);
    static bool supportsLayer(CALayer& layer, int& count, float& minRadius, float& maxRadius,
        std::span<const std::shared_ptr<LayerContentMask>> masks, bool& hasGPUContents);
    bool draw(const SkRect& bounds, float radius);

    static thread_local LiveBlurGroup* _current;
    std::unique_ptr<SkCanvas> _canvas;
    sk_sp<SkSurface> _backdrop;
};

} // namespace Internal
} // namespace NXKit
