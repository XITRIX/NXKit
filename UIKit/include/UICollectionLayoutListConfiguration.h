#pragma once
#include <IndexPath.h>
#include <UIColor.h>
#include <UISwipeActionsConfiguration.h>
#include <optional>
namespace NXKit {
using UICollectionLayoutListSwipeActionsConfigurationProvider =
    std::function<std::shared_ptr<UISwipeActionsConfiguration>(IndexPath)>;
class UICollectionLayoutListConfiguration {
public:
  enum class Appearance { plain, grouped, insetGrouped, sidebar, sidebarPlain };
  enum class HeaderMode { none, supplementary, firstItemInSection };
  explicit UICollectionLayoutListConfiguration(Appearance appearance)
      : _appearance(appearance) {}
  using SwipeActionsConfigurationProvider =
      UICollectionLayoutListSwipeActionsConfigurationProvider;
  SwipeActionsConfigurationProvider leadingSwipeActionsConfigurationProvider,
      trailingSwipeActionsConfigurationProvider;
  Appearance appearance() const { return _appearance; }
  HeaderMode headerMode() const { return _headerMode; }
  void setHeaderMode(HeaderMode value) { _headerMode = value; }
  bool showsSeparators() const { return _separators; }
  void setShowsSeparators(bool value) { _separators = value; }
  std::optional<UIColor> backgroundColor() const { return _background; }
  void setBackgroundColor(std::optional<UIColor> value) { _background = value; }

private:
  Appearance _appearance;
  HeaderMode _headerMode = HeaderMode::none;
  bool _separators = true;
  std::optional<UIColor> _background;
};
} // namespace NXKit
