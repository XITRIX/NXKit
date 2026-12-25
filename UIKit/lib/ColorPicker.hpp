#pragma once
#include <UIColor.h>
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <optional>
#include <string_view>

namespace NXKit::Internal::Picker {
using RGB = std::array<int, 3>;
constexpr int columns = 12, rows = 10;
// sRGB palette in row-major order, from the UIKit comparison grid.
constexpr std::array<unsigned, columns * rows> grid = {
    // clang-format off
0xFFFFFF,0xEBEBEB,0xD6D6D6,0xC2C2C2,0xADADAD,0x999999,0x858585,0x707070,0x5C5C5C,0x474747,0x333333,0x000000,
0x00374A,0x011D57,0x11053B,0x2E063D,0x3C071B,0x5C0701,0x5A1C00,0x583300,0x563D00,0x666100,0x4F5504,0x263E0F,
0x004D65,0x012F7B,0x1A0A52,0x450D59,0x551029,0x831100,0x7B2900,0x7A4A00,0x785800,0x8D8602,0x6F760A,0x38571A,
0x016E8F,0x0042A9,0x2C0977,0x61187C,0x791A3D,0xB51A00,0xAD3E00,0xA96800,0xA67B01,0xC4BC00,0x9BA50E,0x4E7A27,
0x008CB4,0x0056D6,0x371A94,0x7A219E,0x99244F,0xE22400,0xDA5100,0xD38301,0xD19D01,0xF5EC00,0xC3D117,0x669D34,
0x00A1D8,0x0061FE,0x4D22B2,0x982ABC,0xB92D5D,0xFF4015,0xFF6A00,0xFFAB01,0xFDC700,0xFEFB41,0xD9EC37,0x76BB40,
0x01C7FC,0x3A87FE,0x5E30EB,0xBE38F3,0xE63B7A,0xFF6250,0xFF8648,0xFEB43F,0xFECB3E,0xFFF76B,0xE4EF65,0x96D35F,
0x52D6FC,0x74A7FF,0x864FFE,0xD357FE,0xEE719E,0xFF8C82,0xFFA57D,0xFFC777,0xFFD977,0xFFF994,0xEAF28F,0xB1DD8B,
0x93E3FD,0xA7C6FF,0xB18CFE,0xE292FE,0xF4A4C0,0xFFB5AF,0xFFC5AB,0xFFD9A8,0xFEE4A8,0xFFFBB9,0xF2F7B7,0xCDE8B5,
0xCBF0FF,0xD3E2FF,0xD9C9FE,0xEFCAFF,0xF9D3E0,0xFFDBD8,0xFFE2D6,0xFFECD4,0xFFF2D5,0xFEFCDD,0xF7FADB,0xDFEED4,
    // clang-format on
};
inline unsigned gridColor(float x, float y) {
  return grid[std::clamp(int(y * rows), 0, rows - 1) * columns +
              std::clamp(int(x * columns), 0, columns - 1)];
}
inline int byte(float value) { return int(std::round(255 * std::clamp(value, 0.f, 1.f))); }
inline RGB components(unsigned rgb) {
  return {int(rgb >> 16 & 255), int(rgb >> 8 & 255), int(rgb & 255)};
}
inline unsigned packed(RGB rgb) { return (rgb[0] << 16) | (rgb[1] << 8) | rgb[2]; }
inline RGB convert(RGB input, bool toP3) {
  // Both spaces use the sRGB transfer function and a D65 white point.
  constexpr float p3[3][3] = {
      {.822462, .177538, 0}, {.033194, .966806, 0}, {.017083, .072397, .910520}};
  constexpr float srgb[3][3] = {
      {1.22494, -.22494, 0}, {-.042057, 1.042057, 0}, {-.019638, -.078636, 1.098274}};
  const auto &m = toP3 ? p3 : srgb;
  float linear[3];
  for (int i = 0; i < 3; i++) {
    float c = input[i] / 255.f;
    linear[i] = c <= .04045f ? c / 12.92f : std::pow((c + .055f) / 1.055f, 2.4f);
  }
  RGB output;
  for (int i = 0; i < 3; i++) {
    float c = m[i][0] * linear[0] + m[i][1] * linear[1] + m[i][2] * linear[2];
    output[i] = byte(c <= .0031308f ? 12.92f * c : 1.055f * std::pow(c, 1.f / 2.4f) - .055f);
  }
  return output;
}
inline std::optional<unsigned> parseHex(std::string_view text) {
  if (text.starts_with('#'))
    text.remove_prefix(1);
  if (text.size() != 3 && text.size() != 6)
    return {};
  unsigned value;
  if (std::from_chars(text.data(), text.data() + text.size(), value, 16).ptr !=
      text.data() + text.size())
    return {};
  if (text.size() == 3)
    value = (((value & 0xf00) << 8) | ((value & 0xf0) << 4) | (value & 15)) * 17;
  return value;
}
// Normalized transfer curves measured across an achromatic row and a
// primary-to-secondary transition in the reference. The second half of a
// hue pair traverses the same curve backwards. Brightness always decreases.
using Curve = std::array<float, 11>;
constexpr Curve brightness{1, .962f, .902f, .817f, .718f, .601f, .47f, .338f, .204f, .082f, 0};
constexpr Curve hue{0, .016f, .065f, .14656f, .261f, .407f, .572f, .737f, .874f, .966f, 1};
inline float interpolate(const Curve &curve, float t) {
  t = std::clamp(t, 0.f, 1.f) * 10;
  int i = std::min(9, int(t));
  float a = curve[i], b = curve[i + 1];
  float m = i == 0 ? 0 : (b - curve[i - 1]) / 2;
  float n = i == 9 ? 0 : (curve[i + 2] - a) / 2;
  float u = t - i;
  return a + u * (m + u * (3 * (b - a) - 2 * m - n + u * (m + n - 2 * (b - a))));
}
inline float inverse(const Curve &curve, float value) {
  float lo = 0, hi = 1;
  for (int i = 0; i < 16; ++i) {
    float mid = (lo + hi) / 2;
    if ((interpolate(curve, mid) < value) == (curve.back() > curve.front()))
      lo = mid;
    else
      hi = mid;
  }
  return (lo + hi) / 2;
}
inline unsigned spectrum(float x, float y) {
  float h = std::clamp(y, 0.f, 1.f) * 6;
  int sector = std::min(5, int(h));
  float u = h - sector;
  float k = interpolate(hue, sector % 2 ? 1 - u : u);
  float channels[][3] = {{1, k, 0}, {k, 1, 0}, {0, 1, k}, {0, k, 1}, {k, 0, 1}, {1, 0, k}};
  float v = interpolate(brightness, x < .5f ? 2 * x : 2 * x - 1);
  float base = x < .5f ? v : 0, amount = x < .5f ? 1 - v : v;
  RGB c;
  for (int i = 0; i < 3; i++)
    c[i] = byte(base + amount * channels[sector][i]);
  return packed(c);
}
inline std::optional<std::array<float, 2>> spectrumPoint(unsigned value) {
  auto c = components(value);
  auto [lo, hi] = std::minmax_element(c.begin(), c.end());
  // An interior RGB selection can still be located by hue and peak
  // brightness. Only its marker is projected, never the selected color.
  if (*lo == *hi && *lo != 0 && *hi != 255)
    return {};
  float d = *hi - *lo;
  float h = 0;
  if (d) {
    if (c[0] == *hi)
      h = (c[1] - c[2]) / d;
    else if (c[1] == *hi)
      h = 2 + (c[2] - c[0]) / d;
    else
      h = 4 + (c[0] - c[1]) / d;
  }
  if (h < 0)
    h += 6;
  int sector = int(h);
  float u = h - sector;
  float y = (sector + (sector % 2 ? 1 - inverse(hue, 1 - u) : inverse(hue, u))) / 6;
  float x = *hi == 255 ? inverse(brightness, *lo / 255.f) / 2
                       : (1 + inverse(brightness, *hi / 255.f)) / 2;
  return std::array<float, 2>{x, y};
}
} // namespace NXKit::Internal::Picker
