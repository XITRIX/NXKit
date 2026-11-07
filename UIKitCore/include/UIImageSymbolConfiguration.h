#pragma once
#include <Geometry.h>
#include <cmath>
#include <optional>
#include <stdexcept>

namespace NXKit {
enum class UIImageSymbolScale { defaultScale=-1, unspecified=0, small=1, medium=2, large=3 };
enum class UIImageSymbolWeight { unspecified=0, ultraLight=1, thin=2, light=3, regular=4,
    medium=5, semibold=6, bold=7, heavy=8, black=9 };
/** Metric symbol configuration. Palette, multicolor, variable-value and font
    descriptor configurations require symbol-layer/font infrastructure and are
    deliberately not exposed as working APIs. */
class UIImageSymbolConfiguration {
public:
    static UIImageSymbolConfiguration unspecifiedConfiguration() {return {};}
    static UIImageSymbolConfiguration configurationWithScale(UIImageSymbolScale value) {
        if(int(value)<-1||int(value)>3)throw std::invalid_argument("Symbol scale");
        auto result=unspecifiedConfiguration();result._scale=value;return result;
    }
    static UIImageSymbolConfiguration configurationWithPointSize(NXFloat value) {
        if(!std::isfinite(value)||value<=0)throw std::invalid_argument("Symbol point size");
        auto result=unspecifiedConfiguration();result._pointSize=value;return result;
    }
    static UIImageSymbolConfiguration configurationWithWeight(UIImageSymbolWeight value) {
        if(int(value)<0||int(value)>9)throw std::invalid_argument("Symbol weight");
        auto result=unspecifiedConfiguration();result._weight=value;return result;
    }
    static UIImageSymbolConfiguration configurationWithPointSize(NXFloat size,UIImageSymbolWeight weight) {
        return configurationWithPointSize(size).configurationByApplyingConfiguration(configurationWithWeight(weight));
    }
    static UIImageSymbolConfiguration configurationWithPointSize(NXFloat size,UIImageSymbolWeight weight,UIImageSymbolScale scale) {
        return configurationWithPointSize(size,weight).configurationByApplyingConfiguration(configurationWithScale(scale));
    }
    UIImageSymbolConfiguration configurationWithoutScale() const {auto result=*this;result._scale.reset();return result;}
    UIImageSymbolConfiguration configurationWithoutWeight() const {auto result=*this;result._weight.reset();return result;}
    UIImageSymbolConfiguration configurationWithoutPointSizeAndWeight() const {auto result=*this;result._pointSize.reset();result._weight.reset();return result;}
    UIImageSymbolConfiguration configurationByApplyingConfiguration(const UIImageSymbolConfiguration& other) const {
        auto result=*this;
        if(other._pointSize)result._pointSize=other._pointSize;
        if(other._weight)result._weight=other._weight;
        if(other._scale)result._scale=other._scale;
        return result;
    }
    bool isEqualToConfiguration(const UIImageSymbolConfiguration& other) const {return *this==other;}
    bool operator==(const UIImageSymbolConfiguration&) const =default;
    std::optional<NXFloat> pointSize() const {return _pointSize;}
    std::optional<UIImageSymbolWeight> weight() const {return _weight;}
    std::optional<UIImageSymbolScale> scale() const {return _scale;}
private:
    UIImageSymbolConfiguration()=default;
    std::optional<NXFloat> _pointSize;
    std::optional<UIImageSymbolWeight> _weight;
    std::optional<UIImageSymbolScale> _scale;
};
}
