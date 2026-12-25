#include "ListSwipeActions.hpp"
#include "CollectionCellInteraction.hpp"
#include <CADisplayLink.h>
#include <DispatchQueue.h>
#include <UICollectionView.h>
#include <UICollectionViewListCell.h>
#include <UISelectionFeedbackGenerator.h>
#include <UITapGestureRecognizer.h>
#include <UITouch.h>
#include <algorithm>
#include <cmath>

namespace NXKit {
namespace {
using Provider = std::function<std::shared_ptr<UISwipeActionsConfiguration>()>;

std::shared_ptr<UICollectionView>
enclosingCollection(const std::shared_ptr<UIView> &cell) {
  for (auto v = cell; v; v = v->superview().lock())
    if (auto c = std::dynamic_pointer_cast<UICollectionView>(v))
      return c;
  return {};
}

// Exact solution of a damped spring, in points and seconds. Continuing from
// the current position and velocity makes both reversal and re-grab continuous.
struct Spring {
  NXFloat x = 0, velocity = 0;
  bool advance(NXFloat target, NXFloat dt, NXFloat decay, NXFloat frequency) {
    const auto distance = x - target;
    const auto amplitude = (velocity + decay * distance) / frequency;
    const auto angle = frequency * dt;
    const auto envelope = std::exp(-decay * dt);
    const auto value = distance * std::cos(angle) + amplitude * std::sin(angle);
    x = target + envelope * value;
    velocity = envelope * (frequency * (amplitude * std::cos(angle) -
                                        distance * std::sin(angle)) -
                           decay * value);
    if (std::abs(x - target) < .001f && std::abs(velocity) < .02f) {
      *this = {target};
      return false;
    }
    return true;
  }
};

struct Item {
  std::shared_ptr<UIButton> button;
  std::shared_ptr<UILabel> caption;
  NXFloat height = 0, captionHeight = 0;
  Spring scale, opacity;

