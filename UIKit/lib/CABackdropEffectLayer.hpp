#pragma once

#include <BackdropEffect.h>
#include <CALayer.h>
#include <UIGlassEffect.h>
#include <private/UIBlurEffect.h>
#include "GlassInteraction.hpp"

#include "include/core/SkRefCnt.h"
#include <array>
#include <functional>
#include <optional>

class SkRuntimeEffect;
class SkImageFilter;

namespace NXKit {
namespace Internal { struct BackdropPyramidCache; }

class CABackdropEffectLayer final: public CALayer {
public:
    explicit CABackdropEffectLayer(const BackdropEffect& effect);
    explicit CABackdropEffectLayer(CABackdropEffectLayer* layer);
    ~CABackdropEffectLayer() override = default;

    void draw(SkCanvas* context) override;
    std::shared_ptr<CALayer> copy() override;

    void setEffect(const BackdropEffect& effect);
    void setEffect(const UIBlurEffect& effect);
    [[nodiscard]] BackdropEffect effect() const { return *_effect; }
    // Fade the sampled backdrop independently of the content it carries.
    void setBackdropOpacity(NXFloat opacity);
    NXFloat backdropOpacity() const { return _backdropOpacity; }
    using CALayer::renderingCornerRadius;
    std::optional<AnimatableProperty> value(std::string keyPath) override;
    [[nodiscard]] bool samplesOnlyLocalBackdrop() const {
        return !_variableBlur&&!_glassMaterial&&_effect&&_effect->maximumSampleRadius()==0
            &&_effect->backdropBlurRadius()==0&&_effect->backdropScale()==1
            &&!_effect->backdropPyramid()&&_effect->backdropInputs().empty()&&_effect->outputOutset()==0;
    }

    void setMaterialization(NXFloat amount);
    NXFloat materialization() const { return _materialization; }
    void setGlassInteraction(const Internal::GlassInteraction& interaction);
    const Internal::GlassInteraction& glassInteraction() const { return *_interaction; }

    // Resolve both visible materials from the original endpoints on each frame.
    void syncMorphTint(CABackdropEffectLayer& pane, NXFloat progress,
                       CABackdropEffectLayer* movingSource = nullptr);
    void clearMorphTint();
    SkPath glassOutline() const;

    struct SurfaceTransition {
        std::optional<NXRect> materialFrame;
        NXFloat blur = 0;
        NXFloat opacity = 1;
        bool operator==(const SurfaceTransition&) const = default;
    };
    void setSurfaceTransition(std::optional<SurfaceTransition> transition);

protected:
    NXAffineTransform renderingTransform() const override;
    NXFloat renderingOutset() const override { return _effect ? _effect->outputOutset() : 0; }
    void renderSublayers(SkCanvas* canvas) override;
    void update(std::shared_ptr<CALayer> presentation, std::shared_ptr<CABasicAnimation> animation, float progress) override;

private:
    friend class GlassInteractionTestHarness;
    friend class BackdropEffectView;
    friend class CAGlassContainerLayer;
    struct AppearanceObservation;
    void setAppearanceObserver(std::function<void(std::optional<NXFloat>, NXSize)> observer);
    void setGlassMaterial(std::optional<UIGlassEffect> glass, std::shared_ptr<UITraitCollection> traits);
    void observeBackdrop(SkCanvas* context);
    NXRect materialFrame() const;
    NXPoint localGlassContact(NXRect frame) const;
    static sk_sp<SkRuntimeEffect> compile(const BackdropEffect& effect);
    static void validateUniforms(const BackdropEffect& effect, const SkRuntimeEffect& runtimeEffect);
    sk_sp<SkImageFilter> imageFilterForCurrentState(SkCanvas* canvas=nullptr);
    std::shared_ptr<const BackdropEffect> resolvedEffect(NXSize size);
    void invalidateImageFilterCache();
    struct ResolvedMaterial {
        NXSize size;
        BackdropEffect effect;
    };
    // Immutable descriptions are shared by model/presentation copies.
    // A grouped member can resolve both its own size and the group's shared
    // material size. Keep both so steady grouping does not churn the cache.
    std::array<std::shared_ptr<const ResolvedMaterial>, 2> _resolvedMaterials;

    std::shared_ptr<const BackdropEffect> _effect;
    NXFloat _backdropOpacity = 1;
    std::optional<UIBlurEffect> _variableBlur;
    sk_sp<SkRuntimeEffect> _runtimeEffect;
    sk_sp<SkImageFilter> _cachedImageFilter;
    std::shared_ptr<Internal::BackdropPyramidCache> _pyramidCache;
    NXSize _cachedFilterSize;
    NXFloat _cachedFilterCornerRadius = 0;
    CALayerCornerCurve _cachedFilterCornerCurve = CALayerCornerCurve::continuous;
    NXFloat _cachedFilterContentsScale = 0;
    bool _hasCachedFilterState = false;
    NXFloat _cachedGlassShadowOpacity = 1;
    bool _cachedGlassHasExplicitShadow = false;
    NXFloat _cachedInteractionGlow = 0;
    NXFloat _cachedInteractionSpread = 0;
    bool _cachedInteractionMenuPanel = false;
    NXPoint _cachedInteractionLocation;
    // Shared by model and presentation copies, so concurrent app animations
    // continue to receive the live touch feedback.
    std::shared_ptr<Internal::GlassInteraction> _interaction;
    std::optional<SurfaceTransition> _surfaceTransition;
    std::shared_ptr<AppearanceObservation> _appearanceObservation;
    struct GlassTint {
        std::optional<UIColor> color;
        std::optional<NXFloat> opacity;
        bool operator==(const GlassTint&) const = default;
    };
    GlassTint modelTint() const;
    bool hasRenderedTint() const;
    void setMorphTint(std::optional<GlassTint> tint);
    std::optional<GlassTint> _morphTint;
    NXFloat _materialization = 1;
    std::optional<UIGlassEffect> _glassMaterial;
    std::shared_ptr<UITraitCollection> _glassTraits;
};

}
