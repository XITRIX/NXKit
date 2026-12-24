#include <BackdropEffectView.h>
#include <CAShapeLayer.h>
#include <GlassContainerView.h>
#include <UIButton.h>
#include <UICornerConfiguration.h>
#include <UINavigationBar.h>
#include <UISearchController.h>
#include <UISegmentedControl.h>
#include "BackdropInteractionAccess.hpp"
#include "PresentationViewAccess.hpp"
#include "UINavigationBarInternal.hpp"
#include <algorithm>
#include <cmath>

namespace NXKit {
namespace {
constexpr NXFloat navigationSearchRowHeight = 54;
constexpr NXFloat standaloneSearchRowHeight = 64;
constexpr NXFloat fieldHeight = 44;
constexpr NXFloat closeButtonGap = 11;
constexpr NXFloat fallbackCloseGlyphSize = 24;
constexpr NXFloat wideNavigationSearchWidth = 414;
constexpr NXFloat inlineIconWidth = 21;
constexpr NXFloat inlineIconGap = 7;
constexpr NXFloat inlineIconLeading = 12;
constexpr NXFloat inlineIconTrailing = 7;
constexpr NXFloat accessoryHitWidth = 37;
constexpr NXFloat promptRowHeight = 34;
constexpr NXFloat scopeRowHeight = 47;
constexpr NXFloat clearGlyphOpticalShift = 1;

const UIColor placeholderInk([](const auto &traits) {
  const bool dark = traits->userInterfaceStyle() == UIUserInterfaceStyle::dark;
  return UIColor::label.resolvedColorWithTraitCollection(traits).withAlphaComponent(dark ? .35f : .40f);
}, "searchPlaceholderInk");

const UIColor clearPlateInk([](const auto &traits) {
  return UIColor::label.resolvedColorWithTraitCollection(traits).withAlphaComponent(.82f);
}, "searchClearPlateInk");

const UIColor disabledFieldFill([](const auto &traits) {
  const bool dark = traits->userInterfaceStyle() == UIUserInterfaceStyle::dark;
  return UIColor::label.resolvedColorWithTraitCollection(traits).withAlphaComponent(dark ? .06f : .035f);
}, "disabledSearchFieldFill");

std::shared_ptr<UINavigationBar> navigationHost(const UIView &view) {
  const auto parent = view.superview().lock();
  if (auto bar = std::dynamic_pointer_cast<UINavigationBar>(parent))
    return bar;
  return parent ? std::dynamic_pointer_cast<UINavigationBar>(parent->superview().lock()) : nullptr;
}

template <class Key, class Value>
void storeOverride(std::map<Key, std::shared_ptr<Value>> &values, Key key,
                   std::shared_ptr<Value> value) {
  if (value)
    values.insert_or_assign(key, std::move(value));
  else
    values.erase(key);
}

template <class Key, class Value>
std::shared_ptr<Value> findOverride(const std::map<Key, std::shared_ptr<Value>> &values,
                                    Key key) {
  const auto hit = values.find(key);
  return hit == values.end() ? nullptr : hit->second;
}

bool validOffset(UIOffset offset) {
  return std::isfinite(offset.horizontal) && std::isfinite(offset.vertical);
}

class SearchAccessoryControl final : public UIControl {
public:
  explicit SearchAccessoryControl(std::weak_ptr<UISearchBar> owner)
      : _owner(std::move(owner)) {}

protected:
  void controlStateDidChange() override {
    if (const auto bar = _owner.lock())
      bar->setNeedsLayout();
  }

private:
  std::weak_ptr<UISearchBar> _owner;
};
} // namespace

class UISearchBar::SearchTextField final : public UITextField {
public:
  explicit SearchTextField(std::weak_ptr<UISearchBar> owner)
      : _owner(std::move(owner)) {}

  bool becomeFirstResponder() override {
    if (isFirstResponder())
      return true;
    if (const auto owner = _owner.lock()) {
      if (!owner->isEnabled() || !owner->isUserInteractionEnabled())
        return false;
      if (const auto delegate = owner->delegate.lock();
          delegate && !delegate->searchBarShouldBeginEditing(owner))
        return false;
    }
    return UITextField::becomeFirstResponder();
  }

  bool resignFirstResponder() override {
    if (!_forcingEndEditing && isFirstResponder() && isEnabled() && isUserInteractionEnabled() && !isHidden()) {
      if (const auto owner = _owner.lock(); owner && owner->isUserInteractionEnabled())
        if (const auto delegate = owner->delegate.lock();
            delegate && !delegate->searchBarShouldEndEditing(owner))
          return false;
    }
    return UITextField::resignFirstResponder();
  }

  void insertText(const std::string &value) override {
    if (isEnabled() && approve({text().size(), 0}, value))
      UITextField::insertText(value);
  }

  void deleteBackward() override {
    if (!isEnabled())
      return;
    const auto value = text();
    if (value.empty())
      return;
    auto offset = value.size() - 1;
    while (offset > 0 && (static_cast<unsigned char>(value[offset]) & 0xC0) == 0x80)
      --offset;
    if (approve({offset, value.size() - offset}, ""))
      UITextField::deleteBackward();
  }

