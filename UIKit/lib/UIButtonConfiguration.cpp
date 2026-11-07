#include <UIButtonConfiguration.h>
#include <UIButton.h>
#include <cmath>
#include <stdexcept>

using namespace NXKit;
namespace {
template<class T>void enumRange(T value,int low,int high,const char* name){if(int(value)<low||int(value)>high)throw std::invalid_argument(name);}
void finite(NXFloat value,const char* name){if(!std::isfinite(value))throw std::invalid_argument(name);}
}
UIButtonConfiguration::UIButtonConfiguration(FactoryStyle style):_style(style){
    _background.setStrokeWidth(1);
    _background.setDefaultCornerRadius(isGlass()?5.95f:17);
    if(isGlass())_cornerStyle=UIButtonConfigurationCornerStyle::capsule;
    _automaticallyUpdateForSelection=!(isGlass()||style==FactoryStyle::filled||style==FactoryStyle::borderedProminent);
}
#define NXKIT_FACTORY(name) UIButtonConfiguration UIButtonConfiguration::name##ButtonConfiguration(){return UIButtonConfiguration(FactoryStyle::name);}
NXKIT_FACTORY(plain) NXKIT_FACTORY(tinted) NXKIT_FACTORY(gray) NXKIT_FACTORY(filled)
NXKIT_FACTORY(borderless) NXKIT_FACTORY(bordered) NXKIT_FACTORY(borderedTinted) NXKIT_FACTORY(borderedProminent)
NXKIT_FACTORY(glass) NXKIT_FACTORY(prominentGlass) NXKIT_FACTORY(clearGlass) NXKIT_FACTORY(prominentClearGlass)
#undef NXKIT_FACTORY
UIButtonConfiguration UIButtonConfiguration::updatedConfigurationForButton(const UIButton& button) const{return button.resolvedConfiguration(*this);}
bool UIButtonConfiguration::isGlass() const{return _style>=FactoryStyle::glass&&_style<=FactoryStyle::prominentClearGlass;}
void UIButtonConfiguration::setCornerStyle(UIButtonConfigurationCornerStyle value){enumRange(value,-1,4,"Button corner style");_cornerStyle=value;}
void UIButtonConfiguration::setButtonSize(UIButtonConfigurationSize value){
    enumRange(value,0,3,"Button size");_buttonSize=value;
    if(!_background.hasCustomCornerRadius()) {
        NXFloat radius;
        if(value==UIButtonConfigurationSize::small||value==UIButtonConfigurationSize::mini)radius=14;
        else if(value==UIButtonConfigurationSize::large)radius=isGlass()?8.75f:25;
        else radius=isGlass()?5.95f:17;
        _background.setDefaultCornerRadius(radius);
    }
}
void UIButtonConfiguration::setMacIdiomStyle(UIButtonConfigurationMacIdiomStyle value){enumRange(value,0,3,"Button Mac idiom style");_macIdiomStyle=value;}
void UIButtonConfiguration::setTitleLineBreakMode(NSLineBreakMode value){enumRange(value,0,5,"Button title line break mode");_titleLineBreakMode=value;}
void UIButtonConfiguration::setSubtitleLineBreakMode(NSLineBreakMode value){enumRange(value,0,5,"Button subtitle line break mode");_subtitleLineBreakMode=value;}
void UIButtonConfiguration::setIndicator(UIButtonConfigurationIndicator value){enumRange(value,0,2,"Button indicator");_indicator=value;}
NSDirectionalEdgeInsets UIButtonConfiguration::contentInsets() const{
    if(_contentInsets)return *_contentInsets;
    switch(_buttonSize){case UIButtonConfigurationSize::small:case UIButtonConfigurationSize::mini:return {5,10,5,10};
        case UIButtonConfigurationSize::large:return {15,20,15,20};default:return {7,12,7,12};}
}
void UIButtonConfiguration::setContentInsets(NSDirectionalEdgeInsets value){for(auto edge:{value.top,value.leading,value.bottom,value.trailing})finite(edge,"Button content insets");_contentInsets=value;}
void UIButtonConfiguration::setImagePlacement(NSDirectionalRectEdge value){
    if(value!=NSDirectionalRectEdge::top&&value!=NSDirectionalRectEdge::leading&&value!=NSDirectionalRectEdge::bottom&&value!=NSDirectionalRectEdge::trailing)
        throw std::invalid_argument("Button image placement must be one directional edge");_imagePlacement=value;
}
void UIButtonConfiguration::setImagePadding(NXFloat value){finite(value,"Button image padding");_imagePadding=value;}
void UIButtonConfiguration::setTitlePadding(NXFloat value){finite(value,"Button title padding");_titlePadding=value;}
void UIButtonConfiguration::setTitleAlignment(UIButtonConfigurationTitleAlignment value){enumRange(value,0,3,"Button title alignment");_titleAlignment=value;}
NXFloat UIButtonConfiguration::titleFontSize() const{return _buttonSize==UIButtonConfigurationSize::small||_buttonSize==UIButtonConfigurationSize::mini?15:17;}
NXFloat UIButtonConfiguration::subtitleFontSize() const{return _buttonSize==UIButtonConfigurationSize::small||_buttonSize==UIButtonConfigurationSize::mini?12:13;}
NXFloat UIButtonConfiguration::titleFontWeight() const{return 400;}
