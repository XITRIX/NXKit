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
  std::weak_ptr<UICollectionView> _collectionView;
};
} // namespace NXKit
