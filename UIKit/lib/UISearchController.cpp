#include <UIButton.h>
#include <UICornerConfiguration.h>
#include <UISearchController.h>
namespace NXKit {
UISearchBar::UISearchBar()
    : _background(new_shared<UIView>()), _textField(new_shared<UITextField>()),
      _magnifier(new_shared<UIImageView>()), _clear(new_shared<UIControl>()),
      _cancel(new_shared<UIControl>()), _cancelLabel(new_shared<UILabel>()) {
  _background->setBackgroundColor(UIColor::tertiarySystemFill);
  _background->setCornerConfiguration(UICornerConfiguration::capsule());
  _background->setClipsToBounds(true);
  addSubview(_background);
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
  _cancelLabel->setText("Cancel");
  _cancelLabel->setTextColor(UIColor::tint);
  _cancelLabel->setUserInteractionEnabled(false);
  _cancel->addSubview(_cancelLabel);
  addSubview(_cancel);
  const auto weak = weak_from_base<UISearchBar>();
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
NXSize UISearchBar::sizeThatFits(NXSize size) { return {size.width, 54}; }
void UISearchBar::layoutSubviews() {
  UIView::layoutSubviews();
  const auto safe = safeAreaInsets();
  const NXFloat margin = 16;
  auto width =
      std::max(0.f, bounds().width() - safe.left - safe.right - 2 * margin);
  const auto cancelWidth =
      _showsCancel ? _cancelLabel->sizeThatFits({1000, 44}).width + 8 : 0;
  _background->setFrame(
      {safe.left + margin, 0, std::max(0.f, width - cancelWidth),
       std::min(44.f, std::max(0.f, bounds().height()))});
  _magnifier->setImage(UIImage::systemImageNamed(
      "magnifyingglass", 17, 400,
      traitCollection() ? traitCollection()->displayScale() : 1));
  _magnifier->setFrame({14, 12, 20, 20});
  const auto clearWidth = _textField->hasText() ? 28.f : 0.f;
  _clear->setHidden(clearWidth == 0);
  _clear->setFrame({_background->bounds().width() - 36, 8, 28, 28});
  if (!_clear->subviews().empty())
    _clear->subviews().front()->setFrame(_clear->bounds());
  _textField->setFrame(
      {40, 0, std::max(0.f, _background->bounds().width() - 52 - clearWidth),
       44});
  _cancel->setHidden(!_showsCancel || bounds().height() <= 0);
  _cancel->setFrame(
      {safe.left + margin + width - cancelWidth, 0, cancelWidth, 44});
  _cancelLabel->setFrame(_cancel->bounds());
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
  _searchBar->setShowsCancelButton(active, true);
  if (!active) {
    _searchBar->setText("");
    _searchBar->resignFirstResponder();
  }
  if (observer) {
    if (active)
      observer->didPresentSearchController(self);
    else
      observer->didDismissSearchController(self);
  }
}
} // namespace NXKit
