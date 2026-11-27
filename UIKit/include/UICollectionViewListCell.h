#pragma once
#include <UIButton.h>
#include <UICellAccessory.h>
#include <UICollectionLayoutListConfiguration.h>
#include <UICollectionViewCell.h>
#include <UIImageView.h>
#include <UILabel.h>
#include <UIListContentConfiguration.h>
#include <UIPanGestureRecognizer.h>
namespace NXKit {
/** Reusable standard list cell with contentView, text/image configuration,
    selection, disclosure, multiselect and popup accessories. Editing/reorder
    controls, indentation and the full content-configuration protocol are
   pending. */
class UICollectionViewListCell : public UICollectionViewCell {
public:
  static std::shared_ptr<UIView> init() {
    return new_shared<UICollectionViewListCell>();
  }
  UICollectionViewListCell();
  UIListContentConfiguration defaultContentConfiguration() const {
    auto configuration = UIListContentConfiguration::cell();
    if (_isListHeader)
      configuration.textProperties.color = UIColor::secondaryLabel;
    return configuration;
  }
  std::optional<UIListContentConfiguration> contentConfiguration() const {
    return _configuration;
  }
  void setContentConfiguration(std::optional<UIListContentConfiguration>);
  const std::vector<UICellAccessory> &accessories() const {
    return _accessories;
  }
  void setAccessories(std::vector<UICellAccessory>);
  void layoutSubviews() override;
  NXSize sizeThatFits(NXSize) override;
  void setEditing(bool) override;
  void setSelected(bool) override;
  void setHighlighted(bool) override;
  void prepareForReuse() override;
  void setListAppearance(UICollectionLayoutListConfiguration::Appearance,
                         bool separators, bool first, bool last,
                         std::optional<UIColor> background = {});
  void setOutlineExpanded(bool expanded);
  // Framework bridge for UICollectionLayoutListConfiguration's provider.
  void setTrailingSwipeActionsConfigurationProvider(
      std::function<std::shared_ptr<UISwipeActionsConfiguration>()>);

private:
  friend class UICollectionViewCompositionalLayout;
  bool _isListHeader = false;
  class SwipeDelegate;
  std::shared_ptr<SwipeDelegate> _swipeDelegate;
  std::shared_ptr<UIPanGestureRecognizer> _swipePan;
  std::function<std::shared_ptr<UISwipeActionsConfiguration>()> _swipeProvider;
  std::shared_ptr<UISwipeActionsConfiguration> _swipeConfiguration;
  std::vector<std::shared_ptr<UIButton>> _swipeButtons;
  NXFloat _swipeOffset = 0, _swipeStart = 0, _swipeWidth = 0;
  bool _performingSwipe = false;
  bool prepareSwipe();
  void swipeChanged();
  void closeSwipe();
  void arrangeSwipe();
  void performSwipe(size_t);
  std::optional<UIListContentConfiguration> _configuration;
  std::vector<UICellAccessory> _accessories;
  std::shared_ptr<UIView> _background, _separator;
  std::shared_ptr<UILabel> _label;
  std::shared_ptr<UIImageView> _image;
  std::vector<std::shared_ptr<UIView>> _accessoryViews;
  std::vector<size_t> _displayedAccessoryIndices;
  UICollectionLayoutListConfiguration::Appearance _appearance =
      UICollectionLayoutListConfiguration::Appearance::plain;
  bool _separators = true, _first = false, _last = false, _expanded = false;
  std::optional<UIColor> _backgroundColor;
  void updateAppearance();
  void updateAccessories();
};
} // namespace NXKit
