#include "CollectionCellInteraction.hpp"
#include <CABasicAnimation.h>
#include <UICollectionView.h>
#include <UIWindow.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace NXKit {
namespace {
void require(bool valid) {
  if (!valid)
    throw std::invalid_argument(
        "Invalid collection update: conflicting indices or counts");
}

// Deletions and move sources refer to the old model. Reserve insertions and
// move destinations in the final model, then fill every hole in original order.
template <class T> struct Edits {
  std::set<T> removed, inserted, reload;
  std::map<T, T> moves;

  void move(T from, T to) {
    require(removed.insert(from).second);
    require(inserted.insert(to).second);
    moves.emplace(from, to);
  }
  template <class Source, class Destination>
  void validate(Source before, Destination after) const {
    for (auto k : removed)
      require(before(k));
    for (auto k : inserted)
      require(after(k));
    for (auto k : reload)
      require(before(k) && !removed.contains(k));
  }
  void fill(std::map<T, T> &map, auto oldKey, int oldCount, auto newKey,
            int newCount) const {
    int j = 0;
    for (int i = 0; i < oldCount; ++i) {
      auto from = oldKey(i);
      if (removed.contains(from))
        continue;
      while (j < newCount && inserted.contains(newKey(j)))
        ++j;
      require(j < newCount);
      map.emplace(from, newKey(j++));
    }
    while (j < newCount)
      require(inserted.contains(newKey(j++)));
  }
};
} // namespace
struct UICollectionView::Batch {
  Edits<int> sections;
  Edits<Key> items;
  std::set<Key> reconfigure;
  std::vector<std::function<void(bool)>> completions;

  UpdateMap resolve(const std::vector<int> &old,
                    const std::vector<int> &current) const {
    UpdateMap result;
    auto validSection = [](int s, const auto &counts) {
      return s >= 0 && size_t(s) < counts.size();
    };
    sections.validate([&](int s) { return validSection(s, old); },
                      [&](int s) { return validSection(s, current); });
    result.sections = sections.moves;
    auto index = [](int i) { return i; };
    sections.fill(result.sections, index, int(old.size()), index,
                  int(current.size()));
    auto validItem = [&](Key k, const auto &counts) {
      return validSection(k.first, counts) && k.second >= 0 &&
             k.second < counts[k.first];
    };
    auto before = [&](Key k) {
      return validItem(k, old) && result.sections.contains(k.first) &&
             !sections.reload.contains(k.first);
    };
    items.validate(before, [&](Key k) {
      return validItem(k, current) &&
             (!sections.inserted.contains(k.first) ||
              std::any_of(sections.moves.begin(), sections.moves.end(),
                          [&](auto m) { return m.second == k.first; }));
    });
    result.items = items.moves;
    for (auto [from, to] : result.sections) {
      if (sections.reload.contains(from)) {
        result.reloadSections.insert(to);
        continue;
      }
      items.fill(
          result.items, [from](int i) { return Key{from, i}; }, old[from],
          [to](int i) { return Key{to, i}; }, current[to]);
    }
    for (auto k : items.reload)
      result.reload.insert(result.items.at(k));
    for (auto k : reconfigure) {
      require(before(k) && !items.removed.contains(k) &&
              !items.reload.contains(k));
      result.reconfigure.insert(result.items.at(k));
    }
    return result;
  }
};

