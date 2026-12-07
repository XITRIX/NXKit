#include "BackdropShader.hpp"
#include "src/core/SkImageFilter_Base.h"

namespace NXKit::Internal {
namespace {
// Request each reduction at the same bounds whether it feeds its atlas tile
// or the next stencil. Skia can then reuse the evaluated texture for both
// requests without changing its input resampling or coordinate mapping.
class SharedPyramidLevel final : public SkImageFilter_Base {
public:
    SharedPyramidLevel(const sk_sp<SkImageFilter>& input, SkRect bounds)
        : SkImageFilter_Base(&input,1), _bounds(bounds) {}

    Factory getFactory() const override { return nullptr; }
    const char* getTypeName() const override { return "SharedPyramidLevel"; }

private:
    skif::LayerSpace<SkIRect> evaluationBounds(const skif::Mapping& mapping) const {
        return mapping.paramToLayer(skif::ParameterSpace<SkRect>(_bounds)).roundOut();
    }

    skif::FilterResult onFilterImage(const skif::Context& context) const override {
        return getChildOutput(0, context.withNewDesiredOutput(evaluationBounds(context.mapping())));
    }

    skif::LayerSpace<SkIRect> onGetInputLayerBounds(const skif::Mapping& mapping,
        const skif::LayerSpace<SkIRect>&, std::optional<skif::LayerSpace<SkIRect>> contentBounds) const override {
        return getChildInputLayerBounds(0,mapping,evaluationBounds(mapping),contentBounds);
    }

    std::optional<skif::LayerSpace<SkIRect>> onGetOutputLayerBounds(const skif::Mapping& mapping,
        std::optional<skif::LayerSpace<SkIRect>>) const override {
        return evaluationBounds(mapping);
    }

    const SkRect _bounds;
};

}

sk_sp<SkImageFilter> shareBackdropPyramidLevel(const sk_sp<SkImageFilter>& input, SkRect bounds) {
    return sk_make_sp<SharedPyramidLevel>(input,bounds);
}
}
