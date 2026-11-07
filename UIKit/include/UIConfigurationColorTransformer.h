#pragma once
#include <UIColor.h>
#include <functional>
#include <cmath>

namespace NXKit {
using UIConfigurationColorTransformer=std::function<UIColor(const UIColor&)>;
/** Transformations preserve dynamic colors and resolve them in the host trait
    collection. PreferredTint passes through on platforms without a global
    system accent preference. */
inline const UIConfigurationColorTransformer UIConfigurationColorTransformerGrayscale=[](const UIColor& color){
    return UIColor([color](auto traits){
        auto resolved=color.resolvedColorWithTraitCollection(traits);
        const auto luminance=(.2126f*resolved.r()+.7152f*resolved.g()+.0722f*resolved.b())/255.f;
        // The public UIKit transformer encodes its weighted components as
        // sRGB without first linearizing them (confirmed with a native probe).
        const auto encoded=luminance<=.0031308f?12.92f*luminance:1.055f*std::pow(luminance,1.f/2.4f)-.055f;
        const auto value=static_cast<unsigned char>(std::lround(encoded*255));
        return UIColor(value,value,value,resolved.a());
    });
};
inline const UIConfigurationColorTransformer UIConfigurationColorTransformerPreferredTint=[](const UIColor& color){return color;};
inline const UIConfigurationColorTransformer UIConfigurationColorTransformerMonochromeTint=[](const UIColor&){return UIColor::secondaryLabel;};
}
