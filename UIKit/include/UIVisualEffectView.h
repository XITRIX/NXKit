#pragma once

#include <BackdropEffectView.h>
#include <optional>

namespace NXKit {

// Glass subset of UIVisualEffectView. Animate setEffect() in a UIView
// animation block, leaving the view and its ancestors at full opacity.
// Removing the effect does not remove or fade contentView's children.
class UIVisualEffectView : public BackdropEffectView {
public:
    using Effect = std::optional<UIGlassEffect>;
    static std::shared_ptr<UIView> init() { return new_shared<UIVisualEffectView>(); }
    static std::shared_ptr<UIVisualEffectView> initWithEffect(Effect effect) {
        return new_shared<UIVisualEffectView>(std::move(effect));
    }
    explicit UIVisualEffectView(Effect effect = std::nullopt);
    [[nodiscard]] std::shared_ptr<UIView> contentView() const { return _content; }
    [[nodiscard]] Effect effect() const { return _installed ? glassEffect() : std::nullopt; }
    void setEffect(Effect effect);
    void layoutSubviews() override;
private:
    std::shared_ptr<UIView> _content;
    bool _installed = false;
};

} // namespace NXKit
