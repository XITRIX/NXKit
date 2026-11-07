#pragma once
#include <Geometry.h>
#include <cmath>
#include <stdexcept>
namespace NXKit {
/** Portable symbol replacement description. Cocoa's NSSymbolContentTransition
    and NSSymbolEffectOptions objects become typed values. Replacement fades
    old/new artwork; replace also scales it, while magicReplace keeps its size.
    Individual SF Symbol contour morphing is not available in the raster source. */
class UISymbolContentTransition {
public:
    enum class ContentTransition { replace,magicReplace };
    struct Options { NXFloat speed=1; };
    static UISymbolContentTransition transitionWithContentTransition(ContentTransition value) {return {value,{1}};}
    static UISymbolContentTransition transitionWithContentTransition(ContentTransition value,Options options) {
        if(!std::isfinite(options.speed)||options.speed<=0)throw std::invalid_argument("Symbol transition speed must be positive");
        return {value,options};
    }
    ContentTransition contentTransition() const{return _transition;}
    Options options() const{return _options;}
private:
    UISymbolContentTransition(ContentTransition value,Options options):_transition(value),_options(options){}
    ContentTransition _transition;
    Options _options;
};
}
