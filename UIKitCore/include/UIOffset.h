#pragma once

#include <Geometry.h>

namespace NXKit {

struct UIOffset {
  NXFloat horizontal = 0;
  NXFloat vertical = 0;

  bool operator==(const UIOffset &) const = default;
};

inline constexpr UIOffset UIOffsetZero{};

} // namespace NXKit
