#pragma once
#include <UIView.h>
#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <stdexcept>

namespace NXKit {
enum class UIAxis { neither=0, horizontal=1, vertical=2, both=3 };
constexpr UIAxis operator|(UIAxis a,UIAxis b){return UIAxis(unsigned(a)|unsigned(b));}
constexpr UIAxis operator&(UIAxis a,UIAxis b){return UIAxis(unsigned(a)&unsigned(b));}
constexpr UIAxis& operator|=(UIAxis& a,UIAxis b){return a=a|b;}

/** Live view preview used by portable pointer effects. The view reference is
    weak so an installed style cannot retain its button through a callback.
    Context-menu/drop preview targets and path parameters are not implemented. */
class UITargetedPreview {
public:
    explicit UITargetedPreview(const std::shared_ptr<UIView>& view):_view(view){
        if(!view)throw std::invalid_argument("Pointer preview requires a view");
    }
    std::shared_ptr<UIView> view() const {return _view.lock();}
    NXSize size() const {const auto view=_view.lock();return view?view->bounds().size:NXSize{};}
private:
    std::weak_ptr<UIView> _view;
};

enum class UIPointerEffectTintMode { none=0, overlay=1, underlay=2 };
/** UIKit-shaped pointer content description. It is interpreted by the host
    button's hover rendering, without changing the preview view's layout or
    reparenting it. The kind accessor is a portable rendering extension. */
class UIPointerEffect {
public:
    enum class Kind { automatic,highlight,lift,hover };
    static UIPointerEffect effectWithPreview(const UITargetedPreview& preview){return {preview,Kind::automatic};}
    const UITargetedPreview& preview() const {return _preview;}
    Kind kind() const {return _kind;}
    UIPointerEffectTintMode preferredTintMode() const {return _tintMode;}
    bool prefersShadow() const {return _shadow;}
    bool prefersScaledContent() const {return _scaled;}
protected:
    UIPointerEffect(UITargetedPreview preview,Kind kind):_preview(std::move(preview)),_kind(kind){}
    UITargetedPreview _preview;
    Kind _kind;
    UIPointerEffectTintMode _tintMode=UIPointerEffectTintMode::overlay;
    bool _shadow=false,_scaled=true;
};
class UIPointerHighlightEffect:public UIPointerEffect {
public:
    static UIPointerHighlightEffect effectWithPreview(const UITargetedPreview& preview){return UIPointerHighlightEffect(preview);}
private:
    explicit UIPointerHighlightEffect(const UITargetedPreview& preview):UIPointerEffect(preview,Kind::highlight){}
};
class UIPointerLiftEffect:public UIPointerEffect {
public:
    static UIPointerLiftEffect effectWithPreview(const UITargetedPreview& preview){return UIPointerLiftEffect(preview);}
private:
    explicit UIPointerLiftEffect(const UITargetedPreview& preview):UIPointerEffect(preview,Kind::lift){}
};
class UIPointerHoverEffect:public UIPointerEffect {
public:
    static UIPointerHoverEffect effectWithPreview(const UITargetedPreview& preview){return UIPointerHoverEffect(preview);}
    void setPreferredTintMode(UIPointerEffectTintMode value){
        if(int(value)<0||int(value)>2)throw std::invalid_argument("Pointer tint mode");_tintMode=value;
    }
    void setPrefersShadow(bool value){_shadow=value;}
    void setPrefersScaledContent(bool value){_scaled=value;}
private:
    explicit UIPointerHoverEffect(const UITargetedPreview& preview):UIPointerEffect(preview,Kind::hover){}
};

class UIPointerShape {
public:
    enum class Kind { roundedRect,beam };
    static UIPointerShape shapeWithRoundedRect(NXRect rect){
        return shapeWithRoundedRect(rect,std::min<NXFloat>(8,std::max<NXFloat>(0,std::min(rect.width(),rect.height())*.5f)));
    }
    static UIPointerShape shapeWithRoundedRect(NXRect rect,NXFloat radius){
        if(!std::isfinite(rect.minX())||!std::isfinite(rect.minY())||!std::isfinite(rect.width())||!std::isfinite(rect.height())
            ||rect.width()<0||rect.height()<0||!std::isfinite(radius)||radius<0)
            throw std::invalid_argument("Pointer rounded rectangle must be finite and nonnegative");
        auto result=UIPointerShape(Kind::roundedRect);result._rect=rect;
        result._radius=std::min(radius,std::min(rect.width(),rect.height())*.5f);return result;
    }
    static UIPointerShape beamWithPreferredLength(NXFloat length,UIAxis axis){
        if(!std::isfinite(length)||length<0||(axis!=UIAxis::horizontal&&axis!=UIAxis::vertical))
            throw std::invalid_argument("Pointer beam requires a finite length and one axis");
        auto result=UIPointerShape(Kind::beam);result._length=length;result._axis=axis;return result;
    }
    Kind kind() const {return _kind;}
    NXRect rect() const {return _rect;}
    NXFloat cornerRadius() const {return _radius;}
    NXFloat preferredLength() const {return _length;}
    UIAxis axis() const {return _axis;}
private:
    explicit UIPointerShape(Kind kind):_kind(kind){}
    Kind _kind;
    NXRect _rect;
    NXFloat _radius=0,_length=0;
    UIAxis _axis=UIAxis::neither;
};

/** Value configuration for UIButton's pointer-style provider. Native pointer
    morphing is reconstructed with portable hover previews; custom bezier paths
    and pointer accessories are omitted until those systems are usable. */
class UIPointerStyle {
public:
    enum class Kind { effect,shape,hidden,system };
    static UIPointerStyle styleWithEffect(const UIPointerEffect& effect,std::optional<UIPointerShape> shape=std::nullopt){
        auto result=UIPointerStyle(Kind::effect);result._effect=effect;result._shape=std::move(shape);return result;
    }
    static UIPointerStyle styleWithShape(const UIPointerShape& shape,UIAxis constrainedAxes=UIAxis::neither){
        if((unsigned(constrainedAxes)&~unsigned(UIAxis::both))!=0)throw std::invalid_argument("Pointer constrained axes");
        auto result=UIPointerStyle(Kind::shape);result._shape=shape;result._axes=constrainedAxes;return result;
    }
    static UIPointerStyle hiddenPointerStyle(){return UIPointerStyle(Kind::hidden);}
    static UIPointerStyle systemPointerStyle(){return UIPointerStyle(Kind::system);}
    Kind kind() const {return _kind;}
    const std::optional<UIPointerEffect>& effect() const {return _effect;}
    const std::optional<UIPointerShape>& shape() const {return _shape;}
    UIAxis constrainedAxes() const {return _axes;}
private:
    explicit UIPointerStyle(Kind kind):_kind(kind){}
    Kind _kind;
    std::optional<UIPointerEffect> _effect;
    std::optional<UIPointerShape> _shape;
    UIAxis _axes=UIAxis::neither;
};
}