  void layoutSubviews() override {
    UITextField::layoutSubviews();
    if (_hadText == hasText())
      return;
    _hadText = hasText();
    if (const auto owner = _owner.lock())
      owner->setNeedsLayout();
  }

  bool approve(UISearchBarTextRange range, const std::string &value) const {
    if (const auto owner = _owner.lock())
      if (const auto delegate = owner->delegate.lock())
        return delegate->searchBarShouldChangeTextInRanges(owner, {range}, value);
    return true;
  }

protected:
  void interactionDidBecomeUnavailable() override {
    _forcingEndEditing = true;
    UITextField::interactionDidBecomeUnavailable();
    _forcingEndEditing = false;
  }

private:
  std::weak_ptr<UISearchBar> _owner;
  bool _hadText = false;
  bool _forcingEndEditing = false;
};

/** Portable glyphs drawn as paths so the search controls work without a
    platform symbol catalog. Image overrides may use any UIImage. */
class UISearchBar::IconView final : public UIView {
public:
  enum class Shape { search, clear, bookmark, results, close };

  explicit IconView(Shape shape)
      : _image(new_shared<UIImageView>()), _outline(new_shared<CAShapeLayer>()),
        _detail(new_shared<CAShapeLayer>()), _shape(shape) {
    setUserInteractionEnabled(false);
    _image->setContentMode(UIViewContentMode::scaleAspectFit);
    addSubview(_image);
    layer()->addSublayer(_outline);
    layer()->addSublayer(_detail);
    for (const auto &part : {_outline, _detail}) {
      part->setFillColor(std::nullopt);
      part->setLineCap(CAShapeLayerLineCap::round);
      part->setLineWidth(1.7);
    }

    auto details = std::make_shared<UIBezierPath>();
    switch (shape) {
    case Shape::search:
      _outline->setPath(UIBezierPath::bezierPathWithOvalInRect({2, 2, 12, 12})->cgPath());
      line(*details, {12.6, 12.6}, {18, 18});
      break;
    case Shape::clear:
      _outline->setPath(UIBezierPath::bezierPathWithOvalInRect({1.7, 1.7, 16.6, 16.6})->cgPath());
      _outline->setLineWidth(.8);
      line(*details, {6.8, 6.8}, {13.2, 13.2});
      line(*details, {13.2, 6.8}, {6.8, 13.2});
      break;
    case Shape::bookmark:
      details->moveToPoint({5, 2.5});
      details->addLineToPoint({15, 2.5});
      details->addLineToPoint({15, 17.5});
      details->addLineToPoint({10, 14});
      details->addLineToPoint({5, 17.5});
      details->closePath();
      break;
    case Shape::results:
      for (NXFloat y : {5.f, 10.f, 15.f}) {
        line(*details, {3, y}, {3.5, y});
        line(*details, {7, y}, {17, y});
      }
      break;
    case Shape::close:
      _detail->setLineWidth(2);
      line(*details, {4, 4}, {16, 16});
      line(*details, {16, 4}, {4, 16});
      break;
    }
    _detail->setPath(details->cgPath());
    if (_shape == Shape::close)
      updateCloseSymbol();
  }

  void applyAppearance(const std::shared_ptr<UIImage> &image, const UIColor &color) {
    setIconImage(image);
    setInk(color);
  }

  void setInk(const UIColor &color) {
    _image->setTintColor(color);
    _outline->setStrokeColor(color);
    if (_shape == Shape::clear) {
      _outline->setFillColor(clearPlateInk);
      _detail->setStrokeColor(UIColor::systemBackground);
    } else {
      _detail->setStrokeColor(color);
    }
  }

  NXSize sizeThatFits(NXSize size) override {
    if (_shape != Shape::close)
      return UIView::sizeThatFits(size);
    if (const auto image = _image->image())
      return image->size();
    return {fallbackCloseGlyphSize, fallbackCloseGlyphSize};
  }

  void traitCollectionDidChange(std::shared_ptr<UITraitCollection> previous) override {
    UIView::traitCollectionDidChange(previous);
    const auto current = traitCollection();
    if (_shape == Shape::close && current &&
        (!previous || previous->displayScale() != current->displayScale()))
      updateCloseSymbol();
  }

  void layoutSubviews() override {
    UIView::layoutSubviews();
    _image->setFrame(bounds());
    const auto scale = std::min(bounds().width(), bounds().height()) / 20;
    for (const auto &part : {_outline, _detail}) {
      part->setFrame({bounds().midX() - 10, bounds().midY() - 10, 20, 20});
      part->setAffineTransform(NXAffineTransform::scale(scale));
    }
  }

private:
  void setIconImage(const std::shared_ptr<UIImage> &image) {
    _image->setImage(image);
    _outline->setHidden(bool(image));
    _detail->setHidden(bool(image));
  }

