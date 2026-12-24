#include "RuntimeEffectFactory.hpp"
#include "RenderPerformance.hpp"
#include "BackdropShader.hpp"
#include "ProgressiveBlur.hpp"
#include "CABackdropEffectLayer.hpp"
#include "CAGlassContainerLayer.hpp"
#include "GlassAppearance.hpp"
#include "GlassShadow.hpp"
#include "GlassRim.hpp"
#include "GlassForeground.hpp"
#include "BackdropSampling.hpp"
#include "LayerCornerGeometry.hpp"
#include <CABasicAnimation.h>
#include <DispatchQueue.h>
#include <SkiaCtx.h>
#include "include/core/SkCanvas.h"
#include "include/core/SkSurface.h"
#include "src/core/SkCanvasPriv.h"
#include "src/core/SkDevice.h"
#include "src/core/SkSpecialImage.h"

#include "include/core/SkRRect.h"
#include "include/core/SkM44.h"
#include "include/core/SkMaskFilter.h"
#include "include/core/SkBlurTypes.h"
#include "include/effects/SkImageFilters.h"
#include "include/effects/SkRuntimeEffect.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <string_view>

using namespace NXKit;

namespace {
bool hasNativeExterior(const BackdropEffect& material, NXFloat shadowOpacity, bool explicitShadow) {
    if(material.outputOutset()<=0) return false;
    const auto highlight=material.uniform("nativeFilterHighlight");
    const auto highlightColor=material.uniform("nativeFilterHighlightColor");
    // The filter highlight occupies -height <= sdf + offset <= 0. A
    // negative offset therefore places part of its band outside the host.
    if(highlight && highlight->size()==4 && highlight->at(0)>0 && highlight->at(2)>0
       && highlightColor && highlightColor->size()==3 && highlightColor->at(0)<0) return true;
    if(explicitShadow || shadowOpacity<=0) return false;
    for(const auto* name:{"nativeShadowShape","nativeShadowResponse"}) {
        const auto value=material.uniform(name);
        if(value && value->size()==4 && value->at(3)>0) return true;
    }
    return false;
}
}


namespace {
const SkRuntimeEffect::Uniform* findUniform(const SkRuntimeEffect& effect, const char* name) {
    return effect.findUniform(name);
}
}

struct CABackdropEffectLayer::AppearanceObservation {
    std::function<void(std::optional<NXFloat>, NXSize)> observer;
    std::function<void()> requestDisplay;
    bool pending = false;
    bool missedFrame = false;
    uint64_t generation = 0;
};

CABackdropEffectLayer::CABackdropEffectLayer(const BackdropEffect& effect):
    CALayer(),
    _effect(std::make_shared<const BackdropEffect>(effect)),
    _runtimeEffect(compile(effect)),
    _interaction(std::make_shared<Internal::GlassInteraction>()),
    _appearanceObservation(std::make_shared<AppearanceObservation>())
{
    validateUniforms(*_effect, *_runtimeEffect);
}

CABackdropEffectLayer::CABackdropEffectLayer(CABackdropEffectLayer* layer):
    CALayer(layer),
    _resolvedMaterials(layer->_resolvedMaterials),
    _effect(layer->_effect),
    _backdropOpacity(layer->_backdropOpacity),
    _variableBlur(layer->_variableBlur),
    _runtimeEffect(layer->_runtimeEffect),
    _cachedImageFilter(layer->_cachedImageFilter),
    _pyramidCache(layer->_pyramidCache),
    _cachedFilterSize(layer->_cachedFilterSize),
    _cachedFilterCornerRadius(layer->_cachedFilterCornerRadius),
    _cachedFilterCornerCurve(layer->_cachedFilterCornerCurve),
    _cachedFilterContentsScale(layer->_cachedFilterContentsScale),
    _hasCachedFilterState(layer->_hasCachedFilterState),
    _cachedGlassShadowOpacity(layer->_cachedGlassShadowOpacity),
    _cachedGlassHasExplicitShadow(layer->_cachedGlassHasExplicitShadow),
    _cachedInteractionGlow(layer->_cachedInteractionGlow),
    _cachedInteractionSpread(layer->_cachedInteractionSpread),
    _cachedInteractionMenuPanel(layer->_cachedInteractionMenuPanel),
    _cachedInteractionLocation(layer->_cachedInteractionLocation),
    _interaction(layer->_interaction),
    _surfaceTransition(layer->_surfaceTransition),
    _appearanceObservation(layer->_appearanceObservation),
    _morphTint(layer->_morphTint),
    _materialization(layer->_materialization),
    _glassMaterial(layer->_glassMaterial),
    _glassTraits(layer->_glassTraits)
{}

void CABackdropEffectLayer::setBackdropOpacity(NXFloat opacity) {
    if (_backdropOpacity == opacity) return;
    onWillSet("backdropOpacity");
    _backdropOpacity = opacity;
}