std::vector<int> UICollectionView::itemCounts() {
  std::vector<int> counts(numberOfSections());
  for (int s = 0; s < int(counts.size()); ++s)
    counts[s] = numberOfItemsInSection(s);
  return counts;
}
void UICollectionView::performBatchUpdates(
    const std::function<void()> &updates,
    std::function<void(bool)> completion) {
  if (_layingOut)
    throw std::logic_error("Collection updates during layout");
  const bool outer = !_batch;
  if (outer)
    _batch = std::make_shared<Batch>();
  try {
    if (updates)
      updates();
    if (completion)
      _batch->completions.push_back(std::move(completion));
  } catch (...) {
    if (outer)
      _batch.reset();
    throw;
  }
  if (!outer)
    return;
  auto batch = std::exchange(_batch, {});
  auto done = [batch](bool finished) {
    for (auto &callback : batch->completions)
      callback(finished);
  };
  if (!_counts || _preparedSource.lock() != dataSource.lock()) {
    reloadData();
    done(true);
    return;
  }
  auto plan = batch->resolve(*_counts, itemCounts());
  applyUpdates(plan, true, std::move(done));
}
void UICollectionView::recordUpdate(const std::function<void(Batch &)> &edit) {
  if (_batch)
    edit(*_batch);
  else
    performBatchUpdates([&] { edit(*_batch); });
}
void UICollectionView::insertSections(const std::set<int> &sections) {
  recordUpdate([&](Batch &b) {
    for (auto s : sections)
      require(b.sections.inserted.insert(s).second);
  });
}
void UICollectionView::deleteSections(const std::set<int> &sections) {
  recordUpdate([&](Batch &b) {
    for (auto s : sections)
      require(b.sections.removed.insert(s).second);
  });
}
void UICollectionView::reloadSections(const std::set<int> &sections) {
  recordUpdate([&](Batch &b) {
    for (auto s : sections)
      require(b.sections.reload.insert(s).second);
  });
}
void UICollectionView::moveSection(int from, int to) {
  recordUpdate([&](Batch &b) { b.sections.move(from, to); });
}
void UICollectionView::insertItemsAtIndexPaths(
    const std::vector<IndexPath> &paths) {
  recordUpdate([&](Batch &b) {
    for (auto p : paths)
      require(b.items.inserted.insert(key(p)).second);
  });
}
void UICollectionView::deleteItemsAtIndexPaths(
    const std::vector<IndexPath> &paths) {
  recordUpdate([&](Batch &b) {
    for (auto p : paths)
      require(b.items.removed.insert(key(p)).second);
  });
}
void UICollectionView::reloadItemsAtIndexPaths(
    const std::vector<IndexPath> &paths) {
  recordUpdate([&](Batch &b) {
    for (auto p : paths)
      require(b.items.reload.insert(key(p)).second);
  });
}
void UICollectionView::reconfigureItemsAtIndexPaths(
    const std::vector<IndexPath> &paths) {
  recordUpdate([&](Batch &b) {
    for (auto p : paths)
      require(b.reconfigure.insert(key(p)).second);
  });
}
void UICollectionView::moveItemAtIndexPath(IndexPath from, IndexPath to) {
  recordUpdate([&](Batch &b) { b.items.move(key(from), key(to)); });
}

namespace {
struct State {
  NXPoint position;
  NXRect bounds;
  NXFloat opacity;
  explicit State(const std::shared_ptr<UIView> &view) {
    auto layer = view->layer()->presentationOrSelf();
    position = layer->position();
    bounds = layer->bounds();
    opacity = layer->opacity();
  }
};
} // namespace

// Model frames and index paths change together. Only presentation layers
// interpolate. Outgoing views stay mounted but leave the data source and
// cannot be dequeued until their transition completes.
struct UICollectionView::Transition {
  std::map<Key, std::shared_ptr<UICollectionViewCell>> outgoing;
  std::vector<std::shared_ptr<UICollectionReusableView>> headers;
  std::vector<std::pair<std::shared_ptr<CALayer>, std::string>> animations;
  std::vector<std::pair<std::shared_ptr<CALayer>, NXFloat>> depths;
  void placeBehind(const std::shared_ptr<UIView> &view, NXFloat offset) {
    auto layer = view->layer();
    depths.emplace_back(layer, layer->zPosition());
    layer->setZPosition(layer->zPosition() - offset);
  }
  std::shared_ptr<UIViewAnimationGroup> group;
  std::shared_ptr<CAMediaTimingFunction> curve;
  std::function<void(bool)> completion;
  double duration = 0;

