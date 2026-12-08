#include <UITraitCollection.h>
#include <tools/Tools.hpp>
#include <cmath>
#include <stdexcept>

using namespace NXKit;

std::shared_ptr<UITraitCollection> UITraitCollection::_current = new_shared<UITraitCollection>();

std::shared_ptr<UITraitCollection> UITraitCollection::copy() {
    auto newCollection = new_shared<UITraitCollection>();
    newCollection->_userInterfaceLevel=_userInterfaceLevel;newCollection->_overridesLevel=_overridesLevel;newCollection->_overridesStyle=_overridesStyle;newCollection->_overridesGlass=_overridesGlass;
    newCollection->_userInterfaceStyle = _userInterfaceStyle;
    newCollection->_userInterfaceIdiom = _userInterfaceIdiom;
    newCollection->_accessibilityContrast = _accessibilityContrast;
    newCollection->_glassTintAmount = _glassTintAmount;
    newCollection->_displayScale = _displayScale;
    newCollection->_horizontalSizeClass = _horizontalSizeClass;
    newCollection->_verticalSizeClass = _verticalSizeClass;
    return newCollection;
}

std::shared_ptr<UITraitCollection> UITraitCollection::traitCollectionWithGlassTintAmount(NXFloat amount) {
    if (!std::isfinite(amount) || amount < 0 || amount > 1)
        throw std::invalid_argument("Glass tint amount must be finite and between 0 and 1");
    auto traits = new_shared<UITraitCollection>();
    traits->_glassTintAmount = amount;traits->_overridesGlass=true;
    return traits;
}

std::shared_ptr<UITraitCollection> UITraitCollection::traitCollectionWithUserInterfaceLevel(UIUserInterfaceLevel level){if(level!=UIUserInterfaceLevel::base&&level!=UIUserInterfaceLevel::elevated)throw std::invalid_argument("Unknown interface level");auto traits=new_shared<UITraitCollection>();traits->_userInterfaceLevel=level;traits->_overridesLevel=true;return traits;}
std::shared_ptr<UITraitCollection> UITraitCollection::traitCollectionWithUserInterfaceStyle(UIUserInterfaceStyle style){if(style!=UIUserInterfaceStyle::unspecified&&style!=UIUserInterfaceStyle::light&&style!=UIUserInterfaceStyle::dark)throw std::invalid_argument("Unknown interface style");auto traits=new_shared<UITraitCollection>();traits->_userInterfaceStyle=style;traits->_overridesStyle=style!=UIUserInterfaceStyle::unspecified;return traits;}

std::shared_ptr<UITraitCollection> UITraitCollection::traitCollectionWithAccessibilityContrast(UIAccessibilityContrast contrast) {
    if (contrast != UIAccessibilityContrast::unspecified && contrast != UIAccessibilityContrast::normal &&
        contrast != UIAccessibilityContrast::high)
        throw std::invalid_argument("Unknown accessibility contrast");
    auto traits = new_shared<UITraitCollection>();
    traits->_accessibilityContrast = contrast;
    return traits;
}

std::shared_ptr<UITraitCollection> UITraitCollection::traitsByApplyingTraits(const std::shared_ptr<UITraitCollection>& overrides) const {
    auto result = new_shared<UITraitCollection>(*this);
    if (!overrides)
        return result;
    if (overrides->_overridesLevel) {
        result->_userInterfaceLevel = overrides->_userInterfaceLevel;
        result->_overridesLevel = true;
    }
    if (overrides->_overridesStyle)
        result->_userInterfaceStyle = overrides->_userInterfaceStyle;
    if (overrides->_overridesGlass)
        result->_glassTintAmount = overrides->_glassTintAmount;
    if (overrides->_accessibilityContrast != UIAccessibilityContrast::unspecified)
        result->_accessibilityContrast = overrides->_accessibilityContrast;
    return result;
}
