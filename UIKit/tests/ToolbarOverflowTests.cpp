#include "RasterTestContext.hpp"
#include <UIKit.h>
#include <cmath>
#include <iostream>

using namespace NXKit;
namespace {
int failures = 0;
void expect(bool condition, const char *message) {
  if (!condition) {
    ++failures;
    std::cerr << "FAIL: " << message << '\n';
  }
}
bool near(NXFloat a, NXFloat b) { return std::abs(a - b) < .02f; }
class MeasuredButton : public UIButton {
public:
  MeasuredButton(NXFloat width, std::string title, std::function<void()> action)
      : UIButton(UIButtonConfiguration::plainButtonConfiguration(),
                 UIAction(title, std::move(action))), width(width) {
    auto config = *configuration();
    config.setTitle(title);
    setConfiguration(config);
  }
  NXKit::NXSize sizeThatFits(NXKit::NXSize) override { return {width, 38}; }
  NXFloat width;
};
std::shared_ptr<UIButton> overflowButton(const std::shared_ptr<UIToolbar> &bar) {
  const auto children = bar->subviews();
  if (children.empty() || children.back()->isHidden())
    return nullptr;
  const auto controls = children.back()->subviews();
  return controls.empty() ? nullptr
                          : std::dynamic_pointer_cast<UIButton>(controls.front());
}
void layout(const std::shared_ptr<UIToolbar> &bar, NXFloat width = 402) {
  bar->setFrame({0, 0, width, 48});
  bar->setNeedsLayout();
  bar->layoutIfNeeded();
}
void nativeReaderGroups() {
  int likes = 0, comments = 0, bookmarks = 0;
  auto bar = new_shared<UIToolbar>();
  auto like = new_shared<MeasuredButton>(102.333f, "Like", [&] { ++likes; });
  auto comment = new_shared<MeasuredButton>(137.333f, "Comments", [&] { ++comments; });
  auto bookmark = new_shared<MeasuredButton>(46.333f, "Bookmark", [] {});
  auto bookmarkAction = std::make_shared<UIAction>("Reading", [&] { ++bookmarks; });
  bookmark->setMenu(UIMenu::menuWithTitle("", {bookmarkAction}));
  bookmark->setShowsMenuAsPrimaryAction(true);
  auto likeItem = std::make_shared<UIBarButtonItem>(like);
  auto commentItem = std::make_shared<UIBarButtonItem>(comment);
  auto bookmarkItem = std::make_shared<UIBarButtonItem>(bookmark);
  std::vector<std::shared_ptr<UIBarButtonItem>> items{
      likeItem, std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::flexibleSpace),
      commentItem, UIBarButtonItem::fixedSpaceItemOfWidth(16), bookmarkItem};
  bar->setItems(items);
  layout(bar);
  expect(!overflowButton(bar), "native paid-reader widths retain three controls");
  auto commentCapsule = comment->superview().lock();
  auto bookmarkCapsule = bookmark->superview().lock();
  expect(near(bookmarkCapsule->frame().minX() - commentCapsule->frame().maxX(), 28),
         "explicit fixedSpace16 supplements the standard12pt spacing");
  expect(near(comment->frame().minX(), 5) && near(comment->frame().height(), 38),
         "custom views retain the native5pt capsule padding");

  like->width = 105;
  comment->width = 157.667f;
  layout(bar);
  auto overflow = overflowButton(bar);
  expect(overflow && overflow->configuration() &&
             overflow->configuration()->indicator() == UIButtonConfigurationIndicator::none,
         "toolbar overflow presents ellipsis without a popup accessory glyph");
  expect(bool(overflow), "a flexible remainder below12pt collapses the trailing group");
  if (!overflow)
    return;
  expect(bar->items() == items && commentItem->customView() == comment,
         "overflow preserves the item sequence and original custom-view ownership");
  expect(commentCapsule->isHidden() && bookmarkCapsule->isHidden(),
         "comments and bookmark collapse together across their fixed space");
  expect(!like->superview().lock()->isHidden(), "the leading group stays visible");
  expect(near(overflow->superview().lock()->frame().width(), 48) &&
             near(overflow->superview().lock()->frame().height(), 48),
         "the standard overflow capsule is48pt square");
  auto menu = overflow->menu();
  layout(bar);
  expect(overflow->menu() == menu,
         "geometry-only layouts preserve the open overflow menu identity");
  expect(menu && menu->children().size() == 2, "spacers do not become menu entries");
  if (!menu || menu->children().size() != 2)
    return;
  auto commentAction = std::dynamic_pointer_cast<UIAction>(menu->children()[0]);
  auto bookmarkMenu = std::dynamic_pointer_cast<UIMenu>(menu->children()[1]);
  expect(commentAction && commentAction->title() == "Comments",
         "overflow uses the current custom-button title");
  if (commentAction)
    commentAction->perform();
  expect(comments == 1 && likes == 0, "the overflow leaf activates the original button");
  expect(bookmarkMenu && bookmarkMenu->children().size() == 1,
         "a primary menu survives as an overflow submenu");
  if (bookmarkMenu)
    std::dynamic_pointer_cast<UIAction>(bookmarkMenu->children()[0])->perform();
  expect(bookmarks == 1, "submenu selection retains the original menu action");

