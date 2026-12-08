#include <metal_stdlib>
#include <simd/simd.h>
#ifdef __clang__
#pragma clang diagnostic ignored "-Wall"
#endif
using namespace metal;
struct sampler2D {texture2d<half> tex;sampler smp;};half4 sample(sampler2D i, float2 p, float b=-0.475) { return i.tex.sample(i.smp, p, bias(b)); }half4 sample(sampler2D i, float3 p, float b=-0.475) { return i.tex.sample(i.smp, p.xy / p.z, bias(b)); }half4 sampleLod(sampler2D i, float2 p, float lod) { return i.tex.sample(i.smp, p, level(lod)); }half4 sampleLod(sampler2D i, float3 p, float lod) {return i.tex.sample(i.smp, p.xy / p.z, level(lod));}half4 sampleGrad(sampler2D i, float2 p, float2 dPdx, float2 dPdy) {return i.tex.sample(i.smp, p, gradient2d(dPdx, dPdy));}struct CombinedUniformData {
float4 upper2x2_2;
float2 translation_2;
float2 invDimensions_4;
half mode_7;
float4 color_9;
half4 coeffs_11;
float4 xform_15;
float4 rect_15;
float4 radiiWithInverse_15;
};
struct Inputs {
    uint ssboIndexVar [[user(locn0) flat]];
    float2 CoordNormalize_4_Var [[user(locn1)]];
    float4 edgeDistances [[user(locn2)]];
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
    sampler2D image_5;
};
float2x2 float2x2_from_float4(float4 x0) {
    return float2x2(float2(x0.xy), float2(x0.zw));
}
fragment Outputs fragmentMain(Inputs _in [[stage_in]], const device CombinedUniforms& _anonInterface0 [[buffer(1)]], constant IntrinsicUniforms& _anonInterface1 [[buffer(0)]], texture2d<half> image_5_Tex [[texture(0)]], sampler image_5_Smplr [[sampler(0)]], bool _frontFacing [[front_facing]], float4 _fragCoord [[position]]) {
Globals _globals{&_anonInterface0, {}, &_anonInterface1, {image_5_Tex, image_5_Smplr}};
(void)_globals;
Outputs _out;
(void)_out;
_globals.uniformSsboIndex = _in.ssboIndexVar;
half4 _21_sk_csxform_prealpha;
half4 _22_a = sample(_globals.image_5, _in.CoordNormalize_4_Var);
half _23_b = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].mode_7;
if (_23_b < 0.0h) {
_21_sk_csxform_prealpha = half4(_22_a.xyz / max(_22_a.w, 0.0001h), _22_a.w);
} else {
half _24_c = max(_22_a.w, _23_b - 1.0h);
half _25_d = max(_24_c, 1.0h - _23_b);
_21_sk_csxform_prealpha = half4(_22_a.xyz * _25_d, _24_c);
}
half4 _26_a = half4(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].color_9);
half4 _27_c = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].coeffs_11;
half2 _28_d = _27_c.xy + _27_c.zw * half2(_21_sk_csxform_prealpha.w, _26_a.w);
half4 outColor_1 = _26_a * _28_d.x + _21_sk_csxform_prealpha * _28_d.y;
half4 outputCoverage = half4(1.0h);
float2 _29_d = min(_in.edgeDistances.xy, _in.edgeDistances.zw);
float _30_e = min(_29_d.x, _29_d.y) * float4(_fragCoord.x, _fragCoord.y, 0.0, _fragCoord.w).w;
outputCoverage = half4(half(saturate(_30_e)));
float2 devCoord = float4(_fragCoord.x, _fragCoord.y, 0.0, _fragCoord.w).xy - _globals._anonInterface1->viewport.xy;
float2 _31_a = devCoord;
float4 _32_b = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].xform_15;
float4 _33_c = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].rect_15;
float4 _34_d = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].radiiWithInverse_15;
_31_a = float2x2_from_float4(_32_b) * _31_a;
half4 _35_e = half4(sign(_34_d));
half _36_f = _35_e.x;
half _37_g = 0.5h * (_35_e.y + _35_e.z);
float4 _38_h = abs(_34_d) - 1.0;
float4 _39_i = (_31_a.x + float4(-1.0, 1.0, 1.0, -1.0) * _38_h) - _33_c.xzzx;
float4 _40_j = (_31_a.y + float4(-1.0, -1.0, 1.0, 1.0) * _38_h) - _33_c.yyww;
bool4 _41_k = bool4(_39_i.x >= 0.0 || _40_j.x >= 0.0, _39_i.y <= 0.0 || _40_j.y >= 0.0, _39_i.z <= 0.0 || _40_j.z <= 0.0, _39_i.w >= 0.0 || _40_j.w <= 0.0);
_39_i = select(_39_i, float4(-0.5, 0.0, 0.5, 0.0), _41_k);
_40_j = select(_40_j, float4(0.0, -0.5, 0.0, -0.5), _41_k);
float4 _42_l = _39_i * _32_b.x + _40_j * _32_b.y;
float4 _43_m = _39_i * _32_b.z + _40_j * _32_b.w;
float4 _44_n = 0.5 / (abs(_42_l) + abs(_43_m));
float4 _45_o = select((_38_h * _38_h - _39_i * _39_i) - _40_j * _40_j, float4(_31_a, _33_c.zw) - float4(_33_c.xy, _31_a), _41_k);
half4 _46_p = saturate(0.5h + half4(_44_n * _45_o));
half _47_q = ((_46_p.x * _46_p.y) * _46_p.z) * _46_p.w;
half4 outColor_15 = half4(_37_g + _36_f * _47_q);
outputCoverage *= outColor_15.w;
_out.sk_FragColor = outColor_1 * outputCoverage;
return _out;
}
