#pragma once
#include <Geometry.h>
#include <cmath>
#include <memory>
#include <stdexcept>

namespace NXKit {
inline constexpr NXFloat UIFontWeightRegular = 400;
inline constexpr NXFloat UIFontWeightMedium = 500;
inline constexpr NXFloat UIFontWeightSemibold = 600;
inline constexpr NXFloat UIFontWeightBold = 700;
/** Portable system-font descriptor. Weights use the existing NXKit CSS/Skia
    scale; named fonts, descriptor traits and Dynamic Type remain incomplete. */
class UIFont {
public:
  static std::shared_ptr<UIFont>
  systemFontOfSize(NXFloat size, NXFloat weight = UIFontWeightRegular) {
    if (!std::isfinite(size) || size <= 0 || !std::isfinite(weight))
      throw std::invalid_argument(
          "Font metrics must be finite and size positive");
    return std::shared_ptr<UIFont>(new UIFont(size, weight));
  }
  static std::shared_ptr<UIFont> boldSystemFontOfSize(NXFloat size) {
    return systemFontOfSize(size, UIFontWeightBold);
  }
  NXFloat pointSize() const { return _size; }
  NXFloat weight() const { return _weight; }

private:
  UIFont(NXFloat size, NXFloat weight) : _size(size), _weight(weight) {}
  NXFloat _size, _weight;
};
} // namespace NXKit