  commentItem->setEnabled(false);
  layout(bar);
  overflow = overflowButton(bar);
  auto disabled = std::dynamic_pointer_cast<UIAction>(overflow->menu()->children()[0]);
  expect((disabled->attributes() & UIMenuElementAttributes::disabled) !=
             UIMenuElementAttributes::none,
         "live item disabling updates the overflow leaf");
  disabled->perform();
  commentAction->perform();
  expect(comments == 1, "both new and already-open leaves recheck live enabled state");
  commentItem->setEnabled(true);
  comment->setEnabled(false);
  layout(bar);
  overflow = overflowButton(bar);
  disabled = std::dynamic_pointer_cast<UIAction>(overflow->menu()->children()[0]);
  expect((disabled->attributes() & UIMenuElementAttributes::disabled) !=
             UIMenuElementAttributes::none,
         "a disabled custom button remains disabled in overflow");
  comment->setEnabled(true);
  layout(bar, 460);
  expect(!overflowButton(bar) && !comment->superview().lock()->isHidden(),
         "growing the toolbar restores the same custom controls");

  layout(bar, 130);
  overflow = overflowButton(bar);
  expect(overflow && overflow->menu()->children().size() == 3,
         "if necessary even the leading group becomes reachable through overflow");
  bar->setItems({});
  layout(bar);
  expect(!overflowButton(bar) && !bar->point({200, 24}, nullptr),
         "removing items leaves no visible or hittable overflow control");
}
void prominentGlass() {
  auto bar = new_shared<UIToolbar>();
  auto control = UIButton::buttonWithConfiguration(
      UIButtonConfiguration::plainButtonConfiguration());
  auto item = std::make_shared<UIBarButtonItem>(control);
  bar->setItems({item});
  const auto tint = UIColor::systemPink.withAlphaComponent(.3f);
  auto glass = [&] {
    return std::dynamic_pointer_cast<BackdropEffectView>(control->superview().lock());
  };
  item->setTintColor(tint);
  item->setStyle(UIBarButtonItemStyle::done);
  expect(glass() && glass()->glassEffect()->tintColor() == tint &&
             control->tintColor() == UIColor::white,
         "done applies the full tint including alpha to glass and keeps ink legible");
  item->setStyle(UIBarButtonItemStyle::plain);
  expect(glass() && !glass()->glassEffect()->tintColor() && control->tintColor() == tint,
         "plain moves the tint back to the control");
  item->setTintColor(std::nullopt);
  expect(control->tintColor() == bar->tintColor(), "clearing tint restores inheritance");
}
void bareControlsAndLiveSizes() {
  auto bar = new_shared<UIToolbar>();
  auto leading = new_shared<MeasuredButton>(90, "First", [] {});
  auto trailing = new_shared<MeasuredButton>(200, "Last", [] {});
  auto a = std::make_shared<UIBarButtonItem>(leading);
  auto b = std::make_shared<UIBarButtonItem>(trailing);
  b->setHidesSharedBackground(true);
  bar->setItems({a, std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::flexibleSpace), b});
  layout(bar, 250);
  expect(overflowButton(bar) && trailing->superview().expired(),
         "a collapsed bare custom view is retained without a ghost hit area");
  expect(!bar->point({130, 24}, nullptr), "the flexible gap is not hittable");
  trailing->width = 44;
  layout(bar, 250);
  expect(!overflowButton(bar) && trailing->superview().lock() == bar,
         "live intrinsic-size changes restore bare custom views");

  int standardActions = 0;
  auto standard = std::make_shared<UIBarButtonItem>(
      UIAction("Standard", [&] { ++standardActions; }));
  standard->setWidth(200);
  bar->setItems({a, std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::flexibleSpace), standard});
  layout(bar, 250);
  auto overflow = overflowButton(bar);
  expect(overflow && overflow->menu()->children().size() == 1,
         "standard bar items participate in adaptive overflow");
  if (overflow) {
    auto action = std::dynamic_pointer_cast<UIAction>(overflow->menu()->children()[0]);
    if (action)
      action->perform();
  }
  expect(standardActions == 1, "a standard bar item's primary action is forwarded");
}
} // namespace
int main() {
  SkiaCtx::_main = std::make_shared<Internal::RasterTestContext>();
  nativeReaderGroups();
  prominentGlass();
  bareControlsAndLiveSizes();
  {
    auto config=UIButtonConfiguration::plainButtonConfiguration();
    config.setTitle("Title");config.setIndicator(UIButtonConfigurationIndicator::none);
    auto control=UIButton::buttonWithConfiguration(config);
    auto bar=new_shared<UIToolbar>();bar->setItems({std::make_shared<UIBarButtonItem>(control)});
    layout(bar);
    expect(control->frame().minY()==5 && control->frame().height()==38 &&
               control->superview().lock()->bounds().height()==48,
           "modern toolbar stretches ordinary custom content inside its forty-eight-point capsule");
  }
  if (!failures)
    std::cout << "Toolbar overflow tests passed\n";
  return failures ? 1 : 0;
}
