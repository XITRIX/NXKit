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
class UICollectionViewDelegate : public UIScrollViewDelegate {
public:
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
    Batch animations, editing, supplementaries and accessibility are pending. */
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
  bool valid(IndexPath);
  bool beginHighlight(const std::shared_ptr<UICollectionViewCell> &);
  void endHighlight(const std::shared_ptr<UICollectionViewCell> &);
  void recycle(Key, const std::shared_ptr<UICollectionViewCell> &);
  void activate(IndexPath);
};
} // namespace NXKit
