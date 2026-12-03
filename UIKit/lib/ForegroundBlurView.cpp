#include "ForegroundBlurView.hpp"
#include "LayerCornerGeometry.hpp"
#include "NativeLensShader.hpp"
#include "RuntimeEffectFactory.hpp"
#include <BackdropEffectView.h>
#include "include/core/SkCanvas.h"
#include "include/core/SkPaint.h"
#include "include/effects/SkImageFilters.h"
#include <cmath>
#include <string>

namespace NXKit::Internal {
namespace {

sk_sp<SkImageFilter> refractForeground(NXSize size, NXFloat radius, CALayerCornerCurve curve,
                                      NXFloat displacement, NXFloat lensHeight, SkSize rasterScale,
                                      const sk_sp<SkImageFilter>& input) {
    static const auto effect = makeRuntimeShader(SkString(std::string(
        "uniform float cornerCurve;\nuniform float contentScale;\n") +
        layerCornerShaderUniforms + layerCornerShaderSource() + std::string(nativeLensShaderFunctions()) + R"(
        uniform shader foreground;
        uniform float2 halfSize;
        uniform float radius;
        uniform float displacement;
        uniform float lensHeight;
        uniform float2 rasterScale;

        half4 main(float2 pixel) {
            float2 p = pixel / rasterScale;
            float3 surface = roundedBoxSample(p - halfSize, halfSize, radius);
            // The single coordinate map creates the fold at the shoulder.
            // Compositing a second copy would leave separate glyph outlines.
            float2 samplePoint = lensDisplacedAlongField(p, halfSize * 2.0, surface,
                                                        -displacement, lensHeight, 1.0, 0.5);
            return foreground.eval(samplePoint * rasterScale);
        }
    )")).effect;
    if (!effect) return nullptr;

    SkRuntimeShaderBuilder builder(effect);
    builder.uniform("halfSize") = SkV2{size.width * .5f, size.height * .5f};
    builder.uniform("radius") = radius;
    builder.uniform("cornerCurve") = curve == CALayerCornerCurve::continuous ? 1.f : 0.f;
    builder.uniform("contentScale") = std::min(rasterScale.width(), rasterScale.height());
    builder.uniform("rasterScale") = SkV2{rasterScale.width(), rasterScale.height()};
    builder.uniform("displacement") = displacement;
    builder.uniform("lensHeight") = lensHeight;
    bindLayerCornerGeometry(builder, *effect, size, radius);
    return SkImageFilters::RuntimeShader(builder, displacement * std::max(rasterScale.width(), rasterScale.height()),
                                         "foreground", input);
}

}

void ForegroundBlurLayer::setGlassRefraction(NXFloat displacement, NXFloat lensHeight) {
    if (_glassRefraction == displacement && _glassLensHeight == lensHeight) return;
    _glassRefraction = displacement;
    _glassLensHeight = lensHeight;
    if (const auto active = std::static_pointer_cast<ForegroundBlurLayer>(presentation())) {
        active->_glassRefraction = displacement;
        active->_glassLensHeight = lensHeight;
    }
    setNeedsDisplay();
}

NXAffineTransform ForegroundBlurLayer::renderingTransform() const {
    if (const auto source = _interactionSource.lock()) return source->interactionTransform();
    return NXAffineTransform::identity;
}

void ForegroundBlurLayer::renderSublayers(SkCanvas* canvas) {
    const auto size = bounds().size;
    const bool refracts = _glassRefraction >= .01f && _glassLensHeight > 0 && size.width > 0 && size.height > 0;
    SkSize rasterScale = {1, 1};
    if (refracts) {
        // Skia evaluates RuntimeShader images in unscaled parameter space.
        // Move the canvas density into the filter's units before saving its layer.
        const auto matrix = canvas->getTotalMatrix();
        if (matrix.isFinite() && !matrix.hasPerspective()) {
            rasterScale = {std::max(1.f, std::hypot(matrix.getScaleX(), matrix.getSkewY())),
                           std::max(1.f, std::hypot(matrix.getSkewX(), matrix.getScaleY()))};
        }
    }
    const auto sx = rasterScale.width(), sy = rasterScale.height();
    sk_sp<SkImageFilter> filter;
    if (_blur >= .01f) filter = SkImageFilters::Blur(_blur * sx, _blur * sy, nullptr);
    if (refracts) {
        if (auto refraction = refractForeground(size, renderingCornerRadius(), cornerCurve(), _glassRefraction,
                                                _glassLensHeight, rasterScale, filter)) {
            filter = std::move(refraction);
        } else {
            rasterScale = {1, 1};
            if (_blur >= .01f) filter = SkImageFilters::Blur(_blur, _blur, nullptr);
        }
    }
    if (!filter) {
        CALayer::renderSublayers(canvas);
        return;
    }
    const auto x = rasterScale.width(), y = rasterScale.height();
    auto area = SkRect::MakeWH(size.width * x, size.height * y);
    area.outset(_blur * 4 * x, _blur * 4 * y);
    SkPaint paint;
    paint.setImageFilter(std::move(filter));
    SkAutoCanvasRestore restore(canvas, true);
    canvas->scale(1 / x, 1 / y);
    canvas->saveLayer(&area, &paint);
    canvas->scale(x, y);
    CALayer::renderSublayers(canvas);
}

}