void CABackdropEffectLayer::setMaterialization(NXFloat amount) {
    if (_materialization == amount) return;
    onWillSet("glassMaterialization");
    _materialization = amount;
    setNeedsDisplay();
}

std::optional<AnimatableProperty> CABackdropEffectLayer::value(std::string keyPath) {
    if (keyPath == "glassMaterialization") return _materialization;
    if (keyPath == "backdropOpacity") return _backdropOpacity;
    return CALayer::value(std::move(keyPath));
}

void CABackdropEffectLayer::update(std::shared_ptr<CALayer> presentation,
                                  std::shared_ptr<CABasicAnimation> animation, float progress) {
    if (animation->keyPath == "glassMaterialization") {
        if (!animation->fromValue) return;
        const auto from = std::any_cast<NXFloat>(&*animation->fromValue);
        const auto to = animation->toValue ? std::any_cast<NXFloat>(&*animation->toValue) : nullptr;
        if (from) std::static_pointer_cast<CABackdropEffectLayer>(presentation)->_materialization =
            std::clamp(std::lerp(*from, to ? *to : _materialization, progress), 0.f, 1.f);
        return;
    }
    if (animation->keyPath != "backdropOpacity") {
        CALayer::update(std::move(presentation), std::move(animation), progress);
        return;
    }
    if (!animation->fromValue) return;
    if (const auto from = std::any_cast<NXFloat>(&*animation->fromValue))
        std::static_pointer_cast<CABackdropEffectLayer>(presentation)->_backdropOpacity =
            std::clamp(*from + (_backdropOpacity - *from) * progress, 0.f, 1.f);
}

void CABackdropEffectLayer::setGlassMaterial(std::optional<UIGlassEffect> glass,
                                           std::shared_ptr<UITraitCollection> traits) {
    _glassMaterial = std::move(glass);
    _glassTraits = std::move(traits);
    invalidateImageFilterCache();
    if (const auto active = presentation()) {
        auto copy = std::static_pointer_cast<CABackdropEffectLayer>(active);
        copy->_glassMaterial = _glassMaterial;
        copy->_glassTraits = _glassTraits;
        copy->invalidateImageFilterCache();
    }
}

void CABackdropEffectLayer::setAppearanceObserver(std::function<void(std::optional<NXFloat>, NXSize)> observer) {
    ++_appearanceObservation->generation;
    _appearanceObservation->pending = false;
    _appearanceObservation->missedFrame = false;
    _appearanceObservation->observer = std::move(observer);
    const auto weak = weak_from_base<CABackdropEffectLayer>();
    _appearanceObservation->requestDisplay = [weak] {
        if (const auto layer = weak.lock()) layer->setNeedsDisplay();
    };
    setNeedsDisplay();
}

void CABackdropEffectLayer::observeBackdrop(SkCanvas* context) {
    const auto state = _appearanceObservation;
    const auto size = materialFrame().size;
    if (!state->observer) return;
    if (state->pending) {
        state->missedFrame = true;
        return;
    }
    const auto generation = state->generation;
    if (!Internal::isSmallGlass(size)) {
        state->pending = true;
        DispatchQueue::main()->async([state, generation, size] {
            if (state->generation != generation) return;
            state->pending = false;
            if (state->observer) state->observer(std::nullopt, size);
            if (state->missedFrame && state->requestDisplay) state->requestDisplay();
            state->missedFrame = false;
        });
        return;
    }
    // A content mask or opacity group may have an offscreen device. The
    // canvas' root surface omits siblings drawn into that current group.
    auto* device = SkCanvasPriv::TopDevice(context);
    if (!device) return;
    const auto toDevice = SkMatrix::Concat(device->globalToDevice().asM33(), context->getTotalMatrix());
    const auto area = toDevice.mapRect(SkRect::MakeWH(size.width, size.height));
    if (!area.isFinite() || area.isEmpty()) return;
    SkIRect pixels;
    area.roundOut(&pixels);
    if (!pixels.intersect(device->bounds()) || !pixels.intersect(device->devClipBounds())) return;
    // Freeze the prefix before drawing the glass. Graphite enqueues a texture
    // copy here; the existing eight-pixel async readback never waits for GPU work.
    const auto snapshot = device->snapSpecial(pixels, true);
    if (!snapshot) return;
    auto image = snapshot->asImage();
    if (!image) return;
    const auto subset = snapshot->subset();
    if (subset != image->bounds()) {
        // Graphite's internal snapshots may use an approximate backing texture.
        // Crop its valid subset on the same backend so padding never influences
        // luminance; do not rasterize or synchronously read a GPU image.
        auto cropped = device->makeSurface(image->imageInfo().makeDimensions(subset.size()), device->surfaceProps());
        if (!cropped) return;
        cropped->getCanvas()->drawImageRect(image, SkRect::Make(subset),
            SkRect::MakeWH(subset.width(), subset.height()), SkSamplingOptions(), nullptr,
            SkCanvas::kStrict_SrcRectConstraint);
        image = cropped->makeImageSnapshot();
        if (!image) return;
    }
    state->pending = true;
    const auto complete = [state, generation, size](std::optional<NXFloat> luminance) {
        DispatchQueue::main()->async([state, generation, size, luminance] {
            if (state->generation != generation) return;
            state->pending = false;
            if (state->observer) state->observer(luminance, size);
            if (state->missedFrame && state->requestDisplay) state->requestDisplay();
            state->missedFrame = false;
        });
    };
    SkPixmap source;
    if (image->peekPixels(&source)) {
        // Match Graphite's repeated reduction instead of taking eight sparse
        // point samples that can alias stripes or checkerboards.
        using Completion = std::function<void(std::optional<NXFloat>)>;
        image->asyncRescaleAndReadPixels(
            SkImageInfo::MakeN32Premul(8, 8), SkIRect::MakeWH(image->width(), image->height()),
            SkImage::RescaleGamma::kSrc, SkImage::RescaleMode::kRepeatedLinear,
            [](void* opaque, std::unique_ptr<const SkImage::AsyncReadResult> pixels) {
                std::unique_ptr<Completion> callback(static_cast<Completion*>(opaque));
                if (!pixels) { (*callback)(std::nullopt); return; }
                const SkPixmap reduced(SkImageInfo::MakeN32Premul(8, 8),
                                       pixels->data(0), pixels->rowBytes(0));
                (*callback)(Internal::backdropLuminance(reduced));
            }, new Completion(complete)
        );
    } else if (auto renderer = SkiaCtx::main()) {
        renderer->readBackdrop(std::move(image), complete);
    } else {
        complete(std::nullopt);
    }
}

