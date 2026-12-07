#pragma once
#include <Geometry.h>
#include <IndexPath.h>
#include <UIEdgeInsets.h>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace NXKit {
class UICollectionView;
class UICollectionViewCell;
struct UICollectionViewLayoutAttributes {
  IndexPath indexPath;
  NXRect frame;
  std::string representedElementKind;
};
/** Initial portable collection layout contract. Subclasses provide content
    coordinates; supplementary/decoration views and animated invalidation are
    not implemented yet. */
class UICollectionViewLayout {
public:
  virtual ~UICollectionViewLayout() = default;
  virtual void prepareLayout() = 0;
  virtual NXSize collectionViewContentSize() const = 0;
  virtual std::vector<UICollectionViewLayoutAttributes>
  layoutAttributesForElementsInRect(NXRect rect) const = 0;
  virtual std::optional<UICollectionViewLayoutAttributes>
  layoutAttributesForItemAtIndexPath(IndexPath path) const = 0;
  virtual void configureCell(const std::shared_ptr<UICollectionViewCell> &,
                             IndexPath) {}
  void invalidateLayout();
  std::shared_ptr<UICollectionView> collectionView() const {
    return _collectionView.lock();
  }

private:
  friend class UICollectionView;
  // Layouts that always fit their content to the available width cannot
  // gain horizontal overflow just because their previous viewport was wider.
  virtual bool fitsViewportWidth() const { return false; }
  // Width-driven layouts can keep measured attributes when only the viewport
  // height changes. Custom layouts can read both dimensions during prepare.
  virtual bool invalidatesOnViewportHeightChange() const { return true; }
  virtual bool enablesDefaultVerticalBounce() const { return false; }
  std::weak_ptr<UICollectionView> _collectionView;
};
} // namespace NXKit
