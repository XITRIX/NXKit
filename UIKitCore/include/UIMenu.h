#pragma once

#include <UIMenuDisplayPreferences.h>
#include <UIMenuElement.h>
#include <vector>

namespace NXKit {

using UIMenuIdentifier = std::string;

enum class UIMenuOptions : std::uint32_t {
    none = 0,
    displayInline = 1 << 0,
    destructive = 1 << 1,
    singleSelection = 1 << 5,
    displayAsPalette = 1 << 7,
};

constexpr UIMenuOptions operator|(UIMenuOptions a, UIMenuOptions b) {
    return UIMenuOptions(std::uint32_t(a) | std::uint32_t(b));
}
constexpr UIMenuOptions operator&(UIMenuOptions a, UIMenuOptions b) {
    return UIMenuOptions(std::uint32_t(a) & std::uint32_t(b));
}
constexpr UIMenuOptions& operator|=(UIMenuOptions& a, UIMenuOptions b) { return a = a | b; }

enum class UIMenuElementSize { automatic = -1, small = 0, medium = 1, large = 2 };

class UIMenu : public UIMenuElement {
public:
    using Identifier = UIMenuIdentifier;
    using Options = UIMenuOptions;
    using ElementSize = UIMenuElementSize;
    using Children = std::vector<std::shared_ptr<UIMenuElement>>;

    UIMenu(std::string title, Children children, Options options = Options::none,
           Identifier identifier = {}, std::shared_ptr<UIImage> image = nullptr);
    UIMenu(std::string title, std::shared_ptr<UIImage> image,
           Identifier identifier, Options options, Children children);
    UIMenu(std::string title, std::optional<std::string> subtitle, std::shared_ptr<UIImage> image,
           Identifier identifier, Options options, Children children);
    UIMenu(std::string title, std::optional<std::string> subtitle, std::shared_ptr<UIImage> image,
           Identifier identifier, Options options, ElementSize size, Children children);
    UIMenu(std::string title, std::optional<std::string> subtitle, std::shared_ptr<UIImage> image,
           ImageVisibility imageVisibility, Identifier identifier, Options options,
           ElementSize size, Children children);

    static std::shared_ptr<UIMenu> menuWithChildren(Children children);
    static std::shared_ptr<UIMenu> menuWithTitle(std::string title, Children children);
    static std::shared_ptr<UIMenu> menuWithTitle(std::string title, std::shared_ptr<UIImage> image,
                                                Identifier identifier, Options options, Children children);
    [[nodiscard]] const Identifier& identifier() const { return _identifier; }
    [[nodiscard]] Options options() const { return _options; }
    [[nodiscard]] const Children& children() const { return _children; }
    [[nodiscard]] Children selectedElements() const;
    [[nodiscard]] std::shared_ptr<UIMenu> menuByReplacingChildren(Children children) const;
    [[nodiscard]] std::shared_ptr<UIMenu> replacingChildren(Children children) const {
        return menuByReplacingChildren(std::move(children));
    }
    [[nodiscard]] std::shared_ptr<UIMenu> copy() const;

    [[nodiscard]] ElementSize preferredElementSize() const { return _size; }
    void setPreferredElementSize(ElementSize size);
    [[nodiscard]] std::optional<UIMenuDisplayPreferences> displayPreferences() const { return _displayPreferences; }
    void setDisplayPreferences(std::optional<UIMenuDisplayPreferences> preferences) { _displayPreferences = preferences; }

private:
    Identifier _identifier;
    Options _options;
    Children _children;
    ElementSize _size = ElementSize::automatic;
    std::optional<UIMenuDisplayPreferences> _displayPreferences;
};

extern const UIMenuIdentifier UIMenuApplication;
extern const UIMenuIdentifier UIMenuFile;
extern const UIMenuIdentifier UIMenuEdit;
extern const UIMenuIdentifier UIMenuView;
extern const UIMenuIdentifier UIMenuWindow;
extern const UIMenuIdentifier UIMenuHelp;
extern const UIMenuIdentifier UIMenuAbout;
extern const UIMenuIdentifier UIMenuPreferences;
extern const UIMenuIdentifier UIMenuServices;
extern const UIMenuIdentifier UIMenuHide;
extern const UIMenuIdentifier UIMenuQuit;
extern const UIMenuIdentifier UIMenuNewItem;
extern const UIMenuIdentifier UIMenuNewScene;
extern const UIMenuIdentifier UIMenuOpen;
extern const UIMenuIdentifier UIMenuOpenRecent;
extern const UIMenuIdentifier UIMenuClose;
extern const UIMenuIdentifier UIMenuPrint;
extern const UIMenuIdentifier UIMenuDocument;
extern const UIMenuIdentifier UIMenuUndoRedo;
extern const UIMenuIdentifier UIMenuStandardEdit;
extern const UIMenuIdentifier UIMenuFind;
extern const UIMenuIdentifier UIMenuFindPanel;
extern const UIMenuIdentifier UIMenuReplace;
extern const UIMenuIdentifier UIMenuShare;
extern const UIMenuIdentifier UIMenuTextStyle;
extern const UIMenuIdentifier UIMenuSpelling;
extern const UIMenuIdentifier UIMenuSpellingPanel;
extern const UIMenuIdentifier UIMenuSpellingOptions;
extern const UIMenuIdentifier UIMenuSubstitutions;
extern const UIMenuIdentifier UIMenuSubstitutionsPanel;
extern const UIMenuIdentifier UIMenuSubstitutionOptions;
extern const UIMenuIdentifier UIMenuTransformations;
extern const UIMenuIdentifier UIMenuSpeech;
extern const UIMenuIdentifier UIMenuLookup;
extern const UIMenuIdentifier UIMenuLearn;
extern const UIMenuIdentifier UIMenuFormat;
extern const UIMenuIdentifier UIMenuAutoFill;
extern const UIMenuIdentifier UIMenuFont;
extern const UIMenuIdentifier UIMenuTextSize;
extern const UIMenuIdentifier UIMenuTextColor;
extern const UIMenuIdentifier UIMenuTextStylePasteboard;
extern const UIMenuIdentifier UIMenuText;
extern const UIMenuIdentifier UIMenuWritingDirection;
extern const UIMenuIdentifier UIMenuAlignment;
extern const UIMenuIdentifier UIMenuToolbar;
extern const UIMenuIdentifier UIMenuSidebar;
extern const UIMenuIdentifier UIMenuFullscreen;
extern const UIMenuIdentifier UIMenuMinimizeAndZoom;
extern const UIMenuIdentifier UIMenuBringAllToFront;
extern const UIMenuIdentifier UIMenuRoot;

}
