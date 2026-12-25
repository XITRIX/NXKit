#pragma once
#include <NSDiffableDataSourceSectionSnapshot.h>
#include <UICollectionView.h>
#include <algorithm>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

namespace NXKit {
template <class SectionIdentifier, class ItemIdentifier>
class NSDiffableDataSourceSnapshot {
public:
  void appendSections(const std::vector<SectionIdentifier> &sections) {
    auto proposed = _sections;
    for (const auto &section : sections) {
      if (std::find(proposed.begin(), proposed.end(), section) !=
          proposed.end())
        throw std::invalid_argument("Duplicate section identifier");
      proposed.push_back(section);
    }
    _sections = std::move(proposed);
    for (size_t i = 0; i < sections.size(); ++i) {
      _items.emplace_back();
    }
  }
  void appendItems(const std::vector<ItemIdentifier> &items,
                   std::optional<SectionIdentifier> section = {}) {
    if (_sections.empty())
      throw std::logic_error("Append a section before items");
    size_t index = _sections.size() - 1;
    if (section) {
      const auto it = std::find(_sections.begin(), _sections.end(), *section);
      if (it == _sections.end())
        throw std::invalid_argument("Unknown section");
      index = it - _sections.begin();
    }
    auto proposed = _items[index];
    if constexpr (requires(const ItemIdentifier &item) {
                    std::hash<ItemIdentifier>{}(item);
                  }) {
      // Validate large snapshots once across all sections. Keep the
      // equality-only path for portable identifiers without std::hash.
      std::unordered_set<ItemIdentifier> identifiers;
      std::size_t itemCount = items.size();
      for (const auto &sectionItems : _items)
        itemCount += sectionItems.size();
      identifiers.reserve(itemCount);
      for (const auto &sectionItems : _items)
        identifiers.insert(sectionItems.begin(), sectionItems.end());
      for (const auto &item : items)
        if (!identifiers.insert(item).second)
          throw std::invalid_argument("Duplicate item identifier");
      proposed.insert(proposed.end(), items.begin(), items.end());
      _items[index] = std::move(proposed);
      return;
    }
    for (const auto &item : items) {
      if (std::find(proposed.begin(), proposed.end(), item) != proposed.end())
        throw std::invalid_argument("Duplicate item identifier");
      for (size_t i = 0; i < _items.size(); ++i)
        if (i != index && std::find(_items[i].begin(), _items[i].end(), item) !=
                              _items[i].end())
          throw std::invalid_argument("Duplicate item identifier");
      proposed.push_back(item);
    }
    _items[index] = std::move(proposed);
  }
  const std::vector<SectionIdentifier> &sectionIdentifiers() const {
    return _sections;
  }
  const std::vector<ItemIdentifier> &
  itemIdentifiersInSection(SectionIdentifier section) const {
    auto it = std::find(_sections.begin(), _sections.end(), section);
    if (it == _sections.end())
      throw std::out_of_range("Unknown section");
    return _items[it - _sections.begin()];
  }

