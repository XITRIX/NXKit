#pragma once

#include <memory>
#include <vector>
#include "include/core/SkM44.h"

class SkCanvas;

namespace NXKit {
class CALayer;

namespace Internal {
// Draw a live ink subtree in a later sibling pass while leaving its model
// hierarchy, hit testing, and animations at the source.
class LayerForegroundPortal {
public:
    static std::shared_ptr<LayerForegroundPortal> attach(const std::shared_ptr<CALayer>& source,
                                                         const std::shared_ptr<CALayer>& destination);
    void draw(SkCanvas* canvas) const;
private:
    friend class NXKit::CALayer;
    using LayerPath = std::vector<std::shared_ptr<CALayer>>;
    LayerForegroundPortal(const std::shared_ptr<CALayer>& source, const std::shared_ptr<CALayer>& destination);
    bool resolve(LayerPath& sourcePath, SkM44& fromCommon) const;
    bool canDefer() const;
    static SkM44 localTransform(const CALayer& layer);
    std::weak_ptr<CALayer> _source;
    std::weak_ptr<CALayer> _destination;
};
}
}
