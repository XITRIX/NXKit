#include <metal_stdlib>
#include <simd/simd.h>
#ifdef __clang__
#pragma clang diagnostic ignored "-Wall"
#endif
using namespace metal;
struct sampler2D {texture2d<half> tex;sampler smp;};half4 sample(sampler2D i, float2 p, float b=-0.475) { return i.tex.sample(i.smp, p, bias(b)); }half4 sample(sampler2D i, float3 p, float b=-0.475) { return i.tex.sample(i.smp, p.xy / p.z, bias(b)); }half4 sampleLod(sampler2D i, float2 p, float lod) { return i.tex.sample(i.smp, p, level(lod)); }half4 sampleLod(sampler2D i, float3 p, float lod) {return i.tex.sample(i.smp, p.xy / p.z, level(lod));}half4 sampleGrad(sampler2D i, float2 p, float2 dPdx, float2 dPdy) {return i.tex.sample(i.smp, p, gradient2d(dPdx, dPdy));}struct CombinedUniformData {
array<float2, 2> material_resolution_1;
array<float2, 2> material_lensCenter_1;
array<float2, 2> material_lensSize_1;
array<float, 2> material_cornerRadius_1;
array<float, 2> material_cornerCurve_1;
float externalShapeCoverage_1;
array<float, 2> material_maximumSampleRadius_1;
float contentScale_1;
float filterScale_1;
array<float, 2> material_interactionIntensity_1;
array<float, 2> material_interactionSpread_1;
array<float, 2> material_interactionPanel_1;
array<float2, 2> material_interactionLocation_1;
array<float, 2> material_bodyMode_1;
array<float, 2> material_tintMode_1;
array<float, 2> material_referenceAppearance_1;
array<float, 2> material_backdropLuma_1;
array<float4, 2> material_tint_1;
array<float, 2> material_nativeFaceBlack_1;
array<float3, 2> material_nativeFaceTransfer_1;
array<float4, 2> material_nativeFaceFill_1;
array<float2, 2> material_nativeFaceLuma_1;
array<float, 2> material_nativeFaceOpacity_1;
array<float3, 2> material_nativeFillOpacity_1;
array<float4, 2> material_nativeBlurDistances_1;
array<float4, 2> material_nativeBlurOpacities_1;
array<float4, 2> material_nativeRefraction_1;
array<float3, 2> material_nativeRefractionMask_1;
array<float2, 2> material_nativeSDRGradient_1;
array<float, 2> material_nativeDisplayHeadroom_1;
array<float, 2> material_nativeAccentEnabled_1;
array<float4, 2> material_nativeAccent0_1;
array<float4, 2> material_nativeAccent1_1;
array<float4, 2> material_nativeAccent2_1;
array<float3, 2> material_nativeAccentDistances_1;
array<float4, 2> material_nativeAccentTiming0_1;
array<float4, 2> material_nativeAccentTiming1_1;
array<float2, 2> material_nativeAccentTimingKnown_1;
array<float2, 2> material_nativeAccentMaskOptions_1;
array<float4, 2> material_nativeAccentFill_1;
array<float4, 2> material_nativeAccentMatrix0_1;
array<float4, 2> material_nativeAccentMatrix1_1;
array<float4, 2> material_nativeAccentMatrix2_1;
array<float4, 2> material_nativeAccentMatrix3_1;
array<float4, 2> material_nativeAccentMatrixBias_1;
array<float3, 2> material_nativeAccentMatrixOptions_1;
array<float, 2> material_nativeDispersion_1;
array<float, 2> material_nativeEdgeAbsorption_1;
array<float, 2> material_nativeTintOpacity_1;
array<float, 2> material_nativeBrightBackdropShade_1;
array<float, 2> material_nativeDarkSpecularGain_1;
array<float, 2> material_nativeBrightSpecularGain_1;
array<float, 2> material_nativeReflectionDistance_1;
array<float, 2> material_nativeReflectionSpread_1;
array<float4, 2> material_backdropPyramidRect_1;
array<float4, 2> material_backdropPyramidInfo_1;
array<float, 2> material_nativePyramidStretch_1;
array<float, 2> material_nativeMinimumBlurRadius_1;
array<float4, 2> material_nativeBlurRadii_1;
array<float4, 2> inverseX_1;
array<float4, 2> inverseY_1;
array<float4, 2> forwardX_1;
array<float4, 2> forwardY_1;
array<float4, 2> geometry_1;
array<float4, 2> outputBounds_1;
array<float, 2> itemAlpha_1;
float mergeSpacing_1;
array<float4, 2> material_cornerTop_1;
array<float4, 2> material_cornerTopCircle_1;
array<float4, 2> material_cornerRight_1;
array<float4, 2> material_cornerRightCircle_1;
array<float2, 2> material_nativeOutputDistance_1;
array<float4, 2> material_nativeShadowShape_1;
array<float2, 2> material_nativeShadowOffset_1;
array<float4, 2> material_nativeShadowTransfer_1;
array<float4, 2> material_nativeShadowFill_1;
array<float4, 2> material_nativeShadowResponse_1;
array<float4, 2> material_nativeRingShadow_1;
array<float, 2> material_nativeRingShadowOffset_1;
array<float4, 2> material_nativeBleedShape_1;
array<float4, 2> material_nativeBleedTransfer_1;
array<float2, 2> material_nativeBleedDistance_1;
array<float4, 2> material_nativeFilterHighlight_1;
array<float3, 2> material_nativeFilterHighlightColor_1;
array<float4, 2> material_nativeKeyHighlight_1;
array<float4, 2> material_nativeFillHighlight_1;
array<float4, 2> material_nativeKeyHighlightShape_1;
array<float4, 2> material_nativeFillHighlightShape_1;
array<float4, 2> material_nativeKeyHighlightColor_1;
array<float4, 2> material_nativeFillHighlightColor_1;
array<float4, 2> material_nativeHighlightResponse_1;
array<float4, 2> material_nativeHighlightMatrix0_1;
array<float4, 2> material_nativeHighlightMatrix1_1;
array<float4, 2> material_nativeHighlightMatrix2_1;
array<float4, 2> material_nativeHighlightMatrix3_1;
array<float4, 2> material_nativeHighlightMatrixBias_1;
array<float4, 2> material_nativeHighlightMatrixOptions_1;
array<float3, 2> material_nativeLightingClamp_1;
array<float, 2> material_nativeLightingDisplayHeadroom_1;
array<float4, 2> material_nativeHoldingTone_1;
array<float3, 2> material_nativeFilterOptions_1;
float4 upper2x2_2;
float2 translation_2;
float4 decalBounds_3;
float4 upper2x2_4;
float2 translation_4;
float2 invImgSize_6;
float4 subsetInsetClamp_6;
float4 upper2x2_9;
float2 translation_9;
float4 decalBounds_10;
float4 upper2x2_11;
float2 translation_11;
float2 invImgSize_13;
float4 subsetInsetClamp_13;
float4 upper2x2_16;
float2 translation_16;
float4 decalBounds_17;
float4 upper2x2_18;
float2 translation_18;
float2 invImgSize_20;
float4 subsetInsetClamp_20;
};
struct Inputs {
    uint ssboIndexVar [[user(locn0) flat]];
    float2 localCoordsVar [[user(locn1)]];
};
struct Outputs {
    half4 sk_FragColor [[color(0)]];
};
struct CombinedUniforms {
CombinedUniformData combinedUniformData[1];
};
struct IntrinsicUniforms {
float4 viewport;
float4 dstReadBounds;
};
struct Globals {
    const device CombinedUniforms* _anonInterface0;
    uint uniformSsboIndex;
    constant IntrinsicUniforms* _anonInterface1;
    sampler2D image_6;
    sampler2D image_13;
    sampler2D image_20;
    float cornerCurve_1;
    float interactionIntensity_1;
    float interactionSpread_1;
    float interactionPanel_1;
    float2 interactionLocation_1;
    array<float, 2> weights_1;
    array<float, 2> distances_1;
    float2 mergedNormal_1;
    float2 materialNormal_1;
    bool geometryBlended_1;
    float4 cornerTop_1;
    float4 cornerTopCircle_1;
    float4 cornerRight_1;
    float4 cornerRightCircle_1;
};
half4 q_Qh4f2f2Z(float2 a, float2 b, sampler2D c);
half4 q_Qh4f2f2Z(float2 a, float2 b, sampler2D c) {
return sample(c, a * b);
}
half4 sk_decal_image_3_h4f2f4(float2 b, float4 c);
half4 LocalMatrix_2_h4f2(thread Globals& _globals, float2 pos) {
float2 _5_pos = float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_2.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_2.zw) * pos + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_2;
half4 _6_e = half4(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].decalBounds_3 - _5_pos.xyxy) * half4(-1.0h, -1.0h, 1.0h, 1.0h);
_6_e = saturate(_6_e + 0.5h);
float4 _7_c = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].subsetInsetClamp_6;
return (((_6_e.x * _6_e.y) * _6_e.z) * _6_e.w) * q_Qh4f2f2Z(clamp(float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_4.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_4.zw) * _5_pos + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_4, _7_c.xy, _7_c.zw), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].invImgSize_6, _globals.image_6);
}
half4 sk_decal_image_10_h4f2f4(float2 b, float4 c);
half4 sk_decal_image_17_h4f2f4(float2 b, float4 c);
float circularBoxSDF_1_ff2f2f(float2 p, float2 halfDim, float r);
float3 continuousOctant_1_f3f2f4f4(float2 p, float4 se, float4 circle);
float3 continuousCornerSample_1_f3f2f2(thread Globals& _globals, float2 p, float2 halfDim);
float2 lensNormalDirection_1_f2f2f2f(thread Globals& _globals, float2 p, float2 halfDim, float r);
float3 roundedBoxSample_1_f3f2f2f(thread Globals& _globals, float2 p, float2 halfDim, float r);
float3 itemDistance0_1_f3f2(float2 xy);
float3 itemDistance1_1_f3f2(float2 xy);
float mergeGeometry_1_ff2b(thread Globals& _globals, float2 xy, bool record);
void materialOwnership_1_v();
float2 groupXY_material0_1_f2f2(thread Globals& _globals, float2 xy);
half4 groupBackdrop_material0_1_h4f2(thread Globals& _globals, float2 xy);
half4 groupSharp_material0_1_h4f2(thread Globals& _globals, float2 xy);
float nativeLightingAA_material0_1_f();
float nativeLightingHeadroom_material0_1_f(thread Globals& _globals);
float nativeLightingLuma_material0_1_ff3(float3 c);
float3 nativeLightingUnpremul_material0_1_f3h4(half4 c);
float nativeGlassOutputCoverage_material0_1_ff(thread Globals& _globals, float sdf);
float3 nativeLightingTransfer_material0_1_f3f3fff(float3 c, float black, float white, float saturation);
float3 nativeLightingClampColor_material0_1_f3f3ff(float3 c, float limit, float preserveHue);
float nativeLightingErfc_material0_1_ff(float valueInput);
float nativeLightingRingAlpha_material0_1_ffff2(thread Globals& _globals, float sdf, float shiftedRingSDF, float2 normal);
half4 nativeLightingOver_material0_1_h4h4h4(half4 foreground, half4 background);
float nativeLightingBias_material0_1_fff(float coverage, float amount);
float nativeLightingSDFBand_material0_1_fffff2(thread Globals& _globals, float sdf, float height, float curvature, float2 normal);
float nativeLightingSDFDirection_material0_1_ff2ff(float2 normal, float angle, float spread);
float nativeGlassFilterHighlight_material0_1_fff2f(thread Globals& _globals, float sdf, float2 normal, float localScale);
half4 nativeGlassHoldingTone_material0_1_h4fh4(thread Globals& _globals, float sdf, half4 material);
half4 nativeGlassBackgroundFinalize_material0_1_h4fh4h4h3ff2f(float sdf, half4 material, half4 original, half3 exteriorFace, float faceOpacity, float2 normal, float localScale);
half4 nativeGlassExterior_material0_1_h4ffff2h4h4h4(thread Globals& _globals, float sdf, float shiftedShadowSDF, float shiftedRingSDF, float2 normal, half4 backdrop, half4 blurredBackdrop, half4 bleedBackdrop);
float nativeGlassBleedEdge_material0_1_ff(thread Globals& _globals, float sdf);
half3 nativeGlassBleed_material0_1_h3fh3h4(float sdf, half3 body, half4 bleedBackdrop);
half4 nativeGlassRingComposite_material0_1_h4fff2fh4(float sdf, float shiftedRingSDF, float2 normal, float fieldAlpha, half4 material);
float4 nativeLightingHighlightMatrix_material0_1_f4f4(float4 c);
half3 nativeGlassHighlight_material0_1_h3ff2f2h3(thread Globals& _globals, float sdf, float2 localNormal, float2 globalNormal, half3 backdrop);
float3 shadeGlassPress_material0_1_f3f3f2f(thread Globals& _globals, float3 base, float2 point, float coverage);
float2 nativeSampleXY_material0_1_f2f2f2(thread Globals& _globals, float2 origin, float2 target);
float2 nativeSamplingWorld_material0_1_f2f2(float2 xy);
float nativeRadiusLOD_material0_1_ff(thread Globals& _globals, float radius);
float2 nativePyramidPosition_material0_1_f2f2f(thread Globals& _globals, float2 worldXY, float level);
half4 nativePyramidAt_material0_1_h4f2f(thread Globals& _globals, float2 worldXY, float lod);
half4 nativeAtRadius_material0_1_h4f2f2f(thread Globals& _globals, float2 origin, float2 target, float radius);
half4 nativeSharp_material0_1_h4f2f2(float2 origin, float2 target);
half4 nativeBleed_material0_1_h4f2f2(float2 origin, float2 target);
half4 nativeShadow_material0_1_h4f2f2(float2 origin, float2 target);
float3 nativeUnpremul_material0_1_f3h4(half4 p);
float nativeLinearRamp_material0_1_ffff(float x, float a, float b);
float nativeBlurCoverage_material0_1_ff(thread Globals& _globals, float d);
float3 nativeFace_material0_1_f3f3f(thread Globals& _globals, float3 color, float sdf);
float4 nativeAccentMatrix_material0_1_f4f4(float4 color);
float nativeCubic_material0_1_ffff(float t, float p1, float p2);
float nativeTiming_material0_1_fff4f(float x, float4 control, float known);
float4 nativeGradientColor_material0_1_f4f(thread Globals& _globals, float d);
float nativeBevel_material0_1_ffff(float _0_distance, float height, float radius);
half4 nativeGlassBackgroundBody_material0_1_h4f2ff2f(thread Globals& _globals, float2 xy, float sdf, float2 normal, float radius);
half4 nativeGlassDecorate_material0_1_h4f2ff2f2fh4f(float2 xy, float sdf, float2 normal, float2 worldNormal, float radius, half4 material, float surfaceCoverage);
half4 nativeGlassSurface_material0_1_h4f2ff2f2fffh4ffb(float2 xy, float sdf, float2 normal, float2 worldNormal, float radius, float shadowSDF, float ringSDF, half4 original, float coverage, float localScale, bool readSharp);
half4 nativeGlassSurface_material0_1_h4f2ff2f2fffh4ff(float2 xy, float sdf, float2 normal, float2 worldNormal, float radius, float shadowSDF, float ringSDF, half4 original, float coverage, float localScale);
float2 groupXY_material1_1_f2f2(thread Globals& _globals, float2 xy);
half4 groupBackdrop_material1_1_h4f2(thread Globals& _globals, float2 xy);
half4 groupSharp_material1_1_h4f2(thread Globals& _globals, float2 xy);
float nativeLightingAA_material1_1_f();
float nativeLightingHeadroom_material1_1_f(thread Globals& _globals);
float nativeLightingLuma_material1_1_ff3(float3 c);
float3 nativeLightingUnpremul_material1_1_f3h4(half4 c);
float nativeGlassOutputCoverage_material1_1_ff(thread Globals& _globals, float sdf);
float3 nativeLightingTransfer_material1_1_f3f3fff(float3 c, float black, float white, float saturation);
float3 nativeLightingClampColor_material1_1_f3f3ff(float3 c, float limit, float preserveHue);
float nativeLightingErfc_material1_1_ff(float valueInput);
float nativeLightingRingAlpha_material1_1_ffff2(thread Globals& _globals, float sdf, float shiftedRingSDF, float2 normal);
half4 nativeLightingOver_material1_1_h4h4h4(half4 foreground, half4 background);
float nativeLightingBias_material1_1_fff(float coverage, float amount);
float nativeLightingSDFBand_material1_1_fffff2(thread Globals& _globals, float sdf, float height, float curvature, float2 normal);
float nativeLightingSDFDirection_material1_1_ff2ff(float2 normal, float angle, float spread);
float nativeGlassFilterHighlight_material1_1_fff2f(thread Globals& _globals, float sdf, float2 normal, float localScale);
half4 nativeGlassHoldingTone_material1_1_h4fh4(thread Globals& _globals, float sdf, half4 material);
half4 nativeGlassBackgroundFinalize_material1_1_h4fh4h4h3ff2f(float sdf, half4 material, half4 original, half3 exteriorFace, float faceOpacity, float2 normal, float localScale);
half4 nativeGlassExterior_material1_1_h4ffff2h4h4h4(thread Globals& _globals, float sdf, float shiftedShadowSDF, float shiftedRingSDF, float2 normal, half4 backdrop, half4 blurredBackdrop, half4 bleedBackdrop);
float nativeGlassBleedEdge_material1_1_ff(thread Globals& _globals, float sdf);
half3 nativeGlassBleed_material1_1_h3fh3h4(float sdf, half3 body, half4 bleedBackdrop);
half4 nativeGlassRingComposite_material1_1_h4fff2fh4(float sdf, float shiftedRingSDF, float2 normal, float fieldAlpha, half4 material);
float4 nativeLightingHighlightMatrix_material1_1_f4f4(float4 c);
half3 nativeGlassHighlight_material1_1_h3ff2f2h3(thread Globals& _globals, float sdf, float2 localNormal, float2 globalNormal, half3 backdrop);
float3 shadeGlassPress_material1_1_f3f3f2f(thread Globals& _globals, float3 base, float2 point, float coverage);
float2 nativeSampleXY_material1_1_f2f2f2(thread Globals& _globals, float2 origin, float2 target);
float2 nativeSamplingWorld_material1_1_f2f2(float2 xy);
float nativeRadiusLOD_material1_1_ff(thread Globals& _globals, float radius);
float2 nativePyramidPosition_material1_1_f2f2f(thread Globals& _globals, float2 worldXY, float level);
half4 nativePyramidAt_material1_1_h4f2f(thread Globals& _globals, float2 worldXY, float lod);
half4 nativeAtRadius_material1_1_h4f2f2f(thread Globals& _globals, float2 origin, float2 target, float radius);
half4 nativeSharp_material1_1_h4f2f2(float2 origin, float2 target);
half4 nativeBleed_material1_1_h4f2f2(float2 origin, float2 target);
half4 nativeShadow_material1_1_h4f2f2(float2 origin, float2 target);
float3 nativeUnpremul_material1_1_f3h4(half4 p);
float nativeLinearRamp_material1_1_ffff(float x, float a, float b);
float nativeBlurCoverage_material1_1_ff(thread Globals& _globals, float d);
float3 nativeFace_material1_1_f3f3f(thread Globals& _globals, float3 color, float sdf);
float4 nativeAccentMatrix_material1_1_f4f4(float4 color);
float nativeCubic_material1_1_ffff(float t, float p1, float p2);
float nativeTiming_material1_1_fff4f(float x, float4 control, float known);
float4 nativeGradientColor_material1_1_f4f(thread Globals& _globals, float d);
float nativeBevel_material1_1_ffff(float _0_distance, float height, float radius);
half4 nativeGlassBackgroundBody_material1_1_h4f2ff2f(thread Globals& _globals, float2 xy, float sdf, float2 normal, float radius);
half4 nativeGlassDecorate_material1_1_h4f2ff2f2fh4f(float2 xy, float sdf, float2 normal, float2 worldNormal, float radius, half4 material, float surfaceCoverage);
half4 nativeGlassSurface_material1_1_h4f2ff2f2fffh4ffb(float2 xy, float sdf, float2 normal, float2 worldNormal, float radius, float shadowSDF, float ringSDF, half4 original, float coverage, float localScale, bool readSharp);
half4 nativeGlassSurface_material1_1_h4f2ff2f2fffh4ff(float2 xy, float sdf, float2 normal, float2 worldNormal, float radius, float shadowSDF, float ringSDF, half4 original, float coverage, float localScale);
float circularBoxSDF_1_ff2f2f(float2 p, float2 halfDim, float r) {
float2 q = (abs(p) - halfDim) + r;
return (length(max(q, 0.0)) + min(max(q.x, q.y), 0.0)) - r;
}
float3 continuousOctant_1_f3f2f4f4(float2 p, float4 se, float4 circle) {
float2 radial = p - circle.xy;
float2 join = se.zw - circle.xy;
if (radial.x * join.y - radial.y * join.x > 0.0) {
float len = length(radial);
return float3(len - circle.z, radial / max(len, 1e-06));
}
float m = max(max(p.x, p.y), 1e-06);
float norm = m * powr(powr(p.x / m, se.y) + powr(p.y / m, se.y), 1.0 / se.y);
float2 gradient = powr(p / max(norm, 1e-06), float2(se.y - 1.0));
float magnitude = max(length(gradient), 1e-06);
return float3((norm - se.x) / magnitude, gradient / magnitude);
}
float3 continuousCornerSample_1_f3f2f2(thread Globals& _globals, float2 p, float2 halfDim) {
float2 q = abs(p);
float c = halfDim.x - halfDim.y;
float3 result;
if (q.y + c >= q.x) result = continuousOctant_1_f3f2f4f4(float2(q.x, q.y + c), _globals.cornerTop_1, _globals.cornerTopCircle_1); else {
result = continuousOctant_1_f3f2f4f4(float2(q.y, q.x - c), _globals.cornerRight_1, _globals.cornerRightCircle_1);
result.yz = result.zy;
}
float2 direction = float2(float(p.x >= 0.0 ? 1.0 : -1.0), float(p.y >= 0.0 ? 1.0 : -1.0));
result.yz = result.yz * direction;
return result;
}
float2 lensNormalDirection_1_f2f2f2f(thread Globals& _globals, float2 p, float2 halfDim, float r) {
if ((halfDim.x == halfDim.y && r == halfDim.x) && dot(p, p) > 1e-06) {
float len = length(p);
return len == 0.0 && (_globals.cornerCurve_1 < 0.5 || r <= 0.0) ? float2(0.0, 1.0) : p / max(len, 1e-06);
}
if (_globals.cornerCurve_1 > 0.5 && r > 0.0) return continuousCornerSample_1_f3f2f2(_globals, p, halfDim).yz;
float2 q = (abs(p) - halfDim) + r;
float2 direction = float2(float(p.x >= 0.0 ? 1.0 : -1.0), float(p.y >= 0.0 ? 1.0 : -1.0));
if (max(q.x, q.y) > 0.0) {
float2 n = max(q, 0.0);
return (direction * n) / max(length(n), 1e-06);
}
return q.x > q.y ? float2(direction.x, 0.0) : float2(0.0, direction.y);
}
float3 roundedBoxSample_1_f3f2f2f(thread Globals& _globals, float2 p, float2 halfDim, float r) {
if ((halfDim.x == halfDim.y && r == halfDim.x) && dot(p, p) > 1e-06) {
float len = length(p);
float2 normal = len == 0.0 && (_globals.cornerCurve_1 < 0.5 || r <= 0.0) ? float2(0.0, 1.0) : p / max(len, 1e-06);
return float3(len - r, normal);
}
if (_globals.cornerCurve_1 > 0.5 && r > 0.0) return continuousCornerSample_1_f3f2f2(_globals, p, halfDim);
return float3(circularBoxSDF_1_ff2f2f(p, halfDim, r), lensNormalDirection_1_f2f2f2f(_globals, p, halfDim, r));
}
float mergeGeometry_1_ff2b(thread Globals& _globals, float2 xy, bool record) {
float4 _24_g = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].geometry_1[0];
float2 _25_p = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[0].xyz, float3(xy, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[0].xyz, float3(xy, 1.0))) - _24_g.xy * 0.5;
_globals.cornerCurve_1 = _24_g.w;
_globals.cornerTop_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerTop_1[0];
_globals.cornerTopCircle_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerTopCircle_1[0];
_globals.cornerRight_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerRight_1[0];
_globals.cornerRightCircle_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerRightCircle_1[0];
float _26_r = min(_24_g.z, min(_24_g.x, _24_g.y) * 0.5);
float3 _27_surface = roundedBoxSample_1_f3f2f2f(_globals, _25_p, _24_g.xy * 0.5, _26_r);
float _28_d = _27_surface.x;
float2 _29_n = _27_surface.yz;
float2 _30_gradient = float2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[0].x * _29_n.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[0].x * _29_n.y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[0].y * _29_n.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[0].y * _29_n.y);
float _31_magnitude = max(length(_30_gradient), 0.0001);
float3 first = float3(_28_d / _31_magnitude, _30_gradient / _31_magnitude);
float d = first.x;
_globals.mergedNormal_1 = first.yz;
if (record) {
_globals.weights_1[0] = 1.0;
_globals.distances_1[0] = d;
_globals.geometryBlended_1 = false;
}
{
float4 _32_g = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].geometry_1[1];
float2 _33_p = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[1].xyz, float3(xy, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[1].xyz, float3(xy, 1.0))) - _32_g.xy * 0.5;
_globals.cornerCurve_1 = _32_g.w;
_globals.cornerTop_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerTop_1[1];
_globals.cornerTopCircle_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerTopCircle_1[1];
_globals.cornerRight_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerRight_1[1];
_globals.cornerRightCircle_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerRightCircle_1[1];
float _34_r = min(_32_g.z, min(_32_g.x, _32_g.y) * 0.5);
float3 _35_surface = roundedBoxSample_1_f3f2f2f(_globals, _33_p, _32_g.xy * 0.5, _34_r);
float _36_d = _35_surface.x;
float2 _37_n = _35_surface.yz;
float2 _38_gradient = float2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[1].x * _37_n.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[1].x * _37_n.y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[1].y * _37_n.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[1].y * _37_n.y);
float _39_magnitude = max(length(_38_gradient), 0.0001);
float3 item = float3(_36_d / _39_magnitude, _38_gradient / _39_magnitude);
float other = item.x;
if (record) _globals.distances_1[1] = other;
float k = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].mergeSpacing_1 * clamp(0.5 - 0.5 * dot(item.yz, _globals.mergedNormal_1 / max(length(_globals.mergedNormal_1), 0.0001)), 0.0, 1.0);
float h = k > 0.0001 ? clamp(0.5 + (0.5 * (other - d)) / k, 0.0, 1.0) : float(d <= other);
if (record) _globals.weights_1[0] *= h;
if (record) {
_globals.weights_1[1] = 1.0 - h;
_globals.geometryBlended_1 = _globals.geometryBlended_1 || h > 0.0 && h < 1.0;
}
_globals.mergedNormal_1 = mix(item.yz, _globals.mergedNormal_1, h);
d = mix(other, d, h) - (k * h) * (1.0 - h);
}
return d;
}
float2 groupXY_material0_1_f2f2(thread Globals& _globals, float2 xy) {
float3 p = float3(xy / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].filterScale_1, 1.0), 1.0);
return float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[0].xyz, p), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[0].xyz, p)) * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].filterScale_1, 1.0);
}
half4 groupBackdrop_material0_1_h4f2(thread Globals& _globals, float2 xy) {
float2 p = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[0].w < 0.0 ? groupXY_material0_1_f2f2(_globals, xy) : xy;
float2 _40_pos = float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_9.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_9.zw) * p + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_9;
half4 _41_e = half4(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].decalBounds_10 - _40_pos.xyxy) * half4(-1.0h, -1.0h, 1.0h, 1.0h);
_41_e = saturate(_41_e + 0.5h);
float4 _42_c = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].subsetInsetClamp_13;
return (((_41_e.x * _41_e.y) * _41_e.z) * _41_e.w) * q_Qh4f2f2Z(clamp(float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_11.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_11.zw) * _40_pos + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_11, _42_c.xy, _42_c.zw), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].invImgSize_13, _globals.image_13);
}
half4 groupSharp_material0_1_h4f2(thread Globals& _globals, float2 xy) {
return LocalMatrix_2_h4f2(_globals, groupXY_material0_1_f2f2(_globals, xy));
}
float nativeLightingHeadroom_material0_1_f(thread Globals& _globals) {
return min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[0].z, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingDisplayHeadroom_1[0]);
}
float nativeGlassOutputCoverage_material0_1_ff(thread Globals& _globals, float sdf) {
float aa = 0.5 / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0);
return smoothstep(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeOutputDistance_1[0].x - aa, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeOutputDistance_1[0].x + aa, sdf) * (1.0 - smoothstep(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeOutputDistance_1[0].y - aa, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeOutputDistance_1[0].y + aa, sdf));
}
float3 nativeLightingClampColor_material0_1_f3f3ff(float3 c, float limit, float preserveHue) {
if (limit <= 0.0) return c;
if (preserveHue > 0.5) {
float maximum = max(max(c.x, c.y), c.z);
return maximum > limit ? c * (limit / maximum) : c;
}
return clamp(c, float3(-0.75), float3(limit));
}
float nativeLightingErfc_material0_1_ff(float valueInput) {
half x = half(clamp(valueInput, -2.0, 2.0));
half square = x * x;
half value = 0.002954483h * square + -0.0344543457h;
value = value * square + 0.168212891h;
value = value * square + -0.5605469h;
return clamp(float(value * x + 0.5h), 0.0, 1.0);
}
float nativeLightingRingAlpha_material0_1_ffff2(thread Globals& _globals, float sdf, float shiftedRingSDF, float2 normal) {
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[0].w <= 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[0].y <= 0.0) return 0.0;
float inverseRadius = 1.0 / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[0].x, 1e-06);
float start = (shiftedRingSDF * inverseRadius) * 0.707106769;
float finish = ((shiftedRingSDF + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[0].y) * inverseRadius) * 0.707106769;
if (finish <= -2.0 || start >= 2.0) return 0.0;
float ring = clamp(nativeLightingErfc_material0_1_ff(start) - nativeLightingErfc_material0_1_ff(finish), 0.0, 1.0);
float width = max((abs(normal.x) + abs(normal.y)) / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0001);
float coverage = clamp(0.5 - sdf / width, 0.0, 1.0);
return (ring * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[0].w) * mix(1.0, coverage, clamp(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[0].z, 0.0, 1.0));
}
float nativeLightingBias_material0_1_fff(float coverage, float amount) {
amount = clamp(amount, 0.0, 1.0);
if (amount <= 0.0 || coverage <= 0.0) return 0.0;
float coefficient = 1.0 / max(amount, 1e-06) - 2.0;
return coverage / max(1.0 + coefficient * (1.0 - coverage), 1e-06);
}
float nativeLightingSDFBand_material0_1_fffff2(thread Globals& _globals, float sdf, float height, float curvature, float2 normal) {
if (height <= 0.0) return 0.0;
float depth = -sdf;
if (depth < -5.0) return 0.0;
float t = clamp(depth / height, 0.0, 1.0);
if (t >= 1.0) return 0.0;
float shape = mix(1.0, 1.0 - t, curvature);
float width = max((abs(normal.x) + abs(normal.y)) / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0001);
return (shape * clamp(depth / width + 0.5, 0.0, 1.0)) * clamp((height - depth) / width + 0.5, 0.0, 1.0);
}
float nativeLightingSDFDirection_material0_1_ff2ff(float2 normal, float angle, float spread) {
float threshold = cos(clamp(abs(spread), 0.0001, 3.14159274));
float cosine = dot(normal, float2(cos(angle - 1.57079637), sin(angle - 1.57079637)));
return clamp((cosine - threshold) / max(1.0 - threshold, 1e-06), 0.0, 1.0);
}
float nativeGlassFilterHighlight_material0_1_fff2f(thread Globals& _globals, float sdf, float2 normal, float localScale) {
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[0].x <= 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[0].z <= 0.0) return 0.0;
float2 localNormal = (normal * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0)) / max(localScale, 1.0);
float band;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterOptions_1[0].z > 0.5) {
float width = max((abs(localNormal.x) + abs(localNormal.y)) / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0001);
float coverage = clamp(0.5 - sdf / width, 0.0, 1.0);
float depth = -(sdf + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[0].x);
band = (1.0 - coverage) * clamp(depth / width + 0.5, 0.0, 1.0);
} else {
band = nativeLightingSDFBand_material0_1_fffff2(_globals, sdf + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[0].z, 0.75, localNormal);
}
if (band <= 0.0) return 0.0;
float spread = nativeLightingHeadroom_material0_1_f(_globals) <= 1.0 ? _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[0].z : _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[0].w;
float threshold = cos(clamp(abs(spread), 0.0001, 3.14159274));
float cosine = dot(normal, float2(sin(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[0].y), -cos(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[0].y)));
float2 angular = clamp((float2(cosine, -cosine) - threshold) / max(1.0 - threshold, 1e-06), 0.0, 1.0);
return nativeLightingBias_material0_1_fff(band * angular.x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[0].x) + nativeLightingBias_material0_1_fff(band * angular.y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[0].x);
}
half4 nativeGlassHoldingTone_material0_1_h4fh4(thread Globals& _globals, float sdf, half4 material) {
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[0].x <= 0.0) return material;
float span = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[0].w - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[0].z;
float progress = abs(span) > 1e-06 ? clamp((sdf - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[0].z) / span, 0.0, 1.0) : 0.0;
float weight = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[0].x * (1.0 - progress);
float alpha = clamp(float(material.w), 0.0, 1.0);
float3 target = ((float3(material.xyz) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[0].y) * alpha) / max(float(material.w), 1e-06);
return mix(material, half4(half3(target), half(alpha)), half(weight));
}
half4 nativeGlassExterior_material0_1_h4ffff2h4h4h4(thread Globals& _globals, float sdf, float shiftedShadowSDF, float shiftedRingSDF, float2 normal, half4 backdrop, half4 blurredBackdrop, half4 bleedBackdrop) {
float outputMask = nativeGlassOutputCoverage_material0_1_ff(_globals, sdf);
if (outputMask <= 0.0) return half4(0.0h);
float3 shadowSource = float3(blurredBackdrop.xyz) / max(float(blurredBackdrop.w), 1e-06);
half4 result = half4(0.0h);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[0].w > 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[0].w > 0.0) {
float coverage = nativeLightingErfc_material0_1_ff(shiftedShadowSDF / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[0].x, 1e-06));
float sourceLuma = dot(shadowSource, float3(0.2126, 0.7152, 0.0722));
float3 linear = (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowTransfer_1[0].y - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowTransfer_1[0].x) * float3(sourceLuma) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowTransfer_1[0].z * (shadowSource - float3(sourceLuma));
float fillAlpha = clamp(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowFill_1[0].w, 0.0, 1.0);
float3 bias = float3(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowTransfer_1[0].x) * (1.0 - fillAlpha) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowFill_1[0].xyz * fillAlpha;
float contribution = clamp(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[0].z, 0.0, 1.0);
float3 transformed = (linear * (1.0 - fillAlpha)) * contribution + bias;
float nativeAlpha = mix(fillAlpha, 1.0, contribution);
float opacity = clamp(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[0].w, 0.0, 1.0);
float alpha = (coverage * opacity) * nativeAlpha;
transformed /= max(nativeAlpha, 1e-06);
result = half4(half3(transformed * alpha), half(alpha));
}
return result * half(outputMask);
}
float nativeGlassBleedEdge_material0_1_ff(thread Globals& _globals, float sdf) {
if (sdf > 0.5 / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0) || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[0].w <= 0.0) return 0.0;
float span = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedDistance_1[0].y - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedDistance_1[0].x;
return abs(span) > 1e-06 ? clamp((sdf - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedDistance_1[0].x) / span, 0.0, 1.0) : float(sdf <= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedDistance_1[0].x);
}
half3 nativeGlassHighlight_material0_1_h3ff2f2h3(thread Globals& _globals, float sdf, float2 localNormal, float2 globalNormal, half3 backdrop) {
float3 color = float3(backdrop);
float2 normal = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[0].w > 0.5 ? globalNormal : localNormal;
float norm = length(normal);
if (norm > 1e-05) normal /= norm;
float keyHeight = max(0.0, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[0].y * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlightShape_1[0].x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlightShape_1[0].y);
float fillHeight = max(0.0, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[0].y * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlightShape_1[0].x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlightShape_1[0].y);
float keySpread = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[0].w * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlightShape_1[0].z + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlightShape_1[0].w;
float fillSpread = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[0].w * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlightShape_1[0].z + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlightShape_1[0].w;
float curvature = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[0].x;
float key = 0.0;
float fill = 0.0;
float localSDF = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[0].w > 0.5 ? sdf / max(norm, 1e-06) : sdf;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[0].z > 0.0) {
float primary = nativeLightingSDFBand_material0_1_fffff2(_globals, localSDF, keyHeight, curvature, normal);
float diffuse = nativeLightingSDFBand_material0_1_fffff2(_globals, localSDF, keyHeight * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixOptions_1[0].w, 1.0, normal);
if (primary > 0.0) primary *= nativeLightingSDFDirection_material0_1_ff2ff(normal, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[0].x, keySpread);
if (diffuse > 0.0) diffuse *= nativeLightingSDFDirection_material0_1_ff2ff(normal, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[0].x, keySpread * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[0].z);
key = nativeLightingBias_material0_1_fff(primary, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[0].z) + nativeLightingBias_material0_1_fff(diffuse, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[0].z * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[0].y);
}
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[0].z > 0.0) {
float primary = nativeLightingSDFBand_material0_1_fffff2(_globals, localSDF, fillHeight, curvature, normal);
float diffuse = nativeLightingSDFBand_material0_1_fffff2(_globals, localSDF, fillHeight * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixOptions_1[0].w, 1.0, normal);
if (primary > 0.0) primary *= nativeLightingSDFDirection_material0_1_ff2ff(normal, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[0].x, fillSpread);
if (diffuse > 0.0) diffuse *= nativeLightingSDFDirection_material0_1_ff2ff(normal, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[0].x, fillSpread * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[0].z);
fill = nativeLightingBias_material0_1_fff(primary, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[0].z) + nativeLightingBias_material0_1_fff(diffuse, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[0].z * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[0].y);
}
float3 unlitColor = color;
float coverage = key * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlightColor_1[0].w + fill * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlightColor_1[0].w;
if (coverage == 0.0) return half3(nativeLightingClampColor_material0_1_f3f3ff(unlitColor, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[0].x, nativeLightingHeadroom_material0_1_f(_globals)), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[0].y));
float4 _47_c = float4(unlitColor, 1.0);
float4 _48_result = float4(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix0_1[0], _47_c), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix1_1[0], _47_c), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix2_1[0], _47_c), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix3_1[0], _47_c)) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixBias_1[0];
_48_result.xyz = nativeLightingClampColor_material0_1_f3f3ff(_48_result.xyz, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixOptions_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixOptions_1[0].y);
float4 transformed = _48_result;
coverage *= clamp(transformed.w, 0.0, 1.0);
color = unlitColor + coverage * (transformed.xyz - unlitColor);
return half3(nativeLightingClampColor_material0_1_f3f3ff(color, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[0].x, nativeLightingHeadroom_material0_1_f(_globals)), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[0].y));
}
float3 shadeGlassPress_material0_1_f3f3f2f(thread Globals& _globals, float3 base, float2 point, float coverage) {
float glow = clamp(_globals.interactionIntensity_1, 0.0, 1.0) * coverage;
if (glow <= 0.0) return base;
float spread = clamp(_globals.interactionSpread_1, 0.0, 1.0);
float2 offset = point - _globals.interactionLocation_1;
float radius = mix(82.0, 182.0, spread);
float field = exp((-0.5 * dot(offset, offset)) / (radius * radius));
float shortSide = max(1.0, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[0].y));
float longSide = max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[0].y);
float panel = smoothstep(82.0, 206.0, shortSide);
float compactPeak = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_bodyMode_1[0] > 0.5 ? mix(0.21, 0.28, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropLuma_1[0]) : (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[0] > 1.5 ? mix(0.35, 0.37, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropLuma_1[0]) : mix(0.44, 0.51, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropLuma_1[0]));
float peak = (mix(compactPeak, compactPeak * 0.19, panel) * mix(1.0, 2.0, _globals.interactionPanel_1 * panel)) * mix(1.0, 0.58, spread);
float3 lit = mix(base, float3(1.0), (field * peak) * glow);
float platter = (float(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_bodyMode_1[0] < 0.5 && _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[0] < 0.5) * smoothstep(160.0, 280.0, longSide)) * smoothstep(2.5, 4.0, longSide / shortSide);
if (platter > 0.0) {
float brightest = max(base.x, max(base.y, base.z));
float range = brightest - min(base.x, min(base.y, base.z));
float neutral = 1.0 - smoothstep(0.01, 0.1, range);
float light = smoothstep(0.15, 0.85, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropLuma_1[0]);
float gain = mix(1.18 - 0.06 * brightest, 1.06, light);
float3 transmitted = mix(float3(dot(base, float3(0.2126, 0.7152, 0.0722))), base, mix(1.03, 1.06, light)) * gain;
transmitted += float3(neutral * mix(0.02745098, 0.04509804, light));
lit = mix(lit, mix(base, transmitted, field * glow), platter);
}
return lit;
}
float2 nativeSampleXY_material0_1_f2f2f2(thread Globals& _globals, float2 origin, float2 target) {
float2 offset = target - origin;
return (origin + offset * min(1.0, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_maximumSampleRadius_1[0] / max(length(offset), 0.0001))) * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].filterScale_1, 1.0);
}
float nativeRadiusLOD_material0_1_ff(thread Globals& _globals, float radius) {
float r = (((max(radius, 0.0) * 1.6) * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].filterScale_1, 1.0)) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[0].z) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativePyramidStretch_1[0];
float minRadius = (((_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeMinimumBlurRadius_1[0] * 1.6) * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].filterScale_1, 1.0)) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[0].z) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativePyramidStretch_1[0];
float base = float(minRadius >= 2.0);
r *= float(base > 0.5 ? 0.5 : 1.0);
return base + max(0.0, log2(r < 2.0 ? 1.0 + r * 0.5 : r));
}
float2 nativePyramidPosition_material0_1_f2f2f(thread Globals& _globals, float2 worldXY, float level) {
float divisor = exp2(level);
float width = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[0].x;
float height = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[0].y;
float2 tile = float2(1.0);
if (level > 0.5) {
tile.x = width + 3.0;
tile.y = tile.y + (height * (1.0 - 2.0 / divisor) + 2.0 * (level - 1.0));
}
float2 size = float2(width, height) / divisor;
float2 p = (worldXY * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[0].z - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidRect_1[0].xy) / divisor;
return tile + clamp(p, float2(0.5), max(size - 0.5, float2(0.5)));
}
half4 nativePyramidAt_material0_1_h4f2f(thread Globals& _globals, float2 worldXY, float lod) {
lod = clamp(lod, 0.0, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[0].w);
float first = floor(lod);
float second = min(first + 1.0, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[0].w);
half4 low = groupBackdrop_material0_1_h4f2(_globals, nativePyramidPosition_material0_1_f2f2f(_globals, worldXY, first));
if (fract(lod) == 0.0 || first == second) return low;
return mix(low, groupBackdrop_material0_1_h4f2(_globals, nativePyramidPosition_material0_1_f2f2f(_globals, worldXY, second)), half(fract(lod)));
}
half4 nativeAtRadius_material0_1_h4f2f2f(thread Globals& _globals, float2 origin, float2 target, float radius) {
float2 sampleXY = nativeSampleXY_material0_1_f2f2f2(_globals, origin, target);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[0].w < 0.0) return radius > 0.0 ? groupBackdrop_material0_1_h4f2(_globals, sampleXY) : groupSharp_material0_1_h4f2(_globals, sampleXY);
return nativePyramidAt_material0_1_h4f2f(_globals, groupXY_material0_1_f2f2(_globals, sampleXY), nativeRadiusLOD_material0_1_ff(_globals, radius));
}
float3 nativeUnpremul_material0_1_f3h4(half4 p) {
return float3(p.xyz) / max(float(p.w), 1e-06);
}
float nativeLinearRamp_material0_1_ffff(float x, float a, float b) {
return abs(b - a) < 1e-05 ? step(a, x) : clamp((x - a) / (b - a), 0.0, 1.0);
}
float nativeBlurCoverage_material0_1_ff(thread Globals& _globals, float d) {
return ((_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[0].x + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[0].y - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[0].x) * nativeLinearRamp_material0_1_ffff(d, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[0].y)) + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[0].z - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[0].y) * nativeLinearRamp_material0_1_ffff(d, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[0].y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[0].z)) + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[0].w - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[0].z) * nativeLinearRamp_material0_1_ffff(d, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[0].z, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[0].w);
}
float3 nativeFace_material0_1_f3f3f(thread Globals& _globals, float3 color, float sdf) {
float luma = dot(color, float3(0.2126, 0.7152, 0.0722));
float sdr = 1.0 - step(1.00001, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[0]);
float maxLuma = mix(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceLuma_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceLuma_1[0].y, sdr);
float compression = clamp(1.0 + (maxLuma - 1.0) * luma, 0.0, 1.0);
float qLuma = luma * compression;
float3 q = float3(qLuma) + (color * compression - float3(qLuma)) * (1.0 + 0.3 * (1.0 - compression));
float3 result = (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceBlack_1[0] + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceTransfer_1[0].x - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceBlack_1[0]) * qLuma) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceTransfer_1[0].y * (q - float3(qLuma));
result = mix(result, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceFill_1[0].xyz, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceFill_1[0].w);
return result;
}
float nativeCubic_material0_1_ffff(float t, float p1, float p2) {
float u = 1.0 - t;
return ((((3.0 * u) * u) * t) * p1 + (((3.0 * u) * t) * t) * p2) + (t * t) * t;
}
float nativeTiming_material0_1_fff4f(float x, float4 control, float known) {
if (x <= 0.0 || x >= 1.0) return clamp(x, 0.0, 1.0);
if (known < 0.5) return x;
float low = 0.0;
float high = 1.0;
float t = x;
for (int i = 0;i < 14; ++i) {
float value = nativeCubic_material0_1_ffff(t, control.x, control.z);
if (value < x) low = t; else high = t;
t = (low + high) * 0.5;
}
return nativeCubic_material0_1_ffff(t, control.y, control.w);
}
float4 nativeGradientColor_material0_1_f4f(thread Globals& _globals, float d) {
float4 a = d < _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[0].y ? _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccent0_1[0] : _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccent1_1[0];
float4 b = d < _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[0].y ? _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccent1_1[0] : _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccent2_1[0];
float lo = d < _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[0].y ? _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[0].x : _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[0].y;
float hi = d < _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[0].y ? _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[0].y : _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[0].z;
float raw = abs(hi - lo) > 1e-05 ? clamp((d - lo) / (hi - lo), 0.0, 1.0) : step(lo, d);
float t = d < _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[0].y ? nativeTiming_material0_1_fff4f(raw, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentTiming0_1[0], _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentTimingKnown_1[0].x) : nativeTiming_material0_1_fff4f(raw, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentTiming1_1[0], _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentTimingKnown_1[0].y);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMaskOptions_1[0].x > 0.5) {
a.xyz = a.xyz * a.w;
b.xyz = b.xyz * b.w;
float4 c = mix(a, b, t);
c.xyz = c.xyz / max(c.w, 1e-06);
return c;
}
return mix(a, b, t);
}
float nativeBevel_material0_1_ffff(float _0_distance, float height, float radius) {
float t = clamp(-_0_distance / max(height, 1e-06), 0.0, 1.0);
return height > 0.0 ? 1.0 - sqrt(max(t * (2.0 - t), 0.0)) : 0.0;
}
half4 nativeGlassBackgroundBody_material0_1_h4f2ff2f(thread Globals& _globals, float2 xy, float sdf, float2 normal, float radius) {
float inside = nativeBevel_material0_1_ffff(sdf, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefraction_1[0].y, radius);
float displacement = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefraction_1[0].x * inside;
float2 target = xy + normal * displacement;
float effectiveRadius = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[0].x * max(nativeBlurCoverage_material0_1_ff(_globals, sdf + displacement), 0.0);
half4 pixel = nativeAtRadius_material0_1_h4f2f2f(_globals, xy, target, effectiveRadius);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDispersion_1[0] > 0.0 && abs(displacement) > 0.001) {
float2 shift = ((normal * abs(displacement)) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDispersion_1[0]) * 0.3;
half4 red = nativeAtRadius_material0_1_h4f2f2f(_globals, xy, target + shift, effectiveRadius);
half4 blue = nativeAtRadius_material0_1_h4f2f2f(_globals, xy, target - shift, effectiveRadius);
pixel = half4(red.x, pixel.y, blue.z, pixel.w);
}
float3 rgb = nativeUnpremul_material0_1_f3h4(pixel);
float bodyAlpha = 1.0;
if ((_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[0].x > 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[0].y > 0.0) || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[0].z > 0.0) {
half4 fill;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[0].w < 0.0) {
fill = nativeAtRadius_material0_1_h4f2f2f(_globals, xy, xy, 0.0);
} else {
float lod = nativeRadiusLOD_material0_1_ff(_globals, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[0].y);
float2 _49_xy = nativeSampleXY_material0_1_f2f2f2(_globals, xy, xy);
float2 world = groupXY_material0_1_f2f2(_globals, _49_xy);
float2 offset = float2((lod * 0.25) / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[0].z, 1e-06));
fill = (nativePyramidAt_material0_1_h4f2f(_globals, world + offset, lod) + nativePyramidAt_material0_1_h4f2f(_globals, world - offset, lod)) * 0.5h;
}
float3 fillRGB = nativeUnpremul_material0_1_f3h4(fill);
rgb = (((1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[0].y) - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[0].z) * rgb + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[0].y * max(rgb, fillRGB)) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[0].z * min(rgb, fillRGB);
rgb = mix(rgb, fillRGB, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[0].x);
}
float outerMask = nativeLinearRamp_material0_1_ffff(sdf, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefractionMask_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefractionMask_1[0].y);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefractionMask_1[0].z * outerMask > 0.0) {
float outerShift = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefraction_1[0].z * nativeBevel_material0_1_ffff(sdf, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefraction_1[0].w, radius);
half4 outer = nativeAtRadius_material0_1_h4f2f2f(_globals, xy, xy + normal * outerShift, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[0].x * max(nativeBlurCoverage_material0_1_ff(_globals, sdf + outerShift), 0.0));
rgb = mix(rgb, float3(outer.xyz), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefractionMask_1[0].z * outerMask);
bodyAlpha = mix(bodyAlpha, float(outer.w), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefractionMask_1[0].z * outerMask);
}
float3 processed = nativeFace_material0_1_f3f3f(_globals, rgb, sdf);
rgb = mix(rgb, processed, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceOpacity_1[0]);
if (nativeGlassBleedEdge_material0_1_ff(_globals, sdf) > 0.0) {
float2 _50_target = xy + (normal * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[0].x) * nativeBevel_material0_1_ffff(sdf, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[0].z, radius);
{
half4 _51_bleedBackdrop = nativeAtRadius_material0_1_h4f2f2f(_globals, xy, _50_target, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[0].z);
float3 _52_color = float3(half3(rgb));
float _53_edge = nativeGlassBleedEdge_material0_1_ff(_globals, sdf);
if (_53_edge > 0.0) {
float _54_luminance = clamp(dot(_52_color, float3(0.2125, 0.7154, 0.0721)), 0.0, 1.0);
float _55_tone = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[0].w > 0.5 ? _54_luminance : 1.0 - _54_luminance;
float _56_gain = (_55_tone * _55_tone) * _53_edge;
_56_gain *= _56_gain;
float3 _57_c = float3(_51_bleedBackdrop.xyz) / max(float(_51_bleedBackdrop.w), 1e-06);
float _58_black = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[0].x;
float _59_luma = dot(_57_c, float3(0.2126, 0.7152, 0.0722));
float3 _60_bleed = float3(_58_black + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[0].y - _58_black) * _59_luma) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[0].z * (_57_c - float3(_59_luma));
_52_color = mix(_52_color, _60_bleed, clamp(_56_gain * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[0].w, 0.0, 1.0));
}
rgb = float3(half3(_52_color));
}
}
return half4(half3(rgb), half(bodyAlpha));
}
float2 groupXY_material1_1_f2f2(thread Globals& _globals, float2 xy) {
float3 p = float3(xy / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].filterScale_1, 1.0), 1.0);
return float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[1].xyz, p), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[1].xyz, p)) * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].filterScale_1, 1.0);
}
half4 groupBackdrop_material1_1_h4f2(thread Globals& _globals, float2 xy) {
float2 p = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[1].w < 0.0 ? groupXY_material1_1_f2f2(_globals, xy) : xy;
float2 _124_pos = float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_16.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_16.zw) * p + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_16;
half4 _125_e = half4(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].decalBounds_17 - _124_pos.xyxy) * half4(-1.0h, -1.0h, 1.0h, 1.0h);
_125_e = saturate(_125_e + 0.5h);
float4 _126_c = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].subsetInsetClamp_20;
return (((_125_e.x * _125_e.y) * _125_e.z) * _125_e.w) * q_Qh4f2f2Z(clamp(float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_18.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_18.zw) * _124_pos + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_18, _126_c.xy, _126_c.zw), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].invImgSize_20, _globals.image_20);
}
half4 groupSharp_material1_1_h4f2(thread Globals& _globals, float2 xy) {
return LocalMatrix_2_h4f2(_globals, groupXY_material1_1_f2f2(_globals, xy));
}
float nativeLightingHeadroom_material1_1_f(thread Globals& _globals) {
return min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[1].z, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingDisplayHeadroom_1[1]);
}
float nativeGlassOutputCoverage_material1_1_ff(thread Globals& _globals, float sdf) {
float aa = 0.5 / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0);
return smoothstep(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeOutputDistance_1[1].x - aa, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeOutputDistance_1[1].x + aa, sdf) * (1.0 - smoothstep(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeOutputDistance_1[1].y - aa, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeOutputDistance_1[1].y + aa, sdf));
}
float3 nativeLightingClampColor_material1_1_f3f3ff(float3 c, float limit, float preserveHue) {
if (limit <= 0.0) return c;
if (preserveHue > 0.5) {
float maximum = max(max(c.x, c.y), c.z);
return maximum > limit ? c * (limit / maximum) : c;
}
return clamp(c, float3(-0.75), float3(limit));
}
float nativeLightingErfc_material1_1_ff(float valueInput) {
half x = half(clamp(valueInput, -2.0, 2.0));
half square = x * x;
half value = 0.002954483h * square + -0.0344543457h;
value = value * square + 0.168212891h;
value = value * square + -0.5605469h;
return clamp(float(value * x + 0.5h), 0.0, 1.0);
}
float nativeLightingRingAlpha_material1_1_ffff2(thread Globals& _globals, float sdf, float shiftedRingSDF, float2 normal) {
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[1].w <= 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[1].y <= 0.0) return 0.0;
float inverseRadius = 1.0 / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[1].x, 1e-06);
float start = (shiftedRingSDF * inverseRadius) * 0.707106769;
float finish = ((shiftedRingSDF + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[1].y) * inverseRadius) * 0.707106769;
if (finish <= -2.0 || start >= 2.0) return 0.0;
float ring = clamp(nativeLightingErfc_material1_1_ff(start) - nativeLightingErfc_material1_1_ff(finish), 0.0, 1.0);
float width = max((abs(normal.x) + abs(normal.y)) / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0001);
float coverage = clamp(0.5 - sdf / width, 0.0, 1.0);
return (ring * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[1].w) * mix(1.0, coverage, clamp(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[1].z, 0.0, 1.0));
}
float nativeLightingBias_material1_1_fff(float coverage, float amount) {
amount = clamp(amount, 0.0, 1.0);
if (amount <= 0.0 || coverage <= 0.0) return 0.0;
float coefficient = 1.0 / max(amount, 1e-06) - 2.0;
return coverage / max(1.0 + coefficient * (1.0 - coverage), 1e-06);
}
float nativeLightingSDFBand_material1_1_fffff2(thread Globals& _globals, float sdf, float height, float curvature, float2 normal) {
if (height <= 0.0) return 0.0;
float depth = -sdf;
if (depth < -5.0) return 0.0;
float t = clamp(depth / height, 0.0, 1.0);
if (t >= 1.0) return 0.0;
float shape = mix(1.0, 1.0 - t, curvature);
float width = max((abs(normal.x) + abs(normal.y)) / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0001);
return (shape * clamp(depth / width + 0.5, 0.0, 1.0)) * clamp((height - depth) / width + 0.5, 0.0, 1.0);
}
float nativeLightingSDFDirection_material1_1_ff2ff(float2 normal, float angle, float spread) {
float threshold = cos(clamp(abs(spread), 0.0001, 3.14159274));
float cosine = dot(normal, float2(cos(angle - 1.57079637), sin(angle - 1.57079637)));
return clamp((cosine - threshold) / max(1.0 - threshold, 1e-06), 0.0, 1.0);
}
float nativeGlassFilterHighlight_material1_1_fff2f(thread Globals& _globals, float sdf, float2 normal, float localScale) {
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[1].x <= 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[1].z <= 0.0) return 0.0;
float2 localNormal = (normal * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0)) / max(localScale, 1.0);
float band;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterOptions_1[1].z > 0.5) {
float width = max((abs(localNormal.x) + abs(localNormal.y)) / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0001);
float coverage = clamp(0.5 - sdf / width, 0.0, 1.0);
float depth = -(sdf + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[1].x);
band = (1.0 - coverage) * clamp(depth / width + 0.5, 0.0, 1.0);
} else {
band = nativeLightingSDFBand_material1_1_fffff2(_globals, sdf + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[1].z, 0.75, localNormal);
}
if (band <= 0.0) return 0.0;
float spread = nativeLightingHeadroom_material1_1_f(_globals) <= 1.0 ? _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[1].z : _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[1].w;
float threshold = cos(clamp(abs(spread), 0.0001, 3.14159274));
float cosine = dot(normal, float2(sin(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[1].y), -cos(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[1].y)));
float2 angular = clamp((float2(cosine, -cosine) - threshold) / max(1.0 - threshold, 1e-06), 0.0, 1.0);
return nativeLightingBias_material1_1_fff(band * angular.x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[1].x) + nativeLightingBias_material1_1_fff(band * angular.y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[1].x);
}
half4 nativeGlassHoldingTone_material1_1_h4fh4(thread Globals& _globals, float sdf, half4 material) {
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[1].x <= 0.0) return material;
float span = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[1].w - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[1].z;
float progress = abs(span) > 1e-06 ? clamp((sdf - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[1].z) / span, 0.0, 1.0) : 0.0;
float weight = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[1].x * (1.0 - progress);
float alpha = clamp(float(material.w), 0.0, 1.0);
float3 target = ((float3(material.xyz) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[1].y) * alpha) / max(float(material.w), 1e-06);
return mix(material, half4(half3(target), half(alpha)), half(weight));
}
half4 nativeGlassExterior_material1_1_h4ffff2h4h4h4(thread Globals& _globals, float sdf, float shiftedShadowSDF, float shiftedRingSDF, float2 normal, half4 backdrop, half4 blurredBackdrop, half4 bleedBackdrop) {
float outputMask = nativeGlassOutputCoverage_material1_1_ff(_globals, sdf);
if (outputMask <= 0.0) return half4(0.0h);
float3 shadowSource = float3(blurredBackdrop.xyz) / max(float(blurredBackdrop.w), 1e-06);
half4 result = half4(0.0h);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[1].w > 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[1].w > 0.0) {
float coverage = nativeLightingErfc_material1_1_ff(shiftedShadowSDF / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[1].x, 1e-06));
float sourceLuma = dot(shadowSource, float3(0.2126, 0.7152, 0.0722));
float3 linear = (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowTransfer_1[1].y - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowTransfer_1[1].x) * float3(sourceLuma) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowTransfer_1[1].z * (shadowSource - float3(sourceLuma));
float fillAlpha = clamp(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowFill_1[1].w, 0.0, 1.0);
float3 bias = float3(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowTransfer_1[1].x) * (1.0 - fillAlpha) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowFill_1[1].xyz * fillAlpha;
float contribution = clamp(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[1].z, 0.0, 1.0);
float3 transformed = (linear * (1.0 - fillAlpha)) * contribution + bias;
float nativeAlpha = mix(fillAlpha, 1.0, contribution);
float opacity = clamp(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[1].w, 0.0, 1.0);
float alpha = (coverage * opacity) * nativeAlpha;
transformed /= max(nativeAlpha, 1e-06);
result = half4(half3(transformed * alpha), half(alpha));
}
return result * half(outputMask);
}
float nativeGlassBleedEdge_material1_1_ff(thread Globals& _globals, float sdf) {
if (sdf > 0.5 / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0) || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[1].w <= 0.0) return 0.0;
float span = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedDistance_1[1].y - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedDistance_1[1].x;
return abs(span) > 1e-06 ? clamp((sdf - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedDistance_1[1].x) / span, 0.0, 1.0) : float(sdf <= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedDistance_1[1].x);
}
half3 nativeGlassHighlight_material1_1_h3ff2f2h3(thread Globals& _globals, float sdf, float2 localNormal, float2 globalNormal, half3 backdrop) {
float3 color = float3(backdrop);
float2 normal = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[1].w > 0.5 ? globalNormal : localNormal;
float norm = length(normal);
if (norm > 1e-05) normal /= norm;
float keyHeight = max(0.0, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[1].y * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlightShape_1[1].x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlightShape_1[1].y);
float fillHeight = max(0.0, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[1].y * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlightShape_1[1].x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlightShape_1[1].y);
float keySpread = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[1].w * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlightShape_1[1].z + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlightShape_1[1].w;
float fillSpread = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[1].w * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlightShape_1[1].z + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlightShape_1[1].w;
float curvature = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[1].x;
float key = 0.0;
float fill = 0.0;
float localSDF = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[1].w > 0.5 ? sdf / max(norm, 1e-06) : sdf;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[1].z > 0.0) {
float primary = nativeLightingSDFBand_material1_1_fffff2(_globals, localSDF, keyHeight, curvature, normal);
float diffuse = nativeLightingSDFBand_material1_1_fffff2(_globals, localSDF, keyHeight * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixOptions_1[1].w, 1.0, normal);
if (primary > 0.0) primary *= nativeLightingSDFDirection_material1_1_ff2ff(normal, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[1].x, keySpread);
if (diffuse > 0.0) diffuse *= nativeLightingSDFDirection_material1_1_ff2ff(normal, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[1].x, keySpread * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[1].z);
key = nativeLightingBias_material1_1_fff(primary, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[1].z) + nativeLightingBias_material1_1_fff(diffuse, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[1].z * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[1].y);
}
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[1].z > 0.0) {
float primary = nativeLightingSDFBand_material1_1_fffff2(_globals, localSDF, fillHeight, curvature, normal);
float diffuse = nativeLightingSDFBand_material1_1_fffff2(_globals, localSDF, fillHeight * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixOptions_1[1].w, 1.0, normal);
if (primary > 0.0) primary *= nativeLightingSDFDirection_material1_1_ff2ff(normal, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[1].x, fillSpread);
if (diffuse > 0.0) diffuse *= nativeLightingSDFDirection_material1_1_ff2ff(normal, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[1].x, fillSpread * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[1].z);
fill = nativeLightingBias_material1_1_fff(primary, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[1].z) + nativeLightingBias_material1_1_fff(diffuse, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[1].z * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[1].y);
}
float3 unlitColor = color;
float coverage = key * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlightColor_1[1].w + fill * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlightColor_1[1].w;
if (coverage == 0.0) return half3(nativeLightingClampColor_material1_1_f3f3ff(unlitColor, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[1].x, nativeLightingHeadroom_material1_1_f(_globals)), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[1].y));
float4 _131_c = float4(unlitColor, 1.0);
float4 _132_result = float4(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix0_1[1], _131_c), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix1_1[1], _131_c), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix2_1[1], _131_c), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix3_1[1], _131_c)) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixBias_1[1];
_132_result.xyz = nativeLightingClampColor_material1_1_f3f3ff(_132_result.xyz, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixOptions_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixOptions_1[1].y);
float4 transformed = _132_result;
coverage *= clamp(transformed.w, 0.0, 1.0);
color = unlitColor + coverage * (transformed.xyz - unlitColor);
return half3(nativeLightingClampColor_material1_1_f3f3ff(color, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[1].x, nativeLightingHeadroom_material1_1_f(_globals)), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[1].y));
}
float3 shadeGlassPress_material1_1_f3f3f2f(thread Globals& _globals, float3 base, float2 point, float coverage) {
float glow = clamp(_globals.interactionIntensity_1, 0.0, 1.0) * coverage;
if (glow <= 0.0) return base;
float spread = clamp(_globals.interactionSpread_1, 0.0, 1.0);
float2 offset = point - _globals.interactionLocation_1;
float radius = mix(82.0, 182.0, spread);
float field = exp((-0.5 * dot(offset, offset)) / (radius * radius));
float shortSide = max(1.0, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[1].y));
float longSide = max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[1].y);
float panel = smoothstep(82.0, 206.0, shortSide);
float compactPeak = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_bodyMode_1[1] > 0.5 ? mix(0.21, 0.28, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropLuma_1[1]) : (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[1] > 1.5 ? mix(0.35, 0.37, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropLuma_1[1]) : mix(0.44, 0.51, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropLuma_1[1]));
float peak = (mix(compactPeak, compactPeak * 0.19, panel) * mix(1.0, 2.0, _globals.interactionPanel_1 * panel)) * mix(1.0, 0.58, spread);
float3 lit = mix(base, float3(1.0), (field * peak) * glow);
float platter = (float(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_bodyMode_1[1] < 0.5 && _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[1] < 0.5) * smoothstep(160.0, 280.0, longSide)) * smoothstep(2.5, 4.0, longSide / shortSide);
if (platter > 0.0) {
float brightest = max(base.x, max(base.y, base.z));
float range = brightest - min(base.x, min(base.y, base.z));
float neutral = 1.0 - smoothstep(0.01, 0.1, range);
float light = smoothstep(0.15, 0.85, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropLuma_1[1]);
float gain = mix(1.18 - 0.06 * brightest, 1.06, light);
float3 transmitted = mix(float3(dot(base, float3(0.2126, 0.7152, 0.0722))), base, mix(1.03, 1.06, light)) * gain;
transmitted += float3(neutral * mix(0.02745098, 0.04509804, light));
lit = mix(lit, mix(base, transmitted, field * glow), platter);
}
return lit;
}
float2 nativeSampleXY_material1_1_f2f2f2(thread Globals& _globals, float2 origin, float2 target) {
float2 offset = target - origin;
return (origin + offset * min(1.0, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_maximumSampleRadius_1[1] / max(length(offset), 0.0001))) * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].filterScale_1, 1.0);
}
float nativeRadiusLOD_material1_1_ff(thread Globals& _globals, float radius) {
float r = (((max(radius, 0.0) * 1.6) * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].filterScale_1, 1.0)) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[1].z) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativePyramidStretch_1[1];
float minRadius = (((_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeMinimumBlurRadius_1[1] * 1.6) * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].filterScale_1, 1.0)) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[1].z) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativePyramidStretch_1[1];
float base = float(minRadius >= 2.0);
r *= float(base > 0.5 ? 0.5 : 1.0);
return base + max(0.0, log2(r < 2.0 ? 1.0 + r * 0.5 : r));
}
float2 nativePyramidPosition_material1_1_f2f2f(thread Globals& _globals, float2 worldXY, float level) {
float divisor = exp2(level);
float width = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[1].x;
float height = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[1].y;
float2 tile = float2(1.0);
if (level > 0.5) {
tile.x = width + 3.0;
tile.y = tile.y + (height * (1.0 - 2.0 / divisor) + 2.0 * (level - 1.0));
}
float2 size = float2(width, height) / divisor;
float2 p = (worldXY * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[1].z - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidRect_1[1].xy) / divisor;
return tile + clamp(p, float2(0.5), max(size - 0.5, float2(0.5)));
}
half4 nativePyramidAt_material1_1_h4f2f(thread Globals& _globals, float2 worldXY, float lod) {
lod = clamp(lod, 0.0, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[1].w);
float first = floor(lod);
float second = min(first + 1.0, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[1].w);
half4 low = groupBackdrop_material1_1_h4f2(_globals, nativePyramidPosition_material1_1_f2f2f(_globals, worldXY, first));
if (fract(lod) == 0.0 || first == second) return low;
return mix(low, groupBackdrop_material1_1_h4f2(_globals, nativePyramidPosition_material1_1_f2f2f(_globals, worldXY, second)), half(fract(lod)));
}
half4 nativeAtRadius_material1_1_h4f2f2f(thread Globals& _globals, float2 origin, float2 target, float radius) {
float2 sampleXY = nativeSampleXY_material1_1_f2f2f2(_globals, origin, target);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[1].w < 0.0) return radius > 0.0 ? groupBackdrop_material1_1_h4f2(_globals, sampleXY) : groupSharp_material1_1_h4f2(_globals, sampleXY);
return nativePyramidAt_material1_1_h4f2f(_globals, groupXY_material1_1_f2f2(_globals, sampleXY), nativeRadiusLOD_material1_1_ff(_globals, radius));
}
float3 nativeUnpremul_material1_1_f3h4(half4 p) {
return float3(p.xyz) / max(float(p.w), 1e-06);
}
float nativeLinearRamp_material1_1_ffff(float x, float a, float b) {
return abs(b - a) < 1e-05 ? step(a, x) : clamp((x - a) / (b - a), 0.0, 1.0);
}
float nativeBlurCoverage_material1_1_ff(thread Globals& _globals, float d) {
return ((_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[1].x + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[1].y - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[1].x) * nativeLinearRamp_material1_1_ffff(d, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[1].y)) + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[1].z - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[1].y) * nativeLinearRamp_material1_1_ffff(d, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[1].y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[1].z)) + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[1].w - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[1].z) * nativeLinearRamp_material1_1_ffff(d, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[1].z, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[1].w);
}
float3 nativeFace_material1_1_f3f3f(thread Globals& _globals, float3 color, float sdf) {
float luma = dot(color, float3(0.2126, 0.7152, 0.0722));
float sdr = 1.0 - step(1.00001, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[1]);
float maxLuma = mix(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceLuma_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceLuma_1[1].y, sdr);
float compression = clamp(1.0 + (maxLuma - 1.0) * luma, 0.0, 1.0);
float qLuma = luma * compression;
float3 q = float3(qLuma) + (color * compression - float3(qLuma)) * (1.0 + 0.3 * (1.0 - compression));
float3 result = (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceBlack_1[1] + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceTransfer_1[1].x - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceBlack_1[1]) * qLuma) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceTransfer_1[1].y * (q - float3(qLuma));
result = mix(result, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceFill_1[1].xyz, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceFill_1[1].w);
return result;
}
float nativeCubic_material1_1_ffff(float t, float p1, float p2) {
float u = 1.0 - t;
return ((((3.0 * u) * u) * t) * p1 + (((3.0 * u) * t) * t) * p2) + (t * t) * t;
}
float nativeTiming_material1_1_fff4f(float x, float4 control, float known) {
if (x <= 0.0 || x >= 1.0) return clamp(x, 0.0, 1.0);
if (known < 0.5) return x;
float low = 0.0;
float high = 1.0;
float t = x;
for (int i = 0;i < 14; ++i) {
float value = nativeCubic_material1_1_ffff(t, control.x, control.z);
if (value < x) low = t; else high = t;
t = (low + high) * 0.5;
}
return nativeCubic_material1_1_ffff(t, control.y, control.w);
}
float4 nativeGradientColor_material1_1_f4f(thread Globals& _globals, float d) {
float4 a = d < _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[1].y ? _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccent0_1[1] : _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccent1_1[1];
float4 b = d < _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[1].y ? _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccent1_1[1] : _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccent2_1[1];
float lo = d < _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[1].y ? _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[1].x : _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[1].y;
float hi = d < _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[1].y ? _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[1].y : _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[1].z;
float raw = abs(hi - lo) > 1e-05 ? clamp((d - lo) / (hi - lo), 0.0, 1.0) : step(lo, d);
float t = d < _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[1].y ? nativeTiming_material1_1_fff4f(raw, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentTiming0_1[1], _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentTimingKnown_1[1].x) : nativeTiming_material1_1_fff4f(raw, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentTiming1_1[1], _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentTimingKnown_1[1].y);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMaskOptions_1[1].x > 0.5) {
a.xyz = a.xyz * a.w;
b.xyz = b.xyz * b.w;
float4 c = mix(a, b, t);
c.xyz = c.xyz / max(c.w, 1e-06);
return c;
}
return mix(a, b, t);
}
float nativeBevel_material1_1_ffff(float _0_distance, float height, float radius) {
float t = clamp(-_0_distance / max(height, 1e-06), 0.0, 1.0);
return height > 0.0 ? 1.0 - sqrt(max(t * (2.0 - t), 0.0)) : 0.0;
}
half4 nativeGlassBackgroundBody_material1_1_h4f2ff2f(thread Globals& _globals, float2 xy, float sdf, float2 normal, float radius) {
float inside = nativeBevel_material1_1_ffff(sdf, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefraction_1[1].y, radius);
float displacement = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefraction_1[1].x * inside;
float2 target = xy + normal * displacement;
float effectiveRadius = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[1].x * max(nativeBlurCoverage_material1_1_ff(_globals, sdf + displacement), 0.0);
half4 pixel = nativeAtRadius_material1_1_h4f2f2f(_globals, xy, target, effectiveRadius);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDispersion_1[1] > 0.0 && abs(displacement) > 0.001) {
float2 shift = ((normal * abs(displacement)) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDispersion_1[1]) * 0.3;
half4 red = nativeAtRadius_material1_1_h4f2f2f(_globals, xy, target + shift, effectiveRadius);
half4 blue = nativeAtRadius_material1_1_h4f2f2f(_globals, xy, target - shift, effectiveRadius);
pixel = half4(red.x, pixel.y, blue.z, pixel.w);
}
float3 rgb = nativeUnpremul_material1_1_f3h4(pixel);
float bodyAlpha = 1.0;
if ((_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[1].x > 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[1].y > 0.0) || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[1].z > 0.0) {
half4 fill;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[1].w < 0.0) {
fill = nativeAtRadius_material1_1_h4f2f2f(_globals, xy, xy, 0.0);
} else {
float lod = nativeRadiusLOD_material1_1_ff(_globals, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[1].y);
float2 _133_xy = nativeSampleXY_material1_1_f2f2f2(_globals, xy, xy);
float2 world = groupXY_material1_1_f2f2(_globals, _133_xy);
float2 offset = float2((lod * 0.25) / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[1].z, 1e-06));
fill = (nativePyramidAt_material1_1_h4f2f(_globals, world + offset, lod) + nativePyramidAt_material1_1_h4f2f(_globals, world - offset, lod)) * 0.5h;
}
float3 fillRGB = nativeUnpremul_material1_1_f3h4(fill);
rgb = (((1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[1].y) - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[1].z) * rgb + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[1].y * max(rgb, fillRGB)) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[1].z * min(rgb, fillRGB);
rgb = mix(rgb, fillRGB, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[1].x);
}
float outerMask = nativeLinearRamp_material1_1_ffff(sdf, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefractionMask_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefractionMask_1[1].y);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefractionMask_1[1].z * outerMask > 0.0) {
float outerShift = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefraction_1[1].z * nativeBevel_material1_1_ffff(sdf, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefraction_1[1].w, radius);
half4 outer = nativeAtRadius_material1_1_h4f2f2f(_globals, xy, xy + normal * outerShift, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[1].x * max(nativeBlurCoverage_material1_1_ff(_globals, sdf + outerShift), 0.0));
rgb = mix(rgb, float3(outer.xyz), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefractionMask_1[1].z * outerMask);
bodyAlpha = mix(bodyAlpha, float(outer.w), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefractionMask_1[1].z * outerMask);
}
float3 processed = nativeFace_material1_1_f3f3f(_globals, rgb, sdf);
rgb = mix(rgb, processed, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceOpacity_1[1]);
if (nativeGlassBleedEdge_material1_1_ff(_globals, sdf) > 0.0) {
float2 _134_target = xy + (normal * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[1].x) * nativeBevel_material1_1_ffff(sdf, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[1].z, radius);
{
half4 _135_bleedBackdrop = nativeAtRadius_material1_1_h4f2f2f(_globals, xy, _134_target, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[1].z);
float3 _136_color = float3(half3(rgb));
float _137_edge = nativeGlassBleedEdge_material1_1_ff(_globals, sdf);
if (_137_edge > 0.0) {
float _138_luminance = clamp(dot(_136_color, float3(0.2125, 0.7154, 0.0721)), 0.0, 1.0);
float _139_tone = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[1].w > 0.5 ? _138_luminance : 1.0 - _138_luminance;
float _140_gain = (_139_tone * _139_tone) * _137_edge;
_140_gain *= _140_gain;
float3 _141_c = float3(_135_bleedBackdrop.xyz) / max(float(_135_bleedBackdrop.w), 1e-06);
float _142_black = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[1].x;
float _143_luma = dot(_141_c, float3(0.2126, 0.7152, 0.0722));
float3 _144_bleed = float3(_142_black + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[1].y - _142_black) * _143_luma) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[1].z * (_141_c - float3(_143_luma));
_136_color = mix(_136_color, _144_bleed, clamp(_140_gain * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[1].w, 0.0, 1.0));
}
rgb = float3(half3(_136_color));
}
}
return half4(half3(rgb), half(bodyAlpha));
}
half4 RuntimeEffect_1_h4f2(thread Globals& _globals, float2 pos) {
float2 xy = pos / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].filterScale_1, 1.0);
bool covered = false;
covered = covered || ((xy.x >= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].outputBounds_1[0].x && xy.y >= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].outputBounds_1[0].y) && xy.x <= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].outputBounds_1[0].z) && xy.y <= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].outputBounds_1[0].w;
covered = covered || ((xy.x >= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].outputBounds_1[1].x && xy.y >= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].outputBounds_1[1].y) && xy.x <= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].outputBounds_1[1].z) && xy.y <= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].outputBounds_1[1].w;
if (!covered) {
bool blendPossible = false;
float2 bp0 = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[0].xyz, float3(xy, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[0].xyz, float3(xy, 1.0))) - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].geometry_1[0].xy * 0.5;
float bd0 = circularBoxSDF_1_ff2f2f(bp0, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].geometry_1[0].xy * 0.5, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].geometry_1[0].z, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].geometry_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].geometry_1[0].y) * 0.5)) * abs(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[0].x);
float2 bp1 = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[1].xyz, float3(xy, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[1].xyz, float3(xy, 1.0))) - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].geometry_1[1].xy * 0.5;
float bd1 = circularBoxSDF_1_ff2f2f(bp1, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].geometry_1[1].xy * 0.5, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].geometry_1[1].z, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].geometry_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].geometry_1[1].y) * 0.5)) * abs(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[1].x);
blendPossible = blendPossible || abs(bd1 - bd0) <= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].mergeSpacing_1 * 2.0;
if (!blendPossible) return LocalMatrix_2_h4f2(_globals, pos);
}
float rawDistance = mergeGeometry_1_ff2b(_globals, xy, true);
float2 sceneNormal = _globals.mergedNormal_1 / max(length(_globals.mergedNormal_1), 0.0001);
float sceneDistance = rawDistance;
if (_globals.geometryBlended_1) {
float epsilon = max(0.05, 0.25 / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0));
float dx = mergeGeometry_1_ff2b(_globals, xy + float2(epsilon, 0.0), false) - mergeGeometry_1_ff2b(_globals, xy - float2(epsilon, 0.0), false);
float dy = mergeGeometry_1_ff2b(_globals, xy + float2(0.0, epsilon), false) - mergeGeometry_1_ff2b(_globals, xy - float2(0.0, epsilon), false);
float2 gradient = float2(dx, dy) / (2.0 * epsilon);
float magnitude = length(gradient);
if (magnitude > 0.0001) sceneNormal = gradient / magnitude;
sceneDistance = rawDistance / max(magnitude, 0.05);
}
float _208_occupiedOpacity = 0.0;
float _209_shapeOpacity = 0.0;
_globals.weights_1[0] *= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[0];
_208_occupiedOpacity += _globals.weights_1[0];
_209_shapeOpacity = max(_209_shapeOpacity, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[0] * clamp(0.5 - _globals.distances_1[0] * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0, 1.0));
_globals.weights_1[1] *= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[1];
_208_occupiedOpacity += _globals.weights_1[1];
_209_shapeOpacity = max(_209_shapeOpacity, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[1] * clamp(0.5 - _globals.distances_1[1] * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0, 1.0));
_209_shapeOpacity = max(_209_shapeOpacity, _208_occupiedOpacity);
{
float _210_cover = smoothstep(0.0, 1.0, 1.1875 - _globals.distances_1[0] * 0.125);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[0] > 1.5) _210_cover = 0.0;
float _211_alpha = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[0];
float _212_opacity = max(_208_occupiedOpacity, _211_alpha);
float _213_handoff = (_210_cover * _211_alpha) / max(_212_opacity, 0.0001);
_globals.weights_1[0] *= 1.0 - _213_handoff;
_globals.weights_1[1] *= 1.0 - _213_handoff;
_globals.weights_1[0] += _213_handoff * _212_opacity;
_208_occupiedOpacity = mix(_208_occupiedOpacity, _212_opacity, _213_handoff);
}
{
float _214_cover = smoothstep(0.0, 1.0, 1.1875 - _globals.distances_1[1] * 0.125);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[1] > 1.5) _214_cover = 0.0;
float _215_alpha = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[1];
float _216_opacity = max(_208_occupiedOpacity, _215_alpha);
float _217_handoff = (_214_cover * _215_alpha) / max(_216_opacity, 0.0001);
_globals.weights_1[0] *= 1.0 - _217_handoff;
_globals.weights_1[1] *= 1.0 - _217_handoff;
_globals.weights_1[1] += _217_handoff * _216_opacity;
_208_occupiedOpacity = mix(_208_occupiedOpacity, _216_opacity, _217_handoff);
}
{
float _218_cover = smoothstep(0.0, 1.0, 1.1875 - _globals.distances_1[0] * 0.125);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[0] <= 1.5) _218_cover = 0.0;
float _219_alpha = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[0];
float _220_opacity = max(_208_occupiedOpacity, _219_alpha);
float _221_handoff = (_218_cover * _219_alpha) / max(_220_opacity, 0.0001);
_globals.weights_1[0] *= 1.0 - _221_handoff;
_globals.weights_1[1] *= 1.0 - _221_handoff;
_globals.weights_1[0] += _221_handoff * _220_opacity;
_208_occupiedOpacity = mix(_208_occupiedOpacity, _220_opacity, _221_handoff);
}
{
float _222_cover = smoothstep(0.0, 1.0, 1.1875 - _globals.distances_1[1] * 0.125);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[1] <= 1.5) _222_cover = 0.0;
float _223_alpha = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[1];
float _224_opacity = max(_208_occupiedOpacity, _223_alpha);
float _225_handoff = (_222_cover * _223_alpha) / max(_224_opacity, 0.0001);
_globals.weights_1[0] *= 1.0 - _225_handoff;
_globals.weights_1[1] *= 1.0 - _225_handoff;
_globals.weights_1[1] += _225_handoff * _224_opacity;
_208_occupiedOpacity = mix(_208_occupiedOpacity, _224_opacity, _225_handoff);
}
float _226_normalization = _209_shapeOpacity / max(_208_occupiedOpacity, 0.0001);
_globals.weights_1[0] *= _226_normalization;
_globals.weights_1[1] *= _226_normalization;
half4 original = LocalMatrix_2_h4f2(_globals, pos);
float coverage = clamp(0.5 - sceneDistance * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0, 1.0);
half4 result = original;
float groupInteraction = 0.0;
float groupSpread = 0.0;
float groupPanel = 0.0;
float2 groupTouch = xy;
{
float intensity = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionIntensity_1[0] * clamp(0.5 - _globals.distances_1[0] * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0, 1.0);
if (intensity > groupInteraction) {
groupInteraction = intensity;
groupSpread = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionSpread_1[0];
groupPanel = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionPanel_1[0];
float3 touch = float3(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionLocation_1[0], 1.0);
groupTouch = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[0].xyz, touch), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[0].xyz, touch));
}
}
{
float intensity = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionIntensity_1[1] * clamp(0.5 - _globals.distances_1[1] * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0, 1.0);
if (intensity > groupInteraction) {
groupInteraction = intensity;
groupSpread = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionSpread_1[1];
groupPanel = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionPanel_1[1];
float3 touch = float3(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionLocation_1[1], 1.0);
groupTouch = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[1].xyz, touch), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[1].xyz, touch));
}
}
if (_globals.weights_1[0] > 0.0) {
float2 localXY = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[0].xyz, float3(xy, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[0].xyz, float3(xy, 1.0)));
float2 localGradient = float2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[0].x * sceneNormal.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[0].x * sceneNormal.y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[0].y * sceneNormal.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[0].y * sceneNormal.y);
float localMetric = max(length(localGradient), 0.0001);
_globals.materialNormal_1 = localGradient / localMetric;
_globals.interactionIntensity_1 = groupInteraction;
_globals.interactionSpread_1 = groupSpread;
_globals.interactionPanel_1 = groupPanel;
_globals.interactionLocation_1 = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[0].xyz, float3(groupTouch, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[0].xyz, float3(groupTouch, 1.0)));
float localDistance = sceneDistance / localMetric;
if (nativeGlassOutputCoverage_material0_1_ff(_globals, localDistance) > 0.0 || coverage > 0.0) {
float ringDistance = localDistance;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[0].w > 0.0 && _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[0].y > 0.0) {
float2 ringOffset = float2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[0].y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[0].y) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadowOffset_1[0];
ringDistance = mergeGeometry_1_ff2b(_globals, xy - ringOffset, false) / localMetric;
}
float shadowDistance = localDistance;
if (coverage < 1.0 && (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[0].w > 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[0].w > 0.0)) {
float2 shadowOffset = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[0].xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowOffset_1[0]), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[0].xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowOffset_1[0]));
shadowDistance = mergeGeometry_1_ff2b(_globals, xy - shadowOffset, false) / localMetric;
}
float _227_radius = min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerRadius_1[0], min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[0].y) * 0.5);
float _228_localScale = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1 * localMetric;
half4 _229_original = original;
half4 _230_field;
if (coverage >= 1.0) _230_field = nativeGlassBackgroundBody_material0_1_h4f2ff2f(_globals, localXY, localDistance, _globals.materialNormal_1, _227_radius); else {
float _231_shadowShift = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[0].x * nativeBevel_material0_1_ffff(localDistance + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[0].y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[0].z, _227_radius);
half4 _232_shadow = nativeAtRadius_material0_1_h4f2f2f(_globals, localXY, localXY + _globals.materialNormal_1 * _231_shadowShift, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[0].w);
_230_field = nativeGlassExterior_material0_1_h4ffff2h4h4h4(_globals, localDistance, shadowDistance, ringDistance, _globals.materialNormal_1, _229_original, _232_shadow, _229_original);
if (coverage > 0.0) _230_field = mix(_230_field, nativeGlassBackgroundBody_material0_1_h4f2ff2f(_globals, localXY, localDistance, _globals.materialNormal_1, _227_radius), half(coverage));
}
float _233_alpha = clamp(nativeLightingRingAlpha_material0_1_ffff2(_globals, localDistance, ringDistance, _globals.materialNormal_1), 0.0, 1.0);
half4 _234_foreground = half4(0.0h, 0.0h, 0.0h, half(_233_alpha));
_230_field = _234_foreground + _230_field * (1.0h - _234_foreground.w);
bool _235_hasHighlight = nativeGlassFilterHighlight_material0_1_fff2f(_globals, localDistance, _globals.materialNormal_1, _228_localScale) > 1e-06;
if (_235_hasHighlight) {
half4 _236_material = _230_field;
half3 _237_exteriorFace = half3(nativeFace_material0_1_f3f3f(_globals, nativeUnpremul_material0_1_f3h4(_229_original), localDistance));
float _238_amount = nativeGlassFilterHighlight_material0_1_fff2f(_globals, localDistance, _globals.materialNormal_1, _228_localScale);
if (_238_amount > 1e-06) {
float3 _239_raw = float3(_229_original.xyz) / max(float(_229_original.w), 1e-06);
float3 _240_face = float3(_237_exteriorFace);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterOptions_1[0].x > 0.5) _240_face = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[0].y < 0.0 ? min(_240_face, _239_raw) : max(_240_face, _239_raw);
float _241_alpha = float(_236_material.w);
float3 _242_color = float3(_236_material.xyz) + (1.0 - _241_alpha) * mix(_239_raw, _240_face, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceOpacity_1[0] * _238_amount);
_242_color *= 1.0 + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[0].y * _238_amount) * (3.0 - 2.0 * _242_color);
float _243_resultAlpha = _241_alpha + ((1.0 - _241_alpha) * _238_amount) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterOptions_1[0].y;
_236_material = half4(half3(_242_color - (1.0 - _243_resultAlpha) * _239_raw), half(_243_resultAlpha));
}
_230_field = nativeGlassHoldingTone_material0_1_h4fh4(_globals, localDistance, _236_material);
} else _230_field = nativeGlassHoldingTone_material0_1_h4fh4(_globals, localDistance, _230_field);
float3 _244_fieldColor = nativeLightingClampColor_material0_1_f3f3ff(nativeUnpremul_material0_1_f3h4(_230_field), min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[0]), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[0].y);
_230_field = half4(half3(_244_fieldColor) * _230_field.w, _230_field.w);
half4 _245_composited = _230_field + _229_original * (1.0h - _230_field.w);
float3 _246_clamped = clamp(nativeUnpremul_material0_1_f3h4(_245_composited), float3(0.0), float3(min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[0])));
_245_composited = half4(half3(_246_clamped) * _245_composited.w, _245_composited.w);
float3 _247_rgb = nativeUnpremul_material0_1_f3h4(_245_composited);
float _248_materialAlpha = float(_245_composited.w);
float _249_inside = nativeBevel_material0_1_ffff(localDistance, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefraction_1[0].y, _227_radius);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentEnabled_1[0] > 0.5 && _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[0].w > 0.0) {
float4 _250_gradient = nativeGradientColor_material0_1_f4f(_globals, localDistance);
float4 _251_matrixInput = float4(_247_rgb, float(_245_composited.w));
float4 _252_result = float4(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix0_1[0], _251_matrixInput), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix1_1[0], _251_matrixInput), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix2_1[0], _251_matrixInput), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix3_1[0], _251_matrixInput)) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrixBias_1[0];
_252_result.xyz = nativeLightingClampColor_material0_1_f3f3ff(_252_result.xyz, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrixOptions_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrixOptions_1[0].y);
float4 _253_accent = _252_result;
_253_accent.w = clamp(_253_accent.w, 0.0, 1.0);
_253_accent.xyz = _253_accent.xyz * _253_accent.w;
float _254_mask = _250_gradient.w * coverage;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMaskOptions_1[0].y > 0.5) _254_mask *= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[0].w; else {
_253_accent.xyz = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[0].xyz * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[0].w + _253_accent.xyz * (1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[0].w);
_253_accent.w = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[0].w + _253_accent.w * (1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[0].w);
}
_253_accent *= clamp(_254_mask * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[0].w, 0.0, 1.0);
float _255_outAlpha = _253_accent.w + _248_materialAlpha * (1.0 - _253_accent.w);
_247_rgb = (_253_accent.xyz + (_247_rgb * _248_materialAlpha) * (1.0 - _253_accent.w)) / max(_255_outAlpha, 1e-06);
_248_materialAlpha = _255_outAlpha;
} else if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeTintOpacity_1[0] >= 0.0) {
_247_rgb = mix(_247_rgb, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[0].xyz, clamp((_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeTintOpacity_1[0] * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[0].w) * coverage, 0.0, 1.0));
}
_247_rgb *= 1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeEdgeAbsorption_1[0] * _249_inside;
_247_rgb *= 1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBrightBackdropShade_1[0] * smoothstep(0.85, 0.98, dot(_247_rgb, float3(0.2126, 0.7152, 0.0722)));
float3 _256_unlit = _247_rgb;
_247_rgb = float3(nativeGlassHighlight_material0_1_h3ff2f2h3(_globals, localDistance, _globals.materialNormal_1, sceneNormal, half3(_247_rgb)));
float _257_specularGain = mix(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDarkSpecularGain_1[0], _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBrightSpecularGain_1[0], clamp(dot(_256_unlit, float3(0.2126, 0.7152, 0.0722)), 0.0, 1.0));
_247_rgb = mix(_256_unlit, _247_rgb, _257_specularGain);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionDistance_1[0] > 0.0 && _249_inside > 0.0) {
float2 _258_tangent = float2(-_globals.materialNormal_1.y, _globals.materialNormal_1.x) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionSpread_1[0];
half4 _259_reflected = (nativeAtRadius_material0_1_h4f2f2f(_globals, localXY, (localXY + _globals.materialNormal_1 * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionDistance_1[0]) + _258_tangent, 0.0) + nativeAtRadius_material0_1_h4f2f2f(_globals, localXY, (localXY + _globals.materialNormal_1 * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionDistance_1[0]) - _258_tangent, 0.0)) * 0.5h;
_247_rgb = mix(_247_rgb, nativeUnpremul_material0_1_f3h4(_259_reflected), (_249_inside * _249_inside) * 0.1);
}
_247_rgb = shadeGlassPress_material0_1_f3f3f2f(_globals, _247_rgb, localXY, coverage);
_247_rgb = nativeLightingClampColor_material0_1_f3f3ff(_247_rgb, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[0]), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[0].y);
float _260_alpha = clamp(_248_materialAlpha, 0.0, 1.0);
half4 color = half4(half3(_247_rgb * _260_alpha), half(_260_alpha));
result += half(_globals.weights_1[0]) * (color - original);
}
}
if (_globals.weights_1[1] > 0.0) {
float2 localXY = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[1].xyz, float3(xy, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[1].xyz, float3(xy, 1.0)));
float2 localGradient = float2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[1].x * sceneNormal.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[1].x * sceneNormal.y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[1].y * sceneNormal.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[1].y * sceneNormal.y);
float localMetric = max(length(localGradient), 0.0001);
_globals.materialNormal_1 = localGradient / localMetric;
_globals.interactionIntensity_1 = groupInteraction;
_globals.interactionSpread_1 = groupSpread;
_globals.interactionPanel_1 = groupPanel;
_globals.interactionLocation_1 = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[1].xyz, float3(groupTouch, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[1].xyz, float3(groupTouch, 1.0)));
float localDistance = sceneDistance / localMetric;
if (nativeGlassOutputCoverage_material1_1_ff(_globals, localDistance) > 0.0 || coverage > 0.0) {
float ringDistance = localDistance;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[1].w > 0.0 && _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[1].y > 0.0) {
float2 ringOffset = float2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[1].y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[1].y) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadowOffset_1[1];
ringDistance = mergeGeometry_1_ff2b(_globals, xy - ringOffset, false) / localMetric;
}
float shadowDistance = localDistance;
if (coverage < 1.0 && (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[1].w > 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[1].w > 0.0)) {
float2 shadowOffset = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[1].xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowOffset_1[1]), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[1].xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowOffset_1[1]));
shadowDistance = mergeGeometry_1_ff2b(_globals, xy - shadowOffset, false) / localMetric;
}
float _261_radius = min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerRadius_1[1], min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[1].y) * 0.5);
float _262_localScale = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1 * localMetric;
half4 _263_original = original;
half4 _264_field;
if (coverage >= 1.0) _264_field = nativeGlassBackgroundBody_material1_1_h4f2ff2f(_globals, localXY, localDistance, _globals.materialNormal_1, _261_radius); else {
float _265_shadowShift = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[1].x * nativeBevel_material1_1_ffff(localDistance + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[1].y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[1].z, _261_radius);
half4 _266_shadow = nativeAtRadius_material1_1_h4f2f2f(_globals, localXY, localXY + _globals.materialNormal_1 * _265_shadowShift, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[1].w);
_264_field = nativeGlassExterior_material1_1_h4ffff2h4h4h4(_globals, localDistance, shadowDistance, ringDistance, _globals.materialNormal_1, _263_original, _266_shadow, _263_original);
if (coverage > 0.0) _264_field = mix(_264_field, nativeGlassBackgroundBody_material1_1_h4f2ff2f(_globals, localXY, localDistance, _globals.materialNormal_1, _261_radius), half(coverage));
}
float _267_alpha = clamp(nativeLightingRingAlpha_material1_1_ffff2(_globals, localDistance, ringDistance, _globals.materialNormal_1), 0.0, 1.0);
half4 _268_foreground = half4(0.0h, 0.0h, 0.0h, half(_267_alpha));
_264_field = _268_foreground + _264_field * (1.0h - _268_foreground.w);
bool _269_hasHighlight = nativeGlassFilterHighlight_material1_1_fff2f(_globals, localDistance, _globals.materialNormal_1, _262_localScale) > 1e-06;
if (_269_hasHighlight) {
half4 _270_material = _264_field;
half3 _271_exteriorFace = half3(nativeFace_material1_1_f3f3f(_globals, nativeUnpremul_material1_1_f3h4(_263_original), localDistance));
float _272_amount = nativeGlassFilterHighlight_material1_1_fff2f(_globals, localDistance, _globals.materialNormal_1, _262_localScale);
if (_272_amount > 1e-06) {
float3 _273_raw = float3(_263_original.xyz) / max(float(_263_original.w), 1e-06);
float3 _274_face = float3(_271_exteriorFace);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterOptions_1[1].x > 0.5) _274_face = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[1].y < 0.0 ? min(_274_face, _273_raw) : max(_274_face, _273_raw);
float _275_alpha = float(_270_material.w);
float3 _276_color = float3(_270_material.xyz) + (1.0 - _275_alpha) * mix(_273_raw, _274_face, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceOpacity_1[1] * _272_amount);
_276_color *= 1.0 + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[1].y * _272_amount) * (3.0 - 2.0 * _276_color);
float _277_resultAlpha = _275_alpha + ((1.0 - _275_alpha) * _272_amount) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterOptions_1[1].y;
_270_material = half4(half3(_276_color - (1.0 - _277_resultAlpha) * _273_raw), half(_277_resultAlpha));
}
_264_field = nativeGlassHoldingTone_material1_1_h4fh4(_globals, localDistance, _270_material);
} else _264_field = nativeGlassHoldingTone_material1_1_h4fh4(_globals, localDistance, _264_field);
float3 _278_fieldColor = nativeLightingClampColor_material1_1_f3f3ff(nativeUnpremul_material1_1_f3h4(_264_field), min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[1]), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[1].y);
_264_field = half4(half3(_278_fieldColor) * _264_field.w, _264_field.w);
half4 _279_composited = _264_field + _263_original * (1.0h - _264_field.w);
float3 _280_clamped = clamp(nativeUnpremul_material1_1_f3h4(_279_composited), float3(0.0), float3(min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[1])));
_279_composited = half4(half3(_280_clamped) * _279_composited.w, _279_composited.w);
float3 _281_rgb = nativeUnpremul_material1_1_f3h4(_279_composited);
float _282_materialAlpha = float(_279_composited.w);
float _283_inside = nativeBevel_material1_1_ffff(localDistance, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefraction_1[1].y, _261_radius);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentEnabled_1[1] > 0.5 && _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[1].w > 0.0) {
float4 _284_gradient = nativeGradientColor_material1_1_f4f(_globals, localDistance);
float4 _285_matrixInput = float4(_281_rgb, float(_279_composited.w));
float4 _286_result = float4(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix0_1[1], _285_matrixInput), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix1_1[1], _285_matrixInput), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix2_1[1], _285_matrixInput), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix3_1[1], _285_matrixInput)) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrixBias_1[1];
_286_result.xyz = nativeLightingClampColor_material1_1_f3f3ff(_286_result.xyz, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrixOptions_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrixOptions_1[1].y);
float4 _287_accent = _286_result;
_287_accent.w = clamp(_287_accent.w, 0.0, 1.0);
_287_accent.xyz = _287_accent.xyz * _287_accent.w;
float _288_mask = _284_gradient.w * coverage;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMaskOptions_1[1].y > 0.5) _288_mask *= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[1].w; else {
_287_accent.xyz = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[1].xyz * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[1].w + _287_accent.xyz * (1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[1].w);
_287_accent.w = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[1].w + _287_accent.w * (1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[1].w);
}
_287_accent *= clamp(_288_mask * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[1].w, 0.0, 1.0);
float _289_outAlpha = _287_accent.w + _282_materialAlpha * (1.0 - _287_accent.w);
_281_rgb = (_287_accent.xyz + (_281_rgb * _282_materialAlpha) * (1.0 - _287_accent.w)) / max(_289_outAlpha, 1e-06);
_282_materialAlpha = _289_outAlpha;
} else if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeTintOpacity_1[1] >= 0.0) {
_281_rgb = mix(_281_rgb, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[1].xyz, clamp((_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeTintOpacity_1[1] * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[1].w) * coverage, 0.0, 1.0));
}
_281_rgb *= 1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeEdgeAbsorption_1[1] * _283_inside;
_281_rgb *= 1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBrightBackdropShade_1[1] * smoothstep(0.85, 0.98, dot(_281_rgb, float3(0.2126, 0.7152, 0.0722)));
float3 _290_unlit = _281_rgb;
_281_rgb = float3(nativeGlassHighlight_material1_1_h3ff2f2h3(_globals, localDistance, _globals.materialNormal_1, sceneNormal, half3(_281_rgb)));
float _291_specularGain = mix(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDarkSpecularGain_1[1], _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBrightSpecularGain_1[1], clamp(dot(_290_unlit, float3(0.2126, 0.7152, 0.0722)), 0.0, 1.0));
_281_rgb = mix(_290_unlit, _281_rgb, _291_specularGain);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionDistance_1[1] > 0.0 && _283_inside > 0.0) {
float2 _292_tangent = float2(-_globals.materialNormal_1.y, _globals.materialNormal_1.x) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionSpread_1[1];
half4 _293_reflected = (nativeAtRadius_material1_1_h4f2f2f(_globals, localXY, (localXY + _globals.materialNormal_1 * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionDistance_1[1]) + _292_tangent, 0.0) + nativeAtRadius_material1_1_h4f2f2f(_globals, localXY, (localXY + _globals.materialNormal_1 * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionDistance_1[1]) - _292_tangent, 0.0)) * 0.5h;
_281_rgb = mix(_281_rgb, nativeUnpremul_material1_1_f3h4(_293_reflected), (_283_inside * _283_inside) * 0.1);
}
_281_rgb = shadeGlassPress_material1_1_f3f3f2f(_globals, _281_rgb, localXY, coverage);
_281_rgb = nativeLightingClampColor_material1_1_f3f3ff(_281_rgb, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[1]), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[1].y);
float _294_alpha = clamp(_282_materialAlpha, 0.0, 1.0);
half4 color = half4(half3(_281_rgb * _294_alpha), half(_294_alpha));
result += half(_globals.weights_1[1]) * (color - original);
}
}
return result;
}
fragment Outputs fragmentMain(Inputs _in [[stage_in]], const device CombinedUniforms& _anonInterface0 [[buffer(1)]], constant IntrinsicUniforms& _anonInterface1 [[buffer(0)]], texture2d<half> image_6_Tex [[texture(0)]], sampler image_6_Smplr [[sampler(0)]], texture2d<half> image_13_Tex [[texture(1)]], sampler image_13_Smplr [[sampler(1)]], texture2d<half> image_20_Tex [[texture(2)]], sampler image_20_Smplr [[sampler(2)]], bool _frontFacing [[front_facing]], float4 _fragCoord [[position]]) {
Globals _globals{&_anonInterface0, {}, &_anonInterface1, {image_6_Tex, image_6_Smplr}, {image_13_Tex, image_13_Smplr}, {image_20_Tex, image_20_Smplr}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}};
(void)_globals;
Outputs _out;
(void)_out;
_globals.uniformSsboIndex = _in.ssboIndexVar;
half4 outColor_1 = RuntimeEffect_1_h4f2(_globals, _in.localCoordsVar);
_out.sk_FragColor = outColor_1;
return _out;
}
