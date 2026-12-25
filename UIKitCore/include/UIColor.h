#pragma once

#include <UITraitCollection.h>
#include <Geometry.h>
#include <cstdint>
#include <functional>
#include <optional>

namespace NXKit {
namespace Internal { class PresentationViewAccess; }


#define UIColorThemed(lightColor, darkColor, id)                               \
UIColor([](auto collection) {\
if (collection->userInterfaceStyle() == UIUserInterfaceStyle::dark) \
    return darkColor;                                               \
else                                                                \
    return lightColor;\
}, id)

class UIColor {
public:
    UIColor();
    UIColor(UIColor const &color);
    explicit UIColor(const std::function<UIColor(std::shared_ptr<UITraitCollection>)>& dynamicProvider, std::string id = "");
    explicit UIColor(int rawValue, std::string id = "");
    UIColor(unsigned char red, unsigned char green, unsigned char blue, std::string id = "");
    UIColor(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha, std::string id = "");

    [[nodiscard]] unsigned char r() const;
    [[nodiscard]] unsigned char g() const;
    [[nodiscard]] unsigned char b() const;
    [[nodiscard]] unsigned char a() const;
    
    bool operator==(const UIColor& rhs) const;
    bool operator!=(const UIColor& rhs) const;

    // Eight-bit renderers display the clipped sRGB projection. Keep the
    // unexposed components for editing and for consumers that support HDR.
    static UIColor colorWithLinearExposure(UIColor base, NXFloat linearExposure);
    [[nodiscard]] NXFloat linearExposure() const { return _linearExposure; }
    [[nodiscard]] UIColor standardDynamicRangeColor() const;

    UIColor withAlphaComponent(NXFloat alpha);

    [[nodiscard]] UIColor interpolationTo(const UIColor& endResult, NXFloat progress) const;
    [[nodiscard]] uint32_t raw() const;
    [[nodiscard]] UIColor resolvedColorWithTraitCollection(
        const std::shared_ptr<UITraitCollection>& traits
    ) const {
        if (_linearExposure > 1) return *this;
        return UIColor(static_cast<int>(resolvedRaw(traits)));
    }

    // Transparent
    static UIColor clear;

    // Fixed
    static UIColor black;
    static UIColor darkGray;
    static UIColor gray;
    static UIColor lightGray;
    static UIColor white;
    static UIColor red;
    static UIColor orange;
    static UIColor yellow;
    static UIColor green;
    static UIColor cyan;
    static UIColor blue;
    static UIColor purple;
    static UIColor magenta;
    static UIColor brown;

    // Label
    static UIColor label;
    static UIColor secondaryLabel;
    static UIColor tertiaryLabel;
    static UIColor quaternaryLabel;

    // Text
    static UIColor placeholderText;

    // Fill
    static UIColor systemFill;
    static UIColor secondarySystemFill;
    static UIColor tertiarySystemFill;
    static UIColor quaternarySystemFill;

    // NXKit exposes this UIKit-private semantic color for custom controls.
    static UIColor _controlForegroundColor;

    // Separator
    static UIColor separator;
    static UIColor opaqueSeparator;
    
    // Standard content background
    static UIColor systemBackground;
    static UIColor secondarySystemBackground;
    static UIColor tertiarySystemBackground;

    // Grouped content background
    static UIColor systemGroupedBackground;
    static UIColor secondarySystemGroupedBackground;
    static UIColor tertiarySystemGroupedBackground;

    // Tint
    static UIColor tint;

    // Adaptable
    static UIColor systemRed;
    static UIColor systemOrange;
    static UIColor systemYellow;
    static UIColor systemGreen;
    static UIColor systemMint;
    static UIColor systemTeal;
    static UIColor systemCyan;
    static UIColor systemBlue;
    static UIColor systemIndigo;
    static UIColor systemPurple;
    static UIColor systemPink;
    static UIColor systemBrown;

    // Adoptable gray
    static UIColor systemGray;
    static UIColor systemGray2;
    static UIColor systemGray3;
    static UIColor systemGray4;
    static UIColor systemGray5;
    static UIColor systemGray6;

private:
    friend class UIView;
    friend class Internal::PresentationViewAccess;
    [[nodiscard]] uint32_t resolvedRaw(
        const std::shared_ptr<UITraitCollection>& traits
    ) const;

    static UIColor _currentTint;
    std::string _id;
    std::optional<std::function<UIColor(std::shared_ptr<UITraitCollection>)>> dynamicProvider;
    NXFloat _linearExposure = 1;
    uint32_t _baseRGB = 0;
    uint32_t color = 0xFF600060;
};

}