NXAffineTransform CABackdropEffectLayer::renderingTransform() const {
    return _interaction->transform(bounds().size);
}

void CABackdropEffectLayer::setGlassInteraction(const Internal::GlassInteraction& interaction) {
    const bool lightingChanged = _interaction->glow() != interaction.glow()
        || _interaction->menuPanel() != interaction.menuPanel()
        || (interaction.glow() > 0 && (_interaction->location != interaction.location
            || _interaction->lightSpread.value != interaction.lightSpread.value));
    const bool transformChanged = _interaction->transform(bounds().size) != interaction.transform(bounds().size);
    *_interaction = interaction;
    // Lighting values are part of the composed filter's cache key. The
    // material and reduction graph remain valid across touch frames.
    if (lightingChanged || transformChanged) setNeedsDisplay();
}

NXPoint CABackdropEffectLayer::localGlassContact(NXRect frame) const {
    // Touch input is in model coordinates. Undo the visual deformation so
    // rendering the highlight through it keeps the light under the finger.
    const auto inverse = renderingTransform().inverted();
    return (inverse ? _interaction->location.applying(*inverse) : _interaction->location) - frame.origin;
}

sk_sp<SkRuntimeEffect> CABackdropEffectLayer::compile(const BackdropEffect& effect) {
    return Internal::BackdropShader::compile(effect);
}

void CABackdropEffectLayer::validateUniforms(const BackdropEffect& effect,
                                           const SkRuntimeEffect& runtimeEffect) {
    Internal::BackdropShader::validate(effect, runtimeEffect);
}

void CABackdropEffectLayer::setEffect(const BackdropEffect& effect) {
    const auto canReuseRuntimeEffect = _runtimeEffect
        && effect.shaderSource() == _effect->shaderSource()
        && effect.backdropShaderName() == _effect->backdropShaderName();
    auto runtimeEffect = canReuseRuntimeEffect
        ? _runtimeEffect
        : compile(effect);
    validateUniforms(effect, *runtimeEffect);

    _variableBlur.reset();
    _effect = std::make_shared<const BackdropEffect>(effect);
    _glassMaterial.reset();
    _glassTraits.reset();
    _runtimeEffect = std::move(runtimeEffect);
    invalidateImageFilterCache();
    if (const auto activePresentation = presentation()) {
        const auto backdropPresentation = std::static_pointer_cast<CABackdropEffectLayer>(activePresentation);
        backdropPresentation->_effect = _effect;
        backdropPresentation->_variableBlur.reset();
        backdropPresentation->_glassMaterial.reset();
        backdropPresentation->_glassTraits.reset();
        backdropPresentation->_runtimeEffect = _runtimeEffect;
        backdropPresentation->invalidateImageFilterCache();
    }
    setNeedsDisplay();
}

std::shared_ptr<CALayer> CABackdropEffectLayer::copy() {
    return new_shared<CABackdropEffectLayer>(this);
}