  NXFloat fit(const UIContextualAction &action, NXFloat rowHeight) {
    auto c = UIButtonConfiguration::filledButtonConfiguration();
    c.setBaseBackgroundColor(action.backgroundColor());
    c.setBaseForegroundColor(UIColor::white);
    c.setTitleTextAttributesTransformer([](auto attributes) {
      attributes.fontSize = 13;
      attributes.fontWeight = UIFontWeightRegular;
      return attributes;
    });
    c.setImage(action.image());
    height = std::clamp(rowHeight - 8, 0.f, 80.f);
    captionHeight = 0;
    if (caption)
      caption->setHidden(true);
    // UIKit lays symbols and text out horizontally when there is no
    // space for a separate caption and a tappable symbol above it.
    if (action.image() && action.title() && !action.title()->empty()) {
      if (!caption) {
        caption = new_shared<UILabel>();
        caption->setFont(UIFont::systemFontOfSize(13));
        caption->setTextColor(UIColor::secondaryLabel);
        caption->setTextAlignment(NSTextAlignment::center);
        caption->setUserInteractionEnabled(false);
        button->addSubview(caption);
      }
      caption->setText(*action.title());
      const auto size = caption->sizeThatFits({10000, 10000});
      const auto reserve = size.height + 6;
      if (height - reserve >= 32) {
        caption->setHidden(false);
        captionHeight = size.height;
        const auto symbolHeight = std::min(50.f, height - reserve);
        height = symbolHeight + reserve;
        c.setPreferredSymbolConfigurationForImage(
            UIImageSymbolConfiguration::configurationWithPointSize(
                18, UIImageSymbolWeight::regular, UIImageSymbolScale::medium));
        c.setContentInsets({0, 0, reserve, 0});
        c.background().setBackgroundInsets({0, 0, reserve, 0});
        c.setCornerStyle(UIButtonConfigurationCornerStyle::capsule);
        button->setConfiguration(c);
        return std::max(symbolHeight < 50 ? 60.f : 50.f, size.width);
      }
    }
    c.setTitle(action.title());
    c.setImagePlacement(NSDirectionalRectEdge::leading);
    c.setImagePadding(5);
    c.setContentInsets({0, 12, 0, 12});
    if (action.image()) {
      const bool inlineTitle = action.title() && !action.title()->empty();
      if (!inlineTitle)
        height = std::min(height, 50.f);
      c.setPreferredSymbolConfigurationForImage(
          UIImageSymbolConfiguration::configurationWithPointSize(
              inlineTitle ? 13 : 18, UIImageSymbolWeight::regular,
              UIImageSymbolScale::medium));
      if (inlineTitle)
        c.setContentInsets({0, 14, 0, 14});
      c.setCornerStyle(UIButtonConfigurationCornerStyle::capsule);
    } else {
      c.setCornerStyle(UIButtonConfigurationCornerStyle::fixed);
      c.background().setCornerRadius(16);
    }
    button->setConfiguration(c);
    return std::max(action.image() ? 50.f : 55.f,
                    button->sizeThatFits({10000, 10000}).width);
  }
};
} // namespace

// The cell owns its pan. Only the active row installs a dismissal recognizer
// and a scroll observer on its collection. No process-wide open-row state.
class ListSwipePan final : public Internal::CollectionCellPan,
                           public UIGestureRecognizerDelegate {
public:
  Provider leading, trailing;
  std::optional<IndexPath> path;
  static void updateSeparator(const std::shared_ptr<UICollectionViewCell> &,
                              const std::shared_ptr<UICollectionView> &,
                              const std::optional<IndexPath> &);
  bool beginDeletion() override;
  void clear() override;
  void layout() override;
  // The swipe tint owns the row's feedback until the closing spring finishes.
  bool suppressesSelectionTap() const override { return tint != nullptr; }
  std::shared_ptr<UIView> hitTestExposedArea(NXPoint p, UIEvent *event) override {
    if (!underlay)
      return nullptr;
    return underlay->hitTest(p - underlay->frame().origin, event);
  }
  bool gestureRecognizerShouldBegin(
      std::shared_ptr<UIGestureRecognizer>) override;
  bool gestureRecognizerShouldReceiveTouch(std::shared_ptr<UIGestureRecognizer>,
                                           std::shared_ptr<UITouch>) override;
  bool gestureRecognizerShouldBeRequiredToFailBy(
      std::shared_ptr<UIGestureRecognizer> gesture,
      std::shared_ptr<UIGestureRecognizer> other) override {
    return gesture == outside &&
           bool(std::dynamic_pointer_cast<UITapGestureRecognizer>(other));
  }
  bool gestureRecognizerShouldReceivePress(std::shared_ptr<UIGestureRecognizer>,
                                           std::shared_ptr<UIPress>) override {
    return false;
  }

private:
  std::shared_ptr<UICollectionViewCell> cell() {
    return std::dynamic_pointer_cast<UICollectionViewCell>(view().lock());
  }
  std::weak_ptr<UICollectionView> owner;
  std::shared_ptr<UITapGestureRecognizer> outside;
  uint64_t scrollTarget = 0;
  std::shared_ptr<UISwipeActionsConfiguration> config;
  std::vector<Item> items;
  std::shared_ptr<UIView> underlay, tint;
  std::shared_ptr<UISelectionFeedbackGenerator> feedback;
  std::unique_ptr<CADisplayLink> displayLink;
  NXAffineTransform restingTransform;
  bool wasClipped = false;
  NXFloat sign = 1, start = 0, gap = 0, edge = 0, width = 0, openWidth = 0;
  NXFloat dragTravel = 0;
  NXPoint origin, displacement;
  NXSize measuredSize;
  UIEdgeInsets measuredSafe;
  Spring position, expansion, returnOffset;
  Timer tick, lastMove;
  bool deleting = false;
  size_t actionIndex = 0;
  bool dragging = false, open = false, armed = false, performing = false;
  uint64_t generation = 0, invocation = 0;
  void touchesBegan(std::vector<std::shared_ptr<UITouch>> touches,
                    std::shared_ptr<UIEvent> event) override {
    origin = touches.front()->locationIn(view().lock());
    displacement = {};
    UIPanGestureRecognizer::touchesBegan(std::move(touches), std::move(event));
  }
  void touchesMoved(std::vector<std::shared_ptr<UITouch>> touches,
                    std::shared_ptr<UIEvent> event) override {
    // Preserve the initial travel even when a low-rate input source crosses
    // the recognition threshold and the release threshold in a single event.
    displacement = touches.front()->locationIn(view().lock()) - origin;
    UIPanGestureRecognizer::touchesMoved(std::move(touches), std::move(event));
  }
  void didBecomeUnavailable() override { clear(); }
  void didChangeState() override;
  void prepare(const std::shared_ptr<UICollectionViewCell> &,
               const std::shared_ptr<UICollectionView> &);
  void measure(UICollectionViewCell &);
  void updateAdjacentSeparators();
  void animate();
  void step();
  void settle(bool, NXFloat velocity = 0);
  void perform(size_t);
  void translate(const std::shared_ptr<UICollectionViewCell> &, NXFloat);
};

namespace {
std::shared_ptr<ListSwipePan> findPan(UICollectionViewCell &cell) {
  return std::dynamic_pointer_cast<ListSwipePan>(
      Internal::CollectionCellPan::installed(cell));
}
std::shared_ptr<ListSwipePan> install(UICollectionViewCell &cell) {
  if (auto existing = findPan(cell))
    return existing;
  auto pan = new_shared<ListSwipePan>();
  pan->delegate = pan;
  pan->setMaximumNumberOfTouches(1);
  Internal::CollectionCellPan::attach(cell, pan);
  return pan;
}
} // namespace

// Each list row owns the line below it. Keep the configured hidden state
// intact and suppress the line until both adjoining strips have closed.
void ListSwipePan::updateSeparator(
    const std::shared_ptr<UICollectionViewCell> &row,
    const std::shared_ptr<UICollectionView> &collection,
    const std::optional<IndexPath> &index) {
  auto list = std::dynamic_pointer_cast<UICollectionViewListCell>(row);
  if (!list)
    return;
  auto active = [](const std::shared_ptr<UICollectionViewCell> &cell) {
    auto pan = cell ? findPan(*cell) : nullptr;
    return pan && pan->underlay;
  };
  const bool suppress = active(row) ||
      (collection && index && active(collection->cellForItemAtIndexPath(
          {index->item() + 1, index->section()})));
  list->_separator->setAlpha(suppress ? 0.f : 1.f);
}

void ListSwipePan::updateAdjacentSeparators() {
  auto collection = owner.lock();
  updateSeparator(cell(), collection, path);
  if (collection && path && path->item() > 0) {
    const IndexPath above{path->item() - 1, path->section()};
    auto previous = collection->cellForItemAtIndexPath(above);
    // During deletion the data source already maps the next index to
    // the incoming row, while the retiring strip is still visible.
    if (deleting) {
      if (auto list = std::dynamic_pointer_cast<UICollectionViewListCell>(previous))
        list->_separator->setAlpha(0);
    } else {
      updateSeparator(previous, collection, above);
    }
  }
}

void configureListSwipe(const std::shared_ptr<UICollectionViewCell> &cell,
                        const UICollectionLayoutListConfiguration &list,
                        IndexPath path,
                        const std::shared_ptr<UICollectionView> &collection) {
  auto bind = [path](
                  const UICollectionLayoutListSwipeActionsConfigurationProvider
                      &provider) -> Provider {
    if (!provider)
      return {};
    return [provider, path] { return provider(path); };
  };
  if (!list.leadingSwipeActionsConfigurationProvider &&
      !list.trailingSwipeActionsConfigurationProvider) {
    Internal::CollectionCellPan::detach(*cell);
    return;
  }
  auto pan = install(*cell);
  if (pan->path != path)
    pan->clear();
  pan->path = path;
  pan->leading = bind(list.leadingSwipeActionsConfigurationProvider);
  pan->trailing = bind(list.trailingSwipeActionsConfigurationProvider);
  // The preceding row can become visible while its neighbor is open.
  ListSwipePan::updateSeparator(cell, collection, path);
}
void UICollectionViewListCell::setLeadingSwipeActionsConfigurationProvider(
    Provider value) {
  auto pan = install(*this);
  pan->clear();
  pan->leading = std::move(value);
}
void UICollectionViewListCell::setTrailingSwipeActionsConfigurationProvider(
    Provider value) {
  auto pan = install(*this);
  pan->clear();
  pan->trailing = std::move(value);
}

bool ListSwipePan::gestureRecognizerShouldReceiveTouch(
    std::shared_ptr<UIGestureRecognizer> gesture,
    std::shared_ptr<UITouch> touch) {
  if (gesture != outside)
    return true;
  if (!open && !armed && !dragging)
    return false;
  auto hit = touch->view().lock();
  for (auto &item : items)
    if (hit && (hit == item.button || hit->isDescendantOf(item.button)))
      return false;
  return !performing;
}
bool ListSwipePan::gestureRecognizerShouldBegin(
    std::shared_ptr<UIGestureRecognizer> gesture) {
  if (gesture == outside)
    return open && !performing;
  auto row = cell();
  if (!row || row->isEditing() || performing || row->bounds().width() <= 0 ||
      row->bounds().height() <= 0)
    return false;
  if (std::abs(displacement.x) <= std::abs(displacement.y))
    return false;
  if (config)
    return true;
  auto collection = enclosingCollection(row);
  const bool rtl = row->effectiveUserInterfaceLayoutDirection() ==
                   UIUserInterfaceLayoutDirection::rightToLeft;
  auto provider = (displacement.x > 0) != rtl ? leading : trailing;
  if (!provider)
    return false;
  const auto current = generation;
  if (collection && path)
    if (auto d = std::dynamic_pointer_cast<UICollectionViewDelegate>(
            collection->delegate.lock());
        d && !d->collectionViewCanEditItemAtIndexPath(collection, *path))
      return false;
  if (current != generation)
    return false;
  auto actions = provider();
  if (current != generation || !actions || actions->actions().empty() ||
      row->isEditing() ||
      (collection && path && collection->cellForItemAtIndexPath(*path) != row))
    return false;
  sign = displacement.x > 0 ? 1 : -1;
  config = std::move(actions);
  return true;
}

void ListSwipePan::prepare(
    const std::shared_ptr<UICollectionViewCell> &row,
    const std::shared_ptr<UICollectionView> &collection) {
  const auto weak = weak_from_base<ListSwipePan>();
  if (collection) {
    for (auto p : collection->indexPathsForVisibleItems())
      if (auto other = collection->cellForItemAtIndexPath(p);
          other && other != row)
        if (auto pan = findPan(*other); pan && pan->config && !pan->performing)
          pan->settle(false);
    owner = collection;
    outside = new_shared<UITapGestureRecognizer>();
    outside->delegate = shared_from_base<ListSwipePan>();
    outside->onStateChanged = [weak](auto gesture) {
      if (auto self = weak.lock();
          self && gesture->state() == UIGestureRecognizerState::ended)
        self->settle(false);
    };
    collection->addGestureRecognizer(outside);
    scrollTarget = collection->panGestureRecognizer()->addTarget(
        shared_from_this(), [weak](auto gesture) {
          if (auto self = weak.lock();
              self && gesture->state() == UIGestureRecognizerState::began &&
              !self->performing)
            self->settle(false);
        });
  }
  restingTransform = row->contentView()->transform();
  wasClipped = row->clipsToBounds();
  row->setClipsToBounds(true);
  // Content can be transparent. Keep both drawing and hit testing confined
  // to the uncovered strip, even when the finger reverses ahead of a spring.
  underlay = new_shared<UIView>();
  underlay->setClipsToBounds(true);
  row->insertSubviewBelow(underlay, row->contentView());
  updateAdjacentSeparators();
  if (config->performsFirstActionWithFullSwipe()) {
    feedback = UISelectionFeedbackGenerator::feedbackGeneratorForView(underlay);
    feedback->prepare();
  }
  tint = new_shared<UIView>();
  tint->setUserInteractionEnabled(false);
  tint->setBackgroundColor(UIColor::systemFill);
  tint->layer()->setCornerCurve(CALayerCornerCurve::continuous);
  row->insertSubviewBelow(tint, row->contentView());
  for (size_t i = 0; i < config->actions().size(); ++i) {
    auto button = new_shared<UIButton>(
        NXRect{}, UIAction("", [weak, i, token = generation] {
          if (auto self = weak.lock(); self && self->generation == token)
            self->perform(i);
        }));
    button->setHidden(true);
    underlay->addSubview(button);
    items.push_back({button});
  }
  measure(*row);
}

void ListSwipePan::measure(UICollectionViewCell &row) {
  measuredSize = row.bounds().size;
  const auto safe = measuredSafe = row.safeAreaInsets();
  const auto available =
      std::max(0.f, measuredSize.width - safe.left - safe.right);
  const NXFloat count = items.size();
  // Equal slots use the widest title or image. Keep even a crowded set
  // inside the safe viewport with some of the original row still visible.
  gap = std::min(10.f, available / (count + 1) * .25f);
  edge = (sign > 0 ? safe.left : safe.right) + gap;
  width = 0;
  for (size_t i = 0; i < items.size(); ++i)
    width = std::max(width,
                     items[i].fit(*config->actions()[i], measuredSize.height));
  width = std::min(width, (available * .9f - gap * (count + 1)) / count);
  openWidth = edge + count * (width + gap);
}
void ListSwipePan::translate(const std::shared_ptr<UICollectionViewCell> &row,
                             NXFloat x) {
  auto transform = restingTransform;
  transform.tX += x;
  row->contentView()->setTransform(transform);
  if (auto list = std::dynamic_pointer_cast<UICollectionViewListCell>(row)) {
    auto translation = NXAffineTransform::translationBy(x, 0);
    for (auto &accessory : list->_accessoryViews)
      accessory->setTransform(translation);
  }
}

void ListSwipePan::layout() {
  auto row = cell();
  if (!row || !tint)
    return;
  auto b = row->bounds();
  if (measuredSize != b.size || measuredSafe != row->safeAreaInsets()) {
    measure(*row);
    if (!dragging && open && !displayLink)
      position = {openWidth};
  }
  auto amount = std::clamp(position.x, 0.f, b.width());
  auto progress = std::min(1.f, amount / std::max(1.f, openWidth));
  // On a tap the content travels past the expanding action. Keep
  // clipping the action strip independently of the outgoing content.
  const auto exit =
      deleting && !armed
          ? std::clamp((amount - openWidth) /
                           std::max(1.f, b.width() - gap - openWidth),
                       0.f, 1.f)
          : 0.f;
  const auto travel = std::min(b.width(), amount + exit * width / 2);
  translate(row, sign * travel);
  const auto stripX = sign > 0 ? 0.f : b.width() - amount;
  const NXRect strip{stripX, 0, amount, b.height()};
  if (underlay->frame() != strip)
    underlay->setFrame(strip);
  if (tint->bounds().size != b.size)
    tint->setBounds({NXPoint::zero, b.size});
  tint->layer()->setPosition({b.midX() + sign * travel, b.midY()});
  tint->layer()->setCornerRadius(std::min(26.f, b.height() / 2) * progress);
  tint->setAlpha(progress);
  // Compact rows leave four points on each side. Tall rows keep the
  // controls centered, without stretching their contents to fill the row.
  const auto fraction = std::clamp(expansion.x, 0.f, 1.f);
  const auto extra = std::max(0.f, amount - openWidth);
  const auto expansionWidth =
      deleting && armed ? std::min(position.x, b.width() + gap) : amount;
  const auto primaryGrowth = std::lerp(
      extra, std::max(0.f, expansionWidth - edge - gap - width), fraction);
  for (size_t i = 0; i < items.size(); ++i) {
    auto &item = items[i];
    auto &button = item.button;
    const auto height = item.height;
    const auto scale = std::max(0.f, item.scale.x);
    const bool primary = i == (deleting ? actionIndex : 0);
    auto slotWidth = width + (primary ? primaryGrowth : 0);
    auto inset = primary ? edge : edge + i * (width + gap) + primaryGrowth;
    auto x = sign > 0 ? inset : b.width() - inset - slotWidth;
    button->setHidden(scale < .01f || height <= 0 || slotWidth <= 0);
    if (button->isHidden())
      continue;
    // Expansion carries the first item's content from the middle of
    // the slot toward the moving edge, keeping it inside the end cap.
    const auto shift =
        primary ? sign * (slotWidth - width) * .5f * fraction : 0.f;
    auto transform = NXAffineTransform::translationBy(shift, 0);
    if (auto title = button->titleLabel(); title && title->transform() != transform)
      title->setTransform(transform);
    if (auto icon = button->imageView(); icon && icon->transform() != transform)
      icon->setTransform(transform);
    if (button->bounds().size != NXSize{slotWidth, height})
      button->setBounds({0, 0, slotWidth, height});
    button->layer()->setPosition({x - stripX + slotWidth / 2, b.midY()});
    button->setTransform(NXAffineTransform::scale(scale));
    button->setAlpha(std::clamp(item.opacity.x, 0.f, 1.f));
    if (item.captionHeight > 0) {
      const NXRect caption{0, height - item.captionHeight, slotWidth, item.captionHeight};
      if (item.caption->frame() != caption)
        item.caption->setFrame(caption);
      item.caption->setAlpha(1.f - fraction);
    }
  }
}

void ListSwipePan::animate() {
  CALayer::requestFramerate(120);
  if (displayLink)
    return;
  tick = Timer();
  displayLink =
      std::make_unique<CADisplayLink>([weak = weak_from_base<ListSwipePan>()] {
        if (auto self = weak.lock())
          self->step();
      });
}
void ListSwipePan::step() {
  auto row = cell();
  if (!row || !config || row->isEditing()) {
    clear();
    return;
  }
  Timer now;
  const NXFloat dt = std::clamp((now - tick) / 1000., 0., 1.);
  tick = now;
  bool running = false;
  if (deleting && armed) {
    running = position.advance(row->bounds().width(), dt, 27, 19);
  } else if (deleting) {
    // Tapping an exposed destructive action continues the reveal while
    // the collection closes the vertical gap. Never reverse to zero.
    const auto target = std::max(openWidth, row->bounds().width() - gap);
    running = position.advance(target, dt, 14, 3);
  } else if (!dragging || armed) {
    const auto extent = row->bounds().width();
    // While armed the row still follows the finger with reduced leverage.
    // Only the release commits the remaining travel to the opposite edge.
    const auto remaining = dragging ? std::max(0.f, extent - dragTravel) / 8 : 0;
    const auto target = armed ? extent - remaining : open ? openWidth : 0;
    running = position.advance(target, dt, armed ? 43.f : open ? 12.f : 15.f,
                               armed ? 12.f : 3.f);
  } else {
    // The finger keeps tracking directly. Only the extra distance from
    // the full-swipe expansion springs back when the user disarms it.
    running = returnOffset.advance(0, dt, 28, 8);
    position = {dragTravel + returnOffset.x, returnOffset.velocity};
  }
  running |= expansion.advance(armed || deleting ? 1.f : 0.f, dt,
                               armed ? 48.f : 27.f, 12);
  for (size_t i = 0; i < items.size(); ++i) {
    auto &item = items[i];
    // Reveal slots in order. A finger paused partway through a slot must
    // not allow a spring to finish opening over the moving row.
    const auto center = edge + i * (width + gap) + width / 2;
    const auto exposed = std::clamp(
        (position.x - center - gap / 2) / std::max(1.f, width / 2), 0.f, 1.f);
    const NXFloat target = deleting   ? (i == actionIndex ? 1 : 0)
                           : armed    ? (i == 0 ? 1 : 0)
                           : dragging ? exposed
                           : open     ? 1
                                      : 0;
    // Secondary slots emerge more gradually than the edge action.
    const bool secondary = i > 0 && open && !dragging && !armed;
    running |= item.scale.advance(target, dt,
                                  dragging    ? 20.f
                                  : secondary ? 8.f
                                              : 13.f,
                                  dragging    ? 16.f
                                  : secondary ? 9.f
                                              : 12.f);
    running |= item.opacity.advance(target, dt,
                                    deleting   ? 14.f
                                    : dragging ? 18.f
                                    : open     ? 10.f
                                               : 16.f,
                                    4);
  }
  layout();
  if (running) {
    // Touch tracking ends before the reveal/dismissal spring does.
    CALayer::requestFramerate(120);
  } else {
    displayLink.reset();
    if (!dragging && !open && !performing)
      clear();
  }
}
void ListSwipePan::settle(bool reveal, NXFloat velocity) {
  if (!config)
    return;
  dragging = armed = false;
  returnOffset = {};
  open = reveal;
  tick = Timer();
  position.velocity = std::clamp(velocity, -1200.f, 1200.f);
  animate();
}
void ListSwipePan::didChangeState() {
  auto row = cell();
  if (!row || !config)
    return;
  switch (state()) {
  case UIGestureRecognizerState::began:
    if (!tint)
      prepare(row, enclosingCollection(row));
    dragging = true;
    start = position.x;
    [[fallthrough]];
  case UIGestureRecognizerState::changed: {
    if (!dragging)
      return;
    lastMove = Timer();
    // A closed row allows a short horizontal intent interval. Re-grabbing
    // an already moving row tracks from its current displayed position.
    constexpr NXFloat activationTravel = 25;
    auto travel = std::max(0.f, start + sign * displacement.x -
                                    (start == 0 ? activationTravel : 0));
    const auto extent = row->bounds().width();
    const auto threshold =
        std::min(.9f * extent, std::max(openWidth + 44, extent * .6f));
    if (!config->performsFirstActionWithFullSwipe() && travel > openWidth) {
      const auto excess = travel - openWidth;
      travel = openWidth +
               excess / (2 + excess / std::max(1.f, extent - openWidth));
    }
    dragTravel = std::min(travel, extent);
    const bool full = config->performsFirstActionWithFullSwipe() &&
                      travel >= threshold - (armed ? gap * 2 : 0);
    if (full != armed) {
      if (full) {
        returnOffset = {};
        if (position.x == 0)
          position = {dragTravel};
      } else {
        returnOffset = {position.x - dragTravel, position.velocity};
      }
      armed = full;
      if (feedback)
        feedback->selectionChanged();
    }
    if (!armed)
      position = {dragTravel + returnOffset.x, returnOffset.velocity};
    // DispatchQueue drains display links after input, before drawing. Use
    // the latest sample once instead of laying out for every touch event.
    animate();
    break;
  }
  case UIGestureRecognizerState::ended: {
    if (!dragging)
      return;
    dragging = false;
    if (armed) {
      animate();
      perform(0);
      return;
    }
    const auto speed = lastMove.getElapsedTimeInSeconds() > .08
                           ? 0.f
                           : sign * velocityIn(row).x;
    const auto projected =
        dragTravel + std::clamp(speed * .12f, -openWidth, openWidth);
    // A long title must not increase the effort to initiate a reveal.
    const auto threshold =
        start > 0 ? openWidth * .5f : std::min(8.f, openWidth * .5f);
    settle(dragTravel > 0 && projected > threshold, speed + position.velocity);
    break;
  }
  case UIGestureRecognizerState::cancelled:
    if (dragging)
      settle(false);
    break;
  case UIGestureRecognizerState::failed:
    if (!tint)
      clear();
    break;
  default:
    break;
  }
}

void ListSwipePan::perform(size_t index) {
  if (performing || !config || index >= items.size() || (!armed && !open))
    return;
  performing = true;
  actionIndex = index;
  const auto token = ++invocation;
  auto source = items[index].button;
  auto action = config->actions()[index];
  for (auto &item : items)
    item.button->setUserInteractionEnabled(false);
  // The handler may synchronously delete/recycle this very cell. Retain the
  // action and source until it returns, then validate the attempt on main.
  action->perform(source, [weak = weak_from_base<ListSwipePan>(), token,
                           index](bool success) {
    DispatchQueue::main()->async([weak, token, index, success] {
      auto self = weak.lock();
      if (!self || self->invocation != token || !self->performing ||
          self->deleting)
        return;
      self->performing = false;
      for (auto &item : self->items)
        item.button->setUserInteractionEnabled(true);
      if (success)
        self->items[index].scale.velocity = 4;
      self->settle(false);
    });
  });
}
bool ListSwipePan::beginDeletion() {
  auto row = cell();
  if (!row || !performing || !underlay)
    return false;
  deleting = true;
  if (armed) {
    position.velocity =
        std::max(position.velocity,
                 60 * std::max(0.f, row->bounds().width() - position.x));
  } else {
    expansion = {1};
    // Keep the tap highlight through the start of the dismissal.
    items[actionIndex].opacity = {.75f};
    position.velocity =
        14 * std::max(0.f, row->bounds().width() - gap - position.x);
  }
  updateAdjacentSeparators();
  animate();
  return true;
}
void ListSwipePan::clear() {
  deleting = false;
  ++generation;
  displayLink.reset();
  if (auto collection = owner.lock()) {
    if (outside)
      collection->removeGestureRecognizer(outside);
    collection->panGestureRecognizer()->removeTarget(scrollTarget);
  }
  outside.reset();
  if (tint) {
    if (auto row = cell()) {
      translate(row, 0);
      row->setClipsToBounds(wasClipped);
    }
    tint->removeFromSuperview();
    tint.reset();
    underlay->removeFromSuperview();
    underlay.reset();
    updateAdjacentSeparators();
  }
  owner.reset();
  items.clear();
  feedback.reset();
  config.reset();
  dragging = open = armed = performing = false;
  position = expansion = returnOffset = {};
}
} // namespace NXKit
