#pragma once
#include <UIControl.h>
#include <UILabel.h>
namespace NXKit {
/** Initial title-segment subset with equal widths, selection, valueChanged,
    pointer/touch/controller activation and intrinsic sizing. Images,
   per-segment width/enabled state, momentary selection and custom text
   attributes pending. */
class UISegmentedControl : public UIControl {
public:
  static std::shared_ptr<UIView> init() {
    return new_shared<UISegmentedControl>();
  }
  explicit UISegmentedControl(std::vector<std::string> items = {});
  int numberOfSegments() const { return int(_segments.size()); }
  int selectedSegmentIndex() const { return _selected; }
  void setSelectedSegmentIndex(int);
  void insertSegmentWithTitle(std::string, int index, bool animated = false);
  void removeSegmentAtIndex(int, bool animated = false);
  void removeAllSegments();
  std::string titleForSegmentAtIndex(int) const;
  void setTitleForSegmentAtIndex(std::string, int);
  NXSize sizeThatFits(NXSize) override;
  void layoutSubviews() override;
  void setEnabled(bool) override;

private:
  struct Segment {
    std::string title;
    std::shared_ptr<UIControl> control;
    std::shared_ptr<UILabel> label;
  };
  std::vector<Segment> _segments;
  int _selected = -1;
  std::shared_ptr<UIView> _selection;
  void updateSelection();
  void choose(const std::shared_ptr<UIControl> &);
};
} // namespace NXKit
