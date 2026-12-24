#include "KeyboardOcclusion.hpp"
#include <UIWindow.h>
#include <vector>
#include <SkiaCtx.h>
#include <UILabel.h>
#include <UILayoutGuide.h>
#include <UIView.h>
#include <algorithm>
namespace NXKit {
struct UILayoutGuide::KeyboardState {
  NXFloat overlap = 0;
  std::shared_ptr<void> subscription;
  std::weak_ptr<UIWindow> window;
  std::vector<std::weak_ptr<UIView>> clients;
};

void UILayoutGuide::updateKeyboard(NXFloat overlap, double duration) {
  const auto owner = _view.lock();
  if (!owner || !_keyboard || _keyboard->overlap == overlap) return;
  _keyboard->overlap = overlap;
  auto layout = [&] {
    owner->setNeedsLayout();
    std::erase_if(_keyboard->clients, [&](const auto& weak) {
      auto client = weak.lock();
      if (!client || client->window() != owner) return true;
      client->setNeedsLayout();
      return false;
    });
    owner->layoutIfNeeded();
  };
  if (duration > 0)
    UIView::animate(duration, 0, UIViewAnimationOptions(beginFromCurrentState | allowUserInteraction), layout);
  else
    layout();
}

std::shared_ptr<UILayoutGuide> UIView::keyboardLayoutGuide() {
  if (!_keyboardGuide) {
    _keyboardGuide = std::shared_ptr<UILayoutGuide>(new UILayoutGuide(shared_from_this(), false));
    _keyboardGuide->_identifier = "UIViewKeyboardLayoutGuide";
    _keyboardGuide->_keyboard = std::make_shared<UILayoutGuide::KeyboardState>();
    if (dynamic_cast<UIWindow*>(this)) {
      _keyboardGuide->_keyboard->subscription = Internal::observeKeyboard(
          [weak = std::weak_ptr(_keyboardGuide)](NXFloat overlap, double duration) {
            if (auto guide = weak.lock()) guide->updateKeyboard(overlap, duration);
          }, true);
    }
  }
  return _keyboardGuide;
}

NXRect UILayoutGuide::layoutFrame() const {
  auto view = _view.lock();
  if (!view)
    return {};
  const auto bounds = view->bounds();
  const auto insets = _margins ? view->layoutMargins() : view->safeAreaInsets();
  if (_keyboard) {
    NXFloat bottom = insets.bottom;
    if (auto window = view->window()) {
      auto& state = *window->keyboardLayoutGuide()->_keyboard;
      if (view != window && _keyboard->window.lock() != window) {
        _keyboard->window = window;
        state.clients.push_back(view);
      }
      if (state.overlap > 0) {
        // Map the keyboard edge through the actual sheet scale and scroll bounds.
        NXPoint point{window->bounds().midX(), window->bounds().maxY() - state.overlap};
        std::vector<std::shared_ptr<UIView>> path;
        for (auto v = view; v && v != window; v = v->superview().lock()) path.push_back(v);
        for (auto i = path.rbegin(); i != path.rend(); ++i) {
          const auto& v = *i;
          const auto box = v->bounds();
          const auto anchor = v->layer()->anchorPoint();
          const auto inverse = v->transform().inverted();
          if (!inverse) break;
          point = (point - v->layer()->position()).applying(*inverse) + box.origin +
                  NXPoint{box.width() * anchor.x, box.height() * anchor.y};
        }
        bottom = std::max(bottom, bounds.maxY() - point.y);
      }
    }
    bottom = std::clamp(bottom, 0.f, std::max(0.f, bounds.height()));
    return {bounds.minX(), bounds.maxY() - bottom, bounds.width(), bottom};
  }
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
