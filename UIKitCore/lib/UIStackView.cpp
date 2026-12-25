#include <UIStackView.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace NXKit {
void UIStackView::addArrangedSubview(const std::shared_ptr<UIView>& view) {
    insertArrangedSubview(view, _arranged.size());
}

void UIStackView::insertArrangedSubview(const std::shared_ptr<UIView>& view, size_t index) {
    if (!view || index > _arranged.size() || isDescendantOf(view))
        throw std::invalid_argument("Invalid arranged subview or index");
    auto child = view;
    if (child->superview().lock().get() != this) addSubview(child);
    std::erase(_arranged, child);
    _arranged.insert(_arranged.begin() + std::min(index, _arranged.size()), child);
    setNeedsLayout();
}

void UIStackView::removeArrangedSubview(const std::shared_ptr<UIView>& view) {
    auto child = view;
    if (std::erase(_arranged, child)) setNeedsLayout();
}

void UIStackView::willRemoveSubview(const std::shared_ptr<UIView>& view) {
    removeArrangedSubview(view);
    UIView::willRemoveSubview(view);
}

void UIStackView::setAxis(UILayoutConstraintAxis axis) {
    if (_axis == axis) return;
    _axis = axis;
    setNeedsLayout();
}

void UIStackView::setDistribution(UIStackViewDistribution distribution) {
    if (_distribution == distribution) return;
    _distribution = distribution;
    setNeedsLayout();
}

void UIStackView::setSpacing(NXFloat spacing) {
    if (!std::isfinite(spacing)) throw std::invalid_argument("Stack spacing must be finite");
    if (_spacing == spacing) return;
    _spacing = spacing;
    setNeedsLayout();
}

NXSize UIStackView::sizeThatFits(NXSize size) {
    return arrange(size, false);
}

void UIStackView::layoutSubviews() {
    UIView::layoutSubviews();
    arrange(bounds().size, true);
}

NXSize UIStackView::arrange(NXSize size, bool layout) {
    const auto count = std::count_if(_arranged.begin(), _arranged.end(),
                                    [](const auto& v) { return !v->isHidden(); });
    if (!count) return {};
    const bool horizontal = _axis == UILayoutConstraintAxis::horizontal;
    const bool equal = _distribution == UIStackViewDistribution::fillEqually;
    const NXFloat gaps = (count - 1) * _spacing;
    const NXFloat available = std::max(0.f, (horizontal ? size.width : size.height) - gaps);
    const NXFloat cross = horizontal ? size.height : size.width;
    const auto dimensions = [horizontal](NXFloat along, NXFloat across) {
        return horizontal ? NXSize{along, across} : NXSize{across, along};
    };
    NXFloat used = 0, breadth = 0;
    int index = 0;
    for (const auto& view : _arranged) {
        if (view->isHidden()) continue;
        const NXFloat remaining = std::max(0.f, available - used);
        NXFloat length = equal ? available / count : remaining;
        // With no constraint priorities, the last fill item takes any surplus.
        if (!layout || (!equal && index + 1 < count)) {
            const auto fit = view->sizeThatFits(dimensions(length, cross));
            if (!equal) length = std::max(0.f, horizontal ? fit.width : fit.height);
            breadth = std::max(breadth, horizontal ? fit.height : fit.width);
        }
        if (layout) {
            length = std::min(length, remaining);
            auto origin = bounds().origin;
            (horizontal ? origin.x : origin.y) += used + index * _spacing;
            view->setFrame({origin, dimensions(length, cross)});
        }
        used += length;
        ++index;
    }
    return dimensions(std::max(0.f, used + gaps), breadth);
}
} // namespace NXKit
