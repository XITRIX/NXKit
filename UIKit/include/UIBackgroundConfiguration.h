#pragma once
#include <NSDirectionalEdgeInsets.h>
#include <NSDirectionalRectEdge.h>
#include <UIConfigurationColorTransformer.h>
#include <UIGlassEffect.h>
#include <UIShadowProperties.h>
#include <UIViewContentMode.h>
#include <memory>
#include <optional>
#include <variant>

namespace NXKit {
class UIView;
class UIImage;
/** Modern button background value. List-environment factories and cell state
    resolution are outside this button-focused implementation. Effects use a
    typed portable variant instead of Objective-C's UIVisualEffect base class. */
class UIBackgroundConfiguration {
public:
    using VisualEffect=std::variant<std::monostate,UIGlassEffect,BackdropEffect>;
    static UIBackgroundConfiguration clearConfiguration();
    UIBackgroundConfiguration(const UIBackgroundConfiguration&);
    UIBackgroundConfiguration& operator=(const UIBackgroundConfiguration&);
    UIBackgroundConfiguration(UIBackgroundConfiguration&&) noexcept=default;
    UIBackgroundConfiguration& operator=(UIBackgroundConfiguration&&) noexcept=default;
    std::shared_ptr<UIView> customView() const {return _customView;}
    void setCustomView(std::shared_ptr<UIView> value) {_customView=std::move(value);}
    NXFloat cornerRadius() const {return _cornerRadius;}
    bool hasCustomCornerRadius() const {return _customCornerRadius;}
    void setCornerRadius(NXFloat value);
    NSDirectionalEdgeInsets backgroundInsets() const {return _backgroundInsets;}
    void setBackgroundInsets(NSDirectionalEdgeInsets value);
    NSDirectionalRectEdge edgesAddingLayoutMarginsToBackgroundInsets() const {return _marginEdges;}
    void setEdgesAddingLayoutMarginsToBackgroundInsets(NSDirectionalRectEdge value);
    std::optional<UIColor> backgroundColor() const {return _backgroundColor;}
    void setBackgroundColor(std::optional<UIColor> value) {_backgroundColor=std::move(value);_customBackgroundColor=true;}
    bool hasCustomBackgroundColor() const {return _customBackgroundColor;}
    const UIConfigurationColorTransformer& backgroundColorTransformer() const {return _backgroundTransformer;}
    void setBackgroundColorTransformer(UIConfigurationColorTransformer value) {_backgroundTransformer=std::move(value);}
    UIColor resolvedBackgroundColorForTintColor(const UIColor& tintColor) const;
    const VisualEffect& visualEffect() const {return _effect;}
    void setVisualEffect(VisualEffect value) {_effect=std::move(value);}
    void setVisualEffect(const UIGlassEffect& value) {_effect=value;}
    void setVisualEffect(const BackdropEffect& value) {_effect=value;}
    void setVisualEffect(std::nullptr_t) {_effect=std::monostate{};}
    std::shared_ptr<UIImage> image() const {return _image;}
    void setImage(std::shared_ptr<UIImage> value) {_image=std::move(value);}
    UIViewContentMode imageContentMode() const {return _imageContentMode;}
    void setImageContentMode(UIViewContentMode value);
    std::optional<UIColor> strokeColor() const {return _strokeColor;}
    void setStrokeColor(std::optional<UIColor> value) {_strokeColor=std::move(value);_customStrokeColor=true;}
    bool hasCustomStrokeColor() const {return _customStrokeColor;}
    const UIConfigurationColorTransformer& strokeColorTransformer() const {return _strokeTransformer;}
    void setStrokeColorTransformer(UIConfigurationColorTransformer value) {_strokeTransformer=std::move(value);}
    UIColor resolvedStrokeColorForTintColor(const UIColor& tintColor) const;
    NXFloat strokeWidth() const {return _strokeWidth;}
    void setStrokeWidth(NXFloat value);
    NXFloat strokeOutset() const {return _strokeOutset;}
    void setStrokeOutset(NXFloat value);
    std::shared_ptr<UIShadowProperties> shadowProperties() const {return _shadow;}
private:
    friend class UIButton;
    friend class UIButtonConfiguration;
    void setResolvedBackgroundColor(std::optional<UIColor> value) {_backgroundColor=std::move(value);}
    void setDefaultCornerRadius(NXFloat value) {_cornerRadius=value;_customCornerRadius=false;}
    UIBackgroundConfiguration();
    std::shared_ptr<UIView> _customView;
    NXFloat _cornerRadius=0,_strokeWidth=0,_strokeOutset=0;
    bool _customCornerRadius=false;
    NSDirectionalEdgeInsets _backgroundInsets;
    NSDirectionalRectEdge _marginEdges=NSDirectionalRectEdge::none;
    std::optional<UIColor> _backgroundColor=UIColor::clear,_strokeColor=UIColor::clear;
    bool _customBackgroundColor=false,_customStrokeColor=false;
    UIConfigurationColorTransformer _backgroundTransformer,_strokeTransformer;
    VisualEffect _effect;
    std::shared_ptr<UIImage> _image;
    UIViewContentMode _imageContentMode=UIViewContentMode::scaleToFill;
    std::shared_ptr<UIShadowProperties> _shadow;
};
}
