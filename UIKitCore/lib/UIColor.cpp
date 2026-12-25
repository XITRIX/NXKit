#include "UIColor.h"
#include <limits>
#include <cmath>
#include <utility>

using namespace NXKit;

// Transparent
UIColor UIColor::clear = UIColor(0, 0, 0, 0);

// Fixed
UIColor UIColor::black = UIColor(0, 0, 0, "black");
UIColor UIColor::darkGray = UIColor(85, 85, 85, "darkGray");
UIColor UIColor::gray = UIColor(128, 128, 128, "gray");
UIColor UIColor::lightGray = UIColor(170, 170, 170, "lightGray");
UIColor UIColor::white = UIColor(255, 255, 255, "white");
UIColor UIColor::red = UIColor(255, 0, 0, "red");
UIColor UIColor::orange = UIColor(255, 128, 0, "orange");
UIColor UIColor::yellow = UIColor(255, 255, 0, "yellow");
UIColor UIColor::green = UIColor(0, 255, 0, "green");
UIColor UIColor::cyan = UIColor(0, 255, 255, "cyan");
UIColor UIColor::blue = UIColor(0, 0, 255, "blue");
UIColor UIColor::purple = UIColor(128, 0, 128, "purple");
UIColor UIColor::magenta = UIColor(255, 0, 255, "magenta");
UIColor UIColor::brown = UIColor(153, 102, 51, "brown");

// Adaptable
UIColor UIColor::systemRed = UIColorThemed(UIColor(255, 56, 60), UIColor(255, 66, 69), "systemRed");
UIColor UIColor::systemOrange = UIColorThemed(UIColor(255, 141, 40), UIColor(255, 146, 48), "systemOrange");
UIColor UIColor::systemYellow = UIColorThemed(UIColor(255, 204, 0), UIColor(255, 214, 0), "systemYellow");
UIColor UIColor::systemGreen = UIColorThemed(UIColor(52, 199, 89), UIColor(48, 209, 88), "systemGreen");
UIColor UIColor::systemMint = UIColorThemed(UIColor(0, 200, 179), UIColor(0, 218, 195), "systemMint");
UIColor UIColor::systemTeal = UIColorThemed(UIColor(0, 195, 208), UIColor(0, 210, 224), "systemTeal");
UIColor UIColor::systemCyan = UIColorThemed(UIColor(0, 192, 232), UIColor(60, 211, 254), "systemCyan");
UIColor UIColor::systemBlue = UIColorThemed(UIColor(0, 136, 255), UIColor(0, 145, 255), "systemBlue");
UIColor UIColor::systemIndigo = UIColorThemed(UIColor(97, 85, 245), UIColor(109, 124, 255), "systemIndigo");
UIColor UIColor::systemPurple = UIColorThemed(UIColor(203, 48, 224), UIColor(219, 52, 242), "systemPurple");
UIColor UIColor::systemPink = UIColorThemed(UIColor(255, 45, 85), UIColor(255, 55, 95), "systemPink");
UIColor UIColor::systemBrown = UIColorThemed(UIColor(162, 132, 94), UIColor(172, 142, 104), "systemBrown");

// Adoptable gray
UIColor UIColor::systemGray = UIColor(142, 142, 147, "systemGray");
UIColor UIColor::systemGray2 = UIColorThemed(UIColor(174, 174, 178), UIColor(99, 99, 102), "systemGray2");
UIColor UIColor::systemGray3 = UIColorThemed(UIColor(199, 199, 204), UIColor(72, 72, 74), "systemGray3");
UIColor UIColor::systemGray4 = UIColorThemed(UIColor(209, 209, 214), UIColor(58, 58, 60), "systemGray4");
UIColor UIColor::systemGray5 = UIColorThemed(UIColor(229, 229, 234), UIColor(44, 44, 46), "systemGray5");
UIColor UIColor::systemGray6 = UIColorThemed(UIColor(242, 242, 247), UIColor(28, 28, 30), "systemGray6");

