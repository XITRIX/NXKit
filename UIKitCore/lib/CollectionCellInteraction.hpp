#pragma once
#include <UICollectionViewCell.h>
#include <UIPanGestureRecognizer.h>

namespace NXKit::Internal {
// Optional layout-installed pan. Core owns the gesture lifecycle while the
// component kit owns all decoration, measurement and interaction policy.
class CollectionCellPan : public UIPanGestureRecognizer {
public:
  static void attach(UICollectionViewCell &cell,
                     const std::shared_ptr<CollectionCellPan> &pan) {
    cell._layoutPan = pan;
    cell.addGestureRecognizer(pan);
  }
  static void detach(UICollectionViewCell &cell) {
    if (auto pan = cell._layoutPan.lock()) {
      cell._layoutPan.reset();
      pan->clear();
      cell.removeGestureRecognizer(pan);
    }
  }
  static std::shared_ptr<CollectionCellPan>
  installed(UICollectionViewCell &cell) {
    return cell._layoutPan.lock();
  }
  virtual void layout() = 0;
  virtual bool suppressesSelectionTap() const = 0;
  virtual std::shared_ptr<UIView> hitTestExposedArea(NXPoint, UIEvent *) = 0;
  // Keep the action alive under a disappearing cell until recycling.
  virtual bool beginDeletion() = 0;
  virtual void clear() = 0;
};
} // namespace NXKit::Internal
