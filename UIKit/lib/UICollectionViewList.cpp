#include "ViewTraitAccess.hpp"
#include <UICollectionView.h>
#include <UICollectionViewCompositionalLayout.h>
#include <UICollectionViewListCell.h>
#include <UICornerConfiguration.h>
#include <UIViewController.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace NXKit {
namespace {
NXFloat listScale(const std::shared_ptr<UITraitCollection> &traits) {
  return traits ? std::max(1.f, traits->displayScale())
                : (SkiaCtx::main()
                       ? std::max(1.f, SkiaCtx::main()->getScaleFactor())
                       : 1.f);
}

// UIKit gives the accessory a square layout slot while allowing its symbol to
// extend vertically beyond that slot. Keeping the button's fitting height
// avoids scaling a tall symbol down to fit the square.
class ListMenuAccessory final : public UIView {
public:
  ListMenuAccessory(const std::shared_ptr<UIMenu> &menu, NXFloat scale) {
    auto c = UIButtonConfiguration::plainButtonConfiguration();
    const auto metrics = UIImageSymbolConfiguration::configurationWithPointSize(
        13, UIImageSymbolWeight::semibold, UIImageSymbolScale::medium);
    c.setImage(
        UIImage::systemImageNamed("chevron.up.chevron.down", metrics, scale));
    c.setPreferredSymbolConfigurationForImage(metrics);
    c.setIndicator(UIButtonConfigurationIndicator::none);
    c.setContentInsets({0, 0, 0, 0});
    _button = UIButton::buttonWithConfiguration(c);
    _button->setMenu(menu);
    _button->setShowsMenuAsPrimaryAction(true);
    addSubview(_button);
  }
  void layoutSubviews() override {
    UIView::layoutSubviews();
    const auto b = bounds();
    const auto fitting = _button->sizeThatFits({b.width(), 10000});
    const auto height = std::max(b.height(), fitting.height);
    _button->setFrame({0, (b.height() - height) / 2, b.width(), height});
  }

private:
  std::shared_ptr<UIButton> _button;
};
} // namespace