// Label
UIColor UIColor::label = UIColorThemed(UIColor(0, 0, 0), UIColor(255, 255, 255), "label");
UIColor UIColor::secondaryLabel = UIColorThemed(UIColor(0x993c3c43), UIColor(0x99ebebf5), "secondaryLabel");
UIColor UIColor::tertiaryLabel = UIColorThemed(UIColor(0x4c3c3c43), UIColor(0x4cebebf5), "tertiaryLabel");
UIColor UIColor::quaternaryLabel = UIColorThemed(UIColor(0x2d3c3c43), UIColor(0x28ebebf5), "quaternaryLabel");

// Text
UIColor UIColor::placeholderText = UIColorThemed(UIColor(0x3c3c434c), UIColor(0xebebf54c), "placeholderText");

// Fill
UIColor UIColor::systemFill = UIColorThemed(UIColor(0x33787880), UIColor(0x5c787880), "systemFill");
UIColor UIColor::secondarySystemFill = UIColorThemed(UIColor(0x29787880), UIColor(0x52787880), "secondarySystemFill");
UIColor UIColor::tertiarySystemFill = UIColorThemed(UIColor(0x1f787880), UIColor(0x3d787880), "tertiarySystemFill");
UIColor UIColor::quaternarySystemFill = UIColorThemed(UIColor(0x14747480), UIColor(0x2e767680), "quaternarySystemFill");

UIColor UIColor::_controlForegroundColor = UIColor([](auto traits) {
    if (traits->userInterfaceStyle() != UIUserInterfaceStyle::dark)
        return UIColor(255, 255, 255);
    // UIKit's 30% and 38% opacity, rounded to the nearest 8-bit alpha.
    return UIColor(235, 235, 245, traits->accessibilityContrast() == UIAccessibilityContrast::high ? 97 : 77);
}, "_controlForegroundColor");

namespace {
UIColor backgroundColor(int depth, bool grouped, const char* name) {
    return UIColor([depth, grouped](const auto& traits) {
        const auto high = traits->accessibilityContrast() == UIAccessibilityContrast::high;
        if (traits->userInterfaceStyle() != UIUserInterfaceStyle::dark) {
            const bool gray = grouped ? depth != 1 : depth == 1;
            return gray ? (high ? UIColor(235, 235, 240) : UIColor(242, 242, 247)) : UIColor::white;
        }
        // UIKit shares each dark ramp between plain and grouped backgrounds.
        const int index = depth + (traits->userInterfaceLevel() == UIUserInterfaceLevel::elevated);
        static constexpr unsigned char normal[][3] = {{0, 0, 0}, {28, 28, 30}, {44, 44, 46}, {58, 58, 60}};
        static constexpr unsigned char increased[][3] = {{0, 0, 0}, {36, 36, 38}, {54, 54, 56}, {68, 68, 70}};
        const auto& rgb = high ? increased[index] : normal[index];
        return UIColor(rgb[0], rgb[1], rgb[2]);
    }, name);
}
}

UIColor UIColor::systemBackground = backgroundColor(0, false, "systemBackground");
UIColor UIColor::secondarySystemBackground = backgroundColor(1, false, "secondarySystemBackground");
UIColor UIColor::tertiarySystemBackground = backgroundColor(2, false, "tertiarySystemBackground");
UIColor UIColor::systemGroupedBackground = backgroundColor(0, true, "systemGroupedBackground");
UIColor UIColor::secondarySystemGroupedBackground = backgroundColor(1, true, "secondarySystemGroupedBackground");
UIColor UIColor::tertiarySystemGroupedBackground = backgroundColor(2, true, "tertiarySystemGroupedBackground");

// Separator
UIColor UIColor::separator = UIColorThemed(UIColor(0x4a3c3c43), UIColor(0x99545458), "separator");
UIColor UIColor::opaqueSeparator = UIColorThemed(UIColor(198, 198, 200), UIColor(56, 56, 58), "opaqueSeparator");

// Tint
UIColor UIColor::_currentTint = UIColor::systemBlue;
UIColor UIColor::tint = UIColor([](auto) {
    return UIColor::_currentTint;
}, "tint");

UIColor::UIColor(unsigned char r, unsigned char g, unsigned char b, unsigned char a, std::string id): _id(std::move(id)) {
    color = (a & 0xff) << 24 | (r & 0xff) << 16 | (g & 0xff) << 8 | (b & 0xff);
}
UIColor::UIColor(unsigned char r, unsigned char g, unsigned char b, std::string id): UIColor(r, g, b, 255, std::move(id)) {}
UIColor::UIColor(): UIColor(0, 0, 0) {}

