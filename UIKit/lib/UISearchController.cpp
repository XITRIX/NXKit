#include <BackdropEffectView.h>
#include <GlassContainerView.h>
#include <UIButton.h>
#include <UICornerConfiguration.h>
#include <UINavigationBar.h>
#include <UISearchController.h>
#include "BackdropInteractionAccess.hpp"
#include "UINavigationBarInternal.hpp"
namespace NXKit {
namespace {
constexpr NXFloat expandedSearchRowHeight = 54;
constexpr NXFloat expandedFieldHeight = 44;
constexpr NXFloat closeButtonGap = 11;
}

UISearchBar::UISearchBar()
    : _glass(new_shared<GlassContainerView>()), _background(new_shared<UIControl>()),
      _textField(new_shared<UITextField>()),
      _magnifier(new_shared<UIImageView>()), _clear(new_shared<UIControl>()) {
  UIGlassContainerEffect grouping;
  grouping.setSpacing(12);
  _glass->setEffect(grouping);
  addSubview(_glass);
  const auto content = _glass->contentView();

  _background->setBackgroundColor(UIColor::tertiarySystemFill);
  _background->setCornerConfiguration(UICornerConfiguration::capsule());
  _background->setClipsToBounds(true);
  UIGlassEffect material;
  material.setInteractive(true);
  _fieldGlass = new_shared<BackdropEffectView>(material);
  _fieldGlass->setCornerConfiguration(UICornerConfiguration::capsule());
  Internal::BackdropInteractionAccess::setBackdropOpacity(*_fieldGlass, 0);
  content->addSubview(_fieldGlass);
  _fieldGlass->addSubview(_background);
  _textField->setFont(UIFont::systemFontOfSize(17));
  _background->addSubview(_textField);
  _magnifier->setContentMode(UIViewContentMode::scaleAspectFit);
  _magnifier->setUserInteractionEnabled(false);
  _magnifier->setTintColor(UIColor::label);
  _background->addSubview(_magnifier);
  auto clearImage = new_shared<UIImageView>(UIImage::systemImageNamed(
      "xmark.circle.fill", 17, 400,
      SkiaCtx::main() ? SkiaCtx::main()->getScaleFactor() : 1));
  clearImage->setContentMode(UIViewContentMode::scaleAspectFit);
  clearImage->setTintColor(UIColor::secondaryLabel);
  clearImage->setUserInteractionEnabled(false);
  _clear->addSubview(clearImage);
  _background->addSubview(_clear);
  auto configuration = UIButtonConfiguration::glassButtonConfiguration();
  configuration.setCornerStyle(UIButtonConfigurationCornerStyle::capsule);
  configuration.setBaseForegroundColor(UIColor::label);
  configuration.setImage(UIImage::systemImageNamed(
      "xmark", 22, 500, SkiaCtx::main() ? SkiaCtx::main()->getScaleFactor() : 1));
  _cancel = UIButton::buttonWithConfiguration(configuration);
  _cancel->setAlpha(0);
  content->addSubview(_cancel);
  const auto weak = weak_from_base<UISearchBar>();
  _background->addAction(UIAction("", [weak] {
    if (const auto bar = weak.lock())
      bar->becomeFirstResponder();
  }), UIControlEvent::primaryActionTriggered);
  _clear->addAction(UIAction("",
                             [weak] {
                               if (auto bar = weak.lock()) {
                                 bar->setText("");
                                 if (auto observer = bar->delegate.lock())
                                   observer->searchBarTextDidChange(bar, "");
                               }
                             }),
                    UIControlEvent::primaryActionTriggered);
  _cancel->addAction(UIAction("",
                              [weak] {
                                if (auto bar = weak.lock())
                                  if (auto observer = bar->delegate.lock())
                                    observer->searchBarCancelButtonClicked(bar);
                              }),
                     UIControlEvent::primaryActionTriggered);
  _textField->addAction(UIAction("",
                                 [weak] {
                                   if (auto bar = weak.lock()) {
                                     bar->setNeedsLayout();
                                     if (auto observer = bar->delegate.lock())
                                       observer->searchBarTextDidChange(
                                           bar, bar->text());
                                   }
                                 }),
                        UIControlEvent::editingChanged);
  _textField->addAction(UIAction("",
                                 [weak] {
                                   if (auto bar = weak.lock())
                                     if (auto observer = bar->delegate.lock())
                                       observer->searchBarTextDidBeginEditing(
                                           bar);
                                 }),
                        UIControlEvent::editingDidBegin);
  _textField->addAction(UIAction("",
                                 [weak] {
                                   if (auto bar = weak.lock())
                                     if (auto observer = bar->delegate.lock())
                                       observer->searchBarTextDidEndEditing(
                                           bar);
                                 }),
                        UIControlEvent::editingDidEnd);
  _textField->addAction(UIAction("",
                                 [weak] {
                                   if (auto bar = weak.lock())
                                     if (auto observer = bar->delegate.lock())
                                       observer->searchBarSearchButtonClicked(
                                           bar);
                                 }),
                        UIControlEvent::editingDidEndOnExit);
}
void UISearchBar::setPlaceholder(std::string value) {
  UITextAttributes attributes;
  attributes.foregroundColor = UIColor::secondaryLabel;
  _textField->setAttributedPlaceholder(
      NSAttributedString(std::move(value), attributes));
}
void UISearchBar::setText(std::string value) {
  _textField->setText(std::move(value));
  setNeedsLayout();
}
NXSize UISearchBar::sizeThatFits(NXSize size) {
  return {size.width, expandedSearchRowHeight};
}
void UISearchBar::layoutSubviews() {
  UIView::layoutSubviews();
  const auto parent = superview().lock();
  const auto transitionHost = parent ? parent->superview().lock() : nullptr;
  auto navigationBar = dynamic_cast<UINavigationBar*>(parent.get());
  if (!navigationBar)
    navigationBar = dynamic_cast<UINavigationBar*>(transitionHost.get());
  const auto safe = navigationBar ? navigationBar->safeAreaInsets() : safeAreaInsets();
  const NXFloat margin = 16;
  auto width =
      std::max(0.f, bounds().width() - safe.left - safe.right - 2 * margin);
  const auto cancelWidth = _showsCancel ? expandedFieldHeight + closeButtonGap : 0.f;
  const auto rowHeight = std::max(0.f, bounds().height());
  const auto visibleFraction = navigationBar
      ? std::min(1.f, rowHeight / expandedSearchRowHeight) : 1.f;
  // Consume field height and bottom padding together during navigation collapse.
  const auto fieldHeight = std::min(rowHeight, expandedFieldHeight * visibleFraction);
  const auto contentAlpha = std::max(0.f, 2 * visibleFraction - 1);
  const auto centerY = fieldHeight / 2;
  const auto textY = centerY - expandedFieldHeight / 2;
  _glass->setFrame(bounds());
  // Clip the field's contents inside the deforming surface. The glass itself
  // remains free to render its rim and join the close button's backdrop pass.
  const NXRect fieldFrame{safe.left + margin, 0,
                          std::max(0.f, width - cancelWidth), fieldHeight};
  _fieldGlass->setFrame(fieldFrame);
  Internal::BackdropInteractionAccess::setBackdropOpacity(*_fieldGlass, _showsCancel ? 1 : 0);
  _background->setHidden(fieldHeight == 0);
  _background->setFrame(_fieldGlass->bounds());
  _background->setBackgroundColor(_showsCancel ? UIColor::clear : UIColor::tertiarySystemFill);
  _magnifier->setImage(UIImage::systemImageNamed(
      "magnifyingglass", 17, 400,
      traitCollection() ? traitCollection()->displayScale() : 1));
  _magnifier->setFrame({12, centerY - 10, 20, 20});
  _magnifier->setAlpha(contentAlpha);
  const auto clearWidth = _textField->hasText() ? 28.f : 0.f;
  _clear->setHidden(clearWidth == 0);
  _clear->setAlpha(contentAlpha);
  _clear->setFrame({_background->bounds().width() - 36, centerY - 14, 28, 28});
  if (!_clear->subviews().empty())
    _clear->subviews().front()->setFrame(_clear->bounds());
  _textField->setFrame(
      {40, textY, std::max(0.f, _background->bounds().width() - 52 - clearWidth),
       expandedFieldHeight});
  _textField->setAlpha(contentAlpha);
  _cancel->setAlpha(_showsCancel ? contentAlpha : 0.f);
  _cancel->setFrame({safe.left + margin + width + closeButtonGap - cancelWidth,
                     0, expandedFieldHeight, fieldHeight});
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
  return false;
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
    _searchBar->setShowsCancelButton(active);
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