UICollectionViewListCell::UICollectionViewListCell()
    : _background(new_shared<UIView>()), _separator(new_shared<UIView>()),
      _label(new_shared<UILabel>()), _image(new_shared<UIImageView>()) {
  insertSubviewAt(_background, 0);
  addSubview(_separator);
  contentView()->addSubview(_label);
  contentView()->addSubview(_image);
  _background->setUserInteractionEnabled(false);
  _separator->setUserInteractionEnabled(false);
  _label->setNumberOfLines(0);
  _image->setContentMode(UIViewContentMode::scaleAspectFit);
  setLayoutMargins({0, 16, 0, 16});
  contentView()->setLayoutMargins({0, 8, 0, 8});
  contentView()->setPreservesSuperviewLayoutMargins(true);
  setClipsToBounds(true);
  updateAppearance();
}
void UICollectionViewListCell::setContentConfiguration(
    std::optional<UIListContentConfiguration> value) {
  _configuration = std::move(value);
  _label->setHidden(!_configuration);
  _image->setHidden(!_configuration || !_configuration->image);
  if (_configuration) {
    _label->setText(_configuration->text.value_or(""));
    _label->setFont(_configuration->textProperties.font);
    _label->setTextColor(_configuration->textProperties.color);
    _image->setImage(_configuration->image);
  }
  updateAppearance();
}
void UICollectionViewListCell::setAccessories(
    std::vector<UICellAccessory> value) {
  _accessories = std::move(value);
  updateAccessories();
}
void UICollectionViewListCell::setOutlineExpanded(bool value) {
  if (_expanded == value)
    return;
  _expanded = value;
  updateAccessories();
}
void UICollectionViewListCell::updateAccessories() {
  for (auto &view : _accessoryViews)
    view->removeFromSuperview();
  _accessoryViews.clear();
  _displayedAccessoryIndices.clear();
  for (size_t index = 0; index < _accessories.size(); ++index) {
    const auto &accessory = _accessories[index];
    if ((accessory.displayed() == UICellAccessory::Displayed::whenEditing &&
         !isEditing()) ||
        (accessory.displayed() == UICellAccessory::Displayed::whenNotEditing &&
         isEditing()))
      continue;
    _displayedAccessoryIndices.push_back(index);
    std::shared_ptr<UIView> view;
    if (accessory.kind() == UICellAccessory::Kind::popUpMenu) {
      view = new_shared<ListMenuAccessory>(accessory.menu(),
                                           listScale(traitCollection()));
    } else {
      auto image = new_shared<UIImageView>();
      const auto name =
          accessory.kind() == UICellAccessory::Kind::disclosureIndicator
              ? "chevron.forward"
          : accessory.kind() == UICellAccessory::Kind::outlineDisclosure
              ? (_expanded ? "chevron.down" : "chevron.right")
              : (isSelected() ? "checkmark.circle.fill" : "circle");
      auto symbol = UIImage::systemImageNamed(
          name,
          accessory.kind() == UICellAccessory::Kind::multiselect ? 22 : 13,
          accessory.kind() == UICellAccessory::Kind::multiselect ? 400 : 600,
          listScale(traitCollection()));
      if (!symbol &&
          accessory.kind() == UICellAccessory::Kind::disclosureIndicator)
        symbol = UIImage::systemImageNamed("chevron.right", 13, 600,
                                           listScale(traitCollection()));
      image->setImage(symbol);
      image->setContentMode(accessory.kind() == UICellAccessory::Kind::multiselect
                                ? UIViewContentMode::scaleAspectFit
                                : UIViewContentMode::center);
      image->setTintColor(accessory.kind() == UICellAccessory::Kind::multiselect
                              ? (isSelected() ? UIColor::tint : UIColor::tertiaryLabel)
                          : accessory.kind() == UICellAccessory::Kind::outlineDisclosure
                              ? UIColor::secondaryLabel
                              : UIColor::tertiaryLabel);
      view = image;
    }
    addSubview(view);
    _accessoryViews.push_back(view);
  }
  setNeedsLayout();
}
void UICollectionViewListCell::setListAppearance(
    UICollectionLayoutListConfiguration::Appearance appearance, bool separators,
    bool first, bool last, std::optional<UIColor> background) {
  _appearance = appearance;
  _separators = separators;
  _first = first;
  _last = last;
  _backgroundColor = background;
  updateAppearance();
}
void UICollectionViewListCell::updateAppearance() {
  const bool grouped =
      _appearance ==
          UICollectionLayoutListConfiguration::Appearance::insetGrouped ||
      _appearance == UICollectionLayoutListConfiguration::Appearance::grouped;
  _background->setBackgroundColor(
      isSelected() || isHighlighted()
          ? UIColor::tertiarySystemFill
          : _backgroundColor.value_or(
                grouped ? UIColor::secondarySystemGroupedBackground
                        : UIColor::clear));
  _separator->setBackgroundColor(UIColor::separator);
  _separator->setHidden(!_separators || _last || _isListHeader ||
                        (_configuration && _configuration->_isHeader));
  if (_appearance ==
      UICollectionLayoutListConfiguration::Appearance::insetGrouped) {
    auto radius = UICornerRadius::fixed(26);
    setCornerConfiguration(UICornerConfiguration::corners(
        _first ? std::optional(radius) : std::nullopt,
        _first ? std::optional(radius) : std::nullopt,
        _last ? std::optional(radius) : std::nullopt,
        _last ? std::optional(radius) : std::nullopt));
  } else
    setCornerConfiguration(
        UICornerConfiguration::corners(UICornerRadius::fixed(0)));
  setNeedsLayout();
}
void UICollectionViewListCell::setEditing(bool value) {
  UICollectionViewCell::setEditing(value);
  updateAccessories();
}
void UICollectionViewListCell::setSelected(bool value) {
  if (isSelected() == value)
    return;
  UICollectionViewCell::setSelected(value);
  updateAppearance();
  updateAccessories();
}
void UICollectionViewListCell::setHighlighted(bool value) {
  UICollectionViewCell::setHighlighted(value);
  updateAppearance();
}
void UICollectionViewListCell::prepareForReuse() {
  closeSwipe();
  _performingSwipe = false;
  UICollectionViewCell::prepareForReuse();
}
NXSize UICollectionViewListCell::sizeThatFits(NXSize size) {
  if (!_configuration)
    return {size.width, 44};
  const auto margins = layoutMargins();
  const auto accessoryWidth = _accessories.empty() ? 0.f : 32.f;
  const auto imageWidth = _configuration->image ? 36.f : 0.f;
  auto label = _label->sizeThatFits(
      {std::max(0.f, size.width - margins.left - margins.right -
                         accessoryWidth - imageWidth),
       10000});
  return {size.width, std::max(44.f, label.height + 22)};
}
void UICollectionViewListCell::layoutSubviews() {
  UICollectionViewCell::layoutSubviews();
  const auto b = bounds();
  _background->setFrame(b);
  const auto m = layoutMargins();
  NXFloat leading = m.left, trailing = m.right;
  bool hasTrailing = false;
  for (size_t i = 0; i < _accessoryViews.size(); ++i) {
    auto &view = _accessoryViews[i];
    const auto kind = _accessories[_displayedAccessoryIndices[i]].kind();
    if (kind == UICellAccessory::Kind::multiselect) {
      auto size = NXSize{24,24};
      if (auto image = std::dynamic_pointer_cast<UIImageView>(view); image && image->image())
        size = image->image()->size();
      const auto extent = std::max(size.width, size.height);
      size = size * (extent > 28 ? 28 / extent : 1.f);
      view->setFrame({leading + (28 - size.width) / 2,
                      (b.height() - size.height) / 2, size.width, size.height});
      // A leading selection control occupies a 44-point list slot. Content's
      // own margins then provide the text gap, including after reparenting.
      leading += 44;
    } else {
      hasTrailing = true;
      const auto width = 14.f;
      const auto height = 14.f;
      view->setFrame({b.width() - trailing - width, (b.height() - height) / 2,
                      width, height});
      trailing += width;
    }
  }
  const auto safe = safeAreaInsets();
  const auto contentLeft = safe.left + leading - m.left;
  const auto contentRight = hasTrailing ? trailing : safe.right;
  contentView()->setFrame({contentLeft, 0,
                           std::max(0.f, b.width() - contentLeft - contentRight),
                           b.height()});
  const auto cb = contentView()->bounds();
  const auto cm = contentView()->layoutMargins();
  auto textX = cm.left;
  if (_configuration && _configuration->image) {
    _image->setFrame({textX, (b.height() - 28) / 2, 28, 28});
    textX += 36;
  }
  _label->setFrame(
      {textX, 0, std::max(0.f, cb.width() - textX - cm.right), b.height()});
  const auto scale = traitCollection() ? listScale(traitCollection()) : 1;
  const bool insetGrouped =
      _appearance ==
      UICollectionLayoutListConfiguration::Appearance::insetGrouped;
  const bool sidebar = _appearance == UICollectionLayoutListConfiguration::Appearance::sidebar;
  const auto separatorHeight = insetGrouped || sidebar ? 1.f : 1 / scale;
  const auto separatorLeading = sidebar ? contentView()->frame().minX() + cm.left : m.left;
  _separator->setFrame(
      {separatorLeading, b.height() - separatorHeight,
       std::max(0.f, b.width() - separatorLeading - (insetGrouped || sidebar ? m.right : 0.f)),
       separatorHeight});
  arrangeSwipe();
}
void UICollectionViewCompositionalLayout::prepareLayout() {
  _attributes.clear();
  _sections.clear();
  auto view = collectionView();
  if (!view) {
    _size = {};
    return;
  }
  if (!_provider)
    throw std::logic_error("Missing section provider");
  const auto safe = view->safeAreaInsets();
  const auto adjusted = view->adjustedContentInset();
  const auto width = std::max(0.f, view->bounds().width() - adjusted.left - adjusted.right);
  // The scroll view may already apply part of the horizontal safe area via
  // its content offset. Apply only the remaining insets to layout coordinates.
  const auto remainingLeft = [&](NXFloat inset) { return std::max(0.f, inset - adjusted.left); };
  const auto remainingRight = [&](NXFloat inset) { return std::max(0.f, inset - adjusted.right); };
  const auto safeWidth = std::max(0.f, width - remainingLeft(safe.left) - remainingRight(safe.right));
  NXFloat y = 0;
  NSCollectionLayoutEnvironment env({safeWidth, view->bounds().height()});
  for (int section = 0; section < view->numberOfSections(); ++section) {
    auto description = _provider(section, env);
    if (!description)
      throw std::logic_error("Null compositional section");
    auto c = description->listConfiguration();
    _sections.push_back(c);
    const auto appearance = c.appearance();
    const bool sidebar = appearance == UICollectionLayoutListConfiguration::Appearance::sidebar;
    const bool inset = sidebar || appearance ==
        UICollectionLayoutListConfiguration::Appearance::insetGrouped;
    const bool grouped =
        appearance == UICollectionLayoutListConfiguration::Appearance::insetGrouped ||
        appearance == UICollectionLayoutListConfiguration::Appearance::grouped;
    auto margins = view->layoutMargins();
    if (inset) {
      for (auto responder = view->next(); responder;
           responder = responder->next())
        if (auto controller =
                std::dynamic_pointer_cast<UIViewController>(responder)) {
          const auto minimum = controller->systemMinimumLayoutMargins();
          margins.left = std::max(margins.left, minimum.left);
          margins.right = std::max(margins.right, minimum.right);
          break;
        }
    }
    // Plain and grouped rows keep a full-width frame. Their margins and
    // list content view keep text and controls inside the lateral safe area.
    const auto left = inset ? remainingLeft(std::max(safe.left, margins.left)) : 0.f;
    const auto right = inset ? remainingRight(std::max(safe.right, margins.right)) : 0.f;
    const auto rowWidth = std::max(0.f, width - left - right);
    const auto fittingWidth = inset ? rowWidth : safeWidth;
    const bool header =
        c.headerMode() ==
        UICollectionLayoutListConfiguration::HeaderMode::supplementary;
    if (grouped && section > 0)
      y += header ? std::ceil(17.5f * listScale(view->traitCollection())) /
                        listScale(view->traitCollection())
                  : 35.f;
    if (header) {
      auto measure = new_shared<UILabel>();
      Internal::ViewTraitAccess::inherit(*measure, view->traitCollection());
      measure->setText("Ag");
      measure->setFont(UIFont::systemFontOfSize(17, UIFontWeightSemibold));
      const auto headerHeight =
          measure->sizeThatFits({fittingWidth, 10000}).height + 20;
      _attributes.push_back({{0, section},
                             {left, y, rowWidth, headerHeight},
                             UICollectionView::elementKindSectionHeader});
      y += headerHeight;
    }
    for (int item = 0; item < view->numberOfItemsInSection(section); ++item) {
      const IndexPath path{item, section};
      auto attributes = fittingAttributesForItem(*view, path, fittingWidth);
      attributes.frame.origin = {left, y};
      attributes.frame.size.width = rowWidth;
      y += attributes.frame.height();
      _attributes.push_back(std::move(attributes));
    }
    if (grouped && section == view->numberOfSections() - 1)
      y += 20;
    if (sidebar)
      y += 10;
  }
  _size = {width, y};
}
UICollectionViewLayoutAttributes UICollectionViewCompositionalLayout::fittingAttributesForItem(
    UICollectionView& collection, IndexPath path, NXFloat width) {
  return collection.preferredLayoutAttributesForItemAtIndexPath(path, {width, 44});
}
void UICollectionViewCompositionalLayout::configureCell(
    const std::shared_ptr<UICollectionViewCell> &cell, IndexPath path) {
  if (path.section() < 0 || size_t(path.section()) >= _sections.size())
    return;
  cell->setLayoutMargins({0, 16, 0, 16});
  auto list = std::dynamic_pointer_cast<UICollectionViewListCell>(cell);
  if (!list)
    return;
  auto &c = _sections[path.section()];
  list->_isListHeader = path.item() == 0 &&
      c.headerMode() == UICollectionLayoutListConfiguration::HeaderMode::firstItemInSection;
  list->setTrailingSwipeActionsConfigurationProvider(
      c.trailingSwipeActionsConfigurationProvider
          ? [provider = c.trailingSwipeActionsConfigurationProvider,
             path] { return provider(path); }
          : std::function<std::shared_ptr<UISwipeActionsConfiguration>()>{});
  auto collection = collectionView();
  const auto count =
      collection ? collection->numberOfItemsInSection(path.section()) : 0;
  if (auto source = collection ? collection->dataSource.lock() : nullptr)
    list->setOutlineExpanded(source->collectionViewItemIsExpanded(path));
  list->setListAppearance(c.appearance(), c.showsSeparators(), path.item() == 0,
                          path.item() == count - 1, c.backgroundColor());
}
std::vector<UICollectionViewLayoutAttributes>
UICollectionViewCompositionalLayout::layoutAttributesForElementsInRect(
    NXRect rect) const {
  std::vector<UICollectionViewLayoutAttributes> result;
  for (const auto &a : _attributes)
    if (a.frame.intersects(rect))
      result.push_back(a);
  return result;
}
std::optional<UICollectionViewLayoutAttributes>
UICollectionViewCompositionalLayout::layoutAttributesForItemAtIndexPath(
    IndexPath path) const {
  for (const auto &a : _attributes)
    if (a.representedElementKind.empty() && a.indexPath == path)
      return a;
  return {};
}
} // namespace NXKit