UIColor::UIColor(int rawValue, std::string id): color(rawValue), _id(std::move(id)) {}

UIColor::UIColor(UIColor const &color) = default;

UIColor::UIColor(const std::function<UIColor(std::shared_ptr<UITraitCollection>)>& dynamicProvider, std::string id): _id(std::move(id)) {
    this->dynamicProvider = dynamicProvider;
}

uint32_t UIColor::raw() const {
    return resolvedRaw(UITraitCollection::current());
}

uint32_t UIColor::resolvedRaw(
    const std::shared_ptr<UITraitCollection>& traits
) const {
    if (dynamicProvider == std::nullopt) {
        return color;
    }

    const auto resolvedTraits = traits ? traits : UITraitCollection::current();
    return dynamicProvider.value()(resolvedTraits).resolvedRaw(resolvedTraits);
}

unsigned char UIColor::r() const {
    return static_cast<unsigned char>((raw() >> 16) & 0xff);
}

unsigned char UIColor::g() const {
    return static_cast<unsigned char>((raw() >> 8) & 0xff);
}

unsigned char UIColor::b() const {
    return static_cast<unsigned char>(raw() & 0xff);
}

unsigned char UIColor::a() const {
    return static_cast<unsigned char>((raw() >> 24) & 0xff);
}

bool UIColor::operator==(const UIColor& rhs) const {
    if (!_id.empty() || !rhs._id.empty())
        return _id == rhs._id;

    return this->raw() == rhs.raw() && _linearExposure == rhs._linearExposure && _baseRGB == rhs._baseRGB;
}

bool UIColor::operator!=(const UIColor& rhs) const {
    return !(*this == rhs);
}

UIColor UIColor::colorWithLinearExposure(UIColor base, NXFloat multiplier) {
    base = base.standardDynamicRangeColor();
    if (!(multiplier > 1) || !std::isfinite(multiplier)) return base;
    auto expose = [multiplier](unsigned char channel) {
        const float c = channel / 255.f;
        const float linear = c <= .04045f ? c / 12.92f : std::pow((c + .055f) / 1.055f, 2.4f);
        const float value = std::min(1.f, multiplier * linear);
        const float encoded = value <= .0031308f ? value * 12.92f : 1.055f * std::pow(value, 1.f / 2.4f) - .055f;
        return static_cast<unsigned char>(std::lround(255 * encoded));
    };
    UIColor result(expose(base.r()), expose(base.g()), expose(base.b()), base.a());
    result._baseRGB = base.raw() & 0xffffff;
    result._linearExposure = multiplier;
    return result;
}

UIColor UIColor::standardDynamicRangeColor() const {
    return _linearExposure > 1 ? UIColor(int(_baseRGB | (color & 0xff000000))) : *this;
}

UIColor UIColor::withAlphaComponent(NXFloat alpha) {
    if (_linearExposure > 1)
        return colorWithLinearExposure(standardDynamicRangeColor().withAlphaComponent(alpha), _linearExposure);
    UIColor copy(*this);
    auto mixMaxAlpha = std::max(0.0f, std::min(alpha, 1.0f));

    return UIColor([copy, mixMaxAlpha](auto) {
        return UIColor(copy.r(), copy.g(), copy.b(), (unsigned char) (255 * mixMaxAlpha));
    });
}

UIColor UIColor::interpolationTo(const UIColor& endResult, NXFloat progress) const {
    auto startR = r();
    auto startG = g();
    auto startB = b();
    auto startA = a();

    auto endR = endResult.r();
    auto endG = endResult.g();
    auto endB = endResult.b();
    auto endA = endResult.a();

    auto currentProgress = progress * 255;
    auto maxProgress = UINT8_MAX;

    auto resultR = startR + (endR - startR) * currentProgress / maxProgress;
    auto resultG = startG + (endG - startG) * currentProgress / maxProgress;
    auto resultB = startB + (endB - startB) * currentProgress / maxProgress;
    auto resultA = startA + (endA - startA) * currentProgress / maxProgress;

#define res(x) fmaxf(0, fminf(255, abs(x)))

    return UIColor(
        res(resultR),
        res(resultG),
        res(resultB),
        res(resultA)
    );
}
