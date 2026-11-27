#pragma once
#include <functional>

#include <CGImage.h>
#include <NXData.h>
#include <SkiaCtx.h>
#include <UIImageSymbolConfiguration.h>
#include <UIEdgeInsets.h>
#include <string>

namespace NXKit {
namespace Internal {class ImageMetadataAccess;}

class UIImage {
public:
    UIImage(const std::shared_ptr<CGImage>& cgImage, NXFloat scale);

    static std::shared_ptr<UIImage> fromPath(const std::string& path, NXFloat scale = SkiaCtx::main()->getScaleFactor());
    static std::shared_ptr<UIImage> fromRes(const std::string& path, NXFloat scale = SkiaCtx::main()->getScaleFactor());
    static std::shared_ptr<UIImage> fromData(const std::shared_ptr<NXData>& data, NXFloat scale = SkiaCtx::main()->getScaleFactor());

    /** Monochrome SF Symbol on Apple platforms, ready for template tinting.
     Point size and CSS-style weight configure the native symbol; scale controls
     raster density. Unknown names and platforms without SF Symbols return null. */
    // Portable extension: consumers supply a licensed symbol family on hosts
    // without Apple's system catalog. The native provider retains precedence.
    using PortableSystemSymbolProvider=std::function<std::shared_ptr<UIImage>(const std::string&,const UIImageSymbolConfiguration&,NXFloat)>;
    static void setPortableSystemSymbolProvider(PortableSystemSymbolProvider);
    static std::shared_ptr<UIImage> systemImageNamed(const std::string& name);
    static std::shared_ptr<UIImage> systemImageNamed(const std::string& name,
        NXFloat pointSize, NXFloat weight = 400, NXFloat scale = 1);
    static std::shared_ptr<UIImage> systemImageNamed(const std::string& name,
        const UIImageSymbolConfiguration& configuration, NXFloat displayScale=1);
    [[nodiscard]] std::shared_ptr<UIImage> imageByApplyingSymbolConfiguration(
        const UIImageSymbolConfiguration& configuration) const;
    /** Portable rendering extension: rerasterize a configured symbol at the
        host's display density without changing its logical dimensions. */
    [[nodiscard]] std::shared_ptr<UIImage> imageByApplyingSymbolConfiguration(
        const UIImageSymbolConfiguration& configuration,NXFloat displayScale) const;
    [[nodiscard]] bool isSymbolImage() const {return !_symbolName.empty();}
    [[nodiscard]] std::optional<UIImageSymbolConfiguration> symbolConfiguration() const {return _symbolConfiguration;}

    [[nodiscard]] std::shared_ptr<CGImage> cgImage() const { return _cgImage; }
    [[nodiscard]] NXSize size() const { return _size / _scale; }
    [[nodiscard]] NXFloat scale() const { return _scale; }
    /** Logical image alignment metadata, in points. Positive insets exclude
        padding; negative values extend the alignment rectangle. */
    [[nodiscard]] UIEdgeInsets alignmentRectInsets() const {return _alignmentRectInsets;}
    [[nodiscard]] std::shared_ptr<UIImage> imageWithAlignmentRectInsets(UIEdgeInsets insets) const;
    /** Points above the image's bottom edge. Like UIKit, an absent baseline
        reads as zero; hasBaseline distinguishes it from a defined zero. */
    [[nodiscard]] NXFloat baselineOffsetFromBottom() const {return _baselineOffset.value_or(0);}
    [[nodiscard]] bool hasBaseline() const {return _baselineOffset.has_value();}
    [[nodiscard]] std::shared_ptr<UIImage> imageWithBaselineOffsetFromBottom(NXFloat offset) const;
    [[nodiscard]] std::shared_ptr<UIImage> imageWithoutBaseline() const;

    void setRenderModeAsTemplate(bool isTemplate) { _isTemplate = isTemplate; }

private:
    friend class UIImageView;
    friend class Internal::ImageMetadataAccess;
    std::shared_ptr<UIImage> applyingSymbolConfiguration(const UIImageSymbolConfiguration&,NXFloat,bool preserveLayout) const;

    bool _isTemplate = false;
    std::shared_ptr<CGImage> _cgImage;
    NXSize _size;
    NXFloat _scale;
    std::string _symbolName;
    std::optional<UIImageSymbolConfiguration> _symbolConfiguration;
    UIEdgeInsets _alignmentRectInsets;
    std::optional<NXFloat> _baselineOffset;
};
}