namespace NXKit {
class UICollectionViewListCell::SwipeDelegate
    : public UIGestureRecognizerDelegate {
public:
  std::weak_ptr<UICollectionViewListCell> cell;
  bool gestureRecognizerShouldBegin(
      std::shared_ptr<UIGestureRecognizer> gesture) override {
    auto self = cell.lock();
    auto pan = std::dynamic_pointer_cast<UIPanGestureRecognizer>(gesture);
    if (!self || !pan || self->isEditing() || self->_performingSwipe)
      return false;
    const auto v = pan->velocityIn(self);
    return std::abs(v.x) > std::abs(v.y) &&
           (v.x < 0 || self->_swipeOffset < 0) && self->prepareSwipe();
  }
};
void UICollectionViewListCell::setTrailingSwipeActionsConfigurationProvider(
    std::function<std::shared_ptr<UISwipeActionsConfiguration>()> provider) {
  _swipeProvider = std::move(provider);
  if (!_swipeProvider) {
    closeSwipe();
    return;
  }
  if (_swipePan)
    return;
  _swipeDelegate = std::make_shared<SwipeDelegate>();
  _swipeDelegate->cell = weak_from_base<UICollectionViewListCell>();
  _swipePan = new_shared<UIPanGestureRecognizer>();
  _swipePan->setMaximumNumberOfTouches(1);
  _swipePan->delegate = _swipeDelegate;
  _swipePan->onStateChanged =
      [weak = weak_from_base<UICollectionViewListCell>()](auto) {
        if (auto self = weak.lock())
          self->swipeChanged();
      };
  addGestureRecognizer(_swipePan);
}
bool UICollectionViewListCell::prepareSwipe() {
  if (!_swipeProvider)
    return false;
  auto config = _swipeProvider();
  if (!config || config->actions().empty())
    return false;
  for (auto button : _swipeButtons)
    button->removeFromSuperview();
  _swipeButtons.clear();
  _swipeConfiguration = config;
  _swipeWidth = 0;
  for (size_t i = 0; i < config->actions().size(); ++i) {
    auto action = config->actions()[i];
    auto c = UIButtonConfiguration::filledButtonConfiguration();
    c.setTitle(action->title());
    c.setImage(action->image());
    c.setBaseBackgroundColor(action->backgroundColor());
    c.setBaseForegroundColor(UIColor::white);
    c.setCornerStyle(UIButtonConfigurationCornerStyle::fixed);
    c.setContentInsets({8, 16, 8, 16});
    auto button = UIButton::buttonWithConfiguration(
        c, UIAction("", [weak = weak_from_base<UICollectionViewListCell>(), i] {
          if (auto self = weak.lock())
            self->performSwipe(i);
        }));
    button->setHidden(true);
    addSubview(button);
    _swipeWidth +=
        button->sizeThatFits({bounds().width(), bounds().height()}).width;
    _swipeButtons.push_back(button);
  }
  return _swipeWidth > 0;
}
void UICollectionViewListCell::arrangeSwipe() {
  if (_swipeButtons.empty())
    return;
  NXFloat x = bounds().width();
  for (auto button : _swipeButtons) {
    const auto width =
        button->sizeThatFits({bounds().width(), bounds().height()}).width;
    x -= width;
    button->setFrame({x, 0, width, bounds().height()});
    button->setHidden(_swipeOffset >= 0);
  }
  contentView()->setTransform(
      NXAffineTransform::translationBy(_swipeOffset, 0));
  for (auto accessory : _accessoryViews)
    accessory->setHidden(_swipeOffset < 0);
}
void UICollectionViewListCell::closeSwipe() {
  _swipeOffset = 0;
  _swipeStart = 0;
  contentView()->setTransform(NXAffineTransform::identity);
  for (auto button : _swipeButtons)
    button->setHidden(true);
  for (auto accessory : _accessoryViews)
    accessory->setHidden(false);
}
void UICollectionViewListCell::swipeChanged() {
  const auto state = _swipePan->state();
  if (state == UIGestureRecognizerState::began)
    _swipeStart = _swipeOffset;
  else if (state == UIGestureRecognizerState::changed) {
    _swipeOffset = std::clamp(
        _swipeStart + _swipePan->translationInView(shared_from_this()).x,
        -bounds().width(), 0.f);
    arrangeSwipe();
  } else if (state == UIGestureRecognizerState::ended) {
    if (_swipeConfiguration &&
        _swipeConfiguration->performsFirstActionWithFullSwipe() &&
        -_swipeOffset > bounds().width() * .7f) {
      performSwipe(0);
      return;
    }
    _swipeOffset = _swipeOffset < -_swipeWidth / 2 ? -_swipeWidth : 0;
    arrangeSwipe();
  } else if (state == UIGestureRecognizerState::cancelled ||
             state == UIGestureRecognizerState::failed)
    closeSwipe();
}
void UICollectionViewListCell::performSwipe(size_t index) {
  if (_performingSwipe || !_swipeConfiguration ||
      index >= _swipeConfiguration->actions().size())
    return;
  _performingSwipe = true;
  for (auto button : _swipeButtons)
    button->setEnabled(false);
  _swipeConfiguration->actions()[index]->perform(
      _swipeButtons[index],
      [weak = weak_from_base<UICollectionViewListCell>()](bool) {
        if (auto self = weak.lock()) {
          self->_performingSwipe = false;
          self->closeSwipe();
          for (auto button : self->_swipeButtons)
            button->setEnabled(true);
        }
      });
}
} // namespace NXKit
