#pragma once

#include <Geometry.h>
#include <UIEdgeInsets.h>
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace NXKit::Internal {

// Android SDL window coordinates are pixels. NXKit coordinates are density-
// independent points, including when the display's user-selected density changes.
inline float androidPointScale(float displayScale, float extraScale) {
    if (!std::isfinite(displayScale) || displayScale <= 0) displayScale = 1;
    if (!std::isfinite(extraScale) || extraScale <= 0) extraScale = 1;
    return displayScale / extraScale;
}

inline UIEdgeInsets androidSafeArea(NXSize pointSize, int width, int height,
                                    int x, int y, int safeWidth, int safeHeight) {
    if (width <= 0 || height <= 0) return {};
    const auto left = std::clamp(x, 0, width);
    const auto top = std::clamp(y, 0, height);
    // Wide intermediates keep malformed platform rectangles from overflowing.
    const auto right = std::clamp<int64_t>(int64_t(x) + std::max(0, safeWidth), left, width);
    const auto bottom = std::clamp<int64_t>(int64_t(y) + std::max(0, safeHeight), top, height);
    return {top * pointSize.height / height, left * pointSize.width / width,
            (height - bottom) * pointSize.height / height,
            (width - right) * pointSize.width / width};
}

} // namespace NXKit::Internal
