#pragma once
#include "RuntimeEffectFactory.hpp"
#include "GlassVibrancy.hpp"
#include "LayerContentPaint.hpp"
#include "include/effects/SkRuntimeEffect.h"
#include <stdexcept>
#include <string>

namespace NXKit::Internal {
// UIKit distinguishes a semantic color from its resolved RGB copy. Apply
// the measured transfer at draw time against the immediate destination,
// including any button fill between the glass and its title.
inline void applyGlassInk(SkPaint& paint, const UIColor& color, bool dark, NXFloat strength) {
    static const UIColor* const accents[] = {
        &UIColor::systemBlue, &UIColor::systemRed, &UIColor::systemGreen, &UIColor::systemOrange,
        &UIColor::systemPurple, &UIColor::systemMint, &UIColor::systemYellow, &UIColor::systemIndigo,
        &UIColor::systemGray, &UIColor::systemTeal, &UIColor::systemCyan, &UIColor::systemPink
    };
    const bool secondary = color == UIColor::secondaryLabel;
    int index = 0;
    if (!secondary) {
        for (; index < 12; ++index) if (color == *accents[index]) break;
        if (index == 12) return;
    }
    static const auto runtime = [] {
        auto result = makeRuntimeBlender(SkString(std::string(glassVibrancySource) + R"sksl(
uniform float dark;
uniform float strength;
uniform int role;
half4 main(half4 src, half4 dst) {
    if (src.a <= 0 || dst.a <= 0) return src + dst * (1 - src.a);
    float3 bg = float3(dst.rgb) / dst.a;
    float3 ink = float3(src.rgb) / src.a;
    float coverage = src.a;
    float3 target;
    if (role < 0) {
        // Secondary label shifts each channel by +30% or -40%. Its
        // source alpha already contains the ordinary label's 60% opacity.
        coverage = min(1.0, coverage / 0.6);
        target = bg + (dark > 0.5 ? 0.30 : -0.40);
    } else {
        VibrancyProfile p = glassVibrancyProfile(role, dark);
        float3 u = dark > 0.5 ? bg : 1.0 - bg;
        float3 delta = float3(dot(p.red,u), dot(p.green,u), dot(p.blue,u));
        target = ink + (dark > 0.5 ? delta : -delta);
    }
    half4 ordinary = src + dst * (1 - src.a);
    half3 vibrant = half3(mix(bg, clamp(target, 0.0, 1.0), coverage));
    return half4(mix(ordinary.rgb, vibrant * ordinary.a, half(strength) * dst.a), ordinary.a);
})sksl"));
        if (!result.effect) throw std::runtime_error(result.errorText.c_str());
        return result.effect;
    }();
    // Stable plates reuse immutable blenders across all glyphs and frames.
    static thread_local sk_sp<SkBlender> cache[2][13];
    auto& cached = cache[dark][secondary ? 12 : index];
    if (strength == 1 && cached) {
        paint.setBlender(cached);
        return;
    }
    SkRuntimeBlendBuilder builder(runtime);
    builder.uniform("dark") = dark ? 1.f : 0.f;
    builder.uniform("strength") = strength;
    builder.uniform("role") = secondary ? -1 : index;
    auto blender = builder.makeBlender();
    if (strength == 1) cached = blender;
    paint.setBlender(std::move(blender));
}

// Share foreground blending between material children and a resting lens.
inline sk_sp<SkBlender> glassForegroundBlender(bool dark) {
    static const auto runtime=[] {
        const auto code=std::string(glassVibrancySource)+R"sksl(
uniform float dark;
half4 main(half4 source,half4 backdrop) {
    if(source.a<=0)return backdrop;
    half3 color=half3(glassVibrantColor(float3(source.rgb/max(source.a,.0001)),float3(backdrop.rgb/max(backdrop.a,.0001)),dark));
    half3 ink=mix(source.rgb,color*source.a,backdrop.a);
    return half4(ink+backdrop.rgb*(1-source.a),source.a+backdrop.a*(1-source.a));
})sksl";
        auto result=NXKit::Internal::makeRuntimeBlender(SkString(code));
        if(!result.effect)throw std::runtime_error(result.errorText.c_str());
        return result.effect;
    }();
    SkRuntimeBlendBuilder builder(runtime);builder.uniform("dark")=dark?1.f:0.f;
    return builder.makeBlender();
}
}
