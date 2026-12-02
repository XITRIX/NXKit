#pragma once

#include <NSAttributedString.h>
#include <UIBarMetrics.h>
#include <UIControl.h>
#include <UIOffset.h>
#include <limits>
#include <map>
#include <tuple>
#include <variant>

namespace NXKit {

class LensView;
class UIImage;
class UIImageView;
class UILabel;

inline constexpr int UISegmentedControlNoSegment = -1;

enum class UISegmentedControlSegment { any, left, center, right, alone };

// Modern UIKit retains this deprecated property without styling the control.
enum class UISegmentedControlStyle { plain, bordered, bar, bezeled, automatic = 5 };

class UISegmentedControl : public UIControl {
public:
  using Item = std::variant<std::monostate, std::string, std::shared_ptr<UIImage>, UIAction>;
  static constexpr int actionIdentifierNotFound = std::numeric_limits<int>::max();

  static std::shared_ptr<UIView> init() {
    return new_shared<UISegmentedControl>();
  }

  explicit UISegmentedControl(NXRect frame = {});
  explicit UISegmentedControl(std::vector<std::string> items);
  explicit UISegmentedControl(std::vector<Item> items);
  UISegmentedControl(NXRect frame, std::vector<UIAction> actions);

  [[nodiscard]] int numberOfSegments() const { return static_cast<int>(_segments.size()); }
  [[nodiscard]] int selectedSegmentIndex() const { return _momentarySelection.value_or(_selected); }
  void setSelectedSegmentIndex(int index);
  [[nodiscard]] bool isMomentary() const { return _momentary; }
  void setMomentary(bool value);
  [[nodiscard]] bool apportionsSegmentWidthsByContent() const { return _apportions; }
  void setApportionsSegmentWidthsByContent(bool value);
  [[nodiscard]] UISegmentedControlStyle segmentedControlStyle() const { return _style; }
  void setSegmentedControlStyle(UISegmentedControlStyle value) { _style = value; }

  void insertSegmentWithTitle(std::optional<std::string> title, int index, bool animated = false);
  void insertSegmentWithImage(std::shared_ptr<UIImage> image, int index, bool animated = false);
  void insertSegmentWithAction(const UIAction &action, int index, bool animated = false);
  void removeSegmentAtIndex(int index, bool animated = false);
  void removeAllSegments();

  [[nodiscard]] std::optional<std::string> titleForSegmentAtIndex(int index) const;
  void setTitleForSegmentAtIndex(std::optional<std::string> title, int index);
  [[nodiscard]] std::shared_ptr<UIImage> imageForSegmentAtIndex(int index) const;
  void setImageForSegmentAtIndex(std::shared_ptr<UIImage> image, int index);
  [[nodiscard]] std::optional<UIAction> actionForSegmentAtIndex(int index) const;
  [[nodiscard]] int segmentIndexForActionIdentifier(const UIActionIdentifier &identifier) const;
  void setActionForSegmentAtIndex(const UIAction &action, int index);

  [[nodiscard]] NXFloat widthForSegmentAtIndex(int index) const;
  void setWidthForSegmentAtIndex(NXFloat width, int index);
  [[nodiscard]] NXSize contentOffsetForSegmentAtIndex(int index) const;
  void setContentOffsetForSegmentAtIndex(NXSize offset, int index);
  [[nodiscard]] bool isEnabledForSegmentAtIndex(int index) const;
  void setEnabledForSegmentAtIndex(bool enabled, int index);

  [[nodiscard]] std::optional<UIColor> selectedSegmentTintColor() const { return _selectedTint; }
  void setSelectedSegmentTintColor(std::optional<UIColor> color);
  [[nodiscard]] std::shared_ptr<UIImage> backgroundImageForState(UIControlState state, UIBarMetrics metrics) const;
  void setBackgroundImage(std::shared_ptr<UIImage> image, UIControlState state, UIBarMetrics metrics);
  [[nodiscard]] std::shared_ptr<UIImage> dividerImageForLeftSegmentState(
      UIControlState left, UIControlState right, UIBarMetrics metrics) const;
  void setDividerImage(std::shared_ptr<UIImage> image, UIControlState left, UIControlState right, UIBarMetrics metrics);
  [[nodiscard]] std::optional<UITextAttributes> titleTextAttributesForState(UIControlState state) const;
  void setTitleTextAttributes(std::optional<UITextAttributes> attributes, UIControlState state);
  [[nodiscard]] UIOffset contentPositionAdjustmentForSegmentType(
      UISegmentedControlSegment segment, UIBarMetrics metrics) const;
  void setContentPositionAdjustment(UIOffset adjustment, UISegmentedControlSegment segment, UIBarMetrics metrics);

