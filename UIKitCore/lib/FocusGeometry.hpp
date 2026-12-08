#pragma once

#include <UIView.h>
#include <algorithm>
#include <array>
#include <cmath>

namespace NXKit::Internal {

inline bool isFocusVisible(const UIView& view) {
    for (auto parent = view.superview().lock(); parent; parent = parent->superview().lock()) {
        if (parent->isHidden() || parent->alpha() < .01f || !parent->isUserInteractionEnabled()) return false;
    }
    return !view.isHidden() && view.alpha() >= .01f && view.isUserInteractionEnabled();
}

inline bool hasFocusArea(const NXRect& rect) {
    return !rect.isNull() && rect.width() > 0 && rect.height() > 0 &&
        std::isfinite(rect.minX()) && std::isfinite(rect.minY()) &&
        std::isfinite(rect.maxX()) && std::isfinite(rect.maxY());
}

inline NXRect focusRect(const UIView& view, const std::shared_ptr<UIView>& space) {
    const auto bounds = view.bounds();
    const std::array corners{
        view.convertToView({bounds.minX(), bounds.minY()}, space),
        view.convertToView({bounds.maxX(), bounds.minY()}, space),
        view.convertToView({bounds.minX(), bounds.maxY()}, space),
        view.convertToView({bounds.maxX(), bounds.maxY()}, space),
    };
    auto minimum = corners.front(), maximum = corners.front();
    for (auto point : corners) {
        minimum.x = std::min(minimum.x, point.x);
        minimum.y = std::min(minimum.y, point.y);
        maximum.x = std::max(maximum.x, point.x);
        maximum.y = std::max(maximum.y, point.y);
    }
    return {minimum.x, minimum.y, maximum.x - minimum.x, maximum.y - minimum.y};
}

inline NXRect clippedFocusRect(const UIView& view, const std::shared_ptr<UIView>& scope,
                               bool revealInScope = false) {
    auto rect = focusRect(view, scope);
    if (&view == scope.get()) return rect;
    for (auto parent = view.superview().lock(); parent; parent = parent->superview().lock()) {
        if ((parent->clipsToBounds() || parent == scope) && !(parent == scope && revealInScope))
            rect = rect.intersection(focusRect(*parent, scope));
        if (!hasFocusArea(rect) || parent == scope) break;
    }
    return rect;
}

} // namespace NXKit::Internal
