#include <metal_stdlib>
#include <simd/simd.h>
#ifdef __clang__
#pragma clang diagnostic ignored "-Wall"
#endif
using namespace metal;
struct sampler2D {texture2d<half> tex;sampler smp;};half4 sample(sampler2D i, float2 p, float b=-0.475) { return i.tex.sample(i.smp, p, bias(b)); }half4 sample(sampler2D i, float3 p, float b=-0.475) { return i.tex.sample(i.smp, p.xy / p.z, bias(b)); }half4 sampleLod(sampler2D i, float2 p, float lod) { return i.tex.sample(i.smp, p, level(lod)); }half4 sampleLod(sampler2D i, float3 p, float lod) {return i.tex.sample(i.smp, p.xy / p.z, level(lod));}half4 sampleGrad(sampler2D i, float2 p, float2 dPdx, float2 dPdy) {return i.tex.sample(i.smp, p, gradient2d(dPdx, dPdy));}struct CombinedUniformData {
float cornerCurve_1;
float4 cornerTop_1;
float4 cornerTopCircle_1;
float4 cornerRight_1;
float4 cornerRightCircle_1;
float contentScale_1;
float bufferedOptics_1;
float3x3 samplingToOwner_1;
float sourceScale_1;
float dark_1;
float2 size_1;
float pass_1;
float progress_1;
float selection_1;
float opacity_1;
float sourceMagnification_1;
float2 wrapperDisplacement_1;
float2 sourceDisplacement_1;
float4 foregroundRefraction_1;
float4 foregroundAberration_1;
float4 foregroundEdge_1;
float foregroundCaptureMargin_1;
float4 upper2x2_2;
float2 translation_2;
float4 upper2x2_3;
float2 translation_3;
float2 invDimensions_5;
float4 upper2x2_9;
float2 translation_9;
float4 upper2x2_10;
float2 translation_10;
float2 invDimensions_12;
float4 color_16;
};
struct VibrancyProfile_1 {
float3 color;
float3 red;
float3 green;
float3 blue;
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
};
float circularBoxSDF_1_ff2f2f(float2 p, float2 halfDim, float r);
float3 continuousOctant_1_f3f2f4f4(float2 p, float4 se, float4 circle);
float3 continuousCornerSample_1_f3f2f2(thread Globals& _globals, float2 p, float2 halfDim);
float2 lensNormalDirection_1_f2f2f2f(thread Globals& _globals, float2 p, float2 halfDim, float r);
float3 roundedBoxSample_1_f3f2f2f(thread Globals& _globals, float2 p, float2 halfDim, float r);
float3 lensShape_1_f3f2f2(thread Globals& _globals, float2 p, float2 size);
float lensShoulder_1_ffff(float depth, float height, float offset);
float2 lensDisplaced_1_f2f2f2ffff(thread Globals& _globals, float2 p, float2 size, float amount, float height, float curvature, float ovalization);
float lensEdgeOpacity_1_fff4(float sdf, float4 edge);
float2 lensAberration_1_f2f2ff2(float2 normal, float angle, float2 sourceExtent);
float2 lensForegroundExtent_1_f2f2f(float2 size, float margin);
float2 magnifiedPosition_1_f2f2(thread Globals& _globals, float2 p);
float2 sourcePosition_1_f2f2(float2 p);
half4 sourceAt_1_h4f2(float2 p);
half4 displacedSourceAt_1_h4f2(thread Globals& _globals, float2 p);
void spectralSource_1_vf2h3h3(thread Globals& _globals, float2 p, thread half3& ink, thread half3& coverage);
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
if (q.y + c >= q.x) result = continuousOctant_1_f3f2f4f4(float2(q.x, q.y + c), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].cornerTop_1, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].cornerTopCircle_1); else {
result = continuousOctant_1_f3f2f4f4(float2(q.y, q.x - c), _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].cornerRight_1, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].cornerRightCircle_1);
result.yz = result.zy;
}
float2 direction = float2(float(p.x >= 0.0 ? 1.0 : -1.0), float(p.y >= 0.0 ? 1.0 : -1.0));
result.yz = result.yz * direction;
return result;
}
float2 lensNormalDirection_1_f2f2f2f(thread Globals& _globals, float2 p, float2 halfDim, float r) {
if ((halfDim.x == halfDim.y && r == halfDim.x) && dot(p, p) > 1e-06) {
float len = length(p);
return len == 0.0 && (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].cornerCurve_1 < 0.5 || r <= 0.0) ? float2(0.0, 1.0) : p / max(len, 1e-06);
}
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].cornerCurve_1 > 0.5 && r > 0.0) return continuousCornerSample_1_f3f2f2(_globals, p, halfDim).yz;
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
float2 normal = len == 0.0 && (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].cornerCurve_1 < 0.5 || r <= 0.0) ? float2(0.0, 1.0) : p / max(len, 1e-06);
return float3(len - r, normal);
}
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].cornerCurve_1 > 0.5 && r > 0.0) return continuousCornerSample_1_f3f2f2(_globals, p, halfDim);
float2 _0_q = (abs(p) - halfDim) + r;
return float3((length(max(_0_q, 0.0)) + min(max(_0_q.x, _0_q.y), 0.0)) - r, lensNormalDirection_1_f2f2f2f(_globals, p, halfDim, r));
}
float3 lensShape_1_f3f2f2(thread Globals& _globals, float2 p, float2 size) {
return roundedBoxSample_1_f3f2f2f(_globals, p - size * 0.5, size * 0.5, min(size.x, size.y) * 0.5);
}
float lensShoulder_1_ffff(float depth, float height, float offset) {
float t = height > 0.0 ? clamp((depth - offset) / height, 0.0, 1.0) : step(offset, depth);
return 1.0 - sqrt(max(t * (2.0 - t), 0.0));
}
float2 lensDisplaced_1_f2f2f2ffff(thread Globals& _globals, float2 p, float2 size, float amount, float height, float curvature, float ovalization) {
if (amount == 0.0 || height <= 0.0) return p;
float3 field = lensShape_1_f3f2f2(_globals, p, size);
float depth = -field.x;
float width = max((abs(field.y) + abs(field.z)) / max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0001);
float t = clamp(depth / height, 0.0, 1.0);
float flatBand = float(t < 1.0 ? 0.2929 : 0.0);
float strength = mix(flatBand, 1.0 - sqrt(max(t * (2.0 - t), 0.0)), curvature);
float endpoint = clamp((height - depth) / width + 0.5, 0.0, 1.0);
float2 delta = p - size * 0.5;
float2 radial = float2(delta.x, (delta.y * size.x) / max(size.y, 0.0001));
float2 normal = field.yz;
if (length(radial) > 1e-06) {
float2 blended = mix(normal, normalize(radial), ovalization);
if (length(blended) > 1e-06) normal = normalize(blended);
}
return p + normal * ((amount * strength) * endpoint);
}
float2 magnifiedPosition_1_f2f2(thread Globals& _globals, float2 p) {
return _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].sourceMagnification_1 == 1.0 ? p : _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].size_1 * 0.5 + (p - _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].size_1 * 0.5) / _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].sourceMagnification_1;
}
half4 displacedSourceAt_1_h4f2(thread Globals& _globals, float2 p) {
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].bufferedOptics_1 > 0.5) {
return sample(_globals.image_13, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].invDimensions_12 * (float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_10.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_10.zw) * (float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_9.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_9.zw) * (p * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].sourceScale_1) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_9) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_10));
}
float mask = clamp(0.5 - lensShape_1_f3f2f2(_globals, p, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].size_1).x * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0, 1.0);
float2 _2_p = lensDisplaced_1_f2f2f2ffff(_globals, p, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].size_1, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].sourceDisplacement_1.x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].sourceDisplacement_1.y, 1.0, 0.0);
float _3_mask = clamp(0.5 - lensShape_1_f3f2f2(_globals, _2_p, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].size_1).x * max(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].contentScale_1, 1.0), 0.0, 1.0);
float2 _4_pos = magnifiedPosition_1_f2f2(_globals, lensDisplaced_1_f2f2f2ffff(_globals, _2_p, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].size_1, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].wrapperDisplacement_1.x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].wrapperDisplacement_1.y, 1.0, 0.5)) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].sourceScale_1;
return (sample(_globals.image_6, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].invDimensions_5 * (float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_3.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_3.zw) * (float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_2.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_2.zw) * _4_pos + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_2) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_3)) * half(_3_mask)) * half(mask);
}
void spectralSource_1_vf2h3h3(thread Globals& _globals, float2 p, thread half3& ink, thread half3& coverage) {
float3 field = lensShape_1_f3f2f2(_globals, p, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].size_1);
float2 center = p + (field.yz * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].foregroundRefraction_1.x) * lensShoulder_1_ffff(-field.x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].foregroundRefraction_1.y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].foregroundRefraction_1.z);
float _5_angle = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].foregroundAberration_1.w;
float2 _6_sourceExtent = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].size_1 + float2(1.41421354 * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].foregroundCaptureMargin_1);
float _7_c = cos(_5_angle);
float _8_s = sin(_5_angle);
float2 spread = (((float2(field.z * _7_c + field.y * _8_s, field.y * _7_c - field.z * _8_s) * _6_sourceExtent) / max(_6_sourceExtent.yx, float2(0.0001))) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].foregroundAberration_1.x) * lensShoulder_1_ffff(-field.x, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].foregroundAberration_1.y, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].foregroundAberration_1.z);
float3 rgb = float3(0.0);
float3 alpha = float3(0.0);
for (int i = 0;i < 7; ++i) {
float position = 1.0 - float(i) * 0.333333343;
half4 _0_sample = displacedSourceAt_1_h4f2(_globals, center + spread * position);
float r = max(position, 0.0);
float b = max(-position, 0.0);
float g = 1.0 - abs(position);
float3 weight = float3(r, g, b) * float3(0.5, 0.333333343, 0.5);
rgb += float3(_0_sample.xyz) * weight;
alpha += float(_0_sample.w) * weight;
}
ink = half3(rgb);
coverage = half3(alpha);
}
fragment Outputs fragmentMain(Inputs _in [[stage_in]], const device CombinedUniforms& _anonInterface0 [[buffer(1)]], constant IntrinsicUniforms& _anonInterface1 [[buffer(0)]], texture2d<half> image_6_Tex [[texture(0)]], sampler image_6_Smplr [[sampler(0)]], texture2d<half> image_13_Tex [[texture(1)]], sampler image_13_Smplr [[sampler(1)]], bool _frontFacing [[front_facing]], float4 _fragCoord [[position]], half4 sk_LastFragColor [[color(0)]]
) {
Globals _globals{&_anonInterface0, {}, &_anonInterface1, {image_6_Tex, image_6_Smplr}, {image_13_Tex, image_13_Smplr}};
(void)_globals;
Outputs _out;
(void)_out;
    half3 _skTemp0;
    half3 _skTemp1;
_globals.uniformSsboIndex = _in.ssboIndexVar;
float2 _13_p = _in.localCoordsVar;
float2 _14_pos = magnifiedPosition_1_f2f2(_globals, _in.localCoordsVar) * _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].sourceScale_1;
half4 _15_original = sample(_globals.image_6, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].invDimensions_5 * (float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_3.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_3.zw) * (float2x2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_2.xy, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].upper2x2_2.zw) * _14_pos + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_2) + _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].translation_3));
half3 _16_ink = _15_original.xyz;
half3 _17_coverage = _15_original.www;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].progress_1 > 0.0) {
half4 _18_base = displacedSourceAt_1_h4f2(_globals, _13_p);
half3 _19_spectralInk = _18_base.xyz;
half3 _20_spectralCoverage = _18_base.www;
half _21_edge = 0.0h;
if (_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].foregroundAberration_1.x != 0.0 || _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].foregroundRefraction_1.x != 0.0) {
float _22_sdf = lensShape_1_f3f2f2(_globals, _13_p, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].size_1).x;
float4 _23_edge = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].foregroundEdge_1;
float _24_t = abs(_23_edge.y - _23_edge.x) > 1e-06 ? clamp((_22_sdf - _23_edge.x) / (_23_edge.y - _23_edge.x), 0.0, 1.0) : step(_23_edge.x, _22_sdf);
_21_edge = half(1.0 - mix(_23_edge.z, _23_edge.w, _24_t));
if (_21_edge > 0.0h) ((spectralSource_1_vf2h3h3(_globals, _13_p, _skTemp0, _skTemp1)), (_19_spectralInk = _skTemp0), (_20_spectralCoverage = _skTemp1));
}
half3 _25_color = mix(_18_base.xyz, _19_spectralInk, _21_edge);
half3 _26_alpha = mix(_18_base.www, _20_spectralCoverage, _21_edge);
_16_ink = mix(_15_original.xyz, _25_color, half(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].progress_1));
_17_coverage = mix(_15_original.www, _26_alpha, half(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].progress_1));
}
_16_ink *= half(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].opacity_1);
_17_coverage *= half(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].opacity_1);
half _27_alpha = max(_17_coverage.x, max(_17_coverage.y, _17_coverage.z));
half4 outColor_1 = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].pass_1 < 0.5 ? half4(_17_coverage, 1.0h) : half4(_16_ink, _27_alpha);
half4 dstColor = sk_LastFragColor;
half4 outColor_18 = half4(outColor_1.xyz + dstColor.xyz, outColor_1.w + dstColor.w * (1.0h - outColor_1.w));
_out.sk_FragColor = outColor_18;
return _out;
}
