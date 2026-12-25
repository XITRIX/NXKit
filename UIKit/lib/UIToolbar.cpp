#include "BarItemAccess.hpp"
#include "PresentationViewAccess.hpp"
#include <BackdropEffectView.h>
#include <UIButton.h>
#include <UIGlassEffect.h>
#include <UIToolbar.h>
#include <UIMenu.h>
#include <algorithm>
#include <set>
#include <stdexcept>
#include <tuple>
using namespace NXKit;
namespace {
void applyItemAppearance(const UIBarButtonItem &item, UIView &control,
                         const std::shared_ptr<UIView> &capsule, UIColor tint) {
  control.setUserInteractionEnabled(item.isEnabled());
  control.setAlpha(item.isEnabled() ? 1 : .4f);
  const bool prominent = capsule && item.style() == UIBarButtonItemStyle::prominent;
  control.setTintColor(prominent ? std::optional{UIColor::white} : item.tintColor());
  if (capsule) {
    auto glass = std::static_pointer_cast<BackdropEffectView>(capsule);
    auto effect = *glass->glassEffect();
    const auto color = prominent ? std::optional{item.tintColor().value_or(tint)} : std::nullopt;
    if (effect.tintColor() != color) {
      effect.setTintColor(color);
      glass->setEffect(effect);
    }
  }
}

// Presentation state stays private: overflow does not replace public bar items.
class ToolbarOverflowButton : public UIButton {
public:
  struct Entry {
    const UIBarButtonItem *item;
    std::string title;
    std::shared_ptr<UIImage> image;
    std::shared_ptr<UIMenu> menu;
    bool enabled;
    bool operator==(const Entry &) const = default;
  };
  ToolbarOverflowButton()
      : UIButton(UIButtonConfiguration::plainButtonConfiguration()) {
    auto config = *configuration();
    config.setImage(UIImage::systemImageNamed("ellipsis"));
    config.setIndicator(UIButtonConfigurationIndicator::none);
    config.setContentInsets({0, 0, 0, 0});
    setConfiguration(config);
    setShowsMenuAsPrimaryAction(true);
  }
  NXSize sizeThatFits(NXSize) override { return {38, 38}; }
  std::vector<Entry> entries;
};

void updateOverflowMenu(
    const std::shared_ptr<ToolbarOverflowButton> &overflow,
    const std::vector<std::shared_ptr<UIBarButtonItem>> &items,
    const std::vector<std::shared_ptr<UIView>> &controls, size_t first) {
  std::vector<ToolbarOverflowButton::Entry> entries;
  std::vector<std::shared_ptr<UIMenuElement>> children;
  for (size_t i = first; i < items.size(); ++i) {
    if (!controls[i])
      continue;
    auto item = items[i];
    auto button = std::dynamic_pointer_cast<UIButton>(controls[i]);
    auto title = item->title();
    auto image = item->image();
    auto menu = item->menu();
    bool enabled = item->isEnabled();
    if (button) {
      if (title.empty())
        title = button->currentTitle();
      if (!image)
        image = button->currentImage();
      if (!menu && button->showsMenuAsPrimaryAction())
        menu = button->menu();
      enabled = enabled && button->isEnabled();
    } else
      enabled = false; // Arbitrary custom views have no portable activation API.
    entries.push_back({item.get(), title, image, menu, enabled});
    if (menu && enabled) {
      // Preserve menu leaf handlers, attributes and selection state. The button
      // owns a copy, so presenting overflow cannot reparent an app's menu.
      children.push_back(std::make_shared<UIMenu>(
          title, menu->children(), menu->options(), menu->identifier(), image));
      continue;
    }
    std::weak_ptr<UIBarButtonItem> weakItem = item;
    std::weak_ptr<UIButton> weakButton = button;
    auto action = std::make_shared<UIAction>(title, [weakItem, weakButton] {
      auto item = weakItem.lock();
      auto button = weakButton.lock();
      // Recheck live state: a menu may remain open while an item is disabled.
      if (item && item->isEnabled() && button && button->isEnabled())
        button->sendActions(UIControlEvent::touchUpInside);
    });
    action->setImage(image);
    if (!enabled)
      action->setAttributes(UIMenuElementAttributes::disabled);
    children.push_back(action);
  }
  // setMenu dismisses an open menu. Leave it alone for geometry-only layouts.
  if (entries != overflow->entries) {
    overflow->entries = std::move(entries);
    overflow->setMenu(UIMenu::menuWithTitle("", std::move(children)));
  }
}
} // namespace
UIToolbar::UIToolbar(NXRect frame) : UIView(frame) {
  setInsetsLayoutMarginsFromSafeArea(false);
  setLayoutMargins({0,16,0,16});
  setTintColor(UIColor::label);
}
void UIToolbar::setItems(std::vector<std::shared_ptr<UIBarButtonItem>> items,
                         bool) {
  std::set<const UIBarButtonItem *> unique;
  std::set<const UIView *> views;
  for (auto item : items) {
    if (!item || !unique.insert(item.get()).second)
      throw std::invalid_argument(
          "Toolbar items must be non-null and distinct");
    if (auto custom = item->customView();
        custom && (!views.insert(custom.get()).second || custom.get() == this ||
                   isDescendantOf(custom)))
      throw std::invalid_argument("Invalid toolbar custom-view hierarchy");
  }
  _items = std::move(items);
  auto weak = weak_from_base<UIToolbar>();
  for (size_t i = 0; i < _items.size(); ++i)
    Internal::BarItemAccess::observe(*_items[i], shared_from_this(), [weak, i, item = std::weak_ptr(_items[i])] {
      auto self = weak.lock();
      auto changed = item.lock();
      if (!self || !changed || i >= self->_items.size() || self->_items[i] != changed)
        return;
      // An action can change its tint while the menu is returning to this
      // capsule. Keep the live presentation source for nonstructural edits.
      if (auto custom = changed->customView(); custom && i < self->_controls.size() &&
          self->_controls[i] == custom && bool(self->_capsules[i]) == !changed->hidesSharedBackground()) {
        applyItemAppearance(*changed, *custom, self->_capsules[i], self->tintColor());
        self->setNeedsLayout();
        return;
      }
      self->rebuild();
    });
  rebuild();
}
void UIToolbar::rebuild() {
  for (auto v : _controls)
    if (v)
      v->removeFromSuperview();
  for (auto v : _capsules)
    if (v)
      v->removeFromSuperview();
  _controls.clear();
  _capsules.clear();
  for (auto item : _items) {
    const auto system = Internal::BarItemAccess::systemItem(*item);
    if (system == UIBarButtonSystemItem::flexibleSpace ||
        system == UIBarButtonSystemItem::fixedSpace) {
      _controls.push_back(nullptr);
      _capsules.push_back(nullptr);
      continue;
    }
    auto custom = item->customView();
    auto control = custom;
    if (!control) {
      auto c = UIButtonConfiguration::plainButtonConfiguration();
      c.setTitle(item->title());
      c.setImage(item->image());
      c.setIndicator(UIButtonConfigurationIndicator::none);
      auto b = UIButton::buttonWithConfiguration(
          c, item->primaryAction().value_or(UIAction("", [] {})));
      b->setMenu(item->menu());
      b->setShowsMenuAsPrimaryAction(bool(item->menu()));
      b->setEnabled(item->isEnabled());
      control = b;
    }
    std::shared_ptr<UIView> capsule;
    if (!item->hidesSharedBackground()) {
      UIGlassEffect effect;
      effect.setInteractive(true);
      auto glass = new_shared<BackdropEffectView>(effect);
      glass->setCornerConfiguration(UICornerConfiguration::capsule());
      capsule = glass;
      addSubview(capsule);
      capsule->addSubview(control);
    } else
      addSubview(control);
    applyItemAppearance(*item, *control, capsule, tintColor());
    Internal::PresentationViewAccess::setPresentationGlass(*control, capsule);
    _controls.push_back(control);
    _capsules.push_back(capsule);
  }
  auto overflow = new_shared<ToolbarOverflowButton>();
  UIGlassEffect effect;
  effect.setInteractive(true);
  auto capsule = new_shared<BackdropEffectView>(effect);
  capsule->setCornerConfiguration(UICornerConfiguration::capsule());
  capsule->setHidden(true);
  addSubview(capsule);
  capsule->addSubview(overflow);
  Internal::PresentationViewAccess::setPresentationGlass(*overflow, capsule);
  _controls.push_back(overflow);
  _capsules.push_back(capsule);
  setNeedsLayout();
}
NXSize UIToolbar::sizeThatFits(NXSize size) {
  NXFloat height = 48;
  for (size_t i = 0; i < _items.size(); ++i)
    if (auto control = _controls[i])
      height =
          std::max(height, control->sizeThatFits({size.width, 10000}).height +
                               (_capsules[i] ? 10.f : 0.f));
  return {size.width, height};
}
void UIToolbar::layoutSubviews() {
  UIView::layoutSubviews();
  const auto b = bounds();
  const auto margins = layoutMargins();
  const auto safe = safeAreaInsets();
  const auto leading = std::max(margins.left, safe.left),
             trailing = std::max(margins.right, safe.right);
  if (_controls.size() != _items.size() + 1)
    return;
  constexpr NXFloat minimumFlexibleGap = 12;
  constexpr NXFloat overflowWidth = 48;
  const auto available = std::max(0.f, b.width() - leading - trailing);
  struct Group {
    size_t first, end;
    NXFloat width = 0;
    size_t flexibleBefore = 0;
    bool hasControl = false;
  };
  std::vector<Group> groups;
  std::vector<NXFloat> widths(_items.size()), leadingGaps(_items.size());
  size_t flexibleBefore = 0;
  bool startGroup = true, previousControl = false;
  for (size_t i = 0; i < _items.size(); ++i) {
    const auto system = Internal::BarItemAccess::systemItem(*_items[i]);
    if (system == UIBarButtonSystemItem::flexibleSpace) {
      ++flexibleBefore;
      startGroup = true;
      previousControl = false;
      continue;
    }
    if (startGroup) {
      groups.push_back({i, i, 0, flexibleBefore});
      flexibleBefore = 0;
      startGroup = false;
    }
    auto &group = groups.back();
    group.end = i + 1;
    if (system == UIBarButtonSystemItem::fixedSpace)
      widths[i] = _items[i]->width();
    else {
      // Fixed-space items supplement the standard intergroup control spacing.
      leadingGaps[i] = previousControl ? 12.f : 0.f;
      widths[i] =
          (_items[i]->width() > 0
               ? _items[i]->width()
               : std::max(44.f, _controls[i]->sizeThatFits(b.size).width)) +
          (_capsules[i] ? 10.f : 0.f);
      previousControl = true;
      group.hasControl = true;
    }
    group.width += widths[i] + leadingGaps[i];
  }
  auto required = [&](size_t visibleGroups, bool overflow) {
    NXFloat width = overflow ? overflowWidth : 0;
    size_t spaces = overflow && visibleGroups
                        ? groups[visibleGroups].flexibleBefore
                        : 0;
    for (size_t g = 0; g < visibleGroups; ++g) {
      width += groups[g].width;
      spaces += groups[g].flexibleBefore;
    }
    if (!overflow)
      spaces += flexibleBefore;
    return std::pair{width, spaces};
  };
  size_t visibleGroups = groups.size();
  auto [used, flexible] = required(visibleGroups, false);
  bool overflowing = false;
  const bool hasControls = std::any_of(groups.begin(), groups.end(),
                                     [](auto group) { return group.hasControl; });
  while (hasControls && visibleGroups &&
         used + flexible * minimumFlexibleGap > available) {
    overflowing = true;
    do {
      --visibleGroups;
    } while (visibleGroups && !groups[visibleGroups].hasControl);
    std::tie(used, flexible) = required(visibleGroups, true);
  }
  const auto overflow =
      std::static_pointer_cast<ToolbarOverflowButton>(_controls.back());
  const auto overflowCapsule = _capsules.back();
  overflowCapsule->setHidden(!overflowing || available <= 0);
  const auto firstCollapsed =
      overflowing ? groups[visibleGroups].first : _items.size();
  for (size_t i = 0; i < _items.size(); ++i) {
    if (!_controls[i])
      continue;
    const bool hidden = i >= firstCollapsed;
    if (_capsules[i])
      _capsules[i]->setHidden(hidden);
    else if (hidden)
      _controls[i]->removeFromSuperview();
    else if (_controls[i]->superview().lock().get() != this)
      addSubview(_controls[i]);
  }
  if (overflowing)
    updateOverflowMenu(overflow, _items, _controls, firstCollapsed);
  const auto gap = flexible ? std::max(0.f, available - used) / flexible : 0.f;
  NXFloat x = leading;
  auto place = [&](size_t index, NXFloat width) {
    auto control = _controls[index];
    const auto padding = _capsules[index] ? 5.f : 0.f;
    const auto natural = control->sizeThatFits(
        {std::max(0.f, width - padding * 2), b.height()});
    const auto height = std::min(
        b.height(), std::max(_capsules[index] ? 48.f : 0.f,
                             natural.height + padding * 2));
    const NXRect frame{x, (b.height() - height) / 2, width, height};
    if (auto capsule = _capsules[index]) {
      capsule->setFrame(frame);
      control->setFrame({padding, padding,
                         std::max(0.f, frame.width() - padding * 2),
                         std::max(0.f, frame.height() - padding * 2)});
    } else
      control->setFrame(frame);
    x += width;
  };
  for (size_t g = 0; g < visibleGroups; ++g) {
    x += groups[g].flexibleBefore * gap;
    for (size_t i = groups[g].first; i < groups[g].end; ++i) {
      x += leadingGaps[i];
      if (_controls[i])
        place(i, widths[i]);
      else
        x += widths[i];
    }
  }
  if (overflowing) {
    if (visibleGroups)
      x += groups[visibleGroups].flexibleBefore * gap;
    else
      x += std::max(0.f, available - overflowWidth);
    place(_items.size(), std::min(overflowWidth, available));
  }
}

bool UIToolbar::point(NXPoint p, UIEvent *event) {
  if (!UIView::point(p, event))
    return false;
  for (size_t i = 0; i < _controls.size(); ++i)
    if (auto v = _capsules[i] ? _capsules[i] : _controls[i];
        v && v->superview().lock().get() == this && !v->isHidden() &&
        v->frame().contains(p))
      return true;
  return false;
}
