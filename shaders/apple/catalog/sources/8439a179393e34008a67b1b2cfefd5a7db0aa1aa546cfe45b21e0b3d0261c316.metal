#include <metal_stdlib>
#include <simd/simd.h>
#ifdef __clang__
#pragma clang diagnostic ignored "-Wall"
#endif
using namespace metal;
struct sampler2D {texture2d<half> tex;sampler smp;};half4 sample(sampler2D i, float2 p, float b=-0.475) { return i.tex.sample(i.smp, p, bias(b)); }half4 sample(sampler2D i, float3 p, float b=-0.475) { return i.tex.sample(i.smp, p.xy / p.z, bias(b)); }half4 sampleLod(sampler2D i, float2 p, float lod) { return i.tex.sample(i.smp, p, level(lod)); }half4 sampleLod(sampler2D i, float3 p, float lod) {return i.tex.sample(i.smp, p.xy / p.z, level(lod));}half4 sampleGrad(sampler2D i, float2 p, float2 dPdx, float2 dPdy) {return i.tex.sample(i.smp, p, gradient2d(dPdx, dPdy));}struct CombinedUniformData {
array<float2, 4> material_resolution_1;
array<float2, 4> material_lensCenter_1;
array<float2, 4> material_lensSize_1;
array<float, 4> material_cornerRadius_1;
array<float, 4> material_cornerCurve_1;
float externalShapeCoverage_1;
array<float, 4> material_maximumSampleRadius_1;
float contentScale_1;
float filterScale_1;
array<float, 4> material_interactionIntensity_1;
array<float, 4> material_interactionSpread_1;
array<float, 4> material_interactionPanel_1;
array<float2, 4> material_interactionLocation_1;
array<float, 4> material_bodyMode_1;
array<float, 4> material_tintMode_1;
array<float, 4> material_referenceAppearance_1;
array<float, 4> material_backdropLuma_1;
array<float4, 4> material_tint_1;
array<float, 4> material_nativeFaceBlack_1;
array<float3, 4> material_nativeFaceTransfer_1;
array<float4, 4> material_nativeFaceFill_1;
array<float2, 4> material_nativeFaceLuma_1;
array<float, 4> material_nativeFaceOpacity_1;
array<float3, 4> material_nativeFillOpacity_1;
array<float4, 4> material_nativeBlurDistances_1;
array<float4, 4> material_nativeBlurOpacities_1;
array<float4, 4> material_nativeRefraction_1;
array<float3, 4> material_nativeRefractionMask_1;
array<float2, 4> material_nativeSDRGradient_1;
array<float, 4> material_nativeDisplayHeadroom_1;
array<float, 4> material_nativeAccentEnabled_1;
array<float4, 4> material_nativeAccent0_1;
array<float4, 4> material_nativeAccent1_1;
array<float4, 4> material_nativeAccent2_1;
array<float3, 4> material_nativeAccentDistances_1;
array<float4, 4> material_nativeAccentTiming0_1;
array<float4, 4> material_nativeAccentTiming1_1;
array<float2, 4> material_nativeAccentTimingKnown_1;
array<float2, 4> material_nativeAccentMaskOptions_1;
array<float4, 4> material_nativeAccentFill_1;
array<float4, 4> material_nativeAccentMatrix0_1;
array<float4, 4> material_nativeAccentMatrix1_1;
array<float4, 4> material_nativeAccentMatrix2_1;
array<float4, 4> material_nativeAccentMatrix3_1;
array<float4, 4> material_nativeAccentMatrixBias_1;
array<float3, 4> material_nativeAccentMatrixOptions_1;
array<float, 4> material_nativeDispersion_1;
array<float, 4> material_nativeEdgeAbsorption_1;
array<float, 4> material_nativeTintOpacity_1;
array<float, 4> material_nativeBrightBackdropShade_1;
array<float, 4> material_nativeDarkSpecularGain_1;
array<float, 4> material_nativeBrightSpecularGain_1;
array<float, 4> material_nativeReflectionDistance_1;
array<float, 4> material_nativeReflectionSpread_1;
array<float4, 4> material_backdropPyramidRect_1;
array<float4, 4> material_backdropPyramidInfo_1;
array<float, 4> material_nativePyramidStretch_1;
array<float, 4> material_nativeMinimumBlurRadius_1;
array<float4, 4> material_nativeBlurRadii_1;
array<float4, 4> inverseX_1;
array<float4, 4> inverseY_1;
array<float4, 4> forwardX_1;
array<float4, 4> forwardY_1;
array<float4, 4> geometry_1;
array<float4, 4> outputBounds_1;
array<float, 4> itemAlpha_1;
float mergeSpacing_1;
array<float4, 4> material_cornerTop_1;
array<float4, 4> material_cornerTopCircle_1;
array<float4, 4> material_cornerRight_1;
array<float4, 4> material_cornerRightCircle_1;
array<float2, 4> material_nativeOutputDistance_1;
array<float4, 4> material_nativeShadowShape_1;
array<float2, 4> material_nativeShadowOffset_1;
array<float4, 4> material_nativeShadowTransfer_1;
array<float4, 4> material_nativeShadowFill_1;
array<float4, 4> material_nativeShadowResponse_1;
array<float4, 4> material_nativeRingShadow_1;
array<float, 4> material_nativeRingShadowOffset_1;
array<float4, 4> material_nativeBleedShape_1;
array<float4, 4> material_nativeBleedTransfer_1;
array<float2, 4> material_nativeBleedDistance_1;
array<float4, 4> material_nativeFilterHighlight_1;
array<float3, 4> material_nativeFilterHighlightColor_1;
array<float4, 4> material_nativeKeyHighlight_1;
array<float4, 4> material_nativeFillHighlight_1;
array<float4, 4> material_nativeKeyHighlightShape_1;
array<float4, 4> material_nativeFillHighlightShape_1;
array<float4, 4> material_nativeKeyHighlightColor_1;
array<float4, 4> material_nativeFillHighlightColor_1;
array<float4, 4> material_nativeHighlightResponse_1;
array<float4, 4> material_nativeHighlightMatrix0_1;
array<float4, 4> material_nativeHighlightMatrix1_1;
array<float4, 4> material_nativeHighlightMatrix2_1;
array<float4, 4> material_nativeHighlightMatrix3_1;
array<float4, 4> material_nativeHighlightMatrixBias_1;
array<float4, 4> material_nativeHighlightMatrixOptions_1;
array<float3, 4> material_nativeLightingClamp_1;
array<float, 4> material_nativeLightingDisplayHeadroom_1;
array<float4, 4> material_nativeHoldingTone_1;
array<float3, 4> material_nativeFilterOptions_1;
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
float4 upper2x2_23;
float2 translation_23;
float4 decalBounds_24;
float4 upper2x2_25;
float2 translation_25;
float2 invImgSize_27;
float4 subsetInsetClamp_27;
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
    sampler2D image_27;
    float cornerCurve_1;
    float interactionIntensity_1;
    float interactionSpread_1;
    float interactionPanel_1;
    float2 interactionLocation_1;
    array<float, 4> weights_1;
    array<float, 4> distances_1;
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
half4 sk_decal_image_24_h4f2f4(float2 b, float4 c);
float circularBoxSDF_1_ff2f2f(float2 p, float2 halfDim, float r);
float3 continuousOctant_1_f3f2f4f4(float2 p, float4 se, float4 circle);
float3 continuousCornerSample_1_f3f2f2(thread Globals& _globals, float2 p, float2 halfDim);
float2 lensNormalDirection_1_f2f2f2f(thread Globals& _globals, float2 p, float2 halfDim, float r);
float3 roundedBoxSample_1_f3f2f2f(thread Globals& _globals, float2 p, float2 halfDim, float r);
float3 itemDistance0_1_f3f2(float2 xy);
float3 itemDistance1_1_f3f2(float2 xy);
float3 itemDistance2_1_f3f2(float2 xy);
float3 itemDistance3_1_f3f2(float2 xy);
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
float2 groupXY_material2_1_f2f2(thread Globals& _globals, float2 xy);
half4 groupBackdrop_material2_1_h4f2(thread Globals& _globals, float2 xy);
half4 groupSharp_material2_1_h4f2(thread Globals& _globals, float2 xy);
float nativeLightingAA_material2_1_f();
float nativeLightingHeadroom_material2_1_f(thread Globals& _globals);
float nativeLightingLuma_material2_1_ff3(float3 c);
float3 nativeLightingUnpremul_material2_1_f3h4(half4 c);
float nativeGlassOutputCoverage_material2_1_ff(thread Globals& _globals, float sdf);
float3 nativeLightingTransfer_material2_1_f3f3fff(float3 c, float black, float white, float saturation);
float3 nativeLightingClampColor_material2_1_f3f3ff(float3 c, float limit, float preserveHue);
float nativeLightingErfc_material2_1_ff(float valueInput);
float nativeLightingRingAlpha_material2_1_ffff2(thread Globals& _globals, float sdf, float shiftedRingSDF, float2 normal);
half4 nativeLightingOver_material2_1_h4h4h4(half4 foreground, half4 background);
float nativeLightingBias_material2_1_fff(float coverage, float amount);
float nativeLightingSDFBand_material2_1_fffff2(thread Globals& _globals, float sdf, float height, float curvature, float2 normal);
float nativeLightingSDFDirection_material2_1_ff2ff(float2 normal, float angle, float spread);
float nativeGlassFilterHighlight_material2_1_fff2f(thread Globals& _globals, float sdf, float2 normal, float localScale);
half4 nativeGlassHoldingTone_material2_1_h4fh4(thread Globals& _globals, float sdf, half4 material);
half4 nativeGlassBackgroundFinalize_material2_1_h4fh4h4h3ff2f(float sdf, half4 material, half4 original, half3 exteriorFace, float faceOpacity, float2 normal, float localScale);
half4 nativeGlassExterior_material2_1_h4ffff2h4h4h4(thread Globals& _globals, float sdf, float shiftedShadowSDF, float shiftedRingSDF, float2 normal, half4 backdrop, half4 blurredBackdrop, half4 bleedBackdrop);
float nativeGlassBleedEdge_material2_1_ff(thread Globals& _globals, float sdf);
half3 nativeGlassBleed_material2_1_h3fh3h4(float sdf, half3 body, half4 bleedBackdrop);
half4 nativeGlassRingComposite_material2_1_h4fff2fh4(float sdf, float shiftedRingSDF, float2 normal, float fieldAlpha, half4 material);
float4 nativeLightingHighlightMatrix_material2_1_f4f4(float4 c);
half3 nativeGlassHighlight_material2_1_h3ff2f2h3(thread Globals& _globals, float sdf, float2 localNormal, float2 globalNormal, half3 backdrop);
float3 shadeGlassPress_material2_1_f3f3f2f(thread Globals& _globals, float3 base, float2 point, float coverage);
float2 nativeSampleXY_material2_1_f2f2f2(thread Globals& _globals, float2 origin, float2 target);
float2 nativeSamplingWorld_material2_1_f2f2(float2 xy);
float nativeRadiusLOD_material2_1_ff(thread Globals& _globals, float radius);
float2 nativePyramidPosition_material2_1_f2f2f(thread Globals& _globals, float2 worldXY, float level);
half4 nativePyramidAt_material2_1_h4f2f(thread Globals& _globals, float2 worldXY, float lod);
half4 nativeAtRadius_material2_1_h4f2f2f(thread Globals& _globals, float2 origin, float2 target, float radius);
half4 nativeSharp_material2_1_h4f2f2(float2 origin, float2 target);
half4 nativeBleed_material2_1_h4f2f2(float2 origin, float2 target);
half4 nativeShadow_material2_1_h4f2f2(float2 origin, float2 target);
float3 nativeUnpremul_material2_1_f3h4(half4 p);
float nativeLinearRamp_material2_1_ffff(float x, float a, float b);
float nativeBlurCoverage_material2_1_ff(thread Globals& _globals, float d);
float3 nativeFace_material2_1_f3f3f(thread Globals& _globals, float3 color, float sdf);
float4 nativeAccentMatrix_material2_1_f4f4(float4 color);
float nativeCubic_material2_1_ffff(float t, float p1, float p2);
float nativeTiming_material2_1_fff4f(float x, float4 control, float known);
float4 nativeGradientColor_material2_1_f4f(thread Globals& _globals, float d);
float nativeBevel_material2_1_ffff(float _0_distance, float height, float radius);
half4 nativeGlassBackgroundBody_material2_1_h4f2ff2f(thread Globals& _globals, float2 xy, float sdf, float2 normal, float radius);
half4 nativeGlassDecorate_material2_1_h4f2ff2f2fh4f(float2 xy, float sdf, float2 normal, float2 worldNormal, float radius, half4 material, float surfaceCoverage);
half4 nativeGlassSurface_material2_1_h4f2ff2f2fffh4ffb(float2 xy, float sdf, float2 normal, float2 worldNormal, float radius, float shadowSDF, float ringSDF, half4 original, float coverage, float localScale, bool readSharp);
half4 nativeGlassSurface_material2_1_h4f2ff2f2fffh4ff(float2 xy, float sdf, float2 normal, float2 worldNormal, float radius, float shadowSDF, float ringSDF, half4 original, float coverage, float localScale);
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
float2 _32_q = (abs(p) - halfDim) + r;
return float3((length(max(_32_q, 0.0)) + min(max(_32_q.x, _32_q.y), 0.0)) - r, lensNormalDirection_1_f2f2f2f(_globals, p, halfDim, r));
}
float mergeGeometry_1_ff2b(thread Globals& _globals, float2 xy, bool record) {
float4 _33_g = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].geometry_1[0];
float2 _34_p = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[0].xyz, float3(xy, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[0].xyz, float3(xy, 1.0))) - _33_g.xy * 0.5;
_globals.cornerCurve_1 = _33_g.w;
_globals.cornerTop_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerTop_1[0];
_globals.cornerTopCircle_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerTopCircle_1[0];
_globals.cornerRight_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerRight_1[0];
_globals.cornerRightCircle_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerRightCircle_1[0];
float _35_r = min(_33_g.z, min(_33_g.x, _33_g.y) * 0.5);
float3 _36_surface = roundedBoxSample_1_f3f2f2f(_globals, _34_p, _33_g.xy * 0.5, _35_r);
float _37_d = _36_surface.x;
float2 _38_n = _36_surface.yz;
float2 _39_gradient = float2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[0].x * _38_n.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[0].x * _38_n.y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[0].y * _38_n.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[0].y * _38_n.y);
float _40_magnitude = max(length(_39_gradient), 0.0001);
float3 first = float3(_37_d / _40_magnitude, _39_gradient / _40_magnitude);
float d = first.x;
_globals.mergedNormal_1 = first.yz;
if (record) {
_globals.weights_1[0] = 1.0;
_globals.distances_1[0] = d;
_globals.geometryBlended_1 = false;
}
{
float4 _41_g = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].geometry_1[1];
float2 _42_p = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[1].xyz, float3(xy, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[1].xyz, float3(xy, 1.0))) - _41_g.xy * 0.5;
_globals.cornerCurve_1 = _41_g.w;
_globals.cornerTop_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerTop_1[1];
_globals.cornerTopCircle_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerTopCircle_1[1];
_globals.cornerRight_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerRight_1[1];
_globals.cornerRightCircle_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerRightCircle_1[1];
float _43_r = min(_41_g.z, min(_41_g.x, _41_g.y) * 0.5);
float3 _44_surface = roundedBoxSample_1_f3f2f2f(_globals, _42_p, _41_g.xy * 0.5, _43_r);
float _45_d = _44_surface.x;
float2 _46_n = _44_surface.yz;
float2 _47_gradient = float2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[1].x * _46_n.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[1].x * _46_n.y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[1].y * _46_n.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[1].y * _46_n.y);
float _48_magnitude = max(length(_47_gradient), 0.0001);
float3 item = float3(_45_d / _48_magnitude, _47_gradient / _48_magnitude);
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
{
float4 _49_g = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].geometry_1[2];
float2 _50_p = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[2].xyz, float3(xy, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[2].xyz, float3(xy, 1.0))) - _49_g.xy * 0.5;
_globals.cornerCurve_1 = _49_g.w;
_globals.cornerTop_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerTop_1[2];
_globals.cornerTopCircle_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerTopCircle_1[2];
_globals.cornerRight_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerRight_1[2];
_globals.cornerRightCircle_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerRightCircle_1[2];
float _51_r = min(_49_g.z, min(_49_g.x, _49_g.y) * 0.5);
float3 _52_surface = roundedBoxSample_1_f3f2f2f(_globals, _50_p, _49_g.xy * 0.5, _51_r);
float _53_d = _52_surface.x;
float2 _54_n = _52_surface.yz;
float2 _55_gradient = float2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[2].x * _54_n.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[2].x * _54_n.y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[2].y * _54_n.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[2].y * _54_n.y);
float _56_magnitude = max(length(_55_gradient), 0.0001);
float3 item = float3(_53_d / _56_magnitude, _55_gradient / _56_magnitude);
float other = item.x;
if (record) _globals.distances_1[2] = other;
float k = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].mergeSpacing_1 * clamp(0.5 - 0.5 * dot(item.yz, _globals.mergedNormal_1 / max(length(_globals.mergedNormal_1), 0.0001)), 0.0, 1.0);
float h = k > 0.0001 ? clamp(0.5 + (0.5 * (other - d)) / k, 0.0, 1.0) : float(d <= other);
if (record) _globals.weights_1[0] *= h;
if (record) _globals.weights_1[1] *= h;
if (record) {
_globals.weights_1[2] = 1.0 - h;
_globals.geometryBlended_1 = _globals.geometryBlended_1 || h > 0.0 && h < 1.0;
}
_globals.mergedNormal_1 = mix(item.yz, _globals.mergedNormal_1, h);
d = mix(other, d, h) - (k * h) * (1.0 - h);
}
{
float4 _57_g = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].geometry_1[3];
float2 _58_p = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[3].xyz, float3(xy, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[3].xyz, float3(xy, 1.0))) - _57_g.xy * 0.5;
_globals.cornerCurve_1 = _57_g.w;
_globals.cornerTop_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerTop_1[3];
_globals.cornerTopCircle_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerTopCircle_1[3];
_globals.cornerRight_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerRight_1[3];
_globals.cornerRightCircle_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerRightCircle_1[3];
float _59_r = min(_57_g.z, min(_57_g.x, _57_g.y) * 0.5);
float3 _60_surface = roundedBoxSample_1_f3f2f2f(_globals, _58_p, _57_g.xy * 0.5, _59_r);
float _61_d = _60_surface.x;
float2 _62_n = _60_surface.yz;
float2 _63_gradient = float2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[3].x * _62_n.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[3].x * _62_n.y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[3].y * _62_n.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[3].y * _62_n.y);
float _64_magnitude = max(length(_63_gradient), 0.0001);
float3 item = float3(_61_d / _64_magnitude, _63_gradient / _64_magnitude);
float other = item.x;
if (record) _globals.distances_1[3] = other;
float k = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].mergeSpacing_1 * clamp(0.5 - 0.5 * dot(item.yz, _globals.mergedNormal_1 / max(length(_globals.mergedNormal_1), 0.0001)), 0.0, 1.0);
float h = k > 0.0001 ? clamp(0.5 + (0.5 * (other - d)) / k, 0.0, 1.0) : float(d <= other);
if (record) _globals.weights_1[0] *= h;
if (record) _globals.weights_1[1] *= h;
if (record) _globals.weights_1[2] *= h;
if (record) {
_globals.weights_1[3] = 1.0 - h;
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
float2 _65_pos = float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_9.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_9.zw) * p + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_9;
half4 _66_e = half4(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].decalBounds_10 - _65_pos.xyxy) * half4(-1.0h, -1.0h, 1.0h, 1.0h);
_66_e = saturate(_66_e + 0.5h);
float4 _67_c = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].subsetInsetClamp_13;
return (((_66_e.x * _66_e.y) * _66_e.z) * _66_e.w) * q_Qh4f2f2Z(clamp(float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_11.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_11.zw) * _65_pos + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_11, _67_c.xy, _67_c.zw), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].invImgSize_13, _globals.image_13);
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
float4 _72_c = float4(unlitColor, 1.0);
float4 _73_result = float4(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix0_1[0], _72_c), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix1_1[0], _72_c), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix2_1[0], _72_c), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix3_1[0], _72_c)) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixBias_1[0];
_73_result.xyz = nativeLightingClampColor_material0_1_f3f3ff(_73_result.xyz, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixOptions_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixOptions_1[0].y);
float4 transformed = _73_result;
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
float2 _74_xy = nativeSampleXY_material0_1_f2f2f2(_globals, xy, xy);
float2 world = groupXY_material0_1_f2f2(_globals, _74_xy);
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
float2 _75_target = xy + (normal * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[0].x) * nativeBevel_material0_1_ffff(sdf, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[0].z, radius);
{
half4 _76_bleedBackdrop = nativeAtRadius_material0_1_h4f2f2f(_globals, xy, _75_target, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[0].z);
float3 _77_color = float3(half3(rgb));
float _78_edge = nativeGlassBleedEdge_material0_1_ff(_globals, sdf);
if (_78_edge > 0.0) {
float _79_luminance = clamp(dot(_77_color, float3(0.2125, 0.7154, 0.0721)), 0.0, 1.0);
float _80_tone = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[0].w > 0.5 ? _79_luminance : 1.0 - _79_luminance;
float _81_gain = (_80_tone * _80_tone) * _78_edge;
_81_gain *= _81_gain;
float3 _82_c = float3(_76_bleedBackdrop.xyz) / max(float(_76_bleedBackdrop.w), 1e-06);
float _83_black = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[0].x;
float _84_luma = dot(_82_c, float3(0.2126, 0.7152, 0.0722));
float3 _85_bleed = float3(_83_black + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[0].y - _83_black) * _84_luma) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[0].z * (_82_c - float3(_84_luma));
_77_color = mix(_77_color, _85_bleed, clamp(_81_gain * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[0].w, 0.0, 1.0));
}
rgb = float3(half3(_77_color));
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
float2 _149_pos = float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_16.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_16.zw) * p + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_16;
half4 _150_e = half4(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].decalBounds_17 - _149_pos.xyxy) * half4(-1.0h, -1.0h, 1.0h, 1.0h);
_150_e = saturate(_150_e + 0.5h);
float4 _151_c = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].subsetInsetClamp_20;
return (((_150_e.x * _150_e.y) * _150_e.z) * _150_e.w) * q_Qh4f2f2Z(clamp(float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_18.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_18.zw) * _149_pos + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_18, _151_c.xy, _151_c.zw), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].invImgSize_20, _globals.image_20);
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
float4 _156_c = float4(unlitColor, 1.0);
float4 _157_result = float4(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix0_1[1], _156_c), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix1_1[1], _156_c), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix2_1[1], _156_c), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix3_1[1], _156_c)) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixBias_1[1];
_157_result.xyz = nativeLightingClampColor_material1_1_f3f3ff(_157_result.xyz, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixOptions_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixOptions_1[1].y);
float4 transformed = _157_result;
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
float2 _158_xy = nativeSampleXY_material1_1_f2f2f2(_globals, xy, xy);
float2 world = groupXY_material1_1_f2f2(_globals, _158_xy);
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
float2 _159_target = xy + (normal * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[1].x) * nativeBevel_material1_1_ffff(sdf, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[1].z, radius);
{
half4 _160_bleedBackdrop = nativeAtRadius_material1_1_h4f2f2f(_globals, xy, _159_target, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[1].z);
float3 _161_color = float3(half3(rgb));
float _162_edge = nativeGlassBleedEdge_material1_1_ff(_globals, sdf);
if (_162_edge > 0.0) {
float _163_luminance = clamp(dot(_161_color, float3(0.2125, 0.7154, 0.0721)), 0.0, 1.0);
float _164_tone = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[1].w > 0.5 ? _163_luminance : 1.0 - _163_luminance;
float _165_gain = (_164_tone * _164_tone) * _162_edge;
_165_gain *= _165_gain;
float3 _166_c = float3(_160_bleedBackdrop.xyz) / max(float(_160_bleedBackdrop.w), 1e-06);
float _167_black = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[1].x;
float _168_luma = dot(_166_c, float3(0.2126, 0.7152, 0.0722));
float3 _169_bleed = float3(_167_black + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[1].y - _167_black) * _168_luma) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[1].z * (_166_c - float3(_168_luma));
_161_color = mix(_161_color, _169_bleed, clamp(_165_gain * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[1].w, 0.0, 1.0));
}
rgb = float3(half3(_161_color));
}
}
return half4(half3(rgb), half(bodyAlpha));
}
float2 groupXY_material2_1_f2f2(thread Globals& _globals, float2 xy) {
float3 p = float3(xy / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].filterScale_1, 1.0), 1.0);
return float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[2].xyz, p), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[2].xyz, p)) * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].filterScale_1, 1.0);
}
half4 groupBackdrop_material2_1_h4f2(thread Globals& _globals, float2 xy) {
float2 p = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[2].w < 0.0 ? groupXY_material2_1_f2f2(_globals, xy) : xy;
float2 _233_pos = float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_23.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_23.zw) * p + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_23;
half4 _234_e = half4(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].decalBounds_24 - _233_pos.xyxy) * half4(-1.0h, -1.0h, 1.0h, 1.0h);
_234_e = saturate(_234_e + 0.5h);
float4 _235_c = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].subsetInsetClamp_27;
return (((_234_e.x * _234_e.y) * _234_e.z) * _234_e.w) * q_Qh4f2f2Z(clamp(float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_25.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_25.zw) * _233_pos + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_25, _235_c.xy, _235_c.zw), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].invImgSize_27, _globals.image_27);
}
half4 groupSharp_material2_1_h4f2(thread Globals& _globals, float2 xy) {
return LocalMatrix_2_h4f2(_globals, groupXY_material2_1_f2f2(_globals, xy));
}
float nativeLightingHeadroom_material2_1_f(thread Globals& _globals) {
return min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[2].z, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingDisplayHeadroom_1[2]);
}
float nativeGlassOutputCoverage_material2_1_ff(thread Globals& _globals, float sdf) {
float aa = 0.5 / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0);
return smoothstep(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeOutputDistance_1[2].x - aa, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeOutputDistance_1[2].x + aa, sdf) * (1.0 - smoothstep(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeOutputDistance_1[2].y - aa, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeOutputDistance_1[2].y + aa, sdf));
}
float3 nativeLightingClampColor_material2_1_f3f3ff(float3 c, float limit, float preserveHue) {
if (limit <= 0.0) return c;
if (preserveHue > 0.5) {
float maximum = max(max(c.x, c.y), c.z);
return maximum > limit ? c * (limit / maximum) : c;
}
return clamp(c, float3(-0.75), float3(limit));
}
float nativeLightingErfc_material2_1_ff(float valueInput) {
half x = half(clamp(valueInput, -2.0, 2.0));
half square = x * x;
half value = 0.002954483h * square + -0.0344543457h;
value = value * square + 0.168212891h;
value = value * square + -0.5605469h;
return clamp(float(value * x + 0.5h), 0.0, 1.0);
}
float nativeLightingRingAlpha_material2_1_ffff2(thread Globals& _globals, float sdf, float shiftedRingSDF, float2 normal) {
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[2].w <= 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[2].y <= 0.0) return 0.0;
float inverseRadius = 1.0 / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[2].x, 1e-06);
float start = (shiftedRingSDF * inverseRadius) * 0.707106769;
float finish = ((shiftedRingSDF + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[2].y) * inverseRadius) * 0.707106769;
if (finish <= -2.0 || start >= 2.0) return 0.0;
float ring = clamp(nativeLightingErfc_material2_1_ff(start) - nativeLightingErfc_material2_1_ff(finish), 0.0, 1.0);
float width = max((abs(normal.x) + abs(normal.y)) / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0001);
float coverage = clamp(0.5 - sdf / width, 0.0, 1.0);
return (ring * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[2].w) * mix(1.0, coverage, clamp(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[2].z, 0.0, 1.0));
}
float nativeLightingBias_material2_1_fff(float coverage, float amount) {
amount = clamp(amount, 0.0, 1.0);
if (amount <= 0.0 || coverage <= 0.0) return 0.0;
float coefficient = 1.0 / max(amount, 1e-06) - 2.0;
return coverage / max(1.0 + coefficient * (1.0 - coverage), 1e-06);
}
float nativeLightingSDFBand_material2_1_fffff2(thread Globals& _globals, float sdf, float height, float curvature, float2 normal) {
if (height <= 0.0) return 0.0;
float depth = -sdf;
if (depth < -5.0) return 0.0;
float t = clamp(depth / height, 0.0, 1.0);
if (t >= 1.0) return 0.0;
float shape = mix(1.0, 1.0 - t, curvature);
float width = max((abs(normal.x) + abs(normal.y)) / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0001);
return (shape * clamp(depth / width + 0.5, 0.0, 1.0)) * clamp((height - depth) / width + 0.5, 0.0, 1.0);
}
float nativeLightingSDFDirection_material2_1_ff2ff(float2 normal, float angle, float spread) {
float threshold = cos(clamp(abs(spread), 0.0001, 3.14159274));
float cosine = dot(normal, float2(cos(angle - 1.57079637), sin(angle - 1.57079637)));
return clamp((cosine - threshold) / max(1.0 - threshold, 1e-06), 0.0, 1.0);
}
float nativeGlassFilterHighlight_material2_1_fff2f(thread Globals& _globals, float sdf, float2 normal, float localScale) {
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[2].x <= 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[2].z <= 0.0) return 0.0;
float2 localNormal = (normal * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0)) / max(localScale, 1.0);
float band;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterOptions_1[2].z > 0.5) {
float width = max((abs(localNormal.x) + abs(localNormal.y)) / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0001);
float coverage = clamp(0.5 - sdf / width, 0.0, 1.0);
float depth = -(sdf + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[2].x);
band = (1.0 - coverage) * clamp(depth / width + 0.5, 0.0, 1.0);
} else {
band = nativeLightingSDFBand_material2_1_fffff2(_globals, sdf + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[2].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[2].z, 0.75, localNormal);
}
if (band <= 0.0) return 0.0;
float spread = nativeLightingHeadroom_material2_1_f(_globals) <= 1.0 ? _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[2].z : _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[2].w;
float threshold = cos(clamp(abs(spread), 0.0001, 3.14159274));
float cosine = dot(normal, float2(sin(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[2].y), -cos(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[2].y)));
float2 angular = clamp((float2(cosine, -cosine) - threshold) / max(1.0 - threshold, 1e-06), 0.0, 1.0);
return nativeLightingBias_material2_1_fff(band * angular.x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[2].x) + nativeLightingBias_material2_1_fff(band * angular.y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlight_1[2].x);
}
half4 nativeGlassHoldingTone_material2_1_h4fh4(thread Globals& _globals, float sdf, half4 material) {
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[2].x <= 0.0) return material;
float span = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[2].w - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[2].z;
float progress = abs(span) > 1e-06 ? clamp((sdf - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[2].z) / span, 0.0, 1.0) : 0.0;
float weight = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[2].x * (1.0 - progress);
float alpha = clamp(float(material.w), 0.0, 1.0);
float3 target = ((float3(material.xyz) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHoldingTone_1[2].y) * alpha) / max(float(material.w), 1e-06);
return mix(material, half4(half3(target), half(alpha)), half(weight));
}
half4 nativeGlassExterior_material2_1_h4ffff2h4h4h4(thread Globals& _globals, float sdf, float shiftedShadowSDF, float shiftedRingSDF, float2 normal, half4 backdrop, half4 blurredBackdrop, half4 bleedBackdrop) {
float outputMask = nativeGlassOutputCoverage_material2_1_ff(_globals, sdf);
if (outputMask <= 0.0) return half4(0.0h);
float3 shadowSource = float3(blurredBackdrop.xyz) / max(float(blurredBackdrop.w), 1e-06);
half4 result = half4(0.0h);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[2].w > 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[2].w > 0.0) {
float coverage = nativeLightingErfc_material2_1_ff(shiftedShadowSDF / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[2].x, 1e-06));
float sourceLuma = dot(shadowSource, float3(0.2126, 0.7152, 0.0722));
float3 linear = (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowTransfer_1[2].y - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowTransfer_1[2].x) * float3(sourceLuma) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowTransfer_1[2].z * (shadowSource - float3(sourceLuma));
float fillAlpha = clamp(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowFill_1[2].w, 0.0, 1.0);
float3 bias = float3(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowTransfer_1[2].x) * (1.0 - fillAlpha) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowFill_1[2].xyz * fillAlpha;
float contribution = clamp(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[2].z, 0.0, 1.0);
float3 transformed = (linear * (1.0 - fillAlpha)) * contribution + bias;
float nativeAlpha = mix(fillAlpha, 1.0, contribution);
float opacity = clamp(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[2].w, 0.0, 1.0);
float alpha = (coverage * opacity) * nativeAlpha;
transformed /= max(nativeAlpha, 1e-06);
result = half4(half3(transformed * alpha), half(alpha));
}
return result * half(outputMask);
}
float nativeGlassBleedEdge_material2_1_ff(thread Globals& _globals, float sdf) {
if (sdf > 0.5 / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0) || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[2].w <= 0.0) return 0.0;
float span = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedDistance_1[2].y - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedDistance_1[2].x;
return abs(span) > 1e-06 ? clamp((sdf - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedDistance_1[2].x) / span, 0.0, 1.0) : float(sdf <= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedDistance_1[2].x);
}
half3 nativeGlassHighlight_material2_1_h3ff2f2h3(thread Globals& _globals, float sdf, float2 localNormal, float2 globalNormal, half3 backdrop) {
float3 color = float3(backdrop);
float2 normal = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[2].w > 0.5 ? globalNormal : localNormal;
float norm = length(normal);
if (norm > 1e-05) normal /= norm;
float keyHeight = max(0.0, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[2].y * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlightShape_1[2].x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlightShape_1[2].y);
float fillHeight = max(0.0, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[2].y * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlightShape_1[2].x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlightShape_1[2].y);
float keySpread = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[2].w * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlightShape_1[2].z + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlightShape_1[2].w;
float fillSpread = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[2].w * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlightShape_1[2].z + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlightShape_1[2].w;
float curvature = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[2].x;
float key = 0.0;
float fill = 0.0;
float localSDF = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[2].w > 0.5 ? sdf / max(norm, 1e-06) : sdf;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[2].z > 0.0) {
float primary = nativeLightingSDFBand_material2_1_fffff2(_globals, localSDF, keyHeight, curvature, normal);
float diffuse = nativeLightingSDFBand_material2_1_fffff2(_globals, localSDF, keyHeight * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixOptions_1[2].w, 1.0, normal);
if (primary > 0.0) primary *= nativeLightingSDFDirection_material2_1_ff2ff(normal, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[2].x, keySpread);
if (diffuse > 0.0) diffuse *= nativeLightingSDFDirection_material2_1_ff2ff(normal, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[2].x, keySpread * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[2].z);
key = nativeLightingBias_material2_1_fff(primary, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[2].z) + nativeLightingBias_material2_1_fff(diffuse, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlight_1[2].z * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[2].y);
}
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[2].z > 0.0) {
float primary = nativeLightingSDFBand_material2_1_fffff2(_globals, localSDF, fillHeight, curvature, normal);
float diffuse = nativeLightingSDFBand_material2_1_fffff2(_globals, localSDF, fillHeight * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixOptions_1[2].w, 1.0, normal);
if (primary > 0.0) primary *= nativeLightingSDFDirection_material2_1_ff2ff(normal, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[2].x, fillSpread);
if (diffuse > 0.0) diffuse *= nativeLightingSDFDirection_material2_1_ff2ff(normal, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[2].x, fillSpread * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[2].z);
fill = nativeLightingBias_material2_1_fff(primary, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[2].z) + nativeLightingBias_material2_1_fff(diffuse, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlight_1[2].z * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightResponse_1[2].y);
}
float3 unlitColor = color;
float coverage = key * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeKeyHighlightColor_1[2].w + fill * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillHighlightColor_1[2].w;
if (coverage == 0.0) return half3(nativeLightingClampColor_material2_1_f3f3ff(unlitColor, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[2].x, nativeLightingHeadroom_material2_1_f(_globals)), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[2].y));
float4 _240_c = float4(unlitColor, 1.0);
float4 _241_result = float4(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix0_1[2], _240_c), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix1_1[2], _240_c), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix2_1[2], _240_c), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrix3_1[2], _240_c)) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixBias_1[2];
_241_result.xyz = nativeLightingClampColor_material2_1_f3f3ff(_241_result.xyz, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixOptions_1[2].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeHighlightMatrixOptions_1[2].y);
float4 transformed = _241_result;
coverage *= clamp(transformed.w, 0.0, 1.0);
color = unlitColor + coverage * (transformed.xyz - unlitColor);
return half3(nativeLightingClampColor_material2_1_f3f3ff(color, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[2].x, nativeLightingHeadroom_material2_1_f(_globals)), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[2].y));
}
float3 shadeGlassPress_material2_1_f3f3f2f(thread Globals& _globals, float3 base, float2 point, float coverage) {
float glow = clamp(_globals.interactionIntensity_1, 0.0, 1.0) * coverage;
if (glow <= 0.0) return base;
float spread = clamp(_globals.interactionSpread_1, 0.0, 1.0);
float2 offset = point - _globals.interactionLocation_1;
float radius = mix(82.0, 182.0, spread);
float field = exp((-0.5 * dot(offset, offset)) / (radius * radius));
float shortSide = max(1.0, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[2].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[2].y));
float longSide = max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[2].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[2].y);
float panel = smoothstep(82.0, 206.0, shortSide);
float compactPeak = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_bodyMode_1[2] > 0.5 ? mix(0.21, 0.28, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropLuma_1[2]) : (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[2] > 1.5 ? mix(0.35, 0.37, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropLuma_1[2]) : mix(0.44, 0.51, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropLuma_1[2]));
float peak = (mix(compactPeak, compactPeak * 0.19, panel) * mix(1.0, 2.0, _globals.interactionPanel_1 * panel)) * mix(1.0, 0.58, spread);
float3 lit = mix(base, float3(1.0), (field * peak) * glow);
float platter = (float(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_bodyMode_1[2] < 0.5 && _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[2] < 0.5) * smoothstep(160.0, 280.0, longSide)) * smoothstep(2.5, 4.0, longSide / shortSide);
if (platter > 0.0) {
float brightest = max(base.x, max(base.y, base.z));
float range = brightest - min(base.x, min(base.y, base.z));
float neutral = 1.0 - smoothstep(0.01, 0.1, range);
float light = smoothstep(0.15, 0.85, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropLuma_1[2]);
float gain = mix(1.18 - 0.06 * brightest, 1.06, light);
float3 transmitted = mix(float3(dot(base, float3(0.2126, 0.7152, 0.0722))), base, mix(1.03, 1.06, light)) * gain;
transmitted += float3(neutral * mix(0.02745098, 0.04509804, light));
lit = mix(lit, mix(base, transmitted, field * glow), platter);
}
return lit;
}
float2 nativeSampleXY_material2_1_f2f2f2(thread Globals& _globals, float2 origin, float2 target) {
float2 offset = target - origin;
return (origin + offset * min(1.0, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_maximumSampleRadius_1[2] / max(length(offset), 0.0001))) * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].filterScale_1, 1.0);
}
float nativeRadiusLOD_material2_1_ff(thread Globals& _globals, float radius) {
float r = (((max(radius, 0.0) * 1.6) * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].filterScale_1, 1.0)) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[2].z) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativePyramidStretch_1[2];
float minRadius = (((_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeMinimumBlurRadius_1[2] * 1.6) * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].filterScale_1, 1.0)) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[2].z) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativePyramidStretch_1[2];
float base = float(minRadius >= 2.0);
r *= float(base > 0.5 ? 0.5 : 1.0);
return base + max(0.0, log2(r < 2.0 ? 1.0 + r * 0.5 : r));
}
float2 nativePyramidPosition_material2_1_f2f2f(thread Globals& _globals, float2 worldXY, float level) {
float divisor = exp2(level);
float width = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[2].x;
float height = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[2].y;
float2 tile = float2(1.0);
if (level > 0.5) {
tile.x = width + 3.0;
tile.y = tile.y + (height * (1.0 - 2.0 / divisor) + 2.0 * (level - 1.0));
}
float2 size = float2(width, height) / divisor;
float2 p = (worldXY * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[2].z - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidRect_1[2].xy) / divisor;
return tile + clamp(p, float2(0.5), max(size - 0.5, float2(0.5)));
}
half4 nativePyramidAt_material2_1_h4f2f(thread Globals& _globals, float2 worldXY, float lod) {
lod = clamp(lod, 0.0, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[2].w);
float first = floor(lod);
float second = min(first + 1.0, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[2].w);
half4 low = groupBackdrop_material2_1_h4f2(_globals, nativePyramidPosition_material2_1_f2f2f(_globals, worldXY, first));
if (fract(lod) == 0.0 || first == second) return low;
return mix(low, groupBackdrop_material2_1_h4f2(_globals, nativePyramidPosition_material2_1_f2f2f(_globals, worldXY, second)), half(fract(lod)));
}
half4 nativeAtRadius_material2_1_h4f2f2f(thread Globals& _globals, float2 origin, float2 target, float radius) {
float2 sampleXY = nativeSampleXY_material2_1_f2f2f2(_globals, origin, target);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[2].w < 0.0) return radius > 0.0 ? groupBackdrop_material2_1_h4f2(_globals, sampleXY) : groupSharp_material2_1_h4f2(_globals, sampleXY);
return nativePyramidAt_material2_1_h4f2f(_globals, groupXY_material2_1_f2f2(_globals, sampleXY), nativeRadiusLOD_material2_1_ff(_globals, radius));
}
float3 nativeUnpremul_material2_1_f3h4(half4 p) {
return float3(p.xyz) / max(float(p.w), 1e-06);
}
float nativeLinearRamp_material2_1_ffff(float x, float a, float b) {
return abs(b - a) < 1e-05 ? step(a, x) : clamp((x - a) / (b - a), 0.0, 1.0);
}
float nativeBlurCoverage_material2_1_ff(thread Globals& _globals, float d) {
return ((_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[2].x + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[2].y - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[2].x) * nativeLinearRamp_material2_1_ffff(d, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[2].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[2].y)) + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[2].z - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[2].y) * nativeLinearRamp_material2_1_ffff(d, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[2].y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[2].z)) + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[2].w - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurOpacities_1[2].z) * nativeLinearRamp_material2_1_ffff(d, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[2].z, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurDistances_1[2].w);
}
float3 nativeFace_material2_1_f3f3f(thread Globals& _globals, float3 color, float sdf) {
float luma = dot(color, float3(0.2126, 0.7152, 0.0722));
float sdr = 1.0 - step(1.00001, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[2]);
float maxLuma = mix(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceLuma_1[2].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceLuma_1[2].y, sdr);
float compression = clamp(1.0 + (maxLuma - 1.0) * luma, 0.0, 1.0);
float qLuma = luma * compression;
float3 q = float3(qLuma) + (color * compression - float3(qLuma)) * (1.0 + 0.3 * (1.0 - compression));
float3 result = (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceBlack_1[2] + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceTransfer_1[2].x - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceBlack_1[2]) * qLuma) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceTransfer_1[2].y * (q - float3(qLuma));
result = mix(result, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceFill_1[2].xyz, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceFill_1[2].w);
return result;
}
float nativeCubic_material2_1_ffff(float t, float p1, float p2) {
float u = 1.0 - t;
return ((((3.0 * u) * u) * t) * p1 + (((3.0 * u) * t) * t) * p2) + (t * t) * t;
}
float nativeTiming_material2_1_fff4f(float x, float4 control, float known) {
if (x <= 0.0 || x >= 1.0) return clamp(x, 0.0, 1.0);
if (known < 0.5) return x;
float low = 0.0;
float high = 1.0;
float t = x;
for (int i = 0;i < 14; ++i) {
float value = nativeCubic_material2_1_ffff(t, control.x, control.z);
if (value < x) low = t; else high = t;
t = (low + high) * 0.5;
}
return nativeCubic_material2_1_ffff(t, control.y, control.w);
}
float4 nativeGradientColor_material2_1_f4f(thread Globals& _globals, float d) {
float4 a = d < _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[2].y ? _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccent0_1[2] : _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccent1_1[2];
float4 b = d < _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[2].y ? _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccent1_1[2] : _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccent2_1[2];
float lo = d < _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[2].y ? _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[2].x : _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[2].y;
float hi = d < _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[2].y ? _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[2].y : _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[2].z;
float raw = abs(hi - lo) > 1e-05 ? clamp((d - lo) / (hi - lo), 0.0, 1.0) : step(lo, d);
float t = d < _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentDistances_1[2].y ? nativeTiming_material2_1_fff4f(raw, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentTiming0_1[2], _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentTimingKnown_1[2].x) : nativeTiming_material2_1_fff4f(raw, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentTiming1_1[2], _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentTimingKnown_1[2].y);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMaskOptions_1[2].x > 0.5) {
a.xyz = a.xyz * a.w;
b.xyz = b.xyz * b.w;
float4 c = mix(a, b, t);
c.xyz = c.xyz / max(c.w, 1e-06);
return c;
}
return mix(a, b, t);
}
float nativeBevel_material2_1_ffff(float _0_distance, float height, float radius) {
float t = clamp(-_0_distance / max(height, 1e-06), 0.0, 1.0);
return height > 0.0 ? 1.0 - sqrt(max(t * (2.0 - t), 0.0)) : 0.0;
}
half4 nativeGlassBackgroundBody_material2_1_h4f2ff2f(thread Globals& _globals, float2 xy, float sdf, float2 normal, float radius) {
float inside = nativeBevel_material2_1_ffff(sdf, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefraction_1[2].y, radius);
float displacement = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefraction_1[2].x * inside;
float2 target = xy + normal * displacement;
float effectiveRadius = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[2].x * max(nativeBlurCoverage_material2_1_ff(_globals, sdf + displacement), 0.0);
half4 pixel = nativeAtRadius_material2_1_h4f2f2f(_globals, xy, target, effectiveRadius);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDispersion_1[2] > 0.0 && abs(displacement) > 0.001) {
float2 shift = ((normal * abs(displacement)) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDispersion_1[2]) * 0.3;
half4 red = nativeAtRadius_material2_1_h4f2f2f(_globals, xy, target + shift, effectiveRadius);
half4 blue = nativeAtRadius_material2_1_h4f2f2f(_globals, xy, target - shift, effectiveRadius);
pixel = half4(red.x, pixel.y, blue.z, pixel.w);
}
float3 rgb = nativeUnpremul_material2_1_f3h4(pixel);
float bodyAlpha = 1.0;
if ((_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[2].x > 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[2].y > 0.0) || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[2].z > 0.0) {
half4 fill;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[2].w < 0.0) {
fill = nativeAtRadius_material2_1_h4f2f2f(_globals, xy, xy, 0.0);
} else {
float lod = nativeRadiusLOD_material2_1_ff(_globals, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[2].y);
float2 _242_xy = nativeSampleXY_material2_1_f2f2f2(_globals, xy, xy);
float2 world = groupXY_material2_1_f2f2(_globals, _242_xy);
float2 offset = float2((lod * 0.25) / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_backdropPyramidInfo_1[2].z, 1e-06));
fill = (nativePyramidAt_material2_1_h4f2f(_globals, world + offset, lod) + nativePyramidAt_material2_1_h4f2f(_globals, world - offset, lod)) * 0.5h;
}
float3 fillRGB = nativeUnpremul_material2_1_f3h4(fill);
rgb = (((1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[2].y) - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[2].z) * rgb + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[2].y * max(rgb, fillRGB)) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[2].z * min(rgb, fillRGB);
rgb = mix(rgb, fillRGB, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFillOpacity_1[2].x);
}
float outerMask = nativeLinearRamp_material2_1_ffff(sdf, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefractionMask_1[2].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefractionMask_1[2].y);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefractionMask_1[2].z * outerMask > 0.0) {
float outerShift = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefraction_1[2].z * nativeBevel_material2_1_ffff(sdf, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefraction_1[2].w, radius);
half4 outer = nativeAtRadius_material2_1_h4f2f2f(_globals, xy, xy + normal * outerShift, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[2].x * max(nativeBlurCoverage_material2_1_ff(_globals, sdf + outerShift), 0.0));
rgb = mix(rgb, float3(outer.xyz), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefractionMask_1[2].z * outerMask);
bodyAlpha = mix(bodyAlpha, float(outer.w), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefractionMask_1[2].z * outerMask);
}
float3 processed = nativeFace_material2_1_f3f3f(_globals, rgb, sdf);
rgb = mix(rgb, processed, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceOpacity_1[2]);
if (nativeGlassBleedEdge_material2_1_ff(_globals, sdf) > 0.0) {
float2 _243_target = xy + (normal * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[2].x) * nativeBevel_material2_1_ffff(sdf, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[2].z, radius);
{
half4 _244_bleedBackdrop = nativeAtRadius_material2_1_h4f2f2f(_globals, xy, _243_target, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[2].z);
float3 _245_color = float3(half3(rgb));
float _246_edge = nativeGlassBleedEdge_material2_1_ff(_globals, sdf);
if (_246_edge > 0.0) {
float _247_luminance = clamp(dot(_245_color, float3(0.2125, 0.7154, 0.0721)), 0.0, 1.0);
float _248_tone = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[2].w > 0.5 ? _247_luminance : 1.0 - _247_luminance;
float _249_gain = (_248_tone * _248_tone) * _246_edge;
_249_gain *= _249_gain;
float3 _250_c = float3(_244_bleedBackdrop.xyz) / max(float(_244_bleedBackdrop.w), 1e-06);
float _251_black = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[2].x;
float _252_luma = dot(_250_c, float3(0.2126, 0.7152, 0.0722));
float3 _253_bleed = float3(_251_black + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[2].y - _251_black) * _252_luma) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedTransfer_1[2].z * (_250_c - float3(_252_luma));
_245_color = mix(_245_color, _253_bleed, clamp(_249_gain * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBleedShape_1[2].w, 0.0, 1.0));
}
rgb = float3(half3(_245_color));
}
}
return half4(half3(rgb), half(bodyAlpha));
}
fragment Outputs fragmentMain(Inputs _in [[stage_in]], const device CombinedUniforms& _anonInterface0 [[buffer(1)]], constant IntrinsicUniforms& _anonInterface1 [[buffer(0)]], texture2d<half> image_6_Tex [[texture(0)]], sampler image_6_Smplr [[sampler(0)]], texture2d<half> image_13_Tex [[texture(1)]], sampler image_13_Smplr [[sampler(1)]], texture2d<half> image_20_Tex [[texture(2)]], sampler image_20_Smplr [[sampler(2)]], texture2d<half> image_27_Tex [[texture(3)]], sampler image_27_Smplr [[sampler(3)]], bool _frontFacing [[front_facing]], float4 _fragCoord [[position]]) {
Globals _globals{&_anonInterface0, {}, &_anonInterface1, {image_6_Tex, image_6_Smplr}, {image_13_Tex, image_13_Smplr}, {image_20_Tex, image_20_Smplr}, {image_27_Tex, image_27_Smplr}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}};
(void)_globals;
Outputs _out;
(void)_out;
_globals.uniformSsboIndex = _in.ssboIndexVar;
float2 _454_xy = _in.localCoordsVar / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].filterScale_1, 1.0);
float _455_rawDistance = mergeGeometry_1_ff2b(_globals, _454_xy, true);
float2 _456_sceneNormal = _globals.mergedNormal_1 / max(length(_globals.mergedNormal_1), 0.0001);
float _457_sceneDistance = _455_rawDistance;
if (_globals.geometryBlended_1) {
float _458_epsilon = max(0.05, 0.25 / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0));
float _459_dx = mergeGeometry_1_ff2b(_globals, _454_xy + float2(_458_epsilon, 0.0), false) - mergeGeometry_1_ff2b(_globals, _454_xy - float2(_458_epsilon, 0.0), false);
float _460_dy = mergeGeometry_1_ff2b(_globals, _454_xy + float2(0.0, _458_epsilon), false) - mergeGeometry_1_ff2b(_globals, _454_xy - float2(0.0, _458_epsilon), false);
float2 _461_gradient = float2(_459_dx, _460_dy) / (2.0 * _458_epsilon);
float _462_magnitude = length(_461_gradient);
if (_462_magnitude > 0.0001) _456_sceneNormal = _461_gradient / _462_magnitude;
_457_sceneDistance = _455_rawDistance / max(_462_magnitude, 0.05);
}
float _463_occupiedOpacity = 0.0;
float _464_shapeOpacity = 0.0;
_globals.weights_1[0] *= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[0];
_463_occupiedOpacity += _globals.weights_1[0];
_464_shapeOpacity = max(_464_shapeOpacity, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[0] * clamp(0.5 - _globals.distances_1[0] * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0, 1.0));
_globals.weights_1[1] *= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[1];
_463_occupiedOpacity += _globals.weights_1[1];
_464_shapeOpacity = max(_464_shapeOpacity, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[1] * clamp(0.5 - _globals.distances_1[1] * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0, 1.0));
_globals.weights_1[2] *= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[2];
_463_occupiedOpacity += _globals.weights_1[2];
_464_shapeOpacity = max(_464_shapeOpacity, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[2] * clamp(0.5 - _globals.distances_1[2] * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0, 1.0));
_globals.weights_1[3] *= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[3];
_463_occupiedOpacity += _globals.weights_1[3];
_464_shapeOpacity = max(_464_shapeOpacity, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[3] * clamp(0.5 - _globals.distances_1[3] * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0, 1.0));
_464_shapeOpacity = max(_464_shapeOpacity, _463_occupiedOpacity);
{
float _465_cover = smoothstep(0.0, 1.0, 1.1875 - _globals.distances_1[0] * 0.125);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[0] > 1.5) _465_cover = 0.0;
float _466_alpha = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[0];
float _467_opacity = max(_463_occupiedOpacity, _466_alpha);
float _468_handoff = (_465_cover * _466_alpha) / max(_467_opacity, 0.0001);
_globals.weights_1[0] *= 1.0 - _468_handoff;
_globals.weights_1[1] *= 1.0 - _468_handoff;
_globals.weights_1[2] *= 1.0 - _468_handoff;
_globals.weights_1[3] *= 1.0 - _468_handoff;
_globals.weights_1[0] += _468_handoff * _467_opacity;
_463_occupiedOpacity = mix(_463_occupiedOpacity, _467_opacity, _468_handoff);
}
{
float _469_cover = smoothstep(0.0, 1.0, 1.1875 - _globals.distances_1[1] * 0.125);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[1] > 1.5) _469_cover = 0.0;
float _470_alpha = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[1];
float _471_opacity = max(_463_occupiedOpacity, _470_alpha);
float _472_handoff = (_469_cover * _470_alpha) / max(_471_opacity, 0.0001);
_globals.weights_1[0] *= 1.0 - _472_handoff;
_globals.weights_1[1] *= 1.0 - _472_handoff;
_globals.weights_1[2] *= 1.0 - _472_handoff;
_globals.weights_1[3] *= 1.0 - _472_handoff;
_globals.weights_1[1] += _472_handoff * _471_opacity;
_463_occupiedOpacity = mix(_463_occupiedOpacity, _471_opacity, _472_handoff);
}
{
float _473_cover = smoothstep(0.0, 1.0, 1.1875 - _globals.distances_1[2] * 0.125);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[2] > 1.5) _473_cover = 0.0;
float _474_alpha = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[2];
float _475_opacity = max(_463_occupiedOpacity, _474_alpha);
float _476_handoff = (_473_cover * _474_alpha) / max(_475_opacity, 0.0001);
_globals.weights_1[0] *= 1.0 - _476_handoff;
_globals.weights_1[1] *= 1.0 - _476_handoff;
_globals.weights_1[2] *= 1.0 - _476_handoff;
_globals.weights_1[3] *= 1.0 - _476_handoff;
_globals.weights_1[2] += _476_handoff * _475_opacity;
_463_occupiedOpacity = mix(_463_occupiedOpacity, _475_opacity, _476_handoff);
}
{
float _477_cover = smoothstep(0.0, 1.0, 1.1875 - _globals.distances_1[3] * 0.125);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[3] > 1.5) _477_cover = 0.0;
float _478_alpha = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[3];
float _479_opacity = max(_463_occupiedOpacity, _478_alpha);
float _480_handoff = (_477_cover * _478_alpha) / max(_479_opacity, 0.0001);
_globals.weights_1[0] *= 1.0 - _480_handoff;
_globals.weights_1[1] *= 1.0 - _480_handoff;
_globals.weights_1[2] *= 1.0 - _480_handoff;
_globals.weights_1[3] *= 1.0 - _480_handoff;
_globals.weights_1[3] += _480_handoff * _479_opacity;
_463_occupiedOpacity = mix(_463_occupiedOpacity, _479_opacity, _480_handoff);
}
{
float _481_cover = smoothstep(0.0, 1.0, 1.1875 - _globals.distances_1[0] * 0.125);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[0] <= 1.5) _481_cover = 0.0;
float _482_alpha = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[0];
float _483_opacity = max(_463_occupiedOpacity, _482_alpha);
float _484_handoff = (_481_cover * _482_alpha) / max(_483_opacity, 0.0001);
_globals.weights_1[0] *= 1.0 - _484_handoff;
_globals.weights_1[1] *= 1.0 - _484_handoff;
_globals.weights_1[2] *= 1.0 - _484_handoff;
_globals.weights_1[3] *= 1.0 - _484_handoff;
_globals.weights_1[0] += _484_handoff * _483_opacity;
_463_occupiedOpacity = mix(_463_occupiedOpacity, _483_opacity, _484_handoff);
}
{
float _485_cover = smoothstep(0.0, 1.0, 1.1875 - _globals.distances_1[1] * 0.125);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[1] <= 1.5) _485_cover = 0.0;
float _486_alpha = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[1];
float _487_opacity = max(_463_occupiedOpacity, _486_alpha);
float _488_handoff = (_485_cover * _486_alpha) / max(_487_opacity, 0.0001);
_globals.weights_1[0] *= 1.0 - _488_handoff;
_globals.weights_1[1] *= 1.0 - _488_handoff;
_globals.weights_1[2] *= 1.0 - _488_handoff;
_globals.weights_1[3] *= 1.0 - _488_handoff;
_globals.weights_1[1] += _488_handoff * _487_opacity;
_463_occupiedOpacity = mix(_463_occupiedOpacity, _487_opacity, _488_handoff);
}
{
float _489_cover = smoothstep(0.0, 1.0, 1.1875 - _globals.distances_1[2] * 0.125);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[2] <= 1.5) _489_cover = 0.0;
float _490_alpha = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[2];
float _491_opacity = max(_463_occupiedOpacity, _490_alpha);
float _492_handoff = (_489_cover * _490_alpha) / max(_491_opacity, 0.0001);
_globals.weights_1[0] *= 1.0 - _492_handoff;
_globals.weights_1[1] *= 1.0 - _492_handoff;
_globals.weights_1[2] *= 1.0 - _492_handoff;
_globals.weights_1[3] *= 1.0 - _492_handoff;
_globals.weights_1[2] += _492_handoff * _491_opacity;
_463_occupiedOpacity = mix(_463_occupiedOpacity, _491_opacity, _492_handoff);
}
{
float _493_cover = smoothstep(0.0, 1.0, 1.1875 - _globals.distances_1[3] * 0.125);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tintMode_1[3] <= 1.5) _493_cover = 0.0;
float _494_alpha = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].itemAlpha_1[3];
float _495_opacity = max(_463_occupiedOpacity, _494_alpha);
float _496_handoff = (_493_cover * _494_alpha) / max(_495_opacity, 0.0001);
_globals.weights_1[0] *= 1.0 - _496_handoff;
_globals.weights_1[1] *= 1.0 - _496_handoff;
_globals.weights_1[2] *= 1.0 - _496_handoff;
_globals.weights_1[3] *= 1.0 - _496_handoff;
_globals.weights_1[3] += _496_handoff * _495_opacity;
_463_occupiedOpacity = mix(_463_occupiedOpacity, _495_opacity, _496_handoff);
}
float _497_normalization = _464_shapeOpacity / max(_463_occupiedOpacity, 0.0001);
_globals.weights_1[0] *= _497_normalization;
_globals.weights_1[1] *= _497_normalization;
_globals.weights_1[2] *= _497_normalization;
_globals.weights_1[3] *= _497_normalization;
half4 _498_original = LocalMatrix_2_h4f2(_globals, _in.localCoordsVar);
float _499_coverage = clamp(0.5 - _457_sceneDistance * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0, 1.0);
half4 _500_result = half4(0.0h);
float _501_groupInteraction = 0.0;
float _502_groupSpread = 0.0;
float _503_groupPanel = 0.0;
float2 _504_groupTouch = _454_xy;
{
float _505_intensity = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionIntensity_1[0] * clamp(0.5 - _globals.distances_1[0] * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0, 1.0);
if (_505_intensity > _501_groupInteraction) {
_501_groupInteraction = _505_intensity;
_502_groupSpread = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionSpread_1[0];
_503_groupPanel = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionPanel_1[0];
float3 _506_touch = float3(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionLocation_1[0], 1.0);
_504_groupTouch = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[0].xyz, _506_touch), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[0].xyz, _506_touch));
}
}
{
float _507_intensity = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionIntensity_1[1] * clamp(0.5 - _globals.distances_1[1] * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0, 1.0);
if (_507_intensity > _501_groupInteraction) {
_501_groupInteraction = _507_intensity;
_502_groupSpread = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionSpread_1[1];
_503_groupPanel = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionPanel_1[1];
float3 _508_touch = float3(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionLocation_1[1], 1.0);
_504_groupTouch = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[1].xyz, _508_touch), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[1].xyz, _508_touch));
}
}
{
float _509_intensity = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionIntensity_1[2] * clamp(0.5 - _globals.distances_1[2] * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0, 1.0);
if (_509_intensity > _501_groupInteraction) {
_501_groupInteraction = _509_intensity;
_502_groupSpread = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionSpread_1[2];
_503_groupPanel = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionPanel_1[2];
float3 _510_touch = float3(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionLocation_1[2], 1.0);
_504_groupTouch = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[2].xyz, _510_touch), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[2].xyz, _510_touch));
}
}
{
float _511_intensity = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionIntensity_1[3] * clamp(0.5 - _globals.distances_1[3] * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0, 1.0);
if (_511_intensity > _501_groupInteraction) {
_501_groupInteraction = _511_intensity;
_502_groupSpread = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionSpread_1[3];
_503_groupPanel = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionPanel_1[3];
float3 _512_touch = float3(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_interactionLocation_1[3], 1.0);
_504_groupTouch = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[3].xyz, _512_touch), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[3].xyz, _512_touch));
}
}
if (_globals.weights_1[0] > 0.0) {
float2 _513_localXY = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[0].xyz, float3(_454_xy, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[0].xyz, float3(_454_xy, 1.0)));
float2 _514_localGradient = float2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[0].x * _456_sceneNormal.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[0].x * _456_sceneNormal.y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[0].y * _456_sceneNormal.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[0].y * _456_sceneNormal.y);
float _515_localMetric = max(length(_514_localGradient), 0.0001);
_globals.materialNormal_1 = _514_localGradient / _515_localMetric;
_globals.interactionIntensity_1 = _501_groupInteraction;
_globals.interactionSpread_1 = _502_groupSpread;
_globals.interactionPanel_1 = _503_groupPanel;
_globals.interactionLocation_1 = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[0].xyz, float3(_504_groupTouch, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[0].xyz, float3(_504_groupTouch, 1.0)));
float _516_localDistance = _457_sceneDistance / _515_localMetric;
if (nativeGlassOutputCoverage_material0_1_ff(_globals, _516_localDistance) > 0.0 || _499_coverage > 0.0) {
float _517_ringDistance = _516_localDistance;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[0].w > 0.0 && _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[0].y > 0.0) {
float2 _518_ringOffset = float2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[0].y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[0].y) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadowOffset_1[0];
_517_ringDistance = mergeGeometry_1_ff2b(_globals, _454_xy - _518_ringOffset, false) / _515_localMetric;
}
float _519_shadowDistance = _516_localDistance;
if (_499_coverage < 1.0 && (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[0].w > 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[0].w > 0.0)) {
float2 _520_shadowOffset = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[0].xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowOffset_1[0]), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[0].xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowOffset_1[0]));
_519_shadowDistance = mergeGeometry_1_ff2b(_globals, _454_xy - _520_shadowOffset, false) / _515_localMetric;
}
float _521_radius = min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerRadius_1[0], min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[0].y) * 0.5);
float _522_localScale = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1 * _515_localMetric;
half4 _523_original = _498_original;
half4 _524_field;
if (_499_coverage >= 1.0) _524_field = nativeGlassBackgroundBody_material0_1_h4f2ff2f(_globals, _513_localXY, _516_localDistance, _globals.materialNormal_1, _521_radius); else {
float _525_shadowShift = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[0].x * nativeBevel_material0_1_ffff(_516_localDistance + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[0].y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[0].z, _521_radius);
half4 _526_shadow = nativeAtRadius_material0_1_h4f2f2f(_globals, _513_localXY, _513_localXY + _globals.materialNormal_1 * _525_shadowShift, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[0].w);
_524_field = nativeGlassExterior_material0_1_h4ffff2h4h4h4(_globals, _516_localDistance, _519_shadowDistance, _517_ringDistance, _globals.materialNormal_1, _523_original, _526_shadow, _523_original);
if (_499_coverage > 0.0) _524_field = mix(_524_field, nativeGlassBackgroundBody_material0_1_h4f2ff2f(_globals, _513_localXY, _516_localDistance, _globals.materialNormal_1, _521_radius), half(_499_coverage));
}
float _527_alpha = clamp(nativeLightingRingAlpha_material0_1_ffff2(_globals, _516_localDistance, _517_ringDistance, _globals.materialNormal_1), 0.0, 1.0);
half4 _528_foreground = half4(0.0h, 0.0h, 0.0h, half(_527_alpha));
_524_field = _528_foreground + _524_field * (1.0h - _528_foreground.w);
bool _529_hasHighlight = nativeGlassFilterHighlight_material0_1_fff2f(_globals, _516_localDistance, _globals.materialNormal_1, _522_localScale) > 1e-06;
if (_529_hasHighlight) {
half4 _530_material = _524_field;
half3 _531_exteriorFace = half3(nativeFace_material0_1_f3f3f(_globals, nativeUnpremul_material0_1_f3h4(_523_original), _516_localDistance));
float _532_amount = nativeGlassFilterHighlight_material0_1_fff2f(_globals, _516_localDistance, _globals.materialNormal_1, _522_localScale);
if (_532_amount > 1e-06) {
float3 _533_raw = float3(_523_original.xyz) / max(float(_523_original.w), 1e-06);
float3 _534_face = float3(_531_exteriorFace);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterOptions_1[0].x > 0.5) _534_face = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[0].y < 0.0 ? min(_534_face, _533_raw) : max(_534_face, _533_raw);
float _535_alpha = float(_530_material.w);
float3 _536_color = float3(_530_material.xyz) + (1.0 - _535_alpha) * mix(_533_raw, _534_face, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceOpacity_1[0] * _532_amount);
_536_color *= 1.0 + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[0].y * _532_amount) * (3.0 - 2.0 * _536_color);
float _537_resultAlpha = _535_alpha + ((1.0 - _535_alpha) * _532_amount) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterOptions_1[0].y;
_530_material = half4(half3(_536_color - (1.0 - _537_resultAlpha) * _533_raw), half(_537_resultAlpha));
}
_524_field = nativeGlassHoldingTone_material0_1_h4fh4(_globals, _516_localDistance, _530_material);
} else _524_field = nativeGlassHoldingTone_material0_1_h4fh4(_globals, _516_localDistance, _524_field);
float3 _538_fieldColor = nativeLightingClampColor_material0_1_f3f3ff(nativeUnpremul_material0_1_f3h4(_524_field), min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[0]), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[0].y);
_524_field = half4(half3(_538_fieldColor) * _524_field.w, _524_field.w);
half4 _539_composited = _524_field + _523_original * (1.0h - _524_field.w);
float3 _540_clamped = clamp(nativeUnpremul_material0_1_f3h4(_539_composited), float3(0.0), float3(min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[0])));
_539_composited = half4(half3(_540_clamped) * _539_composited.w, _539_composited.w);
float3 _541_rgb = nativeUnpremul_material0_1_f3h4(_539_composited);
float _542_materialAlpha = float(_539_composited.w);
float _543_inside = nativeBevel_material0_1_ffff(_516_localDistance, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefraction_1[0].y, _521_radius);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentEnabled_1[0] > 0.5 && _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[0].w > 0.0) {
float4 _544_gradient = nativeGradientColor_material0_1_f4f(_globals, _516_localDistance);
float4 _545_matrixInput = float4(_541_rgb, float(_539_composited.w));
float4 _546_result = float4(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix0_1[0], _545_matrixInput), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix1_1[0], _545_matrixInput), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix2_1[0], _545_matrixInput), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix3_1[0], _545_matrixInput)) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrixBias_1[0];
_546_result.xyz = nativeLightingClampColor_material0_1_f3f3ff(_546_result.xyz, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrixOptions_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrixOptions_1[0].y);
float4 _547_accent = _546_result;
_547_accent.w = clamp(_547_accent.w, 0.0, 1.0);
_547_accent.xyz = _547_accent.xyz * _547_accent.w;
float _548_mask = _544_gradient.w * _499_coverage;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMaskOptions_1[0].y > 0.5) _548_mask *= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[0].w; else {
_547_accent.xyz = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[0].xyz * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[0].w + _547_accent.xyz * (1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[0].w);
_547_accent.w = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[0].w + _547_accent.w * (1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[0].w);
}
_547_accent *= clamp(_548_mask * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[0].w, 0.0, 1.0);
float _549_outAlpha = _547_accent.w + _542_materialAlpha * (1.0 - _547_accent.w);
_541_rgb = (_547_accent.xyz + (_541_rgb * _542_materialAlpha) * (1.0 - _547_accent.w)) / max(_549_outAlpha, 1e-06);
_542_materialAlpha = _549_outAlpha;
} else if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeTintOpacity_1[0] >= 0.0) {
_541_rgb = mix(_541_rgb, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[0].xyz, clamp((_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeTintOpacity_1[0] * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[0].w) * _499_coverage, 0.0, 1.0));
}
_541_rgb *= 1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeEdgeAbsorption_1[0] * _543_inside;
_541_rgb *= 1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBrightBackdropShade_1[0] * smoothstep(0.85, 0.98, dot(_541_rgb, float3(0.2126, 0.7152, 0.0722)));
float3 _550_unlit = _541_rgb;
_541_rgb = float3(nativeGlassHighlight_material0_1_h3ff2f2h3(_globals, _516_localDistance, _globals.materialNormal_1, _456_sceneNormal, half3(_541_rgb)));
float _551_specularGain = mix(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDarkSpecularGain_1[0], _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBrightSpecularGain_1[0], clamp(dot(_550_unlit, float3(0.2126, 0.7152, 0.0722)), 0.0, 1.0));
_541_rgb = mix(_550_unlit, _541_rgb, _551_specularGain);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionDistance_1[0] > 0.0 && _543_inside > 0.0) {
float2 _552_tangent = float2(-_globals.materialNormal_1.y, _globals.materialNormal_1.x) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionSpread_1[0];
half4 _553_reflected = (nativeAtRadius_material0_1_h4f2f2f(_globals, _513_localXY, (_513_localXY + _globals.materialNormal_1 * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionDistance_1[0]) + _552_tangent, 0.0) + nativeAtRadius_material0_1_h4f2f2f(_globals, _513_localXY, (_513_localXY + _globals.materialNormal_1 * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionDistance_1[0]) - _552_tangent, 0.0)) * 0.5h;
_541_rgb = mix(_541_rgb, nativeUnpremul_material0_1_f3h4(_553_reflected), (_543_inside * _543_inside) * 0.1);
}
_541_rgb = shadeGlassPress_material0_1_f3f3f2f(_globals, _541_rgb, _513_localXY, _499_coverage);
_541_rgb = nativeLightingClampColor_material0_1_f3f3ff(_541_rgb, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[0].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[0]), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[0].y);
float _554_alpha = clamp(_542_materialAlpha, 0.0, 1.0);
half4 _555_color = half4(half3(_541_rgb * _554_alpha), half(_554_alpha));
_500_result += half(_globals.weights_1[0]) * _555_color;
} else _500_result += half(_globals.weights_1[0]) * _498_original;
}
if (_globals.weights_1[1] > 0.0) {
float2 _556_localXY = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[1].xyz, float3(_454_xy, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[1].xyz, float3(_454_xy, 1.0)));
float2 _557_localGradient = float2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[1].x * _456_sceneNormal.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[1].x * _456_sceneNormal.y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[1].y * _456_sceneNormal.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[1].y * _456_sceneNormal.y);
float _558_localMetric = max(length(_557_localGradient), 0.0001);
_globals.materialNormal_1 = _557_localGradient / _558_localMetric;
_globals.interactionIntensity_1 = _501_groupInteraction;
_globals.interactionSpread_1 = _502_groupSpread;
_globals.interactionPanel_1 = _503_groupPanel;
_globals.interactionLocation_1 = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[1].xyz, float3(_504_groupTouch, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[1].xyz, float3(_504_groupTouch, 1.0)));
float _559_localDistance = _457_sceneDistance / _558_localMetric;
if (nativeGlassOutputCoverage_material1_1_ff(_globals, _559_localDistance) > 0.0 || _499_coverage > 0.0) {
float _560_ringDistance = _559_localDistance;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[1].w > 0.0 && _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[1].y > 0.0) {
float2 _561_ringOffset = float2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[1].y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[1].y) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadowOffset_1[1];
_560_ringDistance = mergeGeometry_1_ff2b(_globals, _454_xy - _561_ringOffset, false) / _558_localMetric;
}
float _562_shadowDistance = _559_localDistance;
if (_499_coverage < 1.0 && (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[1].w > 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[1].w > 0.0)) {
float2 _563_shadowOffset = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[1].xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowOffset_1[1]), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[1].xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowOffset_1[1]));
_562_shadowDistance = mergeGeometry_1_ff2b(_globals, _454_xy - _563_shadowOffset, false) / _558_localMetric;
}
float _564_radius = min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerRadius_1[1], min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[1].y) * 0.5);
float _565_localScale = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1 * _558_localMetric;
half4 _566_original = _498_original;
half4 _567_field;
if (_499_coverage >= 1.0) _567_field = nativeGlassBackgroundBody_material1_1_h4f2ff2f(_globals, _556_localXY, _559_localDistance, _globals.materialNormal_1, _564_radius); else {
float _568_shadowShift = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[1].x * nativeBevel_material1_1_ffff(_559_localDistance + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[1].y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[1].z, _564_radius);
half4 _569_shadow = nativeAtRadius_material1_1_h4f2f2f(_globals, _556_localXY, _556_localXY + _globals.materialNormal_1 * _568_shadowShift, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[1].w);
_567_field = nativeGlassExterior_material1_1_h4ffff2h4h4h4(_globals, _559_localDistance, _562_shadowDistance, _560_ringDistance, _globals.materialNormal_1, _566_original, _569_shadow, _566_original);
if (_499_coverage > 0.0) _567_field = mix(_567_field, nativeGlassBackgroundBody_material1_1_h4f2ff2f(_globals, _556_localXY, _559_localDistance, _globals.materialNormal_1, _564_radius), half(_499_coverage));
}
float _570_alpha = clamp(nativeLightingRingAlpha_material1_1_ffff2(_globals, _559_localDistance, _560_ringDistance, _globals.materialNormal_1), 0.0, 1.0);
half4 _571_foreground = half4(0.0h, 0.0h, 0.0h, half(_570_alpha));
_567_field = _571_foreground + _567_field * (1.0h - _571_foreground.w);
bool _572_hasHighlight = nativeGlassFilterHighlight_material1_1_fff2f(_globals, _559_localDistance, _globals.materialNormal_1, _565_localScale) > 1e-06;
if (_572_hasHighlight) {
half4 _573_material = _567_field;
half3 _574_exteriorFace = half3(nativeFace_material1_1_f3f3f(_globals, nativeUnpremul_material1_1_f3h4(_566_original), _559_localDistance));
float _575_amount = nativeGlassFilterHighlight_material1_1_fff2f(_globals, _559_localDistance, _globals.materialNormal_1, _565_localScale);
if (_575_amount > 1e-06) {
float3 _576_raw = float3(_566_original.xyz) / max(float(_566_original.w), 1e-06);
float3 _577_face = float3(_574_exteriorFace);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterOptions_1[1].x > 0.5) _577_face = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[1].y < 0.0 ? min(_577_face, _576_raw) : max(_577_face, _576_raw);
float _578_alpha = float(_573_material.w);
float3 _579_color = float3(_573_material.xyz) + (1.0 - _578_alpha) * mix(_576_raw, _577_face, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceOpacity_1[1] * _575_amount);
_579_color *= 1.0 + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[1].y * _575_amount) * (3.0 - 2.0 * _579_color);
float _580_resultAlpha = _578_alpha + ((1.0 - _578_alpha) * _575_amount) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterOptions_1[1].y;
_573_material = half4(half3(_579_color - (1.0 - _580_resultAlpha) * _576_raw), half(_580_resultAlpha));
}
_567_field = nativeGlassHoldingTone_material1_1_h4fh4(_globals, _559_localDistance, _573_material);
} else _567_field = nativeGlassHoldingTone_material1_1_h4fh4(_globals, _559_localDistance, _567_field);
float3 _581_fieldColor = nativeLightingClampColor_material1_1_f3f3ff(nativeUnpremul_material1_1_f3h4(_567_field), min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[1]), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[1].y);
_567_field = half4(half3(_581_fieldColor) * _567_field.w, _567_field.w);
half4 _582_composited = _567_field + _566_original * (1.0h - _567_field.w);
float3 _583_clamped = clamp(nativeUnpremul_material1_1_f3h4(_582_composited), float3(0.0), float3(min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[1])));
_582_composited = half4(half3(_583_clamped) * _582_composited.w, _582_composited.w);
float3 _584_rgb = nativeUnpremul_material1_1_f3h4(_582_composited);
float _585_materialAlpha = float(_582_composited.w);
float _586_inside = nativeBevel_material1_1_ffff(_559_localDistance, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefraction_1[1].y, _564_radius);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentEnabled_1[1] > 0.5 && _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[1].w > 0.0) {
float4 _587_gradient = nativeGradientColor_material1_1_f4f(_globals, _559_localDistance);
float4 _588_matrixInput = float4(_584_rgb, float(_582_composited.w));
float4 _589_result = float4(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix0_1[1], _588_matrixInput), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix1_1[1], _588_matrixInput), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix2_1[1], _588_matrixInput), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix3_1[1], _588_matrixInput)) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrixBias_1[1];
_589_result.xyz = nativeLightingClampColor_material1_1_f3f3ff(_589_result.xyz, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrixOptions_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrixOptions_1[1].y);
float4 _590_accent = _589_result;
_590_accent.w = clamp(_590_accent.w, 0.0, 1.0);
_590_accent.xyz = _590_accent.xyz * _590_accent.w;
float _591_mask = _587_gradient.w * _499_coverage;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMaskOptions_1[1].y > 0.5) _591_mask *= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[1].w; else {
_590_accent.xyz = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[1].xyz * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[1].w + _590_accent.xyz * (1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[1].w);
_590_accent.w = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[1].w + _590_accent.w * (1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[1].w);
}
_590_accent *= clamp(_591_mask * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[1].w, 0.0, 1.0);
float _592_outAlpha = _590_accent.w + _585_materialAlpha * (1.0 - _590_accent.w);
_584_rgb = (_590_accent.xyz + (_584_rgb * _585_materialAlpha) * (1.0 - _590_accent.w)) / max(_592_outAlpha, 1e-06);
_585_materialAlpha = _592_outAlpha;
} else if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeTintOpacity_1[1] >= 0.0) {
_584_rgb = mix(_584_rgb, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[1].xyz, clamp((_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeTintOpacity_1[1] * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[1].w) * _499_coverage, 0.0, 1.0));
}
_584_rgb *= 1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeEdgeAbsorption_1[1] * _586_inside;
_584_rgb *= 1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBrightBackdropShade_1[1] * smoothstep(0.85, 0.98, dot(_584_rgb, float3(0.2126, 0.7152, 0.0722)));
float3 _593_unlit = _584_rgb;
_584_rgb = float3(nativeGlassHighlight_material1_1_h3ff2f2h3(_globals, _559_localDistance, _globals.materialNormal_1, _456_sceneNormal, half3(_584_rgb)));
float _594_specularGain = mix(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDarkSpecularGain_1[1], _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBrightSpecularGain_1[1], clamp(dot(_593_unlit, float3(0.2126, 0.7152, 0.0722)), 0.0, 1.0));
_584_rgb = mix(_593_unlit, _584_rgb, _594_specularGain);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionDistance_1[1] > 0.0 && _586_inside > 0.0) {
float2 _595_tangent = float2(-_globals.materialNormal_1.y, _globals.materialNormal_1.x) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionSpread_1[1];
half4 _596_reflected = (nativeAtRadius_material1_1_h4f2f2f(_globals, _556_localXY, (_556_localXY + _globals.materialNormal_1 * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionDistance_1[1]) + _595_tangent, 0.0) + nativeAtRadius_material1_1_h4f2f2f(_globals, _556_localXY, (_556_localXY + _globals.materialNormal_1 * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionDistance_1[1]) - _595_tangent, 0.0)) * 0.5h;
_584_rgb = mix(_584_rgb, nativeUnpremul_material1_1_f3h4(_596_reflected), (_586_inside * _586_inside) * 0.1);
}
_584_rgb = shadeGlassPress_material1_1_f3f3f2f(_globals, _584_rgb, _556_localXY, _499_coverage);
_584_rgb = nativeLightingClampColor_material1_1_f3f3ff(_584_rgb, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[1].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[1]), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[1].y);
float _597_alpha = clamp(_585_materialAlpha, 0.0, 1.0);
half4 _598_color = half4(half3(_584_rgb * _597_alpha), half(_597_alpha));
_500_result += half(_globals.weights_1[1]) * _598_color;
} else _500_result += half(_globals.weights_1[1]) * _498_original;
}
if (_globals.weights_1[2] > 0.0) {
float2 _599_localXY = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[2].xyz, float3(_454_xy, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[2].xyz, float3(_454_xy, 1.0)));
float2 _600_localGradient = float2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[2].x * _456_sceneNormal.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[2].x * _456_sceneNormal.y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[2].y * _456_sceneNormal.x + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[2].y * _456_sceneNormal.y);
float _601_localMetric = max(length(_600_localGradient), 0.0001);
_globals.materialNormal_1 = _600_localGradient / _601_localMetric;
_globals.interactionIntensity_1 = _501_groupInteraction;
_globals.interactionSpread_1 = _502_groupSpread;
_globals.interactionPanel_1 = _503_groupPanel;
_globals.interactionLocation_1 = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseX_1[2].xyz, float3(_504_groupTouch, 1.0)), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].inverseY_1[2].xyz, float3(_504_groupTouch, 1.0)));
float _602_localDistance = _457_sceneDistance / _601_localMetric;
if (nativeGlassOutputCoverage_material2_1_ff(_globals, _602_localDistance) > 0.0 || _499_coverage > 0.0) {
float _603_ringDistance = _602_localDistance;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[2].w > 0.0 && _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadow_1[2].y > 0.0) {
float2 _604_ringOffset = float2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[2].y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[2].y) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRingShadowOffset_1[2];
_603_ringDistance = mergeGeometry_1_ff2b(_globals, _454_xy - _604_ringOffset, false) / _601_localMetric;
}
float _605_shadowDistance = _602_localDistance;
if (_499_coverage < 1.0 && (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[2].w > 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[2].w > 0.0)) {
float2 _606_shadowOffset = float2(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardX_1[2].xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowOffset_1[2]), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].forwardY_1[2].xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowOffset_1[2]));
_605_shadowDistance = mergeGeometry_1_ff2b(_globals, _454_xy - _606_shadowOffset, false) / _601_localMetric;
}
float _607_radius = min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_cornerRadius_1[2], min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[2].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_lensSize_1[2].y) * 0.5);
float _608_localScale = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1 * _601_localMetric;
half4 _609_original = _498_original;
half4 _610_field;
if (_499_coverage >= 1.0) _610_field = nativeGlassBackgroundBody_material2_1_h4f2ff2f(_globals, _599_localXY, _602_localDistance, _globals.materialNormal_1, _607_radius); else {
float _611_shadowShift = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[2].x * nativeBevel_material2_1_ffff(_602_localDistance + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowResponse_1[2].y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeShadowShape_1[2].z, _607_radius);
half4 _612_shadow = nativeAtRadius_material2_1_h4f2f2f(_globals, _599_localXY, _599_localXY + _globals.materialNormal_1 * _611_shadowShift, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBlurRadii_1[2].w);
_610_field = nativeGlassExterior_material2_1_h4ffff2h4h4h4(_globals, _602_localDistance, _605_shadowDistance, _603_ringDistance, _globals.materialNormal_1, _609_original, _612_shadow, _609_original);
if (_499_coverage > 0.0) _610_field = mix(_610_field, nativeGlassBackgroundBody_material2_1_h4f2ff2f(_globals, _599_localXY, _602_localDistance, _globals.materialNormal_1, _607_radius), half(_499_coverage));
}
float _613_alpha = clamp(nativeLightingRingAlpha_material2_1_ffff2(_globals, _602_localDistance, _603_ringDistance, _globals.materialNormal_1), 0.0, 1.0);
half4 _614_foreground = half4(0.0h, 0.0h, 0.0h, half(_613_alpha));
_610_field = _614_foreground + _610_field * (1.0h - _614_foreground.w);
bool _615_hasHighlight = nativeGlassFilterHighlight_material2_1_fff2f(_globals, _602_localDistance, _globals.materialNormal_1, _608_localScale) > 1e-06;
if (_615_hasHighlight) {
half4 _616_material = _610_field;
half3 _617_exteriorFace = half3(nativeFace_material2_1_f3f3f(_globals, nativeUnpremul_material2_1_f3h4(_609_original), _602_localDistance));
float _618_amount = nativeGlassFilterHighlight_material2_1_fff2f(_globals, _602_localDistance, _globals.materialNormal_1, _608_localScale);
if (_618_amount > 1e-06) {
float3 _619_raw = float3(_609_original.xyz) / max(float(_609_original.w), 1e-06);
float3 _620_face = float3(_617_exteriorFace);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterOptions_1[2].x > 0.5) _620_face = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[2].y < 0.0 ? min(_620_face, _619_raw) : max(_620_face, _619_raw);
float _621_alpha = float(_616_material.w);
float3 _622_color = float3(_616_material.xyz) + (1.0 - _621_alpha) * mix(_619_raw, _620_face, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFaceOpacity_1[2] * _618_amount);
_622_color *= 1.0 + (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterHighlightColor_1[2].y * _618_amount) * (3.0 - 2.0 * _622_color);
float _623_resultAlpha = _621_alpha + ((1.0 - _621_alpha) * _618_amount) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeFilterOptions_1[2].y;
_616_material = half4(half3(_622_color - (1.0 - _623_resultAlpha) * _619_raw), half(_623_resultAlpha));
}
_610_field = nativeGlassHoldingTone_material2_1_h4fh4(_globals, _602_localDistance, _616_material);
} else _610_field = nativeGlassHoldingTone_material2_1_h4fh4(_globals, _602_localDistance, _610_field);
float3 _624_fieldColor = nativeLightingClampColor_material2_1_f3f3ff(nativeUnpremul_material2_1_f3h4(_610_field), min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[2].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[2]), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[2].y);
_610_field = half4(half3(_624_fieldColor) * _610_field.w, _610_field.w);
half4 _625_composited = _610_field + _609_original * (1.0h - _610_field.w);
float3 _626_clamped = clamp(nativeUnpremul_material2_1_f3h4(_625_composited), float3(0.0), float3(min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[2].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[2])));
_625_composited = half4(half3(_626_clamped) * _625_composited.w, _625_composited.w);
float3 _627_rgb = nativeUnpremul_material2_1_f3h4(_625_composited);
float _628_materialAlpha = float(_625_composited.w);
float _629_inside = nativeBevel_material2_1_ffff(_602_localDistance, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeRefraction_1[2].y, _607_radius);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentEnabled_1[2] > 0.5 && _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[2].w > 0.0) {
float4 _630_gradient = nativeGradientColor_material2_1_f4f(_globals, _602_localDistance);
float4 _631_matrixInput = float4(_627_rgb, float(_625_composited.w));
float4 _632_result = float4(dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix0_1[2], _631_matrixInput), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix1_1[2], _631_matrixInput), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix2_1[2], _631_matrixInput), dot(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrix3_1[2], _631_matrixInput)) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrixBias_1[2];
_632_result.xyz = nativeLightingClampColor_material2_1_f3f3ff(_632_result.xyz, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrixOptions_1[2].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMatrixOptions_1[2].y);
float4 _633_accent = _632_result;
_633_accent.w = clamp(_633_accent.w, 0.0, 1.0);
_633_accent.xyz = _633_accent.xyz * _633_accent.w;
float _634_mask = _630_gradient.w * _499_coverage;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentMaskOptions_1[2].y > 0.5) _634_mask *= _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[2].w; else {
_633_accent.xyz = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[2].xyz * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[2].w + _633_accent.xyz * (1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[2].w);
_633_accent.w = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[2].w + _633_accent.w * (1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeAccentFill_1[2].w);
}
_633_accent *= clamp(_634_mask * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[2].w, 0.0, 1.0);
float _635_outAlpha = _633_accent.w + _628_materialAlpha * (1.0 - _633_accent.w);
_627_rgb = (_633_accent.xyz + (_627_rgb * _628_materialAlpha) * (1.0 - _633_accent.w)) / max(_635_outAlpha, 1e-06);
_628_materialAlpha = _635_outAlpha;
} else if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeTintOpacity_1[2] >= 0.0) {
_627_rgb = mix(_627_rgb, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[2].xyz, clamp((_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeTintOpacity_1[2] * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_tint_1[2].w) * _499_coverage, 0.0, 1.0));
}
_627_rgb *= 1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeEdgeAbsorption_1[2] * _629_inside;
_627_rgb *= 1.0 - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBrightBackdropShade_1[2] * smoothstep(0.85, 0.98, dot(_627_rgb, float3(0.2126, 0.7152, 0.0722)));
float3 _636_unlit = _627_rgb;
_627_rgb = float3(nativeGlassHighlight_material2_1_h3ff2f2h3(_globals, _602_localDistance, _globals.materialNormal_1, _456_sceneNormal, half3(_627_rgb)));
float _637_specularGain = mix(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDarkSpecularGain_1[2], _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeBrightSpecularGain_1[2], clamp(dot(_636_unlit, float3(0.2126, 0.7152, 0.0722)), 0.0, 1.0));
_627_rgb = mix(_636_unlit, _627_rgb, _637_specularGain);
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionDistance_1[2] > 0.0 && _629_inside > 0.0) {
float2 _638_tangent = float2(-_globals.materialNormal_1.y, _globals.materialNormal_1.x) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionSpread_1[2];
half4 _639_reflected = (nativeAtRadius_material2_1_h4f2f2f(_globals, _599_localXY, (_599_localXY + _globals.materialNormal_1 * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionDistance_1[2]) + _638_tangent, 0.0) + nativeAtRadius_material2_1_h4f2f2f(_globals, _599_localXY, (_599_localXY + _globals.materialNormal_1 * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeReflectionDistance_1[2]) - _638_tangent, 0.0)) * 0.5h;
_627_rgb = mix(_627_rgb, nativeUnpremul_material2_1_f3h4(_639_reflected), (_629_inside * _629_inside) * 0.1);
}
_627_rgb = shadeGlassPress_material2_1_f3f3f2f(_globals, _627_rgb, _599_localXY, _499_coverage);
_627_rgb = nativeLightingClampColor_material2_1_f3f3ff(_627_rgb, min(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[2].x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeDisplayHeadroom_1[2]), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].material_nativeLightingClamp_1[2].y);
float _640_alpha = clamp(_628_materialAlpha, 0.0, 1.0);
half4 _641_color = half4(half3(_627_rgb * _640_alpha), half(_640_alpha));
_500_result += half(_globals.weights_1[2]) * _641_color;
} else _500_result += half(_globals.weights_1[2]) * _498_original;
}
half4 outColor_1 = _500_result;
_out.sk_FragColor = outColor_1;
return _out;
}
