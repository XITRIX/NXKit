#pragma once
#include <UICollectionViewLayout.h>
#include <UIView.h>
#include <functional>
#include <optional>
#include <string>

namespace NXKit {
namespace Internal { class CollectionCellPan; }
class UICollectionView;
class UICollectionReusableView : public UIView {
public:
  explicit UICollectionReusableView(NXRect frame = {}) : UIView(frame) {}
  virtual void prepareForReuse() {}
  const std::string &reuseIdentifier() const { return _reuseIdentifier; }

protected:
  UICollectionReusableView(NXRect frame, const std::shared_ptr<CALayer> &layer)
      : UIView(frame, layer) {}

private:
  friend class UICollectionView;
  std::string _reuseIdentifier;
};
class UICollectionViewCell : public UICollectionReusableView {
public:
  explicit UICollectionViewCell(NXRect frame = {});
  std::shared_ptr<UIView> contentView() const { return _contentView; }
  bool isEditing() const { return _editing; }
  virtual void setEditing(bool value);
  void invalidateIntrinsicContentSize() override;
  bool isSelected() const { return _selected; }
  virtual void setSelected(bool value);
  bool isHighlighted() const { return _highlighted; }
  virtual void setHighlighted(bool value);
  virtual UICollectionViewLayoutAttributes preferredLayoutAttributesFitting(
      UICollectionViewLayoutAttributes attributes) {
    const auto fitted = sizeThatFits(attributes.frame.size);
    if (fitted.height > 0)
      attributes.frame.size.height = fitted.height;
    return attributes;
  }
  void prepareForReuse() override;
  void layoutSubviews() override;
  std::shared_ptr<UIView> hitTest(NXPoint, UIEvent *) override;
  bool canBecomeFocused() override;
  void didUpdateFocusIn(UIFocusUpdateContext, UIFocusAnimationCoordinator *) override;
  void pressesBegan(std::set<std::shared_ptr<UIPress>>,
                    std::shared_ptr<UIPressesEvent>) override;
  void pressesEnded(std::set<std::shared_ptr<UIPress>>,
                    std::shared_ptr<UIPressesEvent>) override;
  void pressesCancelled(std::set<std::shared_ptr<UIPress>>,
                        std::shared_ptr<UIPressesEvent>) override;

protected:
  void interactionDidBecomeUnavailable() override;

private:
  friend class UICollectionView;
  friend class Internal::CollectionCellPan;
  std::weak_ptr<Internal::CollectionCellPan> _layoutPan;
  class SelectionGesture;
  bool beginInteractionHighlight();
  void endInteractionHighlight();
  std::shared_ptr<UIView> _contentView;
  std::weak_ptr<std::function<void()>> _activate;
  std::weak_ptr<UICollectionView> _collectionView;
  std::optional<IndexPath> _indexPath, _interactionHighlightPath;
  bool _highlightNotificationSent = false;
  std::shared_ptr<std::function<void()>> _selectPressAction;
  bool _disappearing = false;
  bool _editing = false;
  bool _selected = false, _highlighted = false, _selectPress = false;
};
} // namespace NXKit