void CABackdropEffectLayer::setEffect(const UIBlurEffect& effect) {
    setEffect(BackdropEffect("uniform shader content; uniform float filterScale; half4 main(float2 p){return content.eval(p);}"));
    _variableBlur=effect;
    if(const auto active=presentation())std::static_pointer_cast<CABackdropEffectLayer>(active)->_variableBlur=effect;
    invalidateImageFilterCache();setNeedsDisplay();
}

void CABackdropEffectLayer::invalidateImageFilterCache() {
    _cachedImageFilter.reset();
    _hasCachedFilterState = false;
    _resolvedMaterials = {};
}

std::shared_ptr<const BackdropEffect> CABackdropEffectLayer::resolvedEffect(NXSize size) {
    if (!_glassMaterial) return _effect;
    for (const auto& material : _resolvedMaterials)
        if (material && material->size == size) return {material, &material->effect};
    auto glass = *_glassMaterial;
    if (_morphTint) {
        glass.setTintColor(_morphTint->color);
        glass.setTintOpacity(_morphTint->opacity);
    }
    auto material = std::make_shared<const ResolvedMaterial>(ResolvedMaterial{
        size, glass._backdropEffect(size, _glassTraits)});
    _resolvedMaterials[1] = std::move(_resolvedMaterials[0]);
    _resolvedMaterials[0] = std::move(material);
    // The alias retains the immutable description's owning cache entry even
    // if a later resize replaces that entry during this frame.
    return {_resolvedMaterials[0], &_resolvedMaterials[0]->effect};
}

sk_sp<SkImageFilter> CABackdropEffectLayer::imageFilterForCurrentState(SkCanvas* canvas) {
    const auto frame = materialFrame();
    const auto layerSize = frame.size;
    const auto localInteraction = localGlassContact(frame);
    const auto spread = static_cast<NXFloat>(_interaction->lightSpread.value);
    const auto layerCornerRadius = renderingCornerRadius();
    const auto layerContentsScale = contentsScale();
    const bool framePyramid=resolvedEffect(layerSize)->backdropPyramid().has_value()
        &&Internal::BackdropShader::canFreezePyramid(canvas,std::max<NXFloat>(1,layerContentsScale));
    if(!framePyramid)canvas=nullptr;
    if (!framePyramid && _cachedImageFilter
        && _hasCachedFilterState
        && _cachedFilterSize == layerSize
        && _cachedFilterCornerRadius == layerCornerRadius
        && _cachedFilterCornerCurve == cornerCurve()
        && _cachedFilterContentsScale == layerContentsScale
        && _cachedGlassShadowOpacity == shadowOpacity()
        && _cachedGlassHasExplicitShadow == shadowColor().has_value()
        && _cachedInteractionGlow == _interaction->glow()
        && _cachedInteractionSpread == spread
        && _cachedInteractionMenuPanel == _interaction->menuPanel()
        && _cachedInteractionLocation == localInteraction)
    {
        return _cachedImageFilter;
    }

    const auto material = resolvedEffect(layerSize);
    std::optional<BackdropEffect> adjustedEffect;
    if (shadowColor() || shadowOpacity() != 1) {
        adjustedEffect = *material;
        for (const auto* name : {"nativeShadowShape", "nativeShadowResponse"}) {
            const auto value = adjustedEffect->uniform(name);
            if (value && value->size() == 4) {
                auto adjusted = *value;
                adjusted[3] *= shadowColor() ? 0 : std::max<NXFloat>(0, shadowOpacity());
                adjustedEffect->setUniform(name, adjusted);
            }
        }
    }
    if(material->uniform("nativeFaceBlack") && !hasNativeExterior(*material,shadowOpacity(),shadowColor().has_value())) {
        if(!adjustedEffect) adjustedEffect=*material;
        adjustedEffect->setOutputOutset(0);
    }
    const auto& effect = adjustedEffect ? *adjustedEffect : *material;
    // Native radiusLOD starts at level one when its prefiltered initial
    // reduction is active, including its nominally sharp sample. Generic
    // backdrop programs retain the complete atlas by default.
    const bool sheet = _interaction->sheet();
    if (sheet && !framePyramid && !_pyramidCache)
        _pyramidCache = std::make_shared<Internal::BackdropPyramidCache>();
    auto imageFilter = _variableBlur ? Internal::progressiveBlurFilter(*_variableBlur,layerSize,layerContentsScale) : Internal::BackdropShader::makeFilter(
        effect, _runtimeEffect, layerSize, layerCornerRadius, cornerCurve(),
        layerContentsScale, _interaction->glow(), localInteraction, canvas, _glassMaterial.has_value(), spread,
        _interaction->menuPanel(), sheet || _glassMaterial.has_value(), sheet ? _pyramidCache.get() : nullptr
    );
    if (!imageFilter) {
        invalidateImageFilterCache();
        return nullptr;
    }

    // Frozen prefix/level images belong to this render only. Never retain a
    // frame-specific atlas in the layer's reusable description/filter cache.
    if(framePyramid)return imageFilter;

    _cachedImageFilter = std::move(imageFilter);
    _cachedFilterSize = layerSize;
    _cachedFilterCornerRadius = layerCornerRadius;
    _cachedFilterCornerCurve = cornerCurve();
    _cachedFilterContentsScale = layerContentsScale;
    _cachedGlassShadowOpacity = shadowOpacity();
    _cachedGlassHasExplicitShadow = shadowColor().has_value();
    _cachedInteractionGlow = _interaction->glow();
    _cachedInteractionSpread = spread;
    _cachedInteractionMenuPanel = _interaction->menuPanel();
    _cachedInteractionLocation = localInteraction;
    _hasCachedFilterState = true;
    return _cachedImageFilter;
}

