#pragma once

#include <memory>
#include <Geometry.h>
#include <UIUserInterfaceSizeClass.h>

namespace NXKit {

enum class UIUserInterfaceStyle {
    unspecified,
    light,
    dark
};

enum class UIUserInterfaceLevel {base=0,elevated=1};
enum class UIUserInterfaceIdiom { unspecified = -1, phone, pad, tv, carPlay, mac, vision };

enum class UIAccessibilityContrast {
    unspecified = -1,
    normal,
    high
};

class UITraitCollection {
public:
    std::shared_ptr<UITraitCollection> copy();

    /** Portable extension: Liquid Glass preference, from clear (0) to tinted
     (1). Platforms without a system preference use the regular midpoint (0.5).
     Collections inherit the application-resolved value. */
    static constexpr NXFloat defaultGlassTintAmount = 0.5f;
    NXFloat glassTintAmount() const { return _glassTintAmount; }
    static std::shared_ptr<UITraitCollection> traitCollectionWithGlassTintAmount(NXFloat amount);

    UIUserInterfaceLevel userInterfaceLevel()const{return _userInterfaceLevel;}
    static std::shared_ptr<UITraitCollection> traitCollectionWithUserInterfaceLevel(UIUserInterfaceLevel);
    static std::shared_ptr<UITraitCollection> traitCollectionWithUserInterfaceStyle(UIUserInterfaceStyle);
    std::shared_ptr<UITraitCollection> traitsByApplyingTraits(const std::shared_ptr<UITraitCollection>&)const;
    UIUserInterfaceStyle userInterfaceStyle() const { return _userInterfaceStyle; }
    UIUserInterfaceIdiom userInterfaceIdiom() const { return _userInterfaceIdiom; }
    UIAccessibilityContrast accessibilityContrast() const { return _accessibilityContrast; }
    static std::shared_ptr<UITraitCollection> traitCollectionWithAccessibilityContrast(UIAccessibilityContrast);
    NXFloat displayScale() const { return _displayScale; }
    UIUserInterfaceSizeClass horizontalSizeClass() const { return _horizontalSizeClass; }
    UIUserInterfaceSizeClass verticalSizeClass() const { return _verticalSizeClass; }

    static std::shared_ptr<UITraitCollection> current() { return _current; }
    static void setCurrent(std::shared_ptr<UITraitCollection> current) { _current = current; }

private:
    friend bool applicationRunLoop();
    friend class UIWindow;
    friend class GlassMaterialTestHarness;
    friend class GlassAppearanceTestHarness;
    friend class GlassContainerTestHarness;
    friend class BackdropEffectView;

    static std::shared_ptr<UITraitCollection> _current;

    UIUserInterfaceLevel _userInterfaceLevel=UIUserInterfaceLevel::base;
    bool _overridesLevel=false,_overridesStyle=false,_overridesGlass=false;
    UIUserInterfaceStyle _userInterfaceStyle = UIUserInterfaceStyle::unspecified;
    UIUserInterfaceIdiom _userInterfaceIdiom = UIUserInterfaceIdiom::unspecified;
    UIAccessibilityContrast _accessibilityContrast = UIAccessibilityContrast::unspecified;
    NXFloat _glassTintAmount = defaultGlassTintAmount;
    NXFloat _displayScale = 1;
    UIUserInterfaceSizeClass _horizontalSizeClass = UIUserInterfaceSizeClass::unspecified;
    UIUserInterfaceSizeClass _verticalSizeClass = UIUserInterfaceSizeClass::unspecified;
};

}
