#pragma once

namespace NXKit::Internal {
inline constexpr const char* glassPressLightingShader = R"SKSL(
float3 shadeGlassPress(float3 base, float2 point, float coverage) {
    float glow = clamp(interactionIntensity, 0.0, 1.0) * coverage;
    if (glow <= 0.0) return base;

    // Keep illumination in point space while the silhouette inflates or stretches.
    // Pulling spreads the light and lowers its peak.
    float spread = clamp(interactionSpread, 0.0, 1.0);
    float2 offset = point - interactionLocation;
    float radius = mix(82.0, 182.0, spread);
    float field = exp(-0.5 * dot(offset, offset) / (radius * radius));
    float shortSide = max(1.0, min(lensSize.x, lensSize.y));
    float longSide = max(lensSize.x, lensSize.y);
    float panel = smoothstep(82.0, 206.0, shortSide);
    float compactPeak = bodyMode > 0.5 ? mix(0.21, 0.28, backdropLuma)
        : (tintMode > 1.5 ? mix(0.35, 0.37, backdropLuma) : mix(0.44, 0.51, backdropLuma));
    float peak = mix(compactPeak, compactPeak * 0.19, panel)
        * mix(1.0, 2.0, interactionPanel * panel) * mix(1.0, 0.58, spread);
    float3 lit = mix(base, float3(1.0), field * peak * glow);

    // In a wide neutral platter the same light primarily lifts transmitted color.
    float platter = (bodyMode < 0.5 && tintMode < 0.5 ? 1.0 : 0.0)
        * smoothstep(160.0, 280.0, longSide) * smoothstep(2.5, 4.0, longSide / shortSide);
    if (platter > 0.0) {
        float brightest = max(base.r, max(base.g, base.b));
        float range = brightest - min(base.r, min(base.g, base.b));
        float neutral = 1.0 - smoothstep(0.01, 0.10, range);
        float light = smoothstep(0.15, 0.85, backdropLuma);
        float gain = mix(1.18 - 0.06 * brightest, 1.06, light);
        float3 transmitted = mix(float3(dot(base, float3(.2126, .7152, .0722))), base, mix(1.03, 1.06, light)) * gain;
        transmitted += float3(neutral * mix(7.0 / 255.0, 11.5 / 255.0, light));
        lit = mix(lit, mix(base, transmitted, field * glow), platter);
    }
    return lit;
}
)SKSL";
}
