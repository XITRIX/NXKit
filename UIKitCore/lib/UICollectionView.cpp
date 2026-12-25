#include "CollectionCellInteraction.hpp"
#include "RenderPerformance.hpp"
#include "LiveBlurGroup.hpp"
#include "ViewTraitAccess.hpp"
#include <UICollectionView.h>
#include <UICollectionViewFlowLayout.h>
#include <UIControl.h>
#include <UIPress.h>
#include <UITapGestureRecognizer.h>
#include <UITouch.h>
#include <UIWindow.h>
#include "FocusGeometry.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <tools/IBTools.h>

namespace NXKit {
namespace {
class CollectionCellLayer final : public CALayer {
public:
  CollectionCellLayer() = default;
  explicit CollectionCellLayer(CollectionCellLayer *layer)
      : CALayer(layer), _focusLift(layer->_focusLift), _collection(layer->_collection) {}

  void setFocusLift(NXFloat lift, std::weak_ptr<UICollectionView> collection) {
    if (_focusLift == lift && _collection.lock() == collection.lock()) return;
    onWillSet("focusLift");
    _focusLift = lift;
    _collection = std::move(collection);
  }
  std::shared_ptr<CALayer> copy() override { return new_shared<CollectionCellLayer>(this); }
  std::optional<AnimatableProperty> value(std::string key) override {
    if (key == "focusLift") return _focusLift;
    return CALayer::value(std::move(key));
  }

protected:
  NXAffineTransform renderingTransform() const override {
    if (_focusLift == 0) return NXAffineTransform::identity;
    const auto size = bounds().size;
    const auto scale = 1.f + .13f * _focusLift;
    auto scaleX = scale;
    if (const auto collection = _collection.lock(); collection && size.width > 0) {
      // Wide rows lift without pushing their leading and trailing content
      // outside the collection viewport.
      scaleX = std::clamp(collection->bounds().width() / size.width, 1.f, scale);
    }
    return {scaleX, 0, 0, scale, size.width * (1 - scaleX) / 2, size.height * (1 - scale) / 2};
  }
  void update(std::shared_ptr<CALayer> presentation, std::shared_ptr<CABasicAnimation> animation, float progress) override {
    if (animation->keyPath == "focusLift") {
      if (animation->fromValue) {
        if (const auto from = std::any_cast<NXFloat>(&*animation->fromValue)) {
          auto layer = std::static_pointer_cast<CollectionCellLayer>(presentation);
          layer->setFocusLift(std::clamp(std::lerp(*from, _focusLift, progress), 0.f, 1.f), _collection);
        }
      }
    } else {
      CALayer::update(std::move(presentation), std::move(animation), progress);
    }
  }

private:
  NXFloat _focusLift = 0;
  std::weak_ptr<UICollectionView> _collection;
};
}

// The cell layer only transforms ordinary canvas draws for focus lift.
bool Internal::LiveBlurGroup::isCollectionCellLayer(const CALayer& layer) {
  return typeid(layer) == typeid(CollectionCellLayer);
}

void UICollectionViewLayout::invalidateLayout() {
  if (auto view = collectionView())
    view->invalidateCollectionLayout();
}
// A cell owns selection gestures, while embedded controls own their touches.
// Keeping the framework action in didChangeState also leaves onStateChanged
// available to applications without replacing collection behavior.
class UICollectionViewCell::SelectionGesture final
    : public UITapGestureRecognizer,
      public UIGestureRecognizerDelegate {
public:
  explicit SelectionGesture(std::weak_ptr<UICollectionViewCell> cell)
      : _cell(std::move(cell)) {}
  bool
  gestureRecognizerShouldReceiveTouch(std::shared_ptr<UIGestureRecognizer>,
                                      std::shared_ptr<UITouch> touch) override {
    auto cell = _cell.lock();
    if (!cell)
      return false;
    // Dismissal wins on release, but selection would highlight on touch down.
    if (auto pan = cell->_layoutPan.lock(); pan && pan->suppressesSelectionTap())
      return false;
    for (auto hit = touch->view().lock(); hit && hit != cell;
         hit = hit->superview().lock())
      if (std::dynamic_pointer_cast<UIControl>(hit))
        return false;
    return true;
  }
  bool gestureRecognizerShouldReceivePress(std::shared_ptr<UIGestureRecognizer>,
                                           std::shared_ptr<UIPress>) override {
    // The cell responder handles controller presses, once per sequence.
    return false;
  }
  void touchesBegan(std::vector<std::shared_ptr<UITouch>> touches,
                    std::shared_ptr<UIEvent> event) override {
    UITapGestureRecognizer::touchesBegan(touches, event);
    if (_ownsHighlight || touches.empty())
      return;
    if (auto cell = _cell.lock(); cell && cell->beginInteractionHighlight()) {
      _ownsHighlight = true;
      _action = cell->_activate.lock();
    } else
      setState(UIGestureRecognizerState::failed);
  }
  void touchesEnded(std::vector<std::shared_ptr<UITouch>> touches,
                    std::shared_ptr<UIEvent> event) override {
    auto cell = _cell.lock();
    _endsInside = cell && !touches.empty() &&
                  cell->bounds().contains(touches.front()->locationIn(cell));
    UITapGestureRecognizer::touchesEnded(std::move(touches), std::move(event));
  }

protected:
  void didChangeState() override {
    if (state() != UIGestureRecognizerState::ended &&
        state() != UIGestureRecognizerState::failed &&
        state() != UIGestureRecognizerState::cancelled)
      return;
    auto cell = _cell.lock();
    auto action = std::move(_action);
    const bool activate = _ownsHighlight && _endsInside && cell &&
                          cell->_interactionHighlightPath.has_value() &&
                          state() == UIGestureRecognizerState::ended;
    if (_ownsHighlight) {
      _ownsHighlight = false;
      if (cell)
        cell->endInteractionHighlight();
    }
    if (activate && cell && action && action == cell->_activate.lock())
      (*action)();
  }
  void reset() override {
    if (_ownsHighlight) {
      _ownsHighlight = false;
      if (auto cell = _cell.lock())
        cell->endInteractionHighlight();
    }
    _action.reset();
    _endsInside = false;
    UITapGestureRecognizer::reset();
  }

private:
  std::weak_ptr<UICollectionViewCell> _cell;
  std::shared_ptr<std::function<void()>> _action;
  bool _ownsHighlight = false, _endsInside = false;
};
UICollectionViewCell::UICollectionViewCell(NXRect frame)
    : UICollectionReusableView(frame, new_shared<CollectionCellLayer>()), _contentView(new_shared<UIView>()) {
  addSubview(_contentView);
  auto tap =
      new_shared<SelectionGesture>(weak_from_base<UICollectionViewCell>());
  tap->delegate = tap;
  addGestureRecognizer(tap);
}
bool UICollectionViewCell::canBecomeFocused() {
  const auto collection = _collectionView.lock();
  return collection && _indexPath && !_activate.expired() && collection->canFocusCell(*_indexPath);
}
bool UICollectionViewCell::beginInteractionHighlight() {
  if (auto collection = _collectionView.lock())
    return collection->beginHighlight(shared_from_base<UICollectionViewCell>());
  return false;
}
void UICollectionViewCell::endInteractionHighlight() {
  if (auto collection = _collectionView.lock())
    collection->endHighlight(shared_from_base<UICollectionViewCell>());
  else if (_interactionHighlightPath) {
    _interactionHighlightPath.reset();
    _highlightNotificationSent = false;
    setHighlighted(false);
  }
}
void UICollectionViewCell::interactionDidBecomeUnavailable() {
  _selectPress = false;
  _selectPressAction.reset();
  endInteractionHighlight();
  UICollectionReusableView::interactionDidBecomeUnavailable();
}
void UICollectionViewCell::didUpdateFocusIn(UIFocusUpdateContext context, UIFocusAnimationCoordinator *coordinator) {
  UICollectionReusableView::didUpdateFocusIn(context, coordinator);
  const bool wasFocused = context.previouslyFocusedItem().lock().get() == this;
  const bool focused = context.nextFocusedItem().lock().get() == this;
  if (wasFocused && !focused) {
    _selectPress = false;
    if (std::exchange(_selectPressAction, nullptr)) endInteractionHighlight();
  }
  const auto traits = traitCollection();
  if (wasFocused == focused || !traits || traits->userInterfaceIdiom() != UIUserInterfaceIdiom::tv) return;
  const auto updateLift = [layer = std::static_pointer_cast<CollectionCellLayer>(layer()),
                           collection = _collectionView, focused] {
    layer->setFocusLift(focused ? 1.f : 0.f, collection);
  };
  if (coordinator) coordinator->addCoordinatedAnimations(updateLift);
  else updateLift();
}
void UICollectionViewCell::invalidateIntrinsicContentSize() {
  UICollectionReusableView::invalidateIntrinsicContentSize();
  if (auto collection = _collectionView.lock())
    collection->invalidateCollectionLayout();
}
void UICollectionViewCell::layoutSubviews() {
  UICollectionReusableView::layoutSubviews();
  _contentView->setFrame(bounds());
  if (auto pan = _layoutPan.lock()) pan->layout();
}
std::shared_ptr<UIView> UICollectionViewCell::hitTest(NXPoint point,
                                                     UIEvent *event) {
  if (_disappearing) return nullptr;
  auto hit = UICollectionReusableView::hitTest(point, event);
  // UIView converts through layout frames, which omit the translation of
  // the content layer. Respect normal interaction eligibility first.
  if (hit)
    if (auto pan = _layoutPan.lock())
      if (auto exposed = pan->hitTestExposedArea(point, event))
        return exposed;
  return hit;
}
void UICollectionViewCell::setEditing(bool value) {
  _editing = value;
  if (value)
    if (auto pan = _layoutPan.lock()) pan->clear();
  setNeedsLayout();
}
void UICollectionViewCell::setSelected(bool value) { _selected = value; }
void UICollectionViewCell::setHighlighted(bool value) { _highlighted = value; }
void UICollectionViewCell::prepareForReuse() {
  Internal::CollectionCellPan::detach(*this);
  endInteractionHighlight();
  _selectPressAction.reset();
  setSelected(false);
  setHighlighted(false);
  _selectPress = false;
  UIView::performWithoutAnimation([this] {
    auto cellLayer = std::static_pointer_cast<CollectionCellLayer>(layer());
    cellLayer->removeAnimation("focusLift");
    cellLayer->setFocusLift(0, {});
  });
}
void UICollectionViewCell::pressesBegan(
    std::set<std::shared_ptr<UIPress>> presses,
    std::shared_ptr<UIPressesEvent> event) {
  for (const auto &press : presses)
    if (press && press->type() == UIPressType::select) {
      if (!_selectPress) {
        _selectPress = true;
        auto action = _activate.lock();
        if (beginInteractionHighlight() && _selectPress &&
            action == _activate.lock())
          _selectPressAction = std::move(action);
      }
      return;
    }
  UIView::pressesBegan(std::move(presses), std::move(event));
}
void UICollectionViewCell::pressesEnded(
    std::set<std::shared_ptr<UIPress>> presses,
    std::shared_ptr<UIPressesEvent> event) {
  for (const auto &press : presses)
    if (press && press->type() == UIPressType::select && _selectPress) {
      _selectPress = false;
      auto action = std::move(_selectPressAction);
      if (action)
        endInteractionHighlight();
      if (action && action == _activate.lock())
        (*action)();
      return;
    }
  UIView::pressesEnded(std::move(presses), std::move(event));
}
void UICollectionViewCell::pressesCancelled(
    std::set<std::shared_ptr<UIPress>> presses,
    std::shared_ptr<UIPressesEvent> event) {
  for (const auto &press : presses)
    if (press && press->type() == UIPressType::select && _selectPress) {
      _selectPress = false;
      if (_selectPressAction) {
        _selectPressAction.reset();
        endInteractionHighlight();
      }
      return;
    }
  UIView::pressesCancelled(std::move(presses), std::move(event));
}
namespace {
class CollectionContentView final : public UIView {
public:
  std::shared_ptr<UIView> hitTest(NXPoint point, UIEvent *event) override {
    auto hit = UIView::hitTest(point, event);
    // Let background controls receive touches where no cell handles them.
    return hit.get() == this ? nullptr : hit;
  }
};
} // namespace

UICollectionView::UICollectionView(
    NXRect frame, std::shared_ptr<UICollectionViewLayout> layout)
    : UIScrollView(frame), _content(new_shared<CollectionContentView>()) {
  Internal::LiveBlurGroup::enable(*_content->layer());
  addSubview(_content);
  setClipsToBounds(true);
  setFocusTrackingMode(UIScrollViewFocusTrackingMode::focused);
  setCollectionViewLayout(std::move(layout));
}
void UICollectionView::setCollectionViewLayout(
    std::shared_ptr<UICollectionViewLayout> layout, bool animated) {
  if (!layout)
    throw std::invalid_argument("Collection view requires a layout");
  if (auto owner = layout->collectionView(); owner && owner.get() != this)
    throw std::invalid_argument(
        "Layout already belongs to another collection view");
  if (_layout)
    _layout->_collectionView.reset();
  _layout = std::move(layout);
  _layout->_collectionView = shared_from_base<UICollectionView>();
  // UIKit keeps the list-provided default once such a layout has been installed.
  if (_layout->enablesDefaultVerticalBounce())
    setDefaultAlwaysBounceVertical(true);
  invalidateCollectionLayout();
}
std::shared_ptr<UIView> UICollectionView::init() {
  return new_shared<UICollectionView>(
      NXRect{}, std::make_shared<UICollectionViewFlowLayout>());
}
bool UICollectionView::applyXMLAttribute(const std::string &name,
                                         const std::string &value) {
  if (UIScrollView::applyXMLAttribute(name, value))
    return true;
  if (name == "allowsFocus" || name == "allowsFocusDuringEditing" || name == "remembersLastFocusedIndexPath") {
    const auto parsed = valueToBool(value);
    if (!parsed) return false;
    if (name == "allowsFocus") setAllowsFocus(*parsed);
    else if (name == "allowsFocusDuringEditing") setAllowsFocusDuringEditing(*parsed);
    else setRemembersLastFocusedIndexPath(*parsed);
    return true;
  }
  if (auto flow =
          std::dynamic_pointer_cast<UICollectionViewFlowLayout>(_layout)) {
    if (name == "minimumLineSpacing") {
      if (auto parsed = valueToFloat(value)) {
        flow->setMinimumLineSpacing(*parsed);
        return true;
      }
      return false;
    }
    if (name == "minimumInteritemSpacing") {
      if (auto parsed = valueToFloat(value)) {
        flow->setMinimumInteritemSpacing(*parsed);
        return true;
      }
      return false;
    }
  }
  return false;
}
void UICollectionView::registerClass(CellFactory factory,
                                     std::string identifier) {
  if (!factory || identifier.empty())
    throw std::invalid_argument(
        "A cell factory and nonempty reuse identifier are required");
  _factories[identifier] = std::move(factory);
  _reuse.erase(identifier);
}
std::shared_ptr<UICollectionViewCell>
UICollectionView::dequeueReusableCellWithReuseIdentifier(
    const std::string &identifier, IndexPath path) {
  if (_reconfiguring && *_reconfiguring == key(path)) {
    auto cell = cellForItemAtIndexPath(path);
    if (!cell || cell->reuseIdentifier() != identifier)
      throw std::logic_error("Reconfigure requires the same reuse identifier");
    return cell;
  }
  auto factory = _factories.find(identifier);
  if (factory == _factories.end())
    throw std::invalid_argument("Unregistered collection cell: " + identifier);
  std::shared_ptr<UICollectionViewCell> cell;
  auto &pool = _reuse[identifier];
  if (!pool.empty()) {
    cell = std::move(pool.back());
    pool.pop_back();
    cell->prepareForReuse();
  } else
    cell = factory->second();
  if (!cell)
    throw std::logic_error("Collection cell factory returned null");
  if (cell->superview().lock())
    throw std::logic_error("A dequeued cell is already attached");
  cell->_reuseIdentifier = identifier;
  Internal::ViewTraitAccess::inherit(*cell, traitsForSubviews());
  // UIKit has installed the layout's list context by the time the cell
  // provider asks for defaultContentConfiguration().
  _layout->configureCell(cell, path);
  return cell;
}
int UICollectionView::numberOfSections() {
  auto source = dataSource.lock();
  return source ? std::max(0, source->numberOfSectionsInCollectionView(
                                  shared_from_base<UICollectionView>()))
                : 0;
}
int UICollectionView::numberOfItemsInSection(int section) {
  if (section < 0 || section >= numberOfSections())
    return 0;
  auto source = dataSource.lock();
  return source
             ? std::max(0, source->collectionViewNumberOfItemsInSection(
                               shared_from_base<UICollectionView>(), section))
             : 0;
}
bool UICollectionView::valid(IndexPath p) {
  return p.section() >= 0 && p.item() >= 0 &&
         p.section() < numberOfSections() &&
         p.item() < numberOfItemsInSection(p.section());
}
void UICollectionView::setAllowsFocus(bool value) {
  if (_allowsFocus == value) return;
  _allowsFocus = value;
  if (auto owner = window()) owner->updateFocus();
}
void UICollectionView::setAllowsFocusDuringEditing(bool value) {
  if (_allowsFocusDuringEditing == value) return;
  _allowsFocusDuringEditing = value;
  if (_editing) if (auto owner = window()) owner->updateFocus();
}
bool UICollectionView::canFocusCell(IndexPath path) {
  if (const auto target = std::dynamic_pointer_cast<UICollectionViewDelegate>(delegate.lock())) {
    if (const auto override = target->collectionViewCanFocusItemAtIndexPath(shared_from_base<UICollectionView>(), path))
      return *override;
  }
  return _allowsFocus && (!_editing || _allowsFocusDuringEditing);
}
std::optional<IndexPath> UICollectionView::indexPathForFocusItem(const std::shared_ptr<UIFocusItem> &item) {
  for (auto view = std::dynamic_pointer_cast<UIView>(item); view && view.get() != this;
       view = view->superview().lock()) {
    if (auto cell = std::dynamic_pointer_cast<UICollectionViewCell>(view);
        cell && cell->_collectionView.lock().get() == this) return cell->_indexPath;
  }
  return {};
}
UICollectionViewFocusUpdateContext UICollectionView::collectionFocusContext(UIFocusUpdateContext context) {
  return {context, indexPathForFocusItem(context.previouslyFocusedItem().lock()),
          indexPathForFocusItem(context.nextFocusedItem().lock())};
}
std::vector<std::shared_ptr<UIFocusEnvironment>> UICollectionView::preferredFocusEnvironments() {
  const auto target = std::dynamic_pointer_cast<UICollectionViewDelegate>(delegate.lock());
  auto path = _remembersLastFocus ? _lastFocusPath : std::nullopt;
  if ((!path || !valid(*path)) && target)
    path = target->indexPathForPreferredFocusedViewInCollectionView(shared_from_base<UICollectionView>());
  if (path && valid(*path)) {
    if (const auto cell = cellForItemAtIndexPath(*path); cell && cell->canBecomeFocused()) return {cell};
  }
  return {};
}
bool UICollectionView::shouldUpdateFocusIn(UIFocusUpdateContext context) {
  const auto target = std::dynamic_pointer_cast<UICollectionViewDelegate>(delegate.lock());
  if (target && !target->collectionViewShouldUpdateFocusInContext(shared_from_base<UICollectionView>(),
                                                                 collectionFocusContext(context))) return false;
  return UIScrollView::shouldUpdateFocusIn(context);
}
void UICollectionView::didUpdateFocusIn(UIFocusUpdateContext context, UIFocusAnimationCoordinator *coordinator) {
  const auto update = collectionFocusContext(context);
  if (auto next = update.nextFocusedIndexPath()) _lastFocusPath = next;
  UIScrollView::didUpdateFocusIn(context, coordinator);
  if (auto target = std::dynamic_pointer_cast<UICollectionViewDelegate>(delegate.lock()))
    target->collectionViewDidUpdateFocusInContext(shared_from_base<UICollectionView>(), update, coordinator);
}
void UICollectionView::recycle(
    Key k, const std::shared_ptr<UICollectionViewCell> &cell) {
  cell->_disappearing = false;
  auto action = cell->_activate.lock();
  cell->_activate.reset();
  if (auto it = _activation.find(k);
      it != _activation.end() && it->second == action)
    _activation.erase(it);
  cell->endInteractionHighlight();
  const auto owner = window();
  const auto focused = owner ? std::dynamic_pointer_cast<UIView>(owner->focusSystem()->focusedItem().lock()) : nullptr;
  const bool heldFocus = focused && focused->isDescendantOf(cell);
  cell->_indexPath.reset();
  cell->_collectionView.reset();
  cell->removeFromSuperview();
  if (!heldFocus && !cell->reuseIdentifier().empty())
    _reuse[cell->reuseIdentifier()].push_back(cell);
}
void UICollectionView::reloadData() {
  if (_layingOut) {
    _reloadPending = true;
    setNeedsLayout();
    return;
  }
  finishTransition(false);
  _counts.reset();
  if (auto owner = window())
    if (auto path = indexPathForFocusItem(owner->focusSystem()->focusedItem().lock())) _reloadFocusPath = path;
  for (const auto &[key, view] : _supplementary)
    view->removeFromSuperview();
  _supplementary.clear();
  const auto previous = std::move(_visible);
  _visible.clear();
  for (const auto &[k, cell] : previous)
    recycle(k, cell);
  std::erase_if(_selection,
                [&](Key k) { return !valid(IndexPath(k.second, k.first)); });
  invalidateCollectionLayout();
}
void UICollectionView::invalidateCollectionLayout() {
  _invalid = true;
  setNeedsLayout();
}
std::shared_ptr<UICollectionViewCell>
UICollectionView::cellForItemAtIndexPath(IndexPath p) const {
  auto it = _visible.find(key(p));
  return it == _visible.end() ? nullptr : it->second;
}
std::vector<IndexPath> UICollectionView::indexPathsForVisibleItems() const {
  std::vector<IndexPath> out;
  for (const auto &[k, cell] : _visible)
    if (cell->frame().intersects(bounds()))
      out.emplace_back(k.second, k.first);
  return out;
}
std::vector<IndexPath> UICollectionView::indexPathsForSelectedItems() const {
  std::vector<IndexPath> out;
  for (auto k : _selection)
    out.emplace_back(k.second, k.first);
  return out;
}
void UICollectionView::selectItemAtIndexPath(IndexPath p, bool animated) {
  if (!valid(p))
    throw std::out_of_range("Collection selection index out of range");
  if (!(_editing ? _multipleDuringEditing : _allowsMultipleSelection)) {
    auto old = _selection;
    for (auto k : old)
      if (k != key(p))
        deselectItemAtIndexPath({k.second, k.first}, animated);
  }
  _selection.insert(key(p));
  if (auto cell = cellForItemAtIndexPath(p))
    cell->setSelected(true);
}
void UICollectionView::deselectItemAtIndexPath(IndexPath p, bool animated) {
  _selection.erase(key(p));
  if (auto cell = cellForItemAtIndexPath(p))
    cell->setSelected(false);
}
bool UICollectionView::beginHighlight(
    const std::shared_ptr<UICollectionViewCell> &cell) {
  if (cell->_interactionHighlightPath || cell->superview().lock() != _content)
    return false;
  auto it =
      std::find_if(_visible.begin(), _visible.end(),
                   [&](const auto &entry) { return entry.second == cell; });
  if (it == _visible.end())
    return false;
  const IndexPath path(it->first.second, it->first.first);
  auto action = cell->_activate.lock();
  const auto attached = [&] {
    return action && cell->_activate.lock() == action &&
           cellForItemAtIndexPath(path) == cell &&
           cell->superview().lock() == _content;
  };
  auto self = shared_from_base<UICollectionView>();
  auto observer =
      std::dynamic_pointer_cast<UICollectionViewDelegate>(delegate.lock());
  // Apple specifies that a highlight veto skips the entire user selection
  // process. Programmatic setHighlighted deliberately does not enter here.
  if ((observer &&
       !observer->collectionViewShouldHighlightItemAtIndexPath(self, path)) ||
      !attached())
    return false;
  cell->_interactionHighlightPath = path;
  cell->_highlightNotificationSent = false;
  cell->setHighlighted(true);
  if (!attached() || !cell->_interactionHighlightPath)
    return false;
  cell->_highlightNotificationSent = observer != nullptr;
  if (observer)
    observer->collectionViewDidHighlightItemAtIndexPath(self, path);
  return attached() && cell->_interactionHighlightPath.has_value();
}
void UICollectionView::endHighlight(
    const std::shared_ptr<UICollectionViewCell> &cell) {
  if (!cell->_interactionHighlightPath)
    return;
  auto path = *cell->_interactionHighlightPath;
  const bool notified = cell->_highlightNotificationSent;
  cell->_interactionHighlightPath.reset();
  cell->_highlightNotificationSent = false;
  cell->setHighlighted(false);
  if (notified)
    if (auto observer = std::dynamic_pointer_cast<UICollectionViewDelegate>(
            delegate.lock()))
      observer->collectionViewDidUnhighlightItemAtIndexPath(
          shared_from_base<UICollectionView>(), path);
}
void UICollectionView::activate(IndexPath p) {
  if (!_allowsSelection || !valid(p))
    return;
  auto cell = cellForItemAtIndexPath(p);
  auto action = cell ? cell->_activate.lock() : nullptr;
  auto observer =
      std::dynamic_pointer_cast<UICollectionViewDelegate>(delegate.lock());
  auto self = shared_from_base<UICollectionView>();
  if (observer && !observer->collectionViewShouldSelectItemAtIndexPath(self, p))
    return;
  if (!valid(p) || !cell || cellForItemAtIndexPath(p) != cell ||
      cell->_activate.lock() != action || cell->superview().lock() != _content)
    return;
  if (auto source = dataSource.lock();
      source && source->collectionViewToggleExpansionAtIndexPath(p))
    return;
  if ((_editing ? _multipleDuringEditing : _allowsMultipleSelection) &&
      _selection.contains(key(p))) {
    deselectItemAtIndexPath(p);
    if (observer)
      observer->collectionViewDidDeselectItemAtIndexPath(self, p);
    return;
  }
  selectItemAtIndexPath(p);
  if (observer)
    observer->collectionViewDidSelectItemAtIndexPath(self, p);
}
void UICollectionView::setBackgroundView(std::shared_ptr<UIView> view) {
  if (_backgroundView == view)
    return;
  if (view && (view.get() == this || isDescendantOf(view)))
    throw std::invalid_argument(
        "Collection background creates a hierarchy cycle");
  if (_backgroundView)
    _backgroundView->removeFromSuperview();
  _backgroundView = std::move(view);
  if (_backgroundView) {
    insertSubviewAt(_backgroundView, 0);
    _backgroundView->setFrame(bounds());
  }
  setNeedsLayout();
}
void UICollectionView::setEditing(bool editing, bool animated) {
  if (_editing == editing)
    return;
  _editing = editing;
  for (const auto &[key, cell] : _visible)
    cell->setEditing(editing);
  invalidateCollectionLayout();
  if (auto owner = window()) owner->updateFocus();
}
void UICollectionView::setBounds(NXRect value) {
  const bool moved = bounds().origin != value.origin;
  UIScrollView::setBounds(value);
  if (moved)
    setNeedsLayout();
}
void UICollectionView::layoutMarginsDidChange() {
  UIScrollView::layoutMarginsDidChange();
  invalidateCollectionLayout();
}
bool UICollectionView::contentOverflowsHorizontally(NXFloat visibleWidth) const {
  return (!_layout || !_layout->fitsViewportWidth()) &&
         UIScrollView::contentOverflowsHorizontally(visibleWidth);
}
void UICollectionView::safeAreaInsetsDidChange() {
  UIScrollView::safeAreaInsetsDidChange();
  const auto safe = safeAreaInsets();
  if (safe.left != _lastLayoutSafeArea.left || safe.right != _lastLayoutSafeArea.right)
    invalidateCollectionLayout();
  _lastLayoutSafeArea = safe;
}
void UICollectionView::layoutSubviews() {
  if (_layingOut)
    return;
  _layingOut = true;
  struct LayoutGuard {
    bool &flag;
    ~LayoutGuard() { flag = false; }
  } guard{_layingOut};
  UIView::layoutSubviews();
  const auto previousViewport = _lastViewport;
  const bool resizing = previousViewport != bounds().size && previousViewport.width > 0 &&
                        previousViewport.height > 0;
  if (!resizing)
    layoutScrollGeometry();
  const auto adjusted = adjustedContentInset();
  const UIEdgeInsets horizontalInset{0, adjusted.left, 0, adjusted.right};
  const auto viewport = bounds().size;
  const bool needsPrepare = _invalid || _lastViewport.width != viewport.width ||
      _lastHorizontalInset != horizontalInset ||
      (_lastViewport.height != viewport.height && _layout->invalidatesOnViewportHeightChange());
  _lastViewport = viewport;
  if (needsPrepare) {
    _invalid = false;
    _lastHorizontalInset = horizontalInset;
    _layout->prepareLayout();
    if (_reloadPending) {
      _reloadPending = false;
      _layingOut = false;
      reloadData();
      return;
    }
    _counts = itemCounts();
    _preparedSource = dataSource;
    const auto size = _layout->collectionViewContentSize();
    _content->setFrame({{}, size});
    setContentSize(size);
  }
  if (resizing) {
    // Mounted cells still have their old frames, while the layout already
    // knows the new ones. Resolve the leading visible cell before recycling.
    const auto inset = adjustedContentInset();
    const auto position = contentOffset() + NXPoint{inset.left, inset.top};
    const NXRect visible{position, previousViewport};
    std::optional<NXPoint> anchor;
    NXFloat best = std::numeric_limits<NXFloat>::infinity();
    for (const auto& [key, cell] : _visible) {
      const auto frame = cell->frame();
      if (!visible.intersects(frame) || frame.maxY() <= position.y || frame.maxX() <= position.x ||
          frame.width() <= 0 || frame.height() <= 0)
        continue;
      const auto distance = std::hypot(std::max(0.f, frame.minX() - position.x),
                                       std::max(0.f, frame.minY() - position.y));
      if (distance >= best) continue;
      const auto item = _layout->layoutAttributesForItemAtIndexPath({key.second, key.first});
      if (!item) continue;
      best = distance;
      const auto project = [](NXFloat delta, NXFloat oldLength, NXFloat length) {
        return delta < 0 ? delta : delta / oldLength * length;
      };
      anchor = item->frame.origin + NXPoint{
          project(position.x - frame.minX(), frame.width(), item->frame.width()),
          project(position.y - frame.minY(), frame.height(), item->frame.height())};
      if (distance == 0) break;
    }
    layoutScrollGeometry(anchor);
  }
  if (_backgroundView)
    _backgroundView->setFrame(bounds());
  auto query = bounds();
  query.origin.y -= query.height();
  query.origin.x -= query.width();
  query.size.height *= 3;
  query.size.width *= 3;
  auto attributes = _layout->layoutAttributesForElementsInRect(query);
  std::set<Key> wanted;
  std::set<std::tuple<std::string, int, int>> supplementaryWanted;
  for (const auto &item : attributes) {
    if (item.representedElementKind.empty())
      wanted.insert(key(item.indexPath));
    else
      supplementaryWanted.emplace(item.representedElementKind,
                                  item.indexPath.section(),
                                  item.indexPath.item());
  }
  // A move can cross the entire viewport. Keep its original cell
  // mounted until completion, even if the destination is outside prefetch.
  for (auto k : _transitionItems) {
    if (!wanted.insert(k).second || !needsPrepare)
      continue;
    if (auto item = _layout->layoutAttributesForItemAtIndexPath(
            {k.second, k.first}))
      attributes.push_back(*item);
  }
  for (auto it = _supplementary.begin(); it != _supplementary.end();) {
    if (!supplementaryWanted.contains(it->first)) {
      it->second->removeFromSuperview();
      it = _supplementary.erase(it);
    } else
      ++it;
  }
  std::vector<std::pair<Key, std::shared_ptr<UICollectionViewCell>>> removed;
  for (auto it = _visible.begin(); it != _visible.end();)
    if (!wanted.contains(it->first) && !it->second->isFocused()) {
      removed.push_back(*it);
      it = _visible.erase(it);
    } else
      ++it;
  for (auto &[k, cell] : removed)
    recycle(k, cell);
  if (auto source = dataSource.lock())
    for (const auto &item : attributes) {
      if (!item.representedElementKind.empty()) {
        const auto k =
            std::tuple{item.representedElementKind, item.indexPath.section(),
                       item.indexPath.item()};
        auto it = _supplementary.find(k);
        if (it == _supplementary.end()) {
          auto supplementary =
              source->collectionViewViewForSupplementaryElementOfKind(
                  shared_from_base<UICollectionView>(),
                  item.representedElementKind, item.indexPath);
          if (_reloadPending)
            break;
          if (!supplementary)
            throw std::logic_error("Missing supplementary view provider");
          _content->addSubview(supplementary);
          it = _supplementary.emplace(k, supplementary).first;
        }
        if (it->second->frame() != item.frame)
          it->second->setFrame(item.frame);
        continue;
      }
      const auto k = key(item.indexPath);
      auto it = _visible.find(k);
      if (it == _visible.end()) {
        auto cell = source->collectionViewCellForItemAtIndexPath(
            shared_from_base<UICollectionView>(), item.indexPath);
        if (_reloadPending)
          break;
        if (!cell)
          throw std::logic_error("Collection data source returned a null cell");
        if (cell->superview().lock())
          throw std::logic_error(
              "Collection data source returned an attached cell");
        auto action = std::make_shared<std::function<void()>>(
            [weak = weak_from_base<UICollectionView>(),
             weakCell = std::weak_ptr<UICollectionViewCell>(cell)] {
              if (auto collection = weak.lock())
                if (auto cell = weakCell.lock();
                    cell && cell->_indexPath &&
                    collection->cellForItemAtIndexPath(*cell->_indexPath) == cell &&
                    cell->superview().lock() == collection->_content)
                  collection->activate(*cell->_indexPath);
            });
        cell->_activate = action;
        cell->_indexPath = item.indexPath;
        cell->_collectionView = shared_from_base<UICollectionView>();
        cell->setEditing(_editing);
        _activation[k] = action;
        _layout->configureCell(cell, item.indexPath);
        cell->setSelected(_selection.contains(k));
        _content->addSubview(cell);
        it = _visible.emplace(k, std::move(cell)).first;
      }
      if (it->second->frame() != item.frame)
        it->second->setFrame(item.frame);
    }
  _layingOut = false;
  if (_reloadPending) {
    _reloadPending = false;
    reloadData();
  }
  if (const auto path = std::exchange(_reloadFocusPath, std::nullopt)) {
    if (auto owner = window()) {
      const auto focused = std::dynamic_pointer_cast<UIView>(owner->focusSystem()->focusedItem().lock());
      if ((!focused || focused->window() != owner) &&
          !owner->focusSystem()->requestFocusUpdate(cellForItemAtIndexPath(*path))) owner->updateFocus();
    }
  }
}
UICollectionViewLayoutAttributes
UICollectionView::preferredLayoutAttributesForItemAtIndexPath(IndexPath path,
                                                              NXSize estimate) {
  auto source = dataSource.lock();
  if (!source || !valid(path))
    return {path, {{}, estimate}};
  auto* metrics = Internal::RenderPerformance::current;
  if (metrics)
    ++metrics->collectionSizingCalls;
  Internal::RenderPerformanceScope sizing(metrics ? &metrics->collectionSizingMs : nullptr);
  auto cell = source->collectionViewCellForItemAtIndexPath(
      shared_from_base<UICollectionView>(), path);
  if (!cell)
    throw std::logic_error("Null self-sizing cell");
  if (cell->superview().lock())
    throw std::logic_error("Self-sizing cell already attached");
  Internal::ViewTraitAccess::inherit(*cell, traitsForSubviews());
  cell->setEditing(_editing);
  _layout->configureCell(cell, path);
  cell->setFrame({{}, estimate});
  cell->layoutIfNeeded();
  auto result = cell->preferredLayoutAttributesFitting({path, {{}, estimate}});
  cell->prepareForReuse();
  if (!cell->reuseIdentifier().empty())
    _reuse[cell->reuseIdentifier()].push_back(cell);
  if (!std::isfinite(result.frame.height()) || result.frame.height() < 0)
    throw std::invalid_argument("Invalid preferred cell height");
  return result;
}
namespace {
void requireSize(NXSize s) {
  if (!std::isfinite(s.width) || !std::isfinite(s.height) || s.width <= 0 ||
      s.height <= 0)
    throw std::invalid_argument(
        "Collection item size must be positive and finite");
}
void requireSpacing(NXFloat v) {
  if (!std::isfinite(v) || v < 0)
    throw std::invalid_argument(
        "Collection spacing must be finite and nonnegative");
}
} // namespace
void UICollectionViewFlowLayout::setScrollDirection(
    UICollectionViewScrollDirection value) {
  if (value != UICollectionViewScrollDirection::vertical &&
      value != UICollectionViewScrollDirection::horizontal)
    throw std::invalid_argument("Unknown flow direction");
  if (_direction == value)
    return;
  _direction = value;
  invalidateLayout();
}
void UICollectionViewFlowLayout::setItemSize(NXSize size) {
  requireSize(size);
  _itemSize = size;
  invalidateLayout();
}
void UICollectionViewFlowLayout::setMinimumLineSpacing(NXFloat value) {
  requireSpacing(value);
  _lineSpacing = value;
  invalidateLayout();
}
void UICollectionViewFlowLayout::setMinimumInteritemSpacing(NXFloat value) {
  requireSpacing(value);
  _itemSpacing = value;
  invalidateLayout();
}
void UICollectionViewFlowLayout::setSectionInset(UIEdgeInsets inset) {
  for (auto value : {inset.top, inset.left, inset.bottom, inset.right})
    requireSpacing(value);
  _sectionInset = inset;
  invalidateLayout();
}
void UICollectionViewFlowLayout::setSectionInsetReference(
    UICollectionViewFlowLayoutSectionInsetReference value) {
  if (value != UICollectionViewFlowLayoutSectionInsetReference::contentInset &&
      value != UICollectionViewFlowLayoutSectionInsetReference::safeArea &&
      value != UICollectionViewFlowLayoutSectionInsetReference::layoutMargins)
    throw std::invalid_argument("Unknown inset reference");
  _insetReference = value;
  invalidateLayout();
}
void UICollectionViewFlowLayout::prepareLayout() {
  _attributes.clear();
  auto collection = collectionView();
  if (!collection) {
    _contentSize = {};
    return;
  }
  auto reference = UIEdgeInsets{};
  if (_insetReference ==
      UICollectionViewFlowLayoutSectionInsetReference::layoutMargins)
    reference = collection->layoutMargins();
  if (_insetReference ==
      UICollectionViewFlowLayoutSectionInsetReference::safeArea)
    reference = collection->safeAreaInsets();
  const bool horizontal =
      _direction == UICollectionViewScrollDirection::horizontal;
  // Margins in the scrolling direction include the scroll view's safe area.
  // That area is already represented by adjustedContentInset/contentOffset;
  // only the remainder belongs in the content layout's coordinates.
  const auto adjusted = collection->adjustedContentInset();
  if (horizontal) {
    reference.left = std::max(0.f, reference.left - adjusted.left);
    reference.right = std::max(0.f, reference.right - adjusted.right);
  } else {
    reference.top = std::max(0.f, reference.top - adjusted.top);
    reference.bottom = std::max(0.f, reference.bottom - adjusted.bottom);
  }
  if (horizontal)
    reference = {reference.left, reference.top, reference.right,
                 reference.bottom};
  const auto inset =
      horizontal ? UIEdgeInsets{_sectionInset.left, _sectionInset.top,
                                _sectionInset.right, _sectionInset.bottom}
                 : _sectionInset;
  const auto width =
      horizontal ? collection->bounds().height() : collection->bounds().width();
  const NXFloat left = reference.left + inset.left,
                right = width - reference.right - inset.right;
  NXFloat y = 0;
  auto observer = std::dynamic_pointer_cast<UICollectionViewDelegateFlowLayout>(
      collection->delegate.lock());
  for (int section = 0; section < collection->numberOfSections(); ++section) {
    y += reference.top + inset.top;
    NXFloat x = left, rowHeight = 0;
    std::vector<size_t> row;
    const auto flush = [&](bool finalRow) {
      if (row.empty())
        return;
      // UIKit keeps the requested spacing in the last row of a
      // delegate-sized section, even when there is room for another item.
      if (row.size() > 1 && !(finalRow && observer)) {
        const auto remaining = std::max(0.f, right - (x - _itemSpacing));
        const auto extra = remaining / NXFloat(row.size() - 1);
        for (size_t i = 0; i < row.size(); ++i)
          _attributes[row[i]].frame.origin.x += extra * NXFloat(i);
      }
      y += rowHeight + _lineSpacing;
      x = left;
      rowHeight = 0;
      row.clear();
    };
    for (int item = 0; item < collection->numberOfItemsInSection(section);
         ++item) {
      const IndexPath path(item, section);
      auto size =
          observer ? observer->collectionViewLayoutSizeForItemAtIndexPath(
                         collection, collection->collectionViewLayout(), path)
                   : _itemSize;
      requireSize(size);
      if (horizontal)
        size = {size.height, size.width};
      if (x > left && x + size.width > right + .01f)
        flush(false);
      row.push_back(_attributes.size());
      _attributes.push_back({path, {x, y, size.width, size.height}});
      x += size.width + _itemSpacing;
      rowHeight = std::max(rowHeight, size.height);
    }
    if (!row.empty()) {
      flush(true);
      y -= _lineSpacing;
    }
    y += reference.bottom + inset.bottom;
  }
  if (horizontal)
    for (auto &attributes : _attributes) {
      const auto f = attributes.frame;
      attributes.frame = {f.minY(), f.minX(), f.height(), f.width()};
    }
  _contentSize = horizontal ? NXSize{std::max(0.f, y), width}
                            : NXSize{width, std::max(0.f, y)};
}
std::vector<UICollectionViewLayoutAttributes>
UICollectionViewFlowLayout::layoutAttributesForElementsInRect(
    NXRect rect) const {
  std::vector<UICollectionViewLayoutAttributes> result;
  for (const auto &a : _attributes)
    if (a.frame.intersects(rect))
      result.push_back(a);
  return result;
}
std::optional<UICollectionViewLayoutAttributes>
UICollectionViewFlowLayout::layoutAttributesForItemAtIndexPath(
    IndexPath p) const {
  for (const auto &a : _attributes)
    if (a.indexPath == p)
      return a;
  return {};
}
} // namespace NXKit