  void start(bool swipe, std::weak_ptr<UICollectionView> owner) {
    duration = swipe ? .42 : .46;
    // The critically damped response is slightly faster for a committed swipe.
    curve = std::make_shared<CAMediaTimingFunction>(
        [rate = duration * (swipe ? 23.6 : 21.)](double t) {
          auto x = rate * t;
          return 1 - (1 + x) * std::exp(-x);
        });
    group = std::make_shared<UIViewAnimationGroup>(
        UIViewAnimationOptions::preferredFramesPerSecond120,
        [owner](bool finished) {
          if (auto view = owner.lock())
            view->finishTransition(finished);
        });
    group->_synchronizeFirstFrame = true;
  }
  template <class T>
  void animate(const std::shared_ptr<UIView> &view, const std::string &property,
               T from, T to) {
    if (from == to)
      return;
    auto layer = view->layer();
    auto animation = std::make_shared<CABasicAnimation>(property);
    animation->fromValue = from;
    animation->toValue = to;
    animation->duration = duration;
    animation->timingFunction = curve;
    animation->animationGroup = group;
    auto name = "collection." + property;
    layer->add(animation, name);
    animations.emplace_back(layer, name);
  }
  void move(const std::shared_ptr<UIView> &view, const State &old) {
    auto layer = view->layer();
    animate(view, "position", old.position, layer->position());
    animate(view, "bounds", old.bounds, layer->bounds());
    animate(view, "opacity", old.opacity, layer->opacity());
  }
};

void UICollectionView::finishTransition(bool finished) {
  auto transition = std::exchange(_transition, {});
  if (!transition)
    return;
  _transitionItems.clear();
  if (transition->group)
    transition->group->completion.reset();
  for (auto &[layer, name] : transition->animations)
    layer->removeAnimation(name);
  for (auto &[layer, depth] : transition->depths)
    layer->setZPosition(depth);
  for (auto &[k, cell] : transition->outgoing)
    recycle(k, cell);
  for (auto &view : transition->headers)
    view->removeFromSuperview();
  if (!transition->animations.empty())
    setNeedsLayout();
  if (transition->completion)
    transition->completion(finished);
}

