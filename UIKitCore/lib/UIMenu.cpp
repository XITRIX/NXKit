#include <UIMenu.h>

#include <UIAction.h>
#include <algorithm>
#include <atomic>
#include <stdexcept>

namespace NXKit {

void UIMenuDisplayPreferences::setMaximumNumberOfTitleLines(std::optional<int> lines) {
    if (lines && *lines < 0) throw std::invalid_argument("Invalid menu title line limit");
    _maximumNumberOfTitleLines = lines;
}

UIMenu::UIMenu(std::string title, Children children, Options options, Identifier identifier,
               std::shared_ptr<UIImage> image)
    : UIMenu(std::move(title), {}, std::move(image), std::move(identifier), options,
             ElementSize::automatic, std::move(children)) {}

UIMenu::UIMenu(std::string title, std::shared_ptr<UIImage> image,
               Identifier identifier, Options options, Children children)
    : UIMenu(std::move(title), std::move(children), options, std::move(identifier), std::move(image)) {}

UIMenu::UIMenu(std::string title, std::optional<std::string> subtitle, std::shared_ptr<UIImage> image,
               Identifier identifier, Options options, Children children)
    : UIMenu(std::move(title), std::move(subtitle), std::move(image), std::move(identifier), options,
             ElementSize::automatic, std::move(children)) {}

UIMenu::UIMenu(std::string title, std::optional<std::string> subtitle, std::shared_ptr<UIImage> image,
               Identifier identifier, Options options, ElementSize size, Children children)
    : UIMenu(std::move(title), std::move(subtitle), std::move(image), ImageVisibility::automatic,
             std::move(identifier), options, size, std::move(children)) {}

UIMenu::UIMenu(std::string title, std::optional<std::string> subtitle, std::shared_ptr<UIImage> image,
               ImageVisibility imageVisibility, Identifier identifier, Options options,
               ElementSize size, Children children)
    : UIMenuElement(std::move(title)), _identifier(std::move(identifier)), _options(options),
      _children(std::move(children)) {
    if (std::ranges::find(_children, nullptr) != _children.end()) {
        throw std::invalid_argument("Menu child must not be null");
    }
    static std::atomic_uint64_t nextIdentifier{0};
    if (_identifier.empty()) _identifier = "NXKit.UIMenu." + std::to_string(++nextIdentifier);
    setImage(std::move(image));
    setSubtitle(std::move(subtitle));
    setPreferredImageVisibility(imageVisibility);
    setPreferredElementSize(size);
}

std::shared_ptr<UIMenu> UIMenu::menuWithChildren(Children children) {
    return menuWithTitle({}, std::move(children));
}

std::shared_ptr<UIMenu> UIMenu::menuWithTitle(std::string title, Children children) {
    return std::make_shared<UIMenu>(std::move(title), std::move(children));
}

std::shared_ptr<UIMenu> UIMenu::menuWithTitle(std::string title, std::shared_ptr<UIImage> image,
                                             Identifier identifier, Options options, Children children) {
    return std::make_shared<UIMenu>(std::move(title), std::move(children), options,
                                    std::move(identifier), std::move(image));
}

UIMenu::Children UIMenu::selectedElements() const {
    Children selection;
    for (const auto& child : _children) {
        if (const auto action = std::dynamic_pointer_cast<UIAction>(child)) {
            if (action->state() == UIMenuElementState::on) selection.push_back(action);
        } else if (const auto menu = std::dynamic_pointer_cast<UIMenu>(child)) {
            const auto nested = menu->selectedElements();
            selection.insert(selection.end(), nested.begin(), nested.end());
        }
    }
    return selection;
}

std::shared_ptr<UIMenu> UIMenu::menuByReplacingChildren(Children children) const {
    auto result = std::make_shared<UIMenu>(title(), subtitle(), image(), preferredImageVisibility(),
                                          _identifier, _options, _size, std::move(children));
    result->setHighlightStateUpdateHandler(highlightStateUpdateHandler());
    result->setAccessibilityIdentifier(accessibilityIdentifier());
    result->_displayPreferences = _displayPreferences;
    return result;
}

std::shared_ptr<UIMenu> UIMenu::copy() const {
    Children children;
    children.reserve(_children.size());
    for (const auto& child : _children) {
        if (const auto menu = std::dynamic_pointer_cast<UIMenu>(child)) {
            children.push_back(menu->copy());
        } else if (const auto action = std::dynamic_pointer_cast<UIAction>(child)) {
            children.push_back(std::make_shared<UIAction>(*action));
        } else {
            children.push_back(child);
        }
    }
    return replacingChildren(std::move(children));
}

void UIMenu::setPreferredElementSize(ElementSize size) {
    if (size < ElementSize::automatic || size > ElementSize::large) {
        throw std::invalid_argument("Invalid menu size");
    }
    _size = size;
}

const UIMenuIdentifier UIMenuApplication = "com.apple.menu.application";
const UIMenuIdentifier UIMenuFile = "com.apple.menu.file";
const UIMenuIdentifier UIMenuEdit = "com.apple.menu.edit";
const UIMenuIdentifier UIMenuView = "com.apple.menu.view";
const UIMenuIdentifier UIMenuWindow = "com.apple.menu.window";
const UIMenuIdentifier UIMenuHelp = "com.apple.menu.help";
const UIMenuIdentifier UIMenuAbout = "com.apple.menu.about";
const UIMenuIdentifier UIMenuPreferences = "com.apple.menu.preferences";
const UIMenuIdentifier UIMenuServices = "com.apple.menu.services";
const UIMenuIdentifier UIMenuHide = "com.apple.menu.hide";
const UIMenuIdentifier UIMenuQuit = "com.apple.menu.quit";
const UIMenuIdentifier UIMenuNewItem = "com.apple.menu.new-item";
const UIMenuIdentifier UIMenuNewScene = "com.apple.menu.new-item";
const UIMenuIdentifier UIMenuOpen = "com.apple.menu.open";
const UIMenuIdentifier UIMenuOpenRecent = "com.apple.menu.open-recent";
const UIMenuIdentifier UIMenuClose = "com.apple.menu.close";
const UIMenuIdentifier UIMenuPrint = "com.apple.menu.print";
const UIMenuIdentifier UIMenuDocument = "com.apple.menu.document";
const UIMenuIdentifier UIMenuUndoRedo = "com.apple.menu.undo-redo";
const UIMenuIdentifier UIMenuStandardEdit = "com.apple.menu.standard-edit";
const UIMenuIdentifier UIMenuFind = "com.apple.menu.find";
const UIMenuIdentifier UIMenuFindPanel = "com.apple.menu.find-panel";
const UIMenuIdentifier UIMenuReplace = "com.apple.menu.replace";
const UIMenuIdentifier UIMenuShare = "com.apple.menu.share";
const UIMenuIdentifier UIMenuTextStyle = "com.apple.menu.text-style";
const UIMenuIdentifier UIMenuSpelling = "com.apple.menu.spelling";
const UIMenuIdentifier UIMenuSpellingPanel = "com.apple.menu.spelling-panel";
const UIMenuIdentifier UIMenuSpellingOptions = "com.apple.menu.spelling-options";
const UIMenuIdentifier UIMenuSubstitutions = "com.apple.menu.substitutions";
const UIMenuIdentifier UIMenuSubstitutionsPanel = "com.apple.menu.substitutions-panel";
const UIMenuIdentifier UIMenuSubstitutionOptions = "com.apple.menu.substitution-options";
const UIMenuIdentifier UIMenuTransformations = "com.apple.menu.transformations";
const UIMenuIdentifier UIMenuSpeech = "com.apple.command.speech";
const UIMenuIdentifier UIMenuLookup = "com.apple.menu.lookup";
const UIMenuIdentifier UIMenuLearn = "com.apple.menu.learn";
const UIMenuIdentifier UIMenuFormat = "com.apple.menu.format";
const UIMenuIdentifier UIMenuAutoFill = "com.apple.menu.autofill";
const UIMenuIdentifier UIMenuFont = "com.apple.menu.font";
const UIMenuIdentifier UIMenuTextSize = "com.apple.menu.text-size";
const UIMenuIdentifier UIMenuTextColor = "com.apple.menu.text-color";
const UIMenuIdentifier UIMenuTextStylePasteboard = "com.apple.menu.text-style-pasteboard";
const UIMenuIdentifier UIMenuText = "com.apple.menu.text";
const UIMenuIdentifier UIMenuWritingDirection = "com.apple.menu.writing-direction";
const UIMenuIdentifier UIMenuAlignment = "com.apple.menu.alignment";
const UIMenuIdentifier UIMenuToolbar = "com.apple.menu.toolbar";
const UIMenuIdentifier UIMenuSidebar = "com.apple.menu.sidebar";
const UIMenuIdentifier UIMenuFullscreen = "com.apple.menu.fullscreen";
const UIMenuIdentifier UIMenuMinimizeAndZoom = "com.apple.menu.minimize-and-zoom";
const UIMenuIdentifier UIMenuBringAllToFront = "com.apple.menu.bring-all-to-front";
const UIMenuIdentifier UIMenuRoot = "com.apple.menu.root";

}
