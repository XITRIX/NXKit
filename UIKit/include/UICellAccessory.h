#pragma once
#include <UIMenu.h>
namespace NXKit {
class UICellAccessory {
public:
  enum class Kind {
    disclosureIndicator,
    multiselect,
    outlineDisclosure,
    popUpMenu
  };
  enum class Displayed { always, whenEditing, whenNotEditing };
  struct OutlineDisclosureOptions {
    enum class Style { header, cell };
    Style style = Style::cell;
  };
  static UICellAccessory
  disclosureIndicator(Displayed displayed = Displayed::whenNotEditing) {
    auto result = UICellAccessory(Kind::disclosureIndicator);
    result._displayed = displayed;
    return result;
  }
  static UICellAccessory
  multiselect(Displayed displayed = Displayed::whenEditing) {
    auto result = UICellAccessory(Kind::multiselect);
    result._displayed = displayed;
    return result;
  }
  static UICellAccessory outlineDisclosure(OutlineDisclosureOptions options) {
    return UICellAccessory(Kind::outlineDisclosure);
  }
  static UICellAccessory popUpMenu(std::shared_ptr<UIMenu> menu) {
    auto result = UICellAccessory(Kind::popUpMenu);
    result._menu = std::move(menu);
    return result;
  }
  Displayed displayed() const { return _displayed; }
  Kind kind() const { return _kind; }
  std::shared_ptr<UIMenu> menu() const { return _menu; }

private:
  explicit UICellAccessory(Kind kind) : _kind(kind) {}
  Kind _kind;
  Displayed _displayed = Displayed::always;
  std::shared_ptr<UIMenu> _menu;
};
} // namespace NXKit