void UICollectionView::applyUpdates(const UpdateMap &plan, bool animated,
                                    std::function<void(bool)> completion) {
  const bool animate = animated && !_performWithoutAnimationTick && window() &&
                       !isHidden() && bounds().width() > 0 &&
                       bounds().height() > 0;
  std::map<std::shared_ptr<UIView>, State> previous;
  auto save = [&](auto &&visit, const std::shared_ptr<UIView> &view,
                  bool subtree) -> void {
    previous.emplace(view, State(view));
    if (subtree)
      for (auto &child : view->subviews())
        visit(visit, child, true);
  };
  if (animate) {
    for (auto &[k, cell] : _visible) {
      auto it = plan.items.find(k);
      save(save, cell,
           it != plan.items.end() && plan.reconfigure.contains(it->second));
    }
    for (auto &[k, header] : _supplementary)
      save(save, header, false);
  }
  // An interrupted completion can itself enqueue an update. Deliver it
  // only once the next model, paths and presentation are all consistent.
  auto interrupted = _transition ? std::exchange(_transition->completion, {})
                                 : std::function<void(bool)>{};
  finishTransition(false);
  auto transition = std::make_shared<Transition>();
  transition->completion = std::move(completion);
  auto remap = [&](std::optional<IndexPath> &path) {
    if (!path)
      return;
    auto it = plan.items.find(key(*path));
    if (it == plan.items.end())
      path.reset();
    else
      path = IndexPath(it->second.second, it->second.first);
  };
  remap(_lastFocusPath);
  remap(_reloadFocusPath);
  std::set<Key> selection;
  for (auto k : _selection)
    if (auto it = plan.items.find(k); it != plan.items.end())
      selection.insert(it->second);
  _selection = std::move(selection);

  auto oldActivation = std::exchange(_activation, {});
  auto oldVisible = std::exchange(_visible, {});
  for (auto &[k, cell] : oldVisible) {
    auto it = plan.items.find(k);
    if (it == plan.items.end() || plan.reload.contains(it->second) ||
        plan.reloadSections.contains(it->second.first)) {
      cell->_activate.reset();
      cell->_indexPath.reset();
      cell->_collectionView.reset();
      cell->_disappearing = true;
      transition->outgoing.emplace(k, cell);
      continue;
    }
    auto dest = it->second;
    cell->_indexPath = IndexPath(dest.second, dest.first);
    if (cell->_interactionHighlightPath)
      cell->_interactionHighlightPath = cell->_indexPath;
    _visible.emplace(dest, cell);
    if (animate)
      _transitionItems.insert(dest);
    _activation.emplace(dest, oldActivation.at(k));
  }
  auto oldHeaders = std::exchange(_supplementary, {});
  for (auto &[k, view] : oldHeaders) {
    auto [kind, section, item] = k;
    auto it = plan.sections.find(section);
    if (it == plan.sections.end() || plan.reloadSections.contains(it->second))
      transition->headers.push_back(view);
    else
      _supplementary.emplace(std::tuple{kind, it->second, item}, view);
  }
  _transition = transition;
  auto oldOffset = contentOffset();
  try {
    UIView::performWithoutAnimation([&] {
      if (auto source = dataSource.lock())
        for (auto k : plan.reconfigure) {
          auto path = IndexPath(k.second, k.first);
          auto cell = cellForItemAtIndexPath(path);
          if (!cell)
            continue;
          _reconfiguring = k;
          auto configured = source->collectionViewCellForItemAtIndexPath(
              shared_from_base<UICollectionView>(), path);
          _reconfiguring.reset();
          if (configured != cell)
            throw std::logic_error("Reconfigure must return the original cell");
          cell->setNeedsLayout();
        }
      invalidateCollectionLayout();
      layoutTreeIfNeeded(true, false);
      if (_transition != transition)
        return;
      layoutScrollGeometry();
      for (auto &[k, cell] : _visible)
        _layout->configureCell(cell, {k.second, k.first});
      layoutTreeIfNeeded(true, false);
    });
  } catch (...) {
    _reconfiguring.reset();
    finishTransition(false);
    if (interrupted)
      interrupted(false);
    throw;
  }
  if (_transition == transition && animate) {
    std::set<Key> swiped;
    for (auto &[k, cell] : transition->outgoing)
      if (auto pan = cell->_layoutPan.lock(); pan && pan->beginDeletion())
        swiped.insert(k);
    transition->start(!swiped.empty(), weak_from_base<UICollectionView>());
    auto delta = contentOffset() - oldOffset;
    auto update = [&](auto &&visit, const std::shared_ptr<UIView> &view,
                      bool root) -> void {
      auto it = previous.find(view);
      if (it == previous.end()) {
        if (root && view->frame().intersects(bounds())) {
          // Existing rows slide over an insertion. Replacements start
          // behind the old cell while it fades.
          transition->placeBehind(view, 2);
          transition->animate(view, "opacity", 0.f, view->alpha());
        }
        return;
      }
      auto old = it->second;
      if (root)
        old.position = old.position + delta;
      transition->move(view, old);
      if (!root || old.bounds.size != view->bounds().size)
        for (auto &child : view->subviews())
          visit(visit, child, false);
    };
    // Give overlapping rows their destination order without detaching
    // them from the hierarchy or losing active touches.
    NXFloat rank = 0;
    for (auto &[k, cell] : _visible) {
      auto it = previous.find(cell);
      if (it == previous.end() && cell->frame().intersects(bounds()))
        _transitionItems.insert(k);
      if (it != previous.end() &&
          it->second.position != cell->layer()->position())
        transition->placeBehind(cell, -(++rank / (_visible.size() + 1)));
      update(update, cell, true);
    }
    for (auto &[k, header] : _supplementary)
      update(update, header, true);
    for (auto &view : transition->headers)
      transition->animate(view, "opacity", previous.at(view).opacity, 0.f);
    for (auto &[k, cell] : transition->outgoing) {
      auto old = previous.at(cell);
      transition->placeBehind(cell, 1);
      if (!swiped.contains(k)) {
        transition->animate(cell, "opacity", old.opacity, 0.f);
        continue;
      }
      // Clip from the trailing vertical edge with the same spring as the
      // following row. Leave model bounds intact for the live action strip.
      auto end = old.bounds;
      end.size.height = 0;
      auto top = old.position;
      top.y -= old.bounds.height() * cell->layer()->anchorPoint().y;
      transition->animate(cell, "position", old.position + delta, top);
      transition->animate(cell, "bounds", old.bounds, end);
    }
  }
  if (_transition == transition && transition->animations.empty())
    finishTransition(true);
  if (interrupted)
    interrupted(false);
}
} // namespace NXKit