  NXSize sizeThatFits(NXSize) override;
  void layoutSubviews() override;
  bool canBecomeFocused() override;
  std::shared_ptr<UIView> hitTest(NXPoint point, UIEvent *event) override;
  bool beginTracking(const std::shared_ptr<UITouch> &touch, const std::shared_ptr<UIEvent> &event) override;
  bool continueTracking(const std::shared_ptr<UITouch> &touch, const std::shared_ptr<UIEvent> &event) override;
  void endTracking(const std::shared_ptr<UITouch> &touch, const std::shared_ptr<UIEvent> &event) override;
  void cancelTracking(const std::shared_ptr<UIEvent> &event = nullptr) override;
  void traitCollectionDidChange(std::shared_ptr<UITraitCollection> previous) override;
  bool applyXMLAttribute(const std::string &name, const std::string &value) override;

protected:
  bool trackingContainsPoint(NXPoint point, UIEvent *event) override;
  bool capturesUndelayedDrag(const std::shared_ptr<UITouch> &touch) const override;
  bool shouldClaimUndelayedDrag(NXPoint travel) const override;
  std::optional<double> stationaryDragHoldDuration() const override;
  void undelayedDragBegan(NXPoint origin, NXPoint location) override;
  bool allowsScrollViewCancellation() const override;
  void controlStateDidChange() override;

private:
  class SegmentBackground;
  struct Segment {
    std::optional<std::string> title;
    std::shared_ptr<UIImage> image;
    std::optional<UIAction> action;
    bool enabled = true;
    NXFloat width = 0;
    NXSize offset;
    std::shared_ptr<UIControl> control;
    std::shared_ptr<UILabel> label;
    std::shared_ptr<UIImageView> imageView;
    std::shared_ptr<UIView> selectedContent;
    std::shared_ptr<UILabel> selectedLabel;
    std::shared_ptr<UIImageView> selectedImageView;
    std::shared_ptr<SegmentBackground> background;
    std::shared_ptr<UIImageView> divider;
  };

  void insertSegment(Segment segment, int index, bool animated);
  void applyAction(Segment &segment, const UIAction &action);
  void finishSegmentMutation(bool animated, const Segment *inserted = nullptr,
                             const Segment *removed = nullptr);
  void updateSelection(bool animated);
  void updateAppearance();
  void layoutSegmentContent(Segment &segment, const NXRect &frame, int index,
                            UIBarMetrics metrics, bool usesLens);
  void activateSegment(int index, bool dispatchPrimaryAction, bool animateTap = false);
  void updateLiftGeometry(NXFloat progress);
  void finishTracking(bool cancelled);
  [[nodiscard]] int segmentAtPoint(NXPoint point) const;
  [[nodiscard]] int trackingSegmentAtPoint(NXPoint point) const;
  [[nodiscard]] NXFloat clampedLensCenter(NXFloat x) const;
  [[nodiscard]] bool isInteractiveSegment(int index) const;
  [[nodiscard]] UIControlState segmentState(int index) const;
  [[nodiscard]] std::shared_ptr<UIImage> effectiveBackgroundImage(UIControlState state, UIBarMetrics metrics) const;
  [[nodiscard]] std::shared_ptr<UIImage> effectiveDividerImage(
      UIControlState left, UIControlState right, UIBarMetrics metrics) const;
  [[nodiscard]] UITextAttributes effectiveTitleTextAttributes(UIControlState state) const;
  [[nodiscard]] UIBarMetrics effectiveBarMetrics() const;
  [[nodiscard]] const std::vector<NXFloat> &naturalWidths(UIBarMetrics metrics);
  [[nodiscard]] int displayedSegmentIndex() const;
  [[nodiscard]] NXRect selectionFrame() const;

  std::vector<Segment> _segments;
  int _selected = UISegmentedControlNoSegment;
  int _trackingSegment = UISegmentedControlNoSegment;
  std::optional<NXFloat> _trackingLensCenterX;
  NXFloat _trackingLensGrabOffsetX = 0;
  NXFloat _liftProgress = 0;
  std::optional<int> _momentarySelection;
  bool _momentary = false;
  bool _apportions = false;
  UISegmentedControlStyle _style = UISegmentedControlStyle::automatic;
  std::optional<UIColor> _selectedTint;
  std::map<std::pair<UIControlState, UIBarMetrics>, std::shared_ptr<UIImage>> _backgrounds;
  std::map<std::tuple<UIControlState, UIControlState, UIBarMetrics>, std::shared_ptr<UIImage>> _dividers;
  std::map<UIControlState, UITextAttributes> _titleAttributes;
  std::map<std::pair<UISegmentedControlSegment, UIBarMetrics>, UIOffset> _contentAdjustments;
  std::optional<UIBarMetrics> _measuredBarMetrics;
  std::vector<NXFloat> _naturalWidths;
  std::shared_ptr<UIView> _track;
  std::shared_ptr<UIView> _regularRow;
  std::shared_ptr<UIView> _selectedRow;
  std::shared_ptr<UIView> _regularRowMask;
  std::shared_ptr<LensView> _selection;
};

} // namespace NXKit