  void insertItemsBeforeItem(const std::vector<ItemIdentifier> &ids,
                             const ItemIdentifier &anchor) {
    insertItems(ids, anchor, false);
  }
  void insertItemsAfterItem(const std::vector<ItemIdentifier> &ids,
                            const ItemIdentifier &anchor) {
    insertItems(ids, anchor, true);
  }
  void moveItemBeforeItem(const ItemIdentifier &id,
                          const ItemIdentifier &anchor) {
    moveItem(id, anchor, false);
  }
  void moveItemAfterItem(const ItemIdentifier &id,
                         const ItemIdentifier &anchor) {
    moveItem(id, anchor, true);
  }
  void deleteItems(const std::vector<ItemIdentifier> &ids) {
    for (auto &id : ids)
      locate(id);
    for (auto &id : ids) {
      for (auto &items : _items)
        std::erase(items, id);
      std::erase(_reload, id);
      std::erase(_reconfigure, id);
    }
  }
  void deleteAllItems() { *this = {}; }
  void reloadItems(const std::vector<ItemIdentifier> &ids) {
    for (auto &id : ids)
      locate(id);
    for (auto &id : ids)
      mark(_reload, id);
  }
  void reconfigureItems(const std::vector<ItemIdentifier> &ids) {
    for (auto &id : ids)
      locate(id);
    for (auto &id : ids)
      mark(_reconfigure, id);
  }
  void insertSectionsBeforeSection(const std::vector<SectionIdentifier> &ids,
                                   const SectionIdentifier &anchor) {
    insertSections(ids, anchor, false);
  }
  void insertSectionsAfterSection(const std::vector<SectionIdentifier> &ids,
                                  const SectionIdentifier &anchor) {
    insertSections(ids, anchor, true);
  }
  void moveSectionBeforeSection(const SectionIdentifier &id,
                                const SectionIdentifier &anchor) {
    moveSection(id, anchor, false);
  }
  void moveSectionAfterSection(const SectionIdentifier &id,
                               const SectionIdentifier &anchor) {
    moveSection(id, anchor, true);
  }
  void deleteSections(const std::vector<SectionIdentifier> &ids) {
    std::set<size_t, std::greater<>> indices;
    for (auto &id : ids)
      indices.insert(sectionIndex(id));
    for (auto s : indices) {
      std::erase(_reloadSections, _sections[s]);
      for (auto &id : _items[s]) {
        std::erase(_reload, id);
        std::erase(_reconfigure, id);
      }
      _sections.erase(_sections.begin() + s);
      _items.erase(_items.begin() + s);
    }
  }
  void reloadSections(const std::vector<SectionIdentifier> &ids) {
    for (auto &id : ids)
      sectionIndex(id);
    for (auto &id : ids)
      mark(_reloadSections, id);
  }

private:
  std::vector<ItemIdentifier> _reload, _reconfigure;
  std::vector<SectionIdentifier> _reloadSections;
  static void mark(auto &ids, const auto &id) {
    if (std::find(ids.begin(), ids.end(), id) == ids.end())
      ids.push_back(id);
  }
  std::pair<int, int> locate(const ItemIdentifier &id) const {
    for (int s = 0; s < int(_items.size()); ++s) {
      auto it = std::find(_items[s].begin(), _items[s].end(), id);
      if (it != _items[s].end())
        return {s, int(it - _items[s].begin())};
    }
    throw std::invalid_argument("Unknown item identifier");
  }
  size_t sectionIndex(const SectionIdentifier &id) const {
    auto it = std::find(_sections.begin(), _sections.end(), id);
    if (it == _sections.end())
      throw std::invalid_argument("Unknown section identifier");
    return it - _sections.begin();
  }
  void insertItems(const std::vector<ItemIdentifier> &ids,
                   const ItemIdentifier &anchor, bool after) {
    auto [s, i] = locate(anchor);
    appendItems(ids, _sections[s]);
    auto &section = _items[s];
    std::rotate(section.begin() + i + after, section.end() - ids.size(),
                section.end());
  }
  void moveItem(ItemIdentifier id, ItemIdentifier anchor, bool after) {
    auto [s, i] = locate(id);
    auto [to, j] = locate(anchor);
    if (id == anchor)
      return;
    _items[s].erase(_items[s].begin() + i);
    _items[to].insert(_items[to].begin() + (j + after - (s == to && i < j)),
                      id);
  }
  void insertSections(const std::vector<SectionIdentifier> &ids,
                      const SectionIdentifier &anchor, bool after) {
    auto i = sectionIndex(anchor) + after;
    appendSections(ids);
    std::rotate(_sections.begin() + i, _sections.end() - ids.size(),
                _sections.end());
    std::rotate(_items.begin() + i, _items.end() - ids.size(), _items.end());
  }
  void moveSection(const SectionIdentifier &id, const SectionIdentifier &anchor,
                   bool after) {
    auto from = sectionIndex(id), to = sectionIndex(anchor);
    if (from == to)
      return;
    auto rotate = [&](auto &rows) {
      auto begin = rows.begin();
      if (from < to)
        std::rotate(begin + from, begin + from + 1, begin + to + after);
      else
        std::rotate(begin + to + after, begin + from, begin + from + 1);
    };
    rotate(_sections);
    rotate(_items);
  }
  template <class S, class I> friend class UICollectionViewDiffableDataSource;
  std::vector<SectionIdentifier> _sections;
  std::vector<std::vector<ItemIdentifier>> _items;
};
/** Identifiers preserve mounted cells, selection and focus across updates. */
template <class SectionIdentifier, class ItemIdentifier>
class UICollectionViewDiffableDataSource : public UICollectionViewDataSource {
public:
  using Snapshot =
      NSDiffableDataSourceSnapshot<SectionIdentifier, ItemIdentifier>;
  using CellProvider = std::function<std::shared_ptr<UICollectionViewCell>(
      std::shared_ptr<UICollectionView>, IndexPath, const ItemIdentifier &)>;
  UICollectionViewDiffableDataSource(
      std::shared_ptr<UICollectionView> collection, CellProvider provider)
      : _collection(collection), _provider(std::move(provider)) {}
  std::function<std::shared_ptr<UICollectionReusableView>(
      std::shared_ptr<UICollectionView>, const std::string &, IndexPath)>
      supplementaryViewProvider;
  std::shared_ptr<UICollectionReusableView>
  collectionViewViewForSupplementaryElementOfKind(
      const std::shared_ptr<UICollectionView> &collection,
      const std::string &kind, IndexPath path) override {
    return supplementaryViewProvider
               ? supplementaryViewProvider(collection, kind, path)
               : nullptr;
  }
  using SectionSnapshot = NSDiffableDataSourceSectionSnapshot<ItemIdentifier>;
  struct SectionSnapshotHandlers {
    std::function<void(const ItemIdentifier &)> willExpandItem,
        willCollapseItem;
  };
  SectionSnapshotHandlers sectionSnapshotHandlers;
  void apply(SectionSnapshot snapshot, SectionIdentifier section,
             bool animatingDifferences = true,
             std::function<void()> completion = {}) {
    auto next = _snapshot;
    if (std::find(next._sections.begin(), next._sections.end(), section) ==
        next._sections.end())
      next.appendSections({section});
    auto index = next.sectionIndex(section);
    next._items[index].clear();
    next.appendItems(snapshot.visibleItems(), section);
    auto existing =
        std::find_if(_sectionSnapshots.begin(), _sectionSnapshots.end(),
                     [&](const auto &pair) { return pair.first == section; });
    if (existing == _sectionSnapshots.end())
      _sectionSnapshots.emplace_back(section, snapshot);
    else
      existing->second = snapshot;
    commit(std::move(next), animatingDifferences, std::move(completion));
  }
  SectionSnapshot snapshotForSection(SectionIdentifier section) const {
    for (const auto &pair : _sectionSnapshots)
      if (pair.first == section)
        return pair.second;
    return {};
  }
  bool collectionViewItemIsExpanded(IndexPath path) const override {
    auto item = itemIdentifierForIndexPath(path);
    if (!item)
      return false;
    return snapshotForSection(_snapshot._sections[path.section()])
        .isExpanded(*item);
  }
  bool collectionViewToggleExpansionAtIndexPath(IndexPath path) override {
    auto item = itemIdentifierForIndexPath(path);
    if (!item)
      return false;
    auto section = _snapshot._sections[path.section()];
    auto snapshot = snapshotForSection(section);
    if (!snapshot.hasChildren(*item))
      return false;
    const bool expanded = snapshot.isExpanded(*item);
    const auto handler = expanded ? sectionSnapshotHandlers.willCollapseItem
                                  : sectionSnapshotHandlers.willExpandItem;
    if (handler)
      handler(*item);
    if (expanded)
      snapshot.collapse({*item});
    else
      snapshot.expand({*item});
    apply(std::move(snapshot), section);
    return true;
  }
  void apply(Snapshot snapshot, bool animatingDifferences = true,
             std::function<void()> completion = {}) {
    _sectionSnapshots.clear();
    commit(std::move(snapshot), animatingDifferences, std::move(completion));
  }
  void applySnapshotUsingReloadData(Snapshot snapshot,
                                    std::function<void()> completion = {}) {
    snapshot._reload.clear();
    snapshot._reconfigure.clear();
    snapshot._reloadSections.clear();
    // Selection follows identifiers through reordering, not old index paths.
    auto collection = _collection.lock();
    std::vector<ItemIdentifier> selected;
    if (collection)
      for (auto path : collection->indexPathsForSelectedItems())
        if (auto item = itemIdentifierForIndexPath(path))
          selected.push_back(*item);
    _sectionSnapshots.clear();
    _snapshot = std::move(snapshot);
    if (collection) {
      collection->reloadData();
      for (auto path : collection->indexPathsForSelectedItems())
        collection->deselectItemAtIndexPath(path);
      for (size_t section = 0; section < _snapshot._items.size(); ++section)
        for (size_t item = 0; item < _snapshot._items[section].size(); ++item)
          if (std::find(selected.begin(), selected.end(),
                        _snapshot._items[section][item]) != selected.end())
            collection->selectItemAtIndexPath({int(item), int(section)});
    }
    if (completion)
      completion();
  }
  Snapshot snapshot() const { return _snapshot; }
  std::optional<ItemIdentifier> itemIdentifierForIndexPath(IndexPath p) const {
    if (p.section() < 0 || p.item() < 0 ||
        size_t(p.section()) >= _snapshot._items.size() ||
        size_t(p.item()) >= _snapshot._items[p.section()].size())
      return {};
    return _snapshot._items[p.section()][p.item()];
  }
  int numberOfSectionsInCollectionView(
      const std::shared_ptr<UICollectionView> &) override {
    return int(_snapshot._sections.size());
  }
  int collectionViewNumberOfItemsInSection(
      const std::shared_ptr<UICollectionView> &, int section) override {
    return section >= 0 && size_t(section) < _snapshot._items.size()
               ? int(_snapshot._items[section].size())
               : 0;
  }
  std::shared_ptr<UICollectionViewCell> collectionViewCellForItemAtIndexPath(
      const std::shared_ptr<UICollectionView> &collection,
      IndexPath p) override {
    auto item = itemIdentifierForIndexPath(p);
    return item ? _provider(collection, p, *item) : nullptr;
  }

private:
  void commit(Snapshot snapshot, bool animate,
              std::function<void()> completion) {
    auto view = _collection.lock();
    bool prepared = view && view->_counts && !view->_layingOut &&
                    view->_preparedSource.lock().get() == this;
    UICollectionView::UpdateMap plan;
    if (prepared) {
      for (int s = 0; s < int(_snapshot._sections.size()); ++s) {
        auto it = std::find(snapshot._sections.begin(),
                            snapshot._sections.end(), _snapshot._sections[s]);
        if (it != snapshot._sections.end())
          plan.sections.emplace(s, it - snapshot._sections.begin());
      }
      using Key = UICollectionView::Key;
      auto visit = [](const Snapshot &model, auto callback) {
        for (int s = 0; s < int(model._items.size()); ++s)
          for (int i = 0; i < int(model._items[s].size()); ++i)
            callback(model._items[s][i], Key{s, i});
      };
      if constexpr (requires(const ItemIdentifier &id) {
                      std::hash<ItemIdentifier>{}(id);
                    }) {
        std::unordered_map<ItemIdentifier, Key> positions;
        visit(snapshot, [&](const auto &id, Key k) {
          if (!positions.emplace(id, k).second)
            throw std::invalid_argument("Duplicate item identifier");
        });
        visit(_snapshot, [&](const auto &id, Key k) {
          if (auto it = positions.find(id); it != positions.end())
            plan.items.emplace(k, it->second);
        });
      } else {
        visit(_snapshot, [&](const auto &id, Key k) {
          visit(snapshot, [&](const auto &other, Key dest) {
            if (id == other)
              plan.items.emplace(k, dest);
          });
        });
      }
      for (auto &id : snapshot._reloadSections)
        plan.reloadSections.insert(int(snapshot.sectionIndex(id)));
      for (auto &id : snapshot._reload)
        plan.reload.insert(snapshot.locate(id));
      for (auto &id : snapshot._reconfigure)
        plan.reconfigure.insert(snapshot.locate(id));
    }
    snapshot._reload.clear();
    snapshot._reconfigure.clear();
    snapshot._reloadSections.clear();
    _snapshot = std::move(snapshot);
    if (prepared) {
      view->applyUpdates(plan, animate, [done = std::move(completion)](bool) {
        if (done)
          done();
      });
    } else {
      if (view)
        view->reloadData();
      if (completion)
        completion();
    }
  }
  std::weak_ptr<UICollectionView> _collection;
  CellProvider _provider;
  Snapshot _snapshot;
  std::vector<std::pair<SectionIdentifier, SectionSnapshot>> _sectionSnapshots;

protected:
  void appendItemsToLastSection(const std::vector<ItemIdentifier> &items) {
    if (!_sectionSnapshots.empty())
      throw std::logic_error(
          "Append hierarchical items with a section snapshot");
    _snapshot.appendItems(items);
    // The existing index paths and cell models are still valid.
    if (auto collection = _collection.lock())
      collection->invalidateCollectionLayout();
  }
};
} // namespace NXKit