CABackdropEffectLayer::GlassTint CABackdropEffectLayer::modelTint() const {
    if (!_glassMaterial) return {};
    auto color = _glassMaterial->tintColor();
    if (color) color = color->resolvedColorWithTraitCollection(_glassTraits);
    return {color, _glassMaterial->tintOpacity()};
}

bool CABackdropEffectLayer::hasRenderedTint() const {
    return _morphTint ? _morphTint->color.has_value() : _glassMaterial && _glassMaterial->tintColor().has_value();
}

void CABackdropEffectLayer::setMorphTint(std::optional<GlassTint> tint) {
    if (_morphTint == tint) return;
    _morphTint = tint;
    invalidateImageFilterCache();
    if (const auto active = std::static_pointer_cast<CABackdropEffectLayer>(presentation())) {
        active->_morphTint = tint;
        active->invalidateImageFilterCache();
    }
    setNeedsDisplay();
}

void CABackdropEffectLayer::clearMorphTint() {
    setMorphTint(std::nullopt);
}

void CABackdropEffectLayer::syncMorphTint(CABackdropEffectLayer& pane, NXFloat progress,
                                          CABackdropEffectLayer* movingSource) {
    const auto from = modelTint();
    const auto to = pane.modelTint();
    std::optional<GlassTint> tint;
    if (from != to) {
        const auto t = std::clamp(progress, 0.f, 1.f);
        tint = t < 1 ? from : to;
        if (t > 0 && t < 1) {
            // Neutral glass fades through zero coverage of the other hue.
            // Keep the native accent path unless an explicit opacity is in use.
            if (from.color || to.color) {
                auto a = from.color ? *from.color : *to.color;
                auto b = to.color ? *to.color : a;
                if (!from.color) a = a.withAlphaComponent(0);
                if (!to.color) b = b.withAlphaComponent(0);
                tint->color = a.interpolationTo(b, t);
            }
            if (from.opacity || to.opacity)
                tint->opacity = std::lerp(from.opacity.value_or(1.f), to.opacity.value_or(1.f), t);
        }
    }
    setMorphTint(tint);
    pane.setMorphTint(tint);
    if (movingSource) {
        // The proxy was created at opening. Its button may have changed since.
        if (!tint && movingSource->modelTint() != from) tint = from;
        movingSource->setMorphTint(tint);
    }
}

void CABackdropEffectLayer::setSurfaceTransition(std::optional<SurfaceTransition> transition) {
    if (_surfaceTransition == transition) return;
    _surfaceTransition = transition;
    if (const auto active = std::static_pointer_cast<CABackdropEffectLayer>(presentation())) {
        active->_surfaceTransition = transition;
    }
    setNeedsDisplay();
}

SkPath CABackdropEffectLayer::glassOutline() const {
    if (!_glassMaterial || backdropOpacity() <= 0) return {};
    const auto frame = materialFrame();
    if (frame.width() <= 0 || frame.height() <= 0) return {};
    const auto path = Internal::layerCornerPath(frame.size, renderingCornerRadius(), cornerCurve());
    return path.makeOffset(frame.minX(), frame.minY()).makeTransform(
        NXTransform3DMakeAffineTransform(renderingTransform()).toSkM44().asM33());
}

NXRect CABackdropEffectLayer::materialFrame() const {
    return _surfaceTransition && _surfaceTransition->materialFrame
        ? *_surfaceTransition->materialFrame : NXRect{{}, bounds().size};
}

