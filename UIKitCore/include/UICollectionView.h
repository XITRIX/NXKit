#pragma once
#include <UICollectionViewCell.h>
#include <UICollectionViewLayout.h>
#include <UIScrollView.h>
#include <functional>
#include <map>
#include <set>
#include <tuple>

namespace NXKit {
class UICollectionViewDataSource {
public:
  virtual ~UICollectionViewDataSource() = default;
  virtual std::shared_ptr<UICollectionReusableView>
  collectionViewViewForSupplementaryElementOfKind(
      const std::shared_ptr<UICollectionView> &, const std::string &,
      IndexPath) {
    return nullptr;
  }
  virtual bool collectionViewToggleExpansionAtIndexPath(IndexPath) {
    return false;
  }
  virtual bool collectionViewItemIsExpanded(IndexPath) const { return false; }
  virtual int
  numberOfSectionsInCollectionView(const std::shared_ptr<UICollectionView> &) {
    return 1;
  }
  virtual int collectionViewNumberOfItemsInSection(
      const std::shared_ptr<UICollectionView> &, int section) = 0;
  virtual std::shared_ptr<UICollectionViewCell>
  collectionViewCellForItemAtIndexPath(
      const std::shared_ptr<UICollectionView> &, IndexPath) = 0;
};
class UICollectionViewFocusUpdateContext : public UIFocusUpdateContext {
public:
  std::optional<IndexPath> previouslyFocusedIndexPath() const { return _previous; }
  std::optional<IndexPath> nextFocusedIndexPath() const { return _next; }
private:
  friend class UICollectionView;
  UICollectionViewFocusUpdateContext(UIFocusUpdateContext context,
                                      std::optional<IndexPath> previous,
                                      std::optional<IndexPath> next)
      : UIFocusUpdateContext(context), _previous(previous), _next(next) {}
  std::optional<IndexPath> _previous, _next;
};
class UICollectionViewDelegate : public UIScrollViewDelegate {
public:
  virtual bool collectionViewCanEditItemAtIndexPath(
      const std::shared_ptr<UICollectionView> &, IndexPath) { return true; }
  virtual std::optional<bool> collectionViewCanFocusItemAtIndexPath(
      const std::shared_ptr<UICollectionView> &, IndexPath) { return {}; }
  virtual std::optional<IndexPath> indexPathForPreferredFocusedViewInCollectionView(
      const std::shared_ptr<UICollectionView> &) { return {}; }
  virtual bool collectionViewShouldUpdateFocusInContext(
      const std::shared_ptr<UICollectionView> &, const UICollectionViewFocusUpdateContext &) { return true; }
  virtual void collectionViewDidUpdateFocusInContext(
      const std::shared_ptr<UICollectionView> &, const UICollectionViewFocusUpdateContext &,
      UIFocusAnimationCoordinator *) {}
  virtual bool collectionViewShouldHighlightItemAtIndexPath(
      const std::shared_ptr<UICollectionView> &, IndexPath) {
    return true;
  }
  virtual void collectionViewDidHighlightItemAtIndexPath(
      const std::shared_ptr<UICollectionView> &, IndexPath) {}
  virtual void collectionViewDidUnhighlightItemAtIndexPath(
      const std::shared_ptr<UICollectionView> &, IndexPath) {}
  virtual bool collectionViewShouldSelectItemAtIndexPath(
      const std::shared_ptr<UICollectionView> &, IndexPath) {
    return true;
  }
  virtual void collectionViewDidSelectItemAtIndexPath(
      const std::shared_ptr<UICollectionView> &, IndexPath) {}
  virtual void collectionViewDidDeselectItemAtIndexPath(
      const std::shared_ptr<UICollectionView> &, IndexPath) {}
};
/** Minimum UIKit-compatible reusable collection path: data source, layout,
    viewport virtualization, reuse, selection and scroll delegate delivery.
    Supports item and section updates with stable mounted cell identity. */
class UICollectionView : public UIScrollView {
public:
  static std::shared_ptr<UIView> init();
  bool applyXMLAttribute(const std::string &, const std::string &) override;
  inline static const std::string elementKindSectionHeader =
      "UICollectionElementKindSectionHeader";
  template <class View> class SupplementaryRegistration {
  public:
    using Handler = std::function<void(std::shared_ptr<View>,
                                       const std::string &, IndexPath)>;
    SupplementaryRegistration(std::string kind, Handler handler)
        : elementKind(std::move(kind)), handler(std::move(handler)) {}
    std::string elementKind;
    Handler handler;
  };
  template <class View>
  std::shared_ptr<View> dequeueConfiguredReusableSupplementary(
      const SupplementaryRegistration<View> &registration, IndexPath path) {
    auto result = new_shared<View>();
    registration.handler(result, registration.elementKind, path);
    return result;
  }
  // Portable self-sizing bridge used by estimated compositional list items.
  UICollectionViewLayoutAttributes
  preferredLayoutAttributesForItemAtIndexPath(IndexPath, NXSize estimate);
  using CellFactory = std::function<std::shared_ptr<UICollectionViewCell>()>;
  UICollectionView(NXRect frame,
                   std::shared_ptr<UICollectionViewLayout> layout);
  std::weak_ptr<UICollectionViewDataSource> dataSource;
  // The inherited scroll delegate accepts UICollectionViewDelegate subclasses.
  void registerClass(CellFactory factory, std::string reuseIdentifier);
  std::shared_ptr<UICollectionViewCell>
  dequeueReusableCellWithReuseIdentifier(const std::string &, IndexPath);
  std::shared_ptr<UICollectionViewLayout> collectionViewLayout() const {
    return _layout;
  }
  void setCollectionViewLayout(std::shared_ptr<UICollectionViewLayout>,
                               bool animated = false);
  int numberOfSections();
  int numberOfItemsInSection(int section);
  void reloadData();
  void performBatchUpdates(const std::function<void()> &updates,
                           std::function<void(bool)> completion = {});
  void insertSections(const std::set<int> &);
  void deleteSections(const std::set<int> &);
  void reloadSections(const std::set<int> &);
  void moveSection(int section, int newSection);
  void insertItemsAtIndexPaths(const std::vector<IndexPath> &);
  void deleteItemsAtIndexPaths(const std::vector<IndexPath> &);
  void reloadItemsAtIndexPaths(const std::vector<IndexPath> &);
  void reconfigureItemsAtIndexPaths(const std::vector<IndexPath> &);
  void moveItemAtIndexPath(IndexPath from, IndexPath to);
  std::shared_ptr<UIView> backgroundView() const { return _backgroundView; }
  void setBackgroundView(std::shared_ptr<UIView>);
  bool isEditing() const { return _editing; }
  void setEditing(bool, bool animated = false);
  bool allowsMultipleSelectionDuringEditing() const {
    return _multipleDuringEditing;
  }
  void setAllowsMultipleSelectionDuringEditing(bool value) {
    _multipleDuringEditing = value;
  }
  void invalidateCollectionLayout();
  std::shared_ptr<UICollectionViewCell> cellForItemAtIndexPath(IndexPath) const;
  std::vector<IndexPath> indexPathsForVisibleItems() const;
  std::vector<IndexPath> indexPathsForSelectedItems() const;
  void selectItemAtIndexPath(IndexPath, bool animated = false);
  void deselectItemAtIndexPath(IndexPath, bool animated = false);
  bool allowsFocus() const { return _allowsFocus; }
  void setAllowsFocus(bool value);
  bool allowsFocusDuringEditing() const { return _allowsFocusDuringEditing; }
  void setAllowsFocusDuringEditing(bool value);
  bool remembersLastFocusedIndexPath() const { return _remembersLastFocus; }
  void setRemembersLastFocusedIndexPath(bool value) { _remembersLastFocus = value; }
  std::vector<std::shared_ptr<UIFocusEnvironment>> preferredFocusEnvironments() override;
  bool shouldUpdateFocusIn(UIFocusUpdateContext) override;
  void didUpdateFocusIn(UIFocusUpdateContext, UIFocusAnimationCoordinator *) override;
  bool allowsSelection() const { return _allowsSelection; }
  void setAllowsSelection(bool value) { _allowsSelection = value; }
  bool allowsMultipleSelection() const { return _allowsMultipleSelection; }
  void setAllowsMultipleSelection(bool value) {
    _allowsMultipleSelection = value;
  }
  void setBounds(NXRect bounds) override;
  void layoutSubviews() override;
  void layoutMarginsDidChange() override;

private:
  bool contentOverflowsHorizontally(NXFloat visibleWidth) const override;
  void safeAreaInsetsDidChange() override;
  friend class UICollectionViewCell;
  using Key = std::pair<int, int>;
  static Key key(IndexPath p) { return {p.section(), p.item()}; }
  template <class S, class I> friend class UICollectionViewDiffableDataSource;
  struct UpdateMap {
    std::map<int, int> sections;
    std::map<Key, Key> items;
    std::set<Key> reload, reconfigure;
    std::set<int> reloadSections;
  };
  struct Batch;
  struct Transition;
  std::shared_ptr<Batch> _batch;
  std::shared_ptr<Transition> _transition;
  std::set<Key> _transitionItems;
  std::optional<Key> _reconfiguring;
  std::optional<std::vector<int>> _counts;
  std::weak_ptr<UICollectionViewDataSource> _preparedSource;
  std::vector<int> itemCounts();
  void recordUpdate(const std::function<void(Batch &)> &);
  void applyUpdates(const UpdateMap &, bool, std::function<void(bool)>);
  void finishTransition(bool);
  std::shared_ptr<UICollectionViewLayout> _layout;
  std::shared_ptr<UIView> _content, _backgroundView;
  bool _editing = false, _multipleDuringEditing = false;
  std::map<std::string, CellFactory> _factories;
  std::map<std::string, std::vector<std::shared_ptr<UICollectionViewCell>>>
      _reuse;
  std::map<Key, std::shared_ptr<UICollectionViewCell>> _visible;
  std::map<std::tuple<std::string, int, int>,
           std::shared_ptr<UICollectionReusableView>>
      _supplementary;
  std::map<Key, std::shared_ptr<std::function<void()>>> _activation;
  std::set<Key> _selection;
  bool _invalid = true, _layingOut = false, _allowsSelection = true,
       _allowsMultipleSelection = false;
  bool _reloadPending = false;
  NXSize _lastViewport;
  UIEdgeInsets _lastLayoutSafeArea;
  UIEdgeInsets _lastHorizontalInset;
  bool _allowsFocus = true, _allowsFocusDuringEditing = true, _remembersLastFocus = false;
  std::optional<IndexPath> _lastFocusPath, _reloadFocusPath;
  bool canFocusCell(IndexPath);
  std::optional<IndexPath> indexPathForFocusItem(const std::shared_ptr<UIFocusItem> &);
  UICollectionViewFocusUpdateContext collectionFocusContext(UIFocusUpdateContext);
  bool valid(IndexPath);
  bool beginHighlight(const std::shared_ptr<UICollectionViewCell> &);
  void endHighlight(const std::shared_ptr<UICollectionViewCell> &);
  void recycle(Key, const std::shared_ptr<UICollectionViewCell> &);
  void activate(IndexPath);
};
} // namespace NXKit