  void updateCloseSymbol() {
    const auto configuration = UIImageSymbolConfiguration::configurationWithPointSize(
        17, UIImageSymbolWeight::medium, UIImageSymbolScale::large);
    const auto traits = traitCollection();
    setIconImage(UIImage::systemImageNamed("xmark", configuration,
                                          traits ? traits->displayScale() : 1));
  }

  static void line(UIBezierPath &path, NXPoint from, NXPoint to) {
    path.moveToPoint(from);
    path.addLineToPoint(to);
  }

  std::shared_ptr<UIImageView> _image;
  std::shared_ptr<CAShapeLayer> _outline, _detail;
  Shape _shape;
};

bool UISearchBarDelegate::searchBarShouldChangeTextInRanges(
    const std::shared_ptr<UISearchBar> &bar,
    const std::vector<UISearchBarTextRange> &ranges, const std::string &text) {
  if (ranges.empty())
    return true;
  auto first = ranges.front().location;
  auto last = first + ranges.front().length;
  for (const auto &range : ranges) {
    first = std::min(first, range.location);
    last = std::max(last, range.location + range.length);
  }
  return searchBarShouldChangeTextInRange(bar, {first, last - first}, text);
}

UISearchBar::UISearchBar(NXRect frame)
    : UIView(frame), _glass(new_shared<GlassContainerView>()),
      _background(new_shared<UIControl>()), _barBackground(new_shared<UIImageView>()),
      _fieldBackground(new_shared<UIImageView>()), _scopeBackground(new_shared<UIImageView>()),
      _promptLabel(new_shared<UILabel>()), _scope(new_shared<UISegmentedControl>()) {
  const auto weak = weak_from_base<UISearchBar>();
  _textField = new_shared<SearchTextField>(weak);
  _clear = new_shared<SearchAccessoryControl>(weak);
  _bookmark = new_shared<SearchAccessoryControl>(weak);
  _results = new_shared<SearchAccessoryControl>(weak);

  for (const auto &image : {_barBackground, _fieldBackground, _scopeBackground}) {
    image->setContentMode(UIViewContentMode::scaleToFill);
    image->setUserInteractionEnabled(false);
  }
  _promptLabel->setFont(UIFont::systemFontOfSize(14));
  _promptLabel->setTextAlignment(NSTextAlignment::center);
  _promptLabel->setUserInteractionEnabled(false);
  addSubview(_barBackground);
  addSubview(_promptLabel);
  addSubview(_scopeBackground);

  UIGlassContainerEffect grouping;
  grouping.setSpacing(12);
  _glass->setEffect(grouping);
  addSubview(_glass);
  addSubview(_scope);
  const auto content = _glass->contentView();

  _background->setCornerConfiguration(UICornerConfiguration::capsule());
  _background->setClipsToBounds(true);
  UIGlassEffect material;
  material.setInteractive(true);
  _fieldGlass = new_shared<BackdropEffectView>(material);
  _fieldGlass->setCornerConfiguration(UICornerConfiguration::capsule());
  Internal::BackdropInteractionAccess::setBackdropOpacity(*_fieldGlass, 0);
  content->addSubview(_fieldGlass);
  _fieldGlass->addSubview(_background);
  _background->addSubview(_fieldBackground);
  _textField->setFont(UIFont::systemFontOfSize(17, UIFontWeightMedium));
  _textField->setAutocapitalizationType(UITextAutocapitalizationType::none);
  _background->addSubview(_textField);

  _icons = {new_shared<IconView>(IconView::Shape::search), new_shared<IconView>(IconView::Shape::clear),
            new_shared<IconView>(IconView::Shape::bookmark), new_shared<IconView>(IconView::Shape::results)};
  _background->addSubview(_icons[0]);
  const std::array accessories{_clear, _bookmark, _results};
  for (unsigned index = 0; index != accessories.size(); ++index) {
    accessories[index]->addSubview(_icons[index + 1]);
    _background->addSubview(accessories[index]);
  }

  auto configuration = UIButtonConfiguration::glassButtonConfiguration();
  configuration.setCornerStyle(UIButtonConfigurationCornerStyle::capsule);
  configuration.setContentInsets({0, 0, 0, 0});
  _cancel = UIButton::buttonWithConfiguration(configuration);
  _cancel->setAlpha(0);
  _cancelGlyph = new_shared<IconView>(IconView::Shape::close);
  _cancelGlyph->setInk(UIColor::label);
  // Let UIButton center the glyph and render it within the deforming glass.
  _cancel->setContentView(_cancelGlyph);
  content->addSubview(_cancel);

  _background->addAction(UIAction("", [weak] {
    if (const auto bar = weak.lock())
      bar->becomeFirstResponder();
  }), UIControlEvent::primaryActionTriggered);
  _clear->addAction(UIAction("", [weak] {
    if (const auto bar = weak.lock(); bar && bar->isEnabled() && bar->_textField->hasText()) {
      const auto field = std::static_pointer_cast<SearchTextField>(bar->_textField);
      if (field->approve({0, field->text().size()}, "")) {
        field->setText("");
        field->sendActions(UIControlEvent::editingChanged);
      }
    }
  }), UIControlEvent::primaryActionTriggered);
  _cancel->addAction(UIAction("", [weak] {
    if (const auto bar = weak.lock())
      if (const auto observer = bar->delegate.lock())
        observer->searchBarCancelButtonClicked(bar);
  }), UIControlEvent::primaryActionTriggered);
  _bookmark->addAction(UIAction("", [weak] {
    if (const auto bar = weak.lock())
      if (const auto observer = bar->delegate.lock())
        observer->searchBarBookmarkButtonClicked(bar);
  }), UIControlEvent::primaryActionTriggered);
  _results->addAction(UIAction("", [weak] {
    if (const auto bar = weak.lock())
      if (const auto observer = bar->delegate.lock())
        observer->searchBarResultsListButtonClicked(bar);
  }), UIControlEvent::primaryActionTriggered);
  _scope->addAction(UIAction("", [weak] {
    if (const auto bar = weak.lock())
      if (const auto observer = bar->delegate.lock())
        observer->searchBarSelectedScopeButtonIndexDidChange(bar, bar->selectedScopeButtonIndex());
  }), UIControlEvent::valueChanged);
  _textField->addAction(UIAction("", [weak] {
    if (const auto bar = weak.lock()) {
      bar->setNeedsLayout();
      if (const auto observer = bar->delegate.lock())
        observer->searchBarTextDidChange(bar, bar->text());
    }
  }), UIControlEvent::editingChanged);
  _textField->addAction(UIAction("", [weak] {
    if (const auto bar = weak.lock()) {
      bar->setNeedsLayout();
      if (const auto observer = bar->delegate.lock())
        observer->searchBarTextDidBeginEditing(bar);
    }
  }), UIControlEvent::editingDidBegin);
  _textField->addAction(UIAction("", [weak] {
    if (const auto bar = weak.lock()) {
      bar->setNeedsLayout();
      if (const auto observer = bar->delegate.lock())
        observer->searchBarTextDidEndEditing(bar);
    }
  }), UIControlEvent::editingDidEnd);
  _textField->addAction(UIAction("", [weak] {
    if (const auto bar = weak.lock())
      if (const auto observer = bar->delegate.lock())
        observer->searchBarSearchButtonClicked(bar);
  }), UIControlEvent::editingDidEndOnExit);
}

void UISearchBar::setPlaceholder(std::string value) {
  UITextAttributes attributes;
  attributes.foregroundColor = _barStyle == UIBarStyle::default_
      ? placeholderInk : UIColor::white.withAlphaComponent(.35);
  _textField->setAttributedPlaceholder(NSAttributedString(std::move(value), attributes));
}

void UISearchBar::setText(std::string value) {
  _textField->setText(std::move(value));
  setNeedsLayout();
}

void UISearchBar::setPrompt(std::string value) {
  _prompt = std::move(value);
  _promptLabel->setText(_prompt);
  setNeedsLayout();
}

void UISearchBar::setBarStyle(UIBarStyle value) {
  if (_barStyle == value)
    return;
  _barStyle = value;
  const bool dark = _barStyle != UIBarStyle::default_;
  _textField->setTextColor(dark ? UIColor::white : UIColor::label);
  const auto currentPlaceholder = placeholder();
  if (!currentPlaceholder.empty())
    setPlaceholder(currentPlaceholder);
  _cancelGlyph->setInk(dark ? UIColor::white : UIColor::label);
  setNeedsLayout();
}

UIBarPosition UISearchBar::barPosition() const {
  if (const auto observer = delegate.lock()) {
    const auto bar = const_cast<UISearchBar *>(this)->shared_from_base<UIView>();
    const auto position = observer->positionForBar(bar);
    if (position != UIBarPosition::any)
      return position;
  }
  return navigationHost(*this) ? UIBarPosition::top : UIBarPosition::any;
}

void UISearchBar::setSearchBarStyle(UISearchBarStyle value) {
  _searchBarStyle = value;
  setNeedsLayout();
}

void UISearchBar::setBarTintColor(std::optional<UIColor> value) {
  _barTintColor = std::move(value);
  setNeedsLayout();
}

bool UISearchBar::isTranslucent() const {
  if (_barStyle == UIBarStyle::blackTranslucent)
    return true;
  if (_translucent)
    return *_translucent;
  const auto image = effectiveBarBackground();
  return !image || !image->cgImage() || !image->cgImage()->pointee ||
         !image->cgImage()->pointee->isOpaque();
}

void UISearchBar::setTranslucent(bool value) {
  _translucent = value;
  setNeedsLayout();
}

void UISearchBar::setEnabled(bool value) {
  if (_enabled == value)
    return;
  _enabled = value;
  for (const auto &control : std::array<std::shared_ptr<UIControl>, 7>{
           _background, _textField, _clear, _bookmark, _results, _cancel, _scope})
    control->setEnabled(value);
  setNeedsLayout();
}

bool UISearchBar::becomeFirstResponder() {
  return canBecomeFirstResponder() && _textField->becomeFirstResponder();
}

bool UISearchBar::resignFirstResponder() {
  return _textField->resignFirstResponder();
}

void UISearchBar::setShowsBookmarkButton(bool value) {
  _showsBookmark = value;
  setNeedsLayout();
}

void UISearchBar::setShowsSearchResultsButton(bool value) {
  _showsResults = value;
  setNeedsLayout();
}

void UISearchBar::setSearchResultsButtonSelected(bool value) {
  _resultsSelected = value;
  _results->setSelected(value);
  setNeedsLayout();
}

void UISearchBar::setShowsCancelButton(bool value, bool animated) {
  if (const auto owner = _controller.lock())
    owner->setAutomaticallyShowsCancelButton(false);
  setCancelPresentation(value, animated);
}

void UISearchBar::setCancelPresentation(bool value, bool animated) {
  if (_showsCancel == value)
    return;
  _showsCancel = value;
  updatePresentation(animated);
}

void UISearchBar::setScopeButtonTitles(std::vector<std::string> titles) {
  if (_scopeTitles == titles)
    return;
  const auto previous = selectedScopeButtonIndex();
  _scopeTitles = std::move(titles);
  _scope->removeAllSegments();
  for (std::size_t index = 0; index < _scopeTitles.size(); ++index)
    _scope->insertSegmentWithTitle(_scopeTitles[index], int(index));
  if (!_scopeTitles.empty())
    _scope->setSelectedSegmentIndex(std::clamp(previous, 0, int(_scopeTitles.size()) - 1));
  setNeedsLayout();
}

int UISearchBar::selectedScopeButtonIndex() const {
  return std::max(0, _scope->selectedSegmentIndex());
}

void UISearchBar::setSelectedScopeButtonIndex(int index) {
  if (index >= 0 && std::size_t(index) < _scopeTitles.size())
    _scope->setSelectedSegmentIndex(index);
}

void UISearchBar::setShowsScopeBar(bool value, bool animated) {
  if (const auto owner = _controller.lock())
    owner->setAutomaticallyShowsScopeBar(false);
  setScopePresentation(value, animated);
}

void UISearchBar::setScopePresentation(bool value, bool animated) {
  if (_showsScope == value)
    return;
  _showsScope = value;
  updatePresentation(animated);
}

void UISearchBar::updatePresentation(bool animated) {
  setNeedsLayout();
  if (animated && window())
    UIView::animate(.25, 0, UIViewAnimationOptions(beginFromCurrentState | allowUserInteraction), [this] {
      layoutIfNeeded();
    });
}

void UISearchBar::setBackgroundImage(std::shared_ptr<UIImage> image) {
  _barImage = std::move(image);
  setNeedsLayout();
}

void UISearchBar::setBackgroundImage(std::shared_ptr<UIImage> image, UIBarPosition position,
                                      UIBarMetrics metrics) {
  storeOverride(_barImages, std::pair{position, metrics}, std::move(image));
  setNeedsLayout();
}

std::shared_ptr<UIImage> UISearchBar::backgroundImageForBarPosition(UIBarPosition position,
                                                                     UIBarMetrics metrics) const {
  return findOverride(_barImages, std::pair{position, metrics});
}

std::shared_ptr<UIImage> UISearchBar::effectiveBarBackground() const {
  const auto traits = traitCollection();
  const bool compact = traits && traits->verticalSizeClass() == UIUserInterfaceSizeClass::compact;
  const auto base = compact ? UIBarMetrics::compact : UIBarMetrics::defaultMetrics;
  const auto metrics = _prompt.empty() ? base :
      (compact ? UIBarMetrics::compactPrompt : UIBarMetrics::defaultPrompt);
  const auto position = barPosition();
  for (const auto key : {std::pair{position, metrics}, std::pair{UIBarPosition::any, metrics},
                         std::pair{position, base}, std::pair{UIBarPosition::any, base}})
    if (const auto image = findOverride(_barImages, key))
      return image;
  return _barImage;
}

void UISearchBar::setScopeBarBackgroundImage(std::shared_ptr<UIImage> image) {
  _scopeImage = std::move(image);
  setNeedsLayout();
}

void UISearchBar::setSearchFieldBackgroundImage(std::shared_ptr<UIImage> image,
                                                UIControlState state) {
  if (state != UIControlState::normal && state != UIControlState::disabled)
    return;
  storeOverride(_fieldImages, state, std::move(image));
  setNeedsLayout();
}

std::shared_ptr<UIImage> UISearchBar::searchFieldBackgroundImageForState(UIControlState state) const {
  return findOverride(_fieldImages, state);
}

void UISearchBar::setImage(std::shared_ptr<UIImage> image, UISearchBarIcon icon,
                             UIControlState state) {
  storeOverride(_iconImages, std::pair{icon, state}, std::move(image));
  setNeedsLayout();
}

std::shared_ptr<UIImage> UISearchBar::imageForSearchBarIcon(UISearchBarIcon icon,
                                                            UIControlState state) const {
  return findOverride(_iconImages, std::pair{icon, state});
}

void UISearchBar::setScopeBarButtonBackgroundImage(std::shared_ptr<UIImage> image,
                                                   UIControlState state) {
  _scope->setBackgroundImage(std::move(image), state, UIBarMetrics::defaultMetrics);
}

std::shared_ptr<UIImage> UISearchBar::scopeBarButtonBackgroundImageForState(UIControlState state) const {
  return _scope->backgroundImageForState(state, UIBarMetrics::defaultMetrics);
}

void UISearchBar::setScopeBarButtonDividerImage(std::shared_ptr<UIImage> image,
                                                UIControlState left, UIControlState right) {
  _scope->setDividerImage(std::move(image), left, right, UIBarMetrics::defaultMetrics);
}

std::shared_ptr<UIImage> UISearchBar::scopeBarButtonDividerImageForLeftSegmentState(
    UIControlState left, UIControlState right) const {
  return _scope->dividerImageForLeftSegmentState(left, right, UIBarMetrics::defaultMetrics);
}

void UISearchBar::setScopeBarButtonTitleTextAttributes(std::optional<UITextAttributes> attributes,
                                                        UIControlState state) {
  _scope->setTitleTextAttributes(std::move(attributes), state);
}

std::optional<UITextAttributes> UISearchBar::scopeBarButtonTitleTextAttributesForState(
    UIControlState state) const {
  return _scope->titleTextAttributesForState(state);
}

void UISearchBar::setSearchFieldBackgroundPositionAdjustment(UIOffset adjustment) {
  if (!validOffset(adjustment))
    return;
  _fieldOffset = adjustment;
  setNeedsLayout();
}

void UISearchBar::setSearchTextPositionAdjustment(UIOffset adjustment) {
  if (!validOffset(adjustment))
    return;
  _textOffset = adjustment;
  setNeedsLayout();
}

UIOffset UISearchBar::positionAdjustmentForSearchBarIcon(UISearchBarIcon icon) const {
  const auto position = _iconOffsets.find(icon);
  return position == _iconOffsets.end() ? UIOffset{} : position->second;
}

void UISearchBar::setPositionAdjustment(UIOffset adjustment, UISearchBarIcon icon) {
  if (!validOffset(adjustment))
    return;
  _iconOffsets.insert_or_assign(icon, adjustment);
  setNeedsLayout();
}

NXSize UISearchBar::sizeThatFits(NXSize size) {
  const bool inNavigation = !_controller.expired() || navigationHost(*this);
  const auto promptHeight = _prompt.empty() ? 0.f : promptRowHeight;
  const auto scopeHeight = _showsScope && _scopeTitles.size() > 1 ? scopeRowHeight : 0.f;
  return {size.width, (inNavigation ? navigationSearchRowHeight : standaloneSearchRowHeight) +
                       promptHeight + scopeHeight};
}

void UISearchBar::layoutSubviews() {
  UIView::layoutSubviews();
  const auto bar = navigationHost(*this);
  const auto safe = bar ? bar->safeAreaInsets() : safeAreaInsets();
  const auto safeWidth = bounds().width() - safe.left - safe.right;
  const auto traits = traitCollection();
  // Wide portrait chrome has a larger edge margin. Compact-height and
  // standalone rows keep their existing safe-area-relative margins.
  const bool wideNavigationRow = safeWidth >= wideNavigationSearchWidth && traits &&
      traits->verticalSizeClass() != UIUserInterfaceSizeClass::compact;
  const auto margin = bar ? (wideNavigationRow ? 20.f : 16.f) : 8.f;
  const auto navigationMargins = bar ? bar->layoutMargins() : UIEdgeInsets{};
  const auto leadingInset = std::max(safe.left + margin, navigationMargins.left);
  const auto trailingInset = std::max(safe.right + margin, navigationMargins.right);
  const auto width = std::max(0.f, bounds().width() - leadingInset - trailingInset);
  const auto cancelButtonWidth = std::min(width, fieldHeight);
  const auto cancelSpace = _showsCancel ? std::min(width, cancelButtonWidth + closeButtonGap) : 0.f;
  const auto availableHeight = std::max(0.f, bounds().height());
  const auto promptHeight = _prompt.empty() ? 0.f : std::min(availableHeight, promptRowHeight);
  const auto scopeVisible = _showsScope && _scopeTitles.size() > 1;
  const auto expectedRowHeight = bar || !_controller.expired() ? navigationSearchRowHeight : standaloneSearchRowHeight;
  const auto scopeHeight = scopeVisible
      ? std::clamp(availableHeight - promptHeight - expectedRowHeight, 0.f, scopeRowHeight) : 0.f;
  const auto rowHeight = availableHeight - promptHeight - scopeHeight;
  const auto visibleFraction = bar ? std::min(1.f, rowHeight / navigationSearchRowHeight) : 1.f;
  const auto visibleFieldHeight = std::min(rowHeight, fieldHeight * visibleFraction);
  const auto contentAlpha = std::max(0.f, 2 * visibleFraction - 1);
  const auto x = leadingInset;
  const auto y = promptHeight + (bar ? 0.f : (rowHeight - visibleFieldHeight) / 2);
  const auto fieldWidth = width - cancelSpace;

  const auto barImage = effectiveBarBackground();
  const bool dark = _barStyle != UIBarStyle::default_;
  const auto backing = _barTintColor.value_or(dark ? UIColor::black : UIColor::systemBackground);
  const auto hasBarFill = _barTintColor || !isTranslucent() || dark || (!bar && _searchBarStyle != UISearchBarStyle::minimal);
  _barBackground->setFrame(bounds());
  _barBackground->setImage(barImage);
  _barBackground->setBackgroundColor(hasBarFill ? backing : UIColor::clear);
  _barBackground->setAlpha(barImage && _translucent.value_or(false) ? .88 : 1);
  _promptLabel->setHidden(promptHeight <= 0);
  _promptLabel->setFrame({x, 0, width, promptHeight});
  _promptLabel->setTextColor(dark ? UIColor::white : UIColor::label);
  _scopeBackground->setFrame({0, availableHeight - scopeHeight, bounds().width(), scopeHeight});
  _scopeBackground->setImage(_scopeImage);
  _scopeBackground->setHidden(scopeHeight <= 0 || !_scopeImage);
  const auto actualScopeHeight = std::min(32.f, scopeHeight);
  _scope->setFrame({x, availableHeight - (scopeHeight + actualScopeHeight) / 2, width, actualScopeHeight});
  _scope->setHidden(scopeHeight <= 0);

  _glass->setFrame(bounds());
  const NXRect fieldFrame{x + _fieldOffset.horizontal, y + _fieldOffset.vertical, fieldWidth, visibleFieldHeight};
  _fieldGlass->setFrame(fieldFrame);
  auto fieldImage = searchFieldBackgroundImageForState(_enabled ? UIControlState::normal : UIControlState::disabled);
  if (!fieldImage && !_enabled)
    fieldImage = searchFieldBackgroundImageForState(UIControlState::normal);
  const auto standaloneGlass = !bar && !dark;
  const auto glassVisible = _enabled && !fieldImage && (_showsCancel || standaloneGlass);
  Internal::BackdropInteractionAccess::setBackdropOpacity(*_fieldGlass, glassVisible ? 1 : 0);
  _background->setHidden(visibleFieldHeight <= 0 || fieldWidth <= 0);
  _background->setFrame(_fieldGlass->bounds());
  const auto fill = _enabled
      ? (dark ? UIColor::darkGray : UIColor::tertiarySystemFill)
      : (dark ? UIColor::white.withAlphaComponent(.06f) : disabledFieldFill);
  _background->setBackgroundColor(glassVisible || fieldImage ? UIColor::clear : fill);
  _fieldBackground->setFrame(_background->bounds());
  _fieldBackground->setImage(fieldImage);

  const auto centerY = visibleFieldHeight / 2;
  const auto textY = centerY - fieldHeight / 2;
  const auto disabledAlpha = _enabled ? 1.f : .36f;
  const bool hasClear = _textField->hasText() && !_showsResults;
  const bool hasBookmark = _showsBookmark && !_showsResults && !hasClear;
  const std::array controls{_clear, _bookmark, _results};
  const std::array visible{hasClear, hasBookmark, _showsResults};
  const auto stateFor = [&](UISearchBarIcon icon) {
    if (icon == UISearchBarIcon::search)
      return _enabled ? UIControlState::normal : UIControlState::disabled;
    return controls[static_cast<unsigned>(icon) - 1]->state();
  };
  const auto iconImage = [&](UISearchBarIcon icon) {
    if (const auto image = imageForSearchBarIcon(icon, stateFor(icon)))
      return image;
    return imageForSearchBarIcon(icon, UIControlState::normal);
  };
  const auto searchIcon = UISearchBarIcon::search;
  const auto leadingOffset = positionAdjustmentForSearchBarIcon(searchIcon);
  const auto primaryInk = dark ? UIColor::white : UIColor::label;
  _icons[0]->applyAppearance(iconImage(searchIcon), primaryInk);
  _icons[0]->setFrame({inlineIconLeading + leadingOffset.horizontal,
                      centerY - inlineIconWidth / 2 + leadingOffset.vertical, inlineIconWidth, inlineIconWidth});
  _icons[0]->setAlpha(contentAlpha * disabledAlpha);
  const auto accessoryWidth = std::min(accessoryHitWidth, std::max(0.f, fieldWidth - inlineIconTrailing));
  for (unsigned index = 0; index != controls.size(); ++index) {
    const auto icon = static_cast<UISearchBarIcon>(index + 1);
    const auto adjustment = positionAdjustmentForSearchBarIcon(icon);
    const auto right = std::max(0.f, fieldWidth - inlineIconTrailing);
    controls[index]->setFrame({std::max(0.f, right - accessoryWidth), 0, accessoryWidth, visibleFieldHeight});
    controls[index]->setHidden(!visible[index] || accessoryWidth <= 0);
    controls[index]->setAlpha(contentAlpha * disabledAlpha);
    const auto color = icon == UISearchBarIcon::resultsList && _resultsSelected ? tintColor() : primaryInk;
    _icons[index + 1]->applyAppearance(iconImage(icon), color);
    const auto opticalShift = icon == UISearchBarIcon::clear ? clearGlyphOpticalShift : 0.f;
    _icons[index + 1]->setFrame({(accessoryWidth - 20) / 2 + adjustment.horizontal + opticalShift,
                                 centerY - 10 + adjustment.vertical, 20, 20});
  }

  const auto leading = inlineIconLeading + inlineIconWidth + inlineIconGap;
  const auto trailing = inlineIconTrailing + ((hasClear || hasBookmark || _showsResults) ? accessoryWidth : 0);
  _textField->setFrame({leading + _textOffset.horizontal, textY + _textOffset.vertical,
                       std::max(0.f, fieldWidth - leading - trailing), fieldHeight});
  _textField->setAlpha(contentAlpha * disabledAlpha);
  _cancel->setAlpha(_showsCancel ? contentAlpha * disabledAlpha : 0.f);
  const auto cancelX = x + width + (_showsCancel ? -cancelButtonWidth : closeButtonGap);
  _cancel->setFrame({cancelX, y, cancelButtonWidth, visibleFieldHeight});
  const auto cancelEmphasized = _textField->isEditing() || !_controller.expired();
  _cancelGlyph->setAlpha(cancelEmphasized ? 1.f : .28f);
}

void UISearchBar::tintColorDidChange() {
  UIView::tintColorDidChange();
  setNeedsLayout();
}

bool UISearchBar::applyXMLAttribute(const std::string &name,
                                    const std::string &value) {
  if (UIView::applyXMLAttribute(name, value))
    return true;
  if (name == "placeholder") {
    setPlaceholder(value);
    return true;
  }
  if (name == "text") {
    setText(value);
    return true;
  }
  if (name == "prompt") {
    setPrompt(value);
    return true;
  }
  const auto flag = value == "true" || value == "1";
  if (name == "enabled")
    setEnabled(flag);
  else if (name == "showsCancelButton")
    setShowsCancelButton(flag);
  else if (name == "showsBookmarkButton")
    setShowsBookmarkButton(flag);
  else if (name == "showsSearchResultsButton")
    setShowsSearchResultsButton(flag);
  else if (name == "showsScopeBar")
    setShowsScopeBar(flag);
  else
    return false;
  return true;
}
class UISearchController::SearchDelegate : public UISearchBarDelegate {
public:
  explicit SearchDelegate(std::weak_ptr<UISearchController> owner)
      : owner(std::move(owner)) {}
  std::weak_ptr<UISearchController> owner;
  void
  searchBarTextDidBeginEditing(const std::shared_ptr<UISearchBar> &) override {
    if (auto c = owner.lock())
      c->setActive(true);
  }
  void searchBarTextDidChange(const std::shared_ptr<UISearchBar> &,
                              const std::string &) override {
    if (auto c = owner.lock())
      if (auto updater = c->searchResultsUpdater.lock())
        updater->updateSearchResultsForSearchController(c);
  }
  void
  searchBarCancelButtonClicked(const std::shared_ptr<UISearchBar> &) override {
    if (auto c = owner.lock())
      c->setActive(false);
  }
};
UISearchController::UISearchController()
    : _searchBar(new_shared<UISearchBar>()) {
  _searchDelegate =
      std::make_shared<SearchDelegate>(weak_from_base<UISearchController>());
  _searchBar->delegate = _searchDelegate;
  _searchBar->_controller = weak_from_base<UISearchController>();
}
void UISearchController::setActive(bool active) {
  if (active == _active)
    return;
  auto observer = delegate.lock();
  auto self = shared_from_base<UISearchController>();
  if (observer) {
    if (active)
      observer->willPresentSearchController(self);
    else
      observer->willDismissSearchController(self);
  }
  _active = active;
  if (!active) {
    _searchBar->setText("");
    _searchBar->resignFirstResponder();
  }
  const auto changePresentation = [&] {
#ifdef PLATFORM_IOS
    if (active && _searchBar->searchTextField()->isFirstResponder())
      Internal::PresentationViewAccess::paceKeyboardTransition();
#endif
    if (_automaticallyShowsCancelButton)
      _searchBar->setCancelPresentation(active, false);
    if (_automaticallyShowsScopeBar)
      _searchBar->setScopePresentation(active, false);
    const auto bar = std::dynamic_pointer_cast<UINavigationBar>(_searchBar->superview().lock());
    if (bar)
      Internal::NavigationBarAccess::updateSearchPresentation(*bar, *_searchBar);
    else
      _searchBar->layoutIfNeeded();
  };
  if (_searchBar->window()) {
    const auto duration = active ? .22 : .26;
    UIView::animate(duration, 0, UIViewAnimationOptions(curveEaseOut | beginFromCurrentState |
                   allowUserInteraction | preferredFramesPerSecond120), changePresentation, [](bool) {});
  } else {
    changePresentation();
  }
  if (observer) {
    if (active)
      observer->didPresentSearchController(self);
    else
      observer->didDismissSearchController(self);
  }
}
} // namespace NXKit
