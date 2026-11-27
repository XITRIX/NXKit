#pragma once
#include <UICollectionView.h>

namespace NXKit {
enum class UICollectionViewScrollDirection { vertical, horizontal };
enum class UICollectionViewFlowLayoutSectionInsetReference {
  contentInset,
  safeArea,
  layoutMargins
};
class UICollectionViewDelegateFlowLayout : public UICollectionViewDelegate {
public:
  virtual NXSize collectionViewLayoutSizeForItemAtIndexPath(
      const std::shared_ptr<UICollectionView> &,
      const std::shared_ptr<UICollectionViewLayout> &, IndexPath) = 0;
};
/** Variable-size vertical/horizontal flow with minimum-spacing defaults.
    Flow supplementary sizing and self-sizing estimatedItemSize are pending. */
class UICollectionViewFlowLayout : public UICollectionViewLayout {
public:
  UICollectionViewScrollDirection scrollDirection() const { return _direction; }
  void setScrollDirection(UICollectionViewScrollDirection);
  NXSize itemSize() const { return _itemSize; }
  void setItemSize(NXSize);
  NXFloat minimumLineSpacing() const { return _lineSpacing; }
  void setMinimumLineSpacing(NXFloat);
  NXFloat minimumInteritemSpacing() const { return _itemSpacing; }
  void setMinimumInteritemSpacing(NXFloat);
  UIEdgeInsets sectionInset() const { return _sectionInset; }
  void setSectionInset(UIEdgeInsets);
  UICollectionViewFlowLayoutSectionInsetReference
  sectionInsetReference() const {
    return _insetReference;
  }
  void
      setSectionInsetReference(UICollectionViewFlowLayoutSectionInsetReference);
  void prepareLayout() override;
  NXSize collectionViewContentSize() const override { return _contentSize; }
  std::vector<UICollectionViewLayoutAttributes>
      layoutAttributesForElementsInRect(NXRect) const override;
  std::optional<UICollectionViewLayoutAttributes>
      layoutAttributesForItemAtIndexPath(IndexPath) const override;

private:
  UICollectionViewScrollDirection _direction =
      UICollectionViewScrollDirection::vertical;
  NXSize _itemSize{50, 50}, _contentSize;
  NXFloat _lineSpacing = 10, _itemSpacing = 10;
  UIEdgeInsets _sectionInset;
  UICollectionViewFlowLayoutSectionInsetReference _insetReference =
      UICollectionViewFlowLayoutSectionInsetReference::contentInset;
  std::vector<UICollectionViewLayoutAttributes> _attributes;
};
} // namespace NXKit
