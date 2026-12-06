#pragma once
#include <CALayer.h>
#include <UIGlassContainerEffect.h>
#include "include/effects/SkRuntimeEffect.h"

namespace NXKit {
class CABackdropEffectLayer;
class CAGlassContainerLayer final : public CALayer {
public:
    explicit CAGlassContainerLayer(const UIGlassContainerEffect& effect);
    explicit CAGlassContainerLayer(CAGlassContainerLayer* layer);
    std::shared_ptr<CALayer> copy() override;
    void setEffect(const UIGlassContainerEffect& effect);
    void isolateMaterialPair(const std::shared_ptr<CALayer>& source, const std::shared_ptr<CALayer>& moving,
                             NXFloat spacingIncrease = 0, bool renderInOverlay = false);
    void clearIsolatedMaterialPair(const std::shared_ptr<CALayer>& moving);
    void drawIsolatedMaterialPair(SkCanvas* canvas);
    UIGlassContainerEffect effect() const { return _effect; }
    void draw(SkCanvas* canvas) override;
    static bool contains(const CABackdropEffectLayer* layer);
    static bool defersForeground(const CABackdropEffectLayer* layer);
protected:
    void renderSublayers(SkCanvas* canvas) override;
private:
    struct Item;
    void collect(const std::shared_ptr<CALayer>& layer, const SkMatrix& parent, float alpha,
                 std::vector<Item>& items, const CALayer* overlaySource);
    std::vector<Item> collectItems(const CALayer* overlaySource = nullptr);
    std::vector<Item> takeIsolatedPair(std::vector<Item>& items, bool allowsSourceOnly = false);
    void drawGroup(SkCanvas* canvas, std::vector<Item>& items, NXFloat spacing);
    std::weak_ptr<CALayer> _pairSource;
    std::weak_ptr<CALayer> _pairMoving;
    NXFloat _pairSpacingIncrease = 0;
    bool _pairRendersInOverlay = false;
    UIGlassContainerEffect _effect;
    std::vector<const CABackdropEffectLayer*> _renderedItems;
    const CABackdropEffectLayer* _overlayForeground = nullptr;
    sk_sp<SkRuntimeEffect> _runtime;
    size_t _runtimeCount = 0;
};
}
