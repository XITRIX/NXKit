#pragma once
#include <UIView.h>

namespace NXKit {
enum class UILayoutConstraintAxis { horizontal, vertical };
enum class UIStackViewDistribution { fill, fillEqually };

// Frame-based stack with fill alignment. Arranged order is independent of z-order.
class UIStackView : public UIView {
public:
    using UIView::UIView;
    const std::vector<std::shared_ptr<UIView>>& arrangedSubviews() const { return _arranged; }
    void addArrangedSubview(const std::shared_ptr<UIView>& view);
    void insertArrangedSubview(const std::shared_ptr<UIView>& view, size_t index);
    void removeArrangedSubview(const std::shared_ptr<UIView>& view);
    void willRemoveSubview(const std::shared_ptr<UIView>& view) override;

    UILayoutConstraintAxis axis() const { return _axis; }
    void setAxis(UILayoutConstraintAxis axis);
    UIStackViewDistribution distribution() const { return _distribution; }
    void setDistribution(UIStackViewDistribution distribution);
    NXFloat spacing() const { return _spacing; }
    void setSpacing(NXFloat spacing);

    NXSize sizeThatFits(NXSize size) override;
    void layoutSubviews() override;

private:
    NXSize arrange(NXSize size, bool layout);
    std::vector<std::shared_ptr<UIView>> _arranged;
    UILayoutConstraintAxis _axis = UILayoutConstraintAxis::horizontal;
    UIStackViewDistribution _distribution = UIStackViewDistribution::fill;
    NXFloat _spacing = 0;
};
} // namespace NXKit