void CABackdropEffectLayer::renderSublayers(SkCanvas* canvas) {
    if (CAGlassContainerLayer::defersForeground(this)) return;
    const bool vibrancy = _materialization > 0 && _glassMaterial && _glassMaterial->isContentVibrancyEnabled() && !sublayers().empty();
    // Explicit whole-content vibrancy already owns the composite.
    Internal::LayerContentPaint ink(_glassMaterial && _materialization > 0 && !vibrancy
        ? Internal::applyGlassInk : nullptr,
        _glassTraits && _glassTraits->userInterfaceStyle() == UIUserInterfaceStyle::dark, _materialization);
    if (!_surfaceTransition && !vibrancy) {
        CALayer::renderSublayers(canvas);
        return;
    }

    SkAutoCanvasRestore restore(canvas, true);
    SkPaint paint;
    if (vibrancy) {
        paint.setBlender(Internal::glassForegroundBlender(
            _glassTraits && _glassTraits->userInterfaceStyle() == UIUserInterfaceStyle::dark));
    }
    const auto frame = materialFrame();
    const auto contentBounds = SkRect::MakeXYWH(frame.minX(), frame.minY(), frame.width(), frame.height());
    if (_surfaceTransition) {
        const auto& transition = *_surfaceTransition;
        if (transition.opacity <= 0) return;
        paint.setAlphaf(transition.opacity);
        // The ink keeps its resting horizontal positions. Only its viewport
        // changes, using the same resized outline as the glass material.
        const auto path = Internal::layerCornerPath(frame.size, renderingCornerRadius(), cornerCurve());
        canvas->clipPath(path.makeOffset(frame.origin.x, frame.origin.y), true);
        if (transition.blur >= .01f) {
            paint.setImageFilter(SkImageFilters::Blur(transition.blur, transition.blur, nullptr));
        }
    }
    if (vibrancy || paint.getImageFilter()) {
        // Group vibrancy and foreground blur need an isolated source.
        canvas->saveLayer(&contentBounds, &paint);
    } else if (paint.getAlphaf() < 1) {
        // Blend semantic ink against the live glass and any intervening fills
        // before fading the result. A transparent group loses that destination.
        canvas->saveLayer(SkCanvas::SaveLayerRec(&contentBounds, &paint,
            SkCanvas::kInitWithPrevious_SaveLayerFlag));
    }
    if (frame.origin.y != 0) canvas->translate(0, frame.origin.y);
    CALayer::renderSublayers(canvas);
}

