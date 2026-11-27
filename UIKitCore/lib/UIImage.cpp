#include <UIImage.h>
#include <tools/SharedBase.hpp>
#include <cmath>
#include <algorithm>
#include <stdexcept>

#if defined(__APPLE__)
namespace NXKit::Internal {
std::shared_ptr<UIImage> appleSystemImage(const std::string&,NXFloat,NXFloat,NXFloat,int);
}
#endif

using namespace NXKit;
namespace {UIImage::PortableSystemSymbolProvider portableSymbolProvider;}
void UIImage::setPortableSystemSymbolProvider(PortableSystemSymbolProvider provider){portableSymbolProvider=std::move(provider);}

UIImage::UIImage(const std::shared_ptr<CGImage>& cgImage, NXFloat scale):
    _cgImage(cgImage), _scale(scale), _size(cgImage->size())
{ }

std::shared_ptr<UIImage> UIImage::fromPath(const std::string& path, NXFloat scale) {
    auto imageData = NXData::fromPath(path);
    if (!imageData) { return nullptr; }
    return fromData(imageData, scale);
}

std::shared_ptr<UIImage> UIImage::fromRes(const std::string& path, NXFloat scale) {
    auto imageData = NXData::fromRes(path);
    if (!imageData) { return nullptr; }
    return fromData(imageData, scale);
}

std::shared_ptr<UIImage> UIImage::fromData(const std::shared_ptr<NXData>& data, NXFloat scale) {
    auto image = new_shared<CGImage>(data);
    return new_shared<UIImage>(image, scale);
}

std::shared_ptr<UIImage> UIImage::systemImageNamed(const std::string& name) {
    return systemImageNamed(name,UIImageSymbolConfiguration::unspecifiedConfiguration(),SkiaCtx::main()?SkiaCtx::main()->getScaleFactor():1);
}

std::shared_ptr<UIImage> UIImage::systemImageNamed(const std::string& name,NXFloat pointSize,NXFloat weight,NXFloat scale) {
    if(!std::isfinite(pointSize)||pointSize<=0||!std::isfinite(weight)||!std::isfinite(scale)||scale<=0)
        throw std::invalid_argument("Symbol size, weight and scale must be finite; size and scale must be positive");
    if(name.empty()) return nullptr;
    auto configuration=UIImageSymbolConfiguration::configurationWithPointSize(pointSize,static_cast<UIImageSymbolWeight>(int(std::round(std::clamp((weight-100)/100,0.f,8.f)))+1));
    std::shared_ptr<UIImage> result;
#if defined(__APPLE__)
    result=Internal::appleSystemImage(name,pointSize,weight,scale,int(UIImageSymbolScale::medium));
#endif
    if(!result&&portableSymbolProvider)result=portableSymbolProvider(name,configuration,scale);
    if(result){result->_symbolName=name;result->_symbolConfiguration=configuration;}
    return result;
}

std::shared_ptr<UIImage> UIImage::systemImageNamed(const std::string& name,
    const UIImageSymbolConfiguration& configuration,NXFloat displayScale) {
    if(!std::isfinite(displayScale)||displayScale<=0)throw std::invalid_argument("Symbol display scale");
    if(name.empty())return nullptr;
    std::shared_ptr<UIImage> result;
#if defined(__APPLE__)
    const auto weight=configuration.weight().value_or(UIImageSymbolWeight::regular);
    const auto numericWeight=weight==UIImageSymbolWeight::unspecified?400:NXFloat(int(weight)*100);
    const auto scale=configuration.scale().value_or(UIImageSymbolScale::medium);
    result=Internal::appleSystemImage(name,configuration.pointSize().value_or(17),numericWeight,displayScale,int(scale)<=0?int(UIImageSymbolScale::medium):int(scale));
#endif
    if(!result&&portableSymbolProvider)result=portableSymbolProvider(name,configuration,displayScale);
    if(result){result->_symbolName=name;result->_symbolConfiguration=configuration;}
    return result;
}

std::shared_ptr<UIImage> UIImage::imageByApplyingSymbolConfiguration(const UIImageSymbolConfiguration& configuration) const {
    return applyingSymbolConfiguration(configuration,_scale,false);
}

std::shared_ptr<UIImage> UIImage::imageByApplyingSymbolConfiguration(const UIImageSymbolConfiguration& configuration,NXFloat displayScale) const {
    return applyingSymbolConfiguration(configuration,displayScale,true);
}

std::shared_ptr<UIImage> UIImage::applyingSymbolConfiguration(const UIImageSymbolConfiguration& configuration,NXFloat displayScale,bool preserveLayout) const {
    if(!std::isfinite(displayScale)||displayScale<=0)throw std::invalid_argument("Symbol display scale");
    if(!isSymbolImage())return nullptr;
    auto merged=_symbolConfiguration.value_or(UIImageSymbolConfiguration::unspecifiedConfiguration()).configurationByApplyingConfiguration(configuration);
    auto result=systemImageNamed(_symbolName,merged,displayScale);
    if(result){
        result->_isTemplate=_isTemplate;
        // Renderer pixel extents round differently at 1x/2x/3x. A density-only
        // change must retain the original image's logical layout dimensions.
        if(preserveLayout && _symbolConfiguration && merged==*_symbolConfiguration){
            result->_size=size()*displayScale;
            result->_alignmentRectInsets=_alignmentRectInsets;
            result->_baselineOffset=_baselineOffset;
        }
    }
    return result;
}

std::shared_ptr<UIImage> UIImage::imageWithAlignmentRectInsets(UIEdgeInsets insets) const {
    for(auto edge:{insets.top,insets.left,insets.bottom,insets.right})
        if(!std::isfinite(edge))throw std::invalid_argument("Image alignment insets must be finite");
    auto result=std::make_shared<UIImage>(*this);result->_alignmentRectInsets=insets;return result;
}

std::shared_ptr<UIImage> UIImage::imageWithBaselineOffsetFromBottom(NXFloat offset) const {
    if(!std::isfinite(offset))throw std::invalid_argument("Image baseline offset must be finite");
    auto result=std::make_shared<UIImage>(*this);result->_baselineOffset=offset;return result;
}

std::shared_ptr<UIImage> UIImage::imageWithoutBaseline() const {
    auto result=std::make_shared<UIImage>(*this);result->_baselineOffset.reset();return result;
}
