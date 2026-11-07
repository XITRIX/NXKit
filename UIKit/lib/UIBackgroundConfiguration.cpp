#include <UIBackgroundConfiguration.h>
#include <cmath>
#include <stdexcept>

using namespace NXKit;
namespace {
void finite(NXFloat value,const char* name,bool nonnegative=false) {
    if(!std::isfinite(value)||(nonnegative&&value<0)) throw std::invalid_argument(name);
}
}
UIBackgroundConfiguration::UIBackgroundConfiguration():_shadow(std::make_shared<UIShadowProperties>()){}
UIBackgroundConfiguration UIBackgroundConfiguration::clearConfiguration(){return {};}
UIBackgroundConfiguration::UIBackgroundConfiguration(const UIBackgroundConfiguration& value)
    :_customView(value._customView),_cornerRadius(value._cornerRadius),_strokeWidth(value._strokeWidth),
     _strokeOutset(value._strokeOutset),_backgroundInsets(value._backgroundInsets),_marginEdges(value._marginEdges),
     _backgroundColor(value._backgroundColor),_strokeColor(value._strokeColor),
     _customBackgroundColor(value._customBackgroundColor),_customStrokeColor(value._customStrokeColor),
     _backgroundTransformer(value._backgroundTransformer),_strokeTransformer(value._strokeTransformer),
     _effect(value._effect),_image(value._image),_imageContentMode(value._imageContentMode),_shadow(value._shadow->copy()){
    _customCornerRadius=value._customCornerRadius;
}
UIBackgroundConfiguration& UIBackgroundConfiguration::operator=(const UIBackgroundConfiguration& value){
    if(this!=&value){UIBackgroundConfiguration copy(value);*this=std::move(copy);}return *this;
}
void UIBackgroundConfiguration::setCornerRadius(NXFloat value){finite(value,"Background corner radius",true);_cornerRadius=value;_customCornerRadius=true;}
void UIBackgroundConfiguration::setBackgroundInsets(NSDirectionalEdgeInsets value){
    for(auto edge:{value.top,value.leading,value.bottom,value.trailing})finite(edge,"Background insets");_backgroundInsets=value;
}
void UIBackgroundConfiguration::setEdgesAddingLayoutMarginsToBackgroundInsets(NSDirectionalRectEdge value){
    if((unsigned(value)&~unsigned(NSDirectionalRectEdge::all))!=0)throw std::invalid_argument("Background margin edges");_marginEdges=value;
}
UIColor UIBackgroundConfiguration::resolvedBackgroundColorForTintColor(const UIColor& tintColor) const{
    auto color=_backgroundColor.value_or(tintColor);return _backgroundTransformer?_backgroundTransformer(color):color;
}
UIColor UIBackgroundConfiguration::resolvedStrokeColorForTintColor(const UIColor& tintColor) const{
    auto color=_strokeColor.value_or(tintColor);return _strokeTransformer?_strokeTransformer(color):color;
}
void UIBackgroundConfiguration::setImageContentMode(UIViewContentMode value){
    if(int(value)<0||int(value)>12)throw std::invalid_argument("Background image content mode");_imageContentMode=value;
}
void UIBackgroundConfiguration::setStrokeWidth(NXFloat value){finite(value,"Background stroke width",true);_strokeWidth=value;}
void UIBackgroundConfiguration::setStrokeOutset(NXFloat value){finite(value,"Background stroke outset");_strokeOutset=value;}
