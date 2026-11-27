#include <SkiaCtx.h>
#include <UILabel.h>
#include <UILayoutGuide.h>
#include <UIView.h>
#include <algorithm>
namespace NXKit {
NXRect UILayoutGuide::layoutFrame() const {
  auto view = _view.lock();
  if (!view)
    return {};
  const auto bounds = view->bounds();
  const auto insets = _margins ? view->layoutMargins() : view->safeAreaInsets();
  // NXRect::insetBy historically expands positive insets; guide geometry
  // follows UIKit's inward edge semantics without changing that legacy API.
  NXRect result{bounds.minX() + insets.left, bounds.minY() + insets.top,
                std::max(0.f, bounds.width() - insets.left - insets.right),
                std::max(0.f, bounds.height() - insets.top - insets.bottom)};
  if (_readable && SkiaCtx::main()) {
    // Initial portable readable-width policy: at most 80 measured body
    // characters, centered inside the live margin guide. Dynamic Type and
    // the platform typography policy remain incomplete.
    auto measure = new_shared<UILabel>();
    measure->setFont(UIFont::systemFontOfSize(17));
    measure->setText("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ");
    const auto preferred = measure->sizeThatFits({10000, 1000}).width / 52 * 80;
    if (preferred > 0 && result.width() > preferred) {
      result.origin.x += (result.width() - preferred) / 2;
      result.size.width = preferred;
    }
  }
  return result;
}
std::shared_ptr<UILayoutGuide> UIView::layoutMarginsGuide() {
  if (!_marginGuide)
    _marginGuide = std::shared_ptr<UILayoutGuide>(
        new UILayoutGuide(shared_from_this(), true));
  return _marginGuide;
}
std::shared_ptr<UILayoutGuide> UIView::safeAreaLayoutGuide() {
  if (!_safeGuide)
    _safeGuide = std::shared_ptr<UILayoutGuide>(
        new UILayoutGuide(shared_from_this(), false));
  return _safeGuide;
}
} // namespace NXKit

std::shared_ptr<NXKit::UILayoutGuide> NXKit::UIView::readableContentGuide() {
  if (!_readableGuide)
    _readableGuide = std::shared_ptr<UILayoutGuide>(
        new UILayoutGuide(shared_from_this(), true, true));
  return _readableGuide;
}