void CABackdropEffectLayer::draw(SkCanvas* context) {
    if (_materialization <= 0) return;
    if (_backdropOpacity <= 0 || CAGlassContainerLayer::contains(this)) return;
    auto* metrics = Internal::RenderPerformance::current;
    if (metrics) ++metrics->glass;
    Internal::RenderPerformanceScope timer(metrics ? &metrics->glassMs : nullptr);
    const auto layerBounds = materialFrame();
    if (!_runtimeEffect
        || !std::isfinite(layerBounds.width())
        || !std::isfinite(layerBounds.height())
        || layerBounds.width() <= 0
        || layerBounds.height() <= 0)
    {
        return;
    }

    const bool movedMaterial = layerBounds.origin != NXPoint{};
    SkAutoCanvasRestore restoreMaterial(context, movedMaterial);
    if (movedMaterial) context->translate(layerBounds.origin.x, layerBounds.origin.y);
    observeBackdrop(context);
    auto imageFilter = imageFilterForCurrentState(context);
    if (!imageFilter) return;

    const auto rect = SkRect::MakeWH(layerBounds.width(), layerBounds.height());
    SkAutoCanvasRestore restoreBackdropOpacity(context, false);
    // The sheet already restores its filtered backdrop in a separate pass.
    // Fade that pass directly instead of nesting a second full-sheet copy.
    const auto resolvedMaterial = resolvedEffect(layerBounds.size);
    const bool nativeMaterial = !Internal::BackdropShader::uniformValues(*resolvedMaterial, "nativeFaceBlack").empty();
    const bool sheetFilter = _interaction->sheet() && nativeMaterial;
    if (_backdropOpacity < 1 && !sheetFilter) {
        auto area = rect;
        area.outset(renderingOutset(), renderingOutset());
        SkPaint opacityPaint;
        opacityPaint.setAlphaf(_backdropOpacity);
        context->saveLayer(SkCanvas::SaveLayerRec(&area, &opacityPaint,
            SkCanvas::kInitWithPrevious_SaveLayerFlag));
    }
    const auto shape = Internal::layerCornerPath(layerBounds.size, renderingCornerRadius(), cornerCurve());

    SkPaint effectPaint;
    effectPaint.setAntiAlias(true);
    // Variable blur replaces sampled backdrop pixels. Source-over would add
    // translucent pixels twice even for a zero-radius/transparent mask.
    if(_variableBlur)effectPaint.setBlendMode(SkBlendMode::kSrc);
    effectPaint.setImageFilter(std::move(imageFilter));

    // RuntimeShader image filters force a translate-only CTM in Skia. Render
    // opt-in shaders in pixel coordinates instead of making Skia rasterize a
    // one-point grid and upscale it on Retina displays. Their filterScale
    // uniform maps optical distances back to local points inside the shader.
    const auto filterScale = (_variableBlur || findUniform(*_runtimeEffect, "filterScale"))
        && std::isfinite(contentsScale())
        ? std::max<NXFloat>(1, contentsScale()) : 1.0f;
    auto outputRect = rect;
    const bool nativeExterior=nativeMaterial && hasNativeExterior(*resolvedMaterial,shadowOpacity(),shadowColor().has_value());
    if (nativeExterior && !masksToBounds()) outputRect.outset(resolvedMaterial->outputOutset(), resolvedMaterial->outputOutset());
    const auto filterRect = SkRect::MakeLTRB(outputRect.left() * filterScale, outputRect.top() * filterScale,
        outputRect.right() * filterScale, outputRect.bottom() * filterScale);
    // The filter reads the original canvas below. Composite its output
    // directly over that same live backdrop, never over a transparent group.
    const auto alpha = sheetFilter ? _materialization * _backdropOpacity : _materialization;
    if (alpha < 1) effectPaint.setAlphaf(alpha);
    else if (nativeMaterial) effectPaint.setBlendMode(SkBlendMode::kSrc);
    context->save();
    // Apply coverage once in device space; the built-in shader supplies the
    // fully shaded material and shares this clip's continuous silhouette.
    if (!masksToBounds() && !nativeExterior) context->clipPath(shape, true);
    context->scale(1.0f / filterScale, 1.0f / filterScale);
    // saveLayer's bounds are an allocation hint, not an output clip. Native
    // exterior materials replace pixels with kSrc; limit that replacement to
    // their declared output before bounding the sharp backdrop input.
    if (nativeExterior) context->clipRect(filterRect);
    if (nativeMaterial) {
        // Only the filtered backdrop is drawn here. Keep the rounded output
        // clip and fade on restore, without initializing a padded input layer.
        const auto filter=effectPaint.refImageFilter();
        effectPaint.setImageFilter(nullptr);
        context->saveLayer(SkCanvas::SaveLayerRec(&filterRect,&effectPaint,filter.get(),0));
    } else {
        context->saveLayer(SkCanvas::SaveLayerRec(&filterRect,&effectPaint,
            SkCanvas::kInitWithPrevious_SaveLayerFlag));
    }
    context->restore();
    context->restore();

    // Native materials include their own merged-distance rim and shadow in
    // the same original-backdrop pass. Never feed an old contour/shadow back
    // into that result or paint the elevation twice.
    if (nativeMaterial) return;

    // The native dark contour lies outside the material's coverage. Keep it
    // separate from the clipped body and automatic elevation, with one shared
    // distance/normal law also used by glass containers. It must never enter
    // the input sampled for the refraction above.
    const auto contourEffect = resolvedEffect(layerBounds.size);
    const auto scalar = [&](const char* name,float fallback) {
        const auto value=Internal::BackdropShader::uniformValues(*contourEffect, name);
        return !value.empty() ? value.front() : fallback;
    };
    const auto light=Internal::BackdropShader::uniformValues(*contourEffect, "specLightDirection");
    const float contourStrength=scalar("edge",0)*scalar("edgeAbsorption",0)/0.035f;
    if (scalar("referenceAppearance",0)>.5f && scalar("bodyMode",1)<.5f
        && contourStrength>0 && scalar("specWidthPx",0)>0 && light.size()==2) {
        static thread_local const auto runtime=[] {
            auto source=std::string("uniform shader scene; uniform float2 size, light; uniform float cornerRadius, cornerCurve, scale, dark, power, width, strength;\n")
                +Internal::layerCornerShaderUniforms+Internal::glassShadowGeometrySource()+Internal::glassRimSource
                +R"SKSL(
half4 main(float2 pixelXY) {
    float2 xy=pixelXY/max(scale,1.0), halfDim=size*0.5, p=xy-halfDim;
    float r=min(cornerRadius,min(halfDim.x,halfDim.y));
    float3 surface=roundedBoxSample(p,halfDim,r);
    float d=surface.x;
    float2 normal=surface.yz;
    half4 original=scene.eval(pixelXY);
    // Read beyond the already drawn material's AA footprint. Subtract only
    // the backdrop contribution: otherwise black backgrounds incorrectly lose
    // some of the glass's fractional edge coverage to the exterior contour.
    half4 outside=scene.eval((xy+normal*max(2.0-d,0.0))*max(scale,1.0));
    float luma=dot(outside.rgb/max(outside.a,0.0001),half3(0.2126,0.7152,0.0722));
    float density=glassRimDarkening(d,normal,luma,dark,light,power,width,scale,strength,min(size.x,size.y));
    half3 loss=min(half3(density)*outside.a,outside.rgb);
    return half4(max(original.rgb-loss,half3(0)),original.a);
})SKSL";
            auto compiled=NXKit::Internal::makeRuntimeShader(SkString(source));
            if(!compiled.effect) throw std::runtime_error("Glass contour shader: "+std::string(compiled.errorText.c_str()));
            return compiled.effect;
        }();
        SkRuntimeEffectBuilder builder(runtime);
        const float size[]={layerBounds.width(),layerBounds.height()};
        builder.uniform("size").set(size,2);builder.uniform("light").set(light.data(),2);
        builder.uniform("cornerRadius")=renderingCornerRadius();
        builder.uniform("cornerCurve")=cornerCurve()==CALayerCornerCurve::continuous?1.0f:0.0f;
        Internal::bindLayerCornerGeometry(builder, *runtime, layerBounds.size, renderingCornerRadius());
        builder.uniform("scale")=filterScale;
        builder.uniform("dark")=scalar("backdropLuma",.85f)<.5f?1.0f:0.0f;
        builder.uniform("power")=scalar("specDirectionalPower",3);
        builder.uniform("width")=scalar("specWidthPx",.8f);
        builder.uniform("strength")=contourStrength;
        SkPaint paint;paint.setImageFilter(SkImageFilters::RuntimeShader(builder,3*filterScale,"scene",nullptr));
        auto contourBounds=rect;contourBounds.outset(scalar("specWidthPx",.8f)*.625f+1,scalar("specWidthPx",.8f)*.625f+1);
        context->save();context->clipPath(shape,SkClipOp::kDifference,true);
        context->scale(1/filterScale,1/filterScale);
        contourBounds=SkRect::MakeLTRB(contourBounds.left()*filterScale,contourBounds.top()*filterScale,contourBounds.right()*filterScale,contourBounds.bottom()*filterScale);
        context->clipRect(contourBounds);
        context->saveLayer(SkCanvas::SaveLayerRec(&contourBounds,&paint,SkCanvas::kInitWithPrevious_SaveLayerFlag));
        context->restore();context->restore();
    }

    // Native regular glass casts one inverse-clipped elevation field. Sample
    // the backdrop first so this layer never refracts its own shadow. Clear
    // glass has no default shadow; an explicit app shadow retains precedence.
    const auto material = Internal::BackdropShader::uniformValues(*_effect, "referenceAppearance");
    const auto appearance = Internal::BackdropShader::uniformValues(*_effect, "backdropLuma");
    const auto body = Internal::BackdropShader::uniformValues(*_effect, "bodyMode");
    if (!material.empty() && material.front()>0.5f && !appearance.empty() && !body.empty() && body.front()<0.5f
        && !shadowColor() && shadowOpacity()>0) {
        static thread_local const auto runtime=[] {
            auto source=std::string("uniform float2 shadowSize; uniform float cornerRadius, cornerCurve, shadowSigma, shadowOpacity; uniform float2 shadowOffset;\n")
                +Internal::layerCornerShaderUniforms+Internal::glassShadowGeometrySource()+Internal::glassShadowCDF
                +"half4 main(float2 xy) { float2 halfDim=shadowSize*0.5; float d=boxRoundedSDF(xy-shadowOffset-halfDim,halfDim,min(cornerRadius,min(halfDim.x,halfDim.y))); return half4(0,0,0,half(shadowOpacity*glassShadowTail(d/shadowSigma))); }";
            auto compiled=NXKit::Internal::makeRuntimeShader(SkString(source));
            if(!compiled.effect) throw std::runtime_error("Glass shadow shader: "+std::string(compiled.errorText.c_str()));
            return compiled.effect;
        }();
        const auto parameters=Internal::glassShadow(layerBounds.size,appearance.front()<0.5f);
        SkRuntimeEffectBuilder builder(runtime);
        const float size[]={layerBounds.width(),layerBounds.height()},offset[]={0,parameters.offset};
        builder.uniform("shadowSize").set(size,2); builder.uniform("shadowOffset").set(offset,2);
        builder.uniform("cornerRadius")=renderingCornerRadius();
        builder.uniform("cornerCurve")=cornerCurve()==CALayerCornerCurve::continuous?1.0f:0.0f;
        Internal::bindLayerCornerGeometry(builder, *runtime, layerBounds.size, renderingCornerRadius());
        builder.uniform("shadowSigma")=parameters.sigma;
        builder.uniform("shadowOpacity")=parameters.opacity*shadowOpacity();
        SkPaint paint; paint.setShader(builder.makeShader());
        auto shadowBounds=rect;shadowBounds.outset(4*parameters.sigma+parameters.offset,4*parameters.sigma+parameters.offset);
        context->save();context->clipPath(shape,SkClipOp::kDifference,true);
        context->drawRect(shadowBounds,paint);context->restore();
    }
}
