#pragma once
#include <UIBarButtonItem.h>
#include <stdexcept>
#include <vector>
namespace NXKit {
/** Fixed trailing/leading group. Representative-item collapsing is pending. */
class UIBarButtonItemGroup {
public:
  static std::shared_ptr<UIBarButtonItemGroup>
  fixedGroup(std::vector<std::shared_ptr<UIBarButtonItem>> items) {
    for (const auto &item : items)
      if (!item)
        throw std::invalid_argument("Null grouped bar item");
    return std::shared_ptr<UIBarButtonItemGroup>(
        new UIBarButtonItemGroup(std::move(items)));
  }
  const std::vector<std::shared_ptr<UIBarButtonItem>> &barButtonItems() const {
    return _items;
  }

private:
  explicit UIBarButtonItemGroup(
      std::vector<std::shared_ptr<UIBarButtonItem>> items)
      : _items(std::move(items)) {}
  std::vector<std::shared_ptr<UIBarButtonItem>> _items;
};
} // namespace NXKit
