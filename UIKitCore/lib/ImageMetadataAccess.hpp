#pragma once
#include <UIImage.h>

namespace NXKit::Internal {
/** Platform decoders supply logical metadata independently of pixel rounding.
    This private bridge does not expose a platform image or renderer type. */
class ImageMetadataAccess {
public:
    static void setNative(const std::shared_ptr<UIImage>& image,NXSize logicalSize,
                          UIEdgeInsets insets,std::optional<NXFloat> baseline) {
        if(!image)return;
        image->_size=logicalSize*image->_scale;
        image->_alignmentRectInsets=insets;
        image->_baselineOffset=baseline;
    }
};
}
