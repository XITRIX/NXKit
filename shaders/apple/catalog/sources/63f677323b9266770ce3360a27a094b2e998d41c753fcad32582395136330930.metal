#include <metal_stdlib>
#include <simd/simd.h>
#ifdef __clang__
#pragma clang diagnostic ignored "-Wall"
#endif
using namespace metal;
struct CombinedUniformData {
float4 upper2x2_1;
float2 translation_1;
array<float4, 4> colors_3;
float4 offsets_3;
int tilemode_3;
int colorSpace_3;
int doUnPremul_3;
half mode_4;
};
struct Inputs {
    uint ssboIndexVar [[user(locn0) flat]];
    float2 LocalMatrix_1_Var [[user(locn1)]];
    float4 jacobian [[user(locn2)]];
    float4 edgeDistances [[user(locn3)]];
    float4 xRadii [[user(locn4) flat]];
    float4 yRadii [[user(locn5) flat]];
    float2 strokeParams [[user(locn6) flat]];
    float2 perPixelControl [[user(locn7)]];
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
};
void K_Qvf2f22f2f2f2f2(thread float2& a, float2x2 b, float2 c, float2 d, float2 e, float2 f);
half3 a_Qh3h3(half3 a);
half3 css_hsl_to_srgb_Qh3h3(half3 b);
half3 css_lab_to_xyz_Qh3h3(half3 a);
half3 css_oklab_gamut_map_to_linear_srgb_Qh3h3(half3 a);
half3 css_oklab_to_linear_srgb_Qh3h3(half3 a);
void L_Qvf2f22f2f4f4f4(thread float2& a, float2x2 b, float2 c, float4 e, float4 f, float4 g);
half4 interpolated_to_rgb_unpremul_Qh4h4ii(half4 a, int b, int c);
float2 v_Qf2if2(int a, float2 b);
half4 w_Qh4f4f4f2(array<float4, 4> a, float4 b, float2 c);
float2x2 float2x2_from_float4(float4 x0) {
    return float2x2(float2(x0.xy), float2(x0.zw));
}
void K_Qvf2f22f2f2f2f2(thread float2& a, float2x2 b, float2 c, float2 d, float2 e, float2 f) {
float2 g = f - d;
if (all((g > float2(0.0)))) if (all((f > float2(0.0))) || c.x > 0.0 && c.y < 0.0) {
float2 _83_a = g * e;
float2 _84_e = 1.0 / (f * f + c.x * c.x);
float2 _85_g = _84_e * _83_a;
float2 _86_c = _85_g * b;
float _87_h = rsqrt(dot(_86_c, _86_c));
float _88_i = (0.5 * _87_h) * (dot(_83_a, _85_g) - 1.0);
float _89_j = ((f.x * c.x) * _84_e.x) * _87_h;
float2 h = float2(_89_j - _88_i, _89_j + _88_i);
h.y = f.x - c.x <= 0.0 ? 1.0 : -h.y;
a = min(a, h);
} else if (c.y == 0.0) {
float2 _90_c = e * b;
float h = ((c.x - g.x) - g.y) * rsqrt(dot(_90_c, _90_c));
a.x = min(a.x, h);
}
}
half3 a_Qh3h3(half3 a) {
return half3(a.z, a.y * cos(((a.x) * 0.0174532925)), a.y * sin(((a.x) * 0.0174532925)));
}
half3 css_hsl_to_srgb_Qh3h3(half3 b) {
    half _skTemp0;
    half _skTemp1;
    half3 _skTemp2;
    half _skTemp3;
b.x = (_skTemp0 = b.x, _skTemp1 = 360.0h, _skTemp0 - _skTemp1 * floor(_skTemp0 / _skTemp1));
if (b.x < 0.0h) b.x = b.x + 360.0h;
b.yz = b.yz * 0.01h;
half3 c = (_skTemp2 = half3(0.0h, 8.0h, 4.0h) + b.x * 0.0333333351h, _skTemp3 = 12.0h, _skTemp2 - _skTemp3 * floor(_skTemp2 / _skTemp3));
half d = b.y * min(b.z, 1.0h - b.z);
return b.z - d * clamp(min(c - 3.0h, 9.0h - c), -1.0h, 1.0h);
}
half3 css_lab_to_xyz_Qh3h3(half3 a) {
half3 d;
d.y = (a.x + 16.0h) * 0.00862069h;
d.x = a.y * 0.002h + d.y;
d.z = d.y - a.z * 0.005h;
half3 g = powr(d, half3(3.0h));
half3 h = half3(g.x > 0.008856452h ? g.x : (116.0h * d.x - 16.0h) * 0.00110705639h, a.x > 8.000001h ? g.y : a.x * 0.00110705639h, g.z > 0.008856452h ? g.z : (116.0h * d.z - 16.0h) * 0.00110705639h);
return h * half3(0.9642956h, 1.0h, 0.825104535h);
}
half3 css_oklab_gamut_map_to_linear_srgb_Qh3h3(half3 a) {
const half2 r = half2(-0.014804h, -0.162608h);
const half2 s = half2(-0.276786h, 0.004193h);
half2 z = a.yz;
half A;
half2 B;
half2 C;
if (dot(z, half2(0.409702h, -0.912219h)) < 0.0h) if (dot(z, half2(0.460276h, 0.887776h)) < 0.0h) if (dot(z, half2(-0.171122h, 0.98525h)) < 0.0h) {
A = 0.102047h;
B = r;
C = s;
} else {
A = 0.092029h;
B = half2(-0.038533h, -0.00165h);
C = half2(-0.232572h, -0.094331h);
} else if (dot(z, half2(0.947925h, 0.318495h)) < 0.0h) {
A = 0.081709h;
B = half2(-0.034601h, -0.002215h);
C = half2(0.012185h, 0.338031h);
} else {
A = 0.091132h;
B = half2(0.07037h, 0.034139h);
C = half2(0.01817h, 0.37855h);
} else if (dot(z, half2(-0.9068h, 0.421562h)) < 0.0h) if (dot(z, half2(-0.397919h, -0.917421h)) < 0.0h) {
A = 0.113902h;
B = half2(0.090836h, 0.036251h);
C = half2(0.226781h, 0.018764h);
} else {
A = 0.161739h;
B = half2(-0.008202h, -0.264819h);
C = half2(0.187156h, -0.284304h);
} else {
A = 0.102047h;
B = r;
C = s;
}
half D = 1.0h;
half E = dot(B, z);
if (E > 0.0h) {
half F = 1.0h - a.x;
half G = A * F;
if (G < E) D = min(D, G / E);
}
half F = dot(C, z);
if (F > 0.0h) {
half G = a.x;
half H = A * G;
if (H < F) D = min(D, H / F);
}
a.yz = a.yz * D;
return css_oklab_to_linear_srgb_Qh3h3(a);
}
half3 css_oklab_to_linear_srgb_Qh3h3(half3 a) {
half b = (a.x + 0.396337777h * a.y) + 0.215803757h * a.z;
half c = (a.x - 0.105561346h * a.y) - 0.06385417h * a.z;
half d = (a.x - 0.08948418h * a.y) - 1.29148555h * a.z;
half e = (b * b) * b;
half f = (c * c) * c;
half g = (d * d) * d;
return half3((4.0767417h * e - 3.3077116h * f) + 0.230969936h * g, (-1.268438h * e + 2.60975742h * f) - 0.341319382h * g, (-0.00419608643h * e - 0.7034186h * f) + 1.70761466h * g);
}
void L_Qvf2f22f2f4f4f4(thread float2& a, float2x2 b, float2 c, float4 e, float4 f, float4 g) {
    float2 _skTemp4;
    float2 _skTemp5;
    float2 _skTemp6;
    float2 _skTemp7;
((K_Qvf2f22f2f2f2f2((_skTemp4 = a), b, c, e.xy, float2(-1.0), float2(f.x, g.x))), (a = _skTemp4));
((K_Qvf2f22f2f2f2f2((_skTemp5 = a), b, c, e.zy, float2(1.0, -1.0), float2(f.y, g.y))), (a = _skTemp5));
((K_Qvf2f22f2f2f2f2((_skTemp6 = a), b, c, e.zw, float2(1.0), float2(f.z, g.z))), (a = _skTemp6));
((K_Qvf2f22f2f2f2f2((_skTemp7 = a), b, c, e.xw, float2(-1.0, 1.0), float2(f.w, g.w))), (a = _skTemp7));
}
half4 interpolated_to_rgb_unpremul_Qh4h4ii(half4 a, int b, int c) {
if (bool(c)) switch (b) {
case 2:
case 3:
case 4:
a = half4(a.xyz / max(a.w, 0.0001h), a.w);
break;
case 5:
case 6:
case 7:
case 9:
case 10:
a = half4(a.x, a.yz / max(a.w, 0.0001h), a.w);
break;
}
switch (b) {
case 2:
a.xyz = css_lab_to_xyz_Qh3h3(a.xyz);
break;
case 3:
a.xyz = css_oklab_to_linear_srgb_Qh3h3(a.xyz);
break;
case 4:
a.xyz = css_oklab_gamut_map_to_linear_srgb_Qh3h3(a.xyz);
break;
case 5:
a.xyz = css_lab_to_xyz_Qh3h3(a_Qh3h3(a.xyz));
break;
case 6:
a.xyz = css_oklab_to_linear_srgb_Qh3h3(a_Qh3h3(a.xyz));
break;
case 7:
a.xyz = css_oklab_gamut_map_to_linear_srgb_Qh3h3(a_Qh3h3(a.xyz));
break;
case 9:
a.xyz = css_hsl_to_srgb_Qh3h3(a.xyz);
break;
case 10:
half3 _3_a = a.xyz;
half3 _4_b;
_3_a.yz = _3_a.yz * 0.01h;
if (_3_a.y + _3_a.z >= 1.0h) _4_b = half3(_3_a.y / (_3_a.y + _3_a.z)); else {
_4_b = css_hsl_to_srgb_Qh3h3(half3(_3_a.x, 100.0h, 50.0h));
_4_b *= (1.0h - _3_a.y) - _3_a.z;
_4_b += _3_a.y;
}
a.xyz = _4_b;
break;
}
return a;
}
float2 v_Qf2if2(int a, float2 b) {
switch (a) {
case 0:
b.x = saturate(b.x);
break;
case 1:
b.x = fract(b.x);
break;
case 2:
{
float c = b.x - 1.0;
b.x = (c - 2.0 * floor(c * 0.5)) - 1.0;
if (false) b.x = clamp(b.x, -1.0, 1.0);
b.x = abs(b.x);
break;
}
case 3:
if (b.x < 0.0 || b.x > 1.0) return float2(0.0, -1.0);
break;
}
return b;
}
half4 w_Qh4f4f4f2(array<float4, 4> a, float4 b, float2 c) {
if (c.y < 0.0) return half4(0.0h); else if (c.x <= b.x) return half4(a[0]); else if (c.x < b.y) return half4(mix(a[0], a[1], (c.x - b.x) / (b.y - b.x))); else if (c.x < b.z) return half4(mix(a[1], a[2], (c.x - b.y) / (b.z - b.y))); else if (c.x < b.w) return half4(mix(a[2], a[3], (c.x - b.z) / (b.w - b.z))); else return half4(a[3]);
}
fragment Outputs fragmentMain(Inputs _in [[stage_in]], const device CombinedUniforms& _anonInterface0 [[buffer(1)]], constant IntrinsicUniforms& _anonInterface1 [[buffer(0)]], bool _frontFacing [[front_facing]], float4 _fragCoord [[position]]) {
Globals _globals{&_anonInterface0, {}, &_anonInterface1};
(void)_globals;
Outputs _out;
(void)_out;
    float2 _skTemp8;
_globals.uniformSsboIndex = _in.ssboIndexVar;
float2 _14_g = float2(_in.LocalMatrix_1_Var.x + 1e-05, 1.0);
_14_g = v_Qf2if2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].tilemode_3, _14_g);
half4 _15_h = w_Qh4f4f4f2(_globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].colors_3, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].offsets_3, _14_g);
half4 _16_sk_csxform_prealpha;
half4 _17_a = interpolated_to_rgb_unpremul_Qh4h4ii(_15_h, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].colorSpace_3, _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].doUnPremul_3);
half _18_b = _globals._anonInterface0->combinedUniformData[_globals.uniformSsboIndex].mode_4;
if (_18_b < 0.0h) {
_16_sk_csxform_prealpha = half4(_17_a.xyz / max(_17_a.w, 0.0001h), _17_a.w);
} else {
half _19_c = max(_17_a.w, _18_b - 1.0h);
half _20_d = max(_19_c, 1.0h - _18_b);
_16_sk_csxform_prealpha = half4(_17_a.xyz * _20_d, _19_c);
}
half4 outColor_1 = _16_sk_csxform_prealpha;
half4 outputCoverage = half4(1.0h);
half4 _21_analytic_rrect_coverage_fn;
if (_in.perPixelControl.x > 0.0) _21_analytic_rrect_coverage_fn = half4(1.0h); else if (_in.perPixelControl.y > 1.0) {
float2 _22_h = min(_in.edgeDistances.xy, _in.edgeDistances.zw);
float _23_i = min(_22_h.x, _22_h.y) * float4(_fragCoord.x, _fragCoord.y, 0.0, _fragCoord.w).w;
float _24_j = (_in.perPixelControl.y - 1.0) * float4(_fragCoord.x, _fragCoord.y, 0.0, _fragCoord.w).w;
float _25_k = 1.0 - 0.5 * _24_j;
_21_analytic_rrect_coverage_fn = half4(half(saturate(_24_j * (_23_i + _25_k))));
} else {
float2x2 _26_h = float2x2_from_float4(_in.jacobian) * (1.0 / float4(_fragCoord.x, _fragCoord.y, 0.0, _fragCoord.w).w);
float2 _27_c = float2(1.0, 0.0) * _26_h;
float2 _28_c = float2(0.0, 1.0) * _26_h;
float2 _29_i = float2(rsqrt(dot(_27_c, _27_c)), rsqrt(dot(_28_c, _28_c)));
float2 _30_j = _29_i * (_in.strokeParams.x + min(_in.edgeDistances.xy, _in.edgeDistances.zw));
float2 _31_k = float2(min(_30_j.x, _30_j.y), -1.0);
float _32_l;
float _33_m;
if (_in.perPixelControl.x > -0.95) {
float2 _34_n = _29_i * ((_in.edgeDistances.xy + _in.edgeDistances.zw) + 2.0 * _in.strokeParams.xx);
_32_l = min(min(_34_n.x, _34_n.y), 1.0);
_33_m = 1.0 - 0.5 * _32_l;
} else {
float2 _35_n = (2.0 * _in.strokeParams.x) * _29_i;
float2 _36_o = _35_n - _30_j;
_31_k.y = -max(_36_o.x, _36_o.y);
if (_in.strokeParams.x > 0.0) {
float _37_p = min(_35_n.x, _35_n.y);
float2 _38_q = select(float2(_37_p), _35_n, (_36_o >= float2(-0.5)));
_32_l = saturate(max(_38_q.x, _38_q.y));
_33_m = 1.0 - 0.5 * _32_l;
} else _32_l = (_33_m = 1.0);
}
((L_Qvf2f22f2f4f4f4((_skTemp8 = _31_k), _26_h, _in.strokeParams, _in.edgeDistances, _in.xRadii, _in.yRadii)), (_31_k = _skTemp8));
float _39_n = min(_in.perPixelControl.y, 0.0) * float4(_fragCoord.x, _fragCoord.y, 0.0, _fragCoord.w).w;
float _40_o = _32_l * (min(_31_k.x + _39_n, -_31_k.y) + _33_m);
_21_analytic_rrect_coverage_fn = half4(half(saturate(_40_o)));
}
outputCoverage = _21_analytic_rrect_coverage_fn;
_out.sk_FragColor = outColor_1 * outputCoverage;
return _out;
}
