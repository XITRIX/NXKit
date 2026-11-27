#include <UICornerConfiguration.h>
#include <UISegmentedControl.h>
#include <stdexcept>
namespace NXKit {
UISegmentedControl::UISegmentedControl(std::vector<std::string> items)
    : _selection(new_shared<UIView>()) {
  setBackgroundColor(UIColor::tertiarySystemFill);
  setCornerConfiguration(UICornerConfiguration::capsule());
  _selection->setCornerConfiguration(UICornerConfiguration::capsule());
  _selection->setBackgroundColor(
      UIColorThemed(UIColor::white, UIColor::systemGray2, "segmentSelection"));
  _selection->setUserInteractionEnabled(false);
  addSubview(_selection);
  for (auto &item : items)
    insertSegmentWithTitle(std::move(item), numberOfSegments());
  updateSelection();
}
void UISegmentedControl::insertSegmentWithTitle(std::string title, int index,
                                                bool animated) {
  if (index < 0 || index > numberOfSegments())
    throw std::out_of_range("Segment insertion index");
  auto control = new_shared<UIControl>();
  auto label = new_shared<UILabel>();
  label->setFontSize(13);
  label->setTextAlignment(NSTextAlignment::center);
  label->setText(title);
  label->setUserInteractionEnabled(false);
  control->addSubview(label);
  control->setEnabled(isEnabled());
  control->addAction(UIAction("",
                              [weak = weak_from_base<UISegmentedControl>(),
                               button = std::weak_ptr<UIControl>(control)] {
                                if (auto self = weak.lock())
                                  self->choose(button.lock());
                              }),
                     UIControlEvent::primaryActionTriggered);
  addSubview(control);
  _segments.insert(_segments.begin() + index,
                   {std::move(title), control, label});
  if (_selected >= index)
    ++_selected;
  updateSelection();
  invalidateIntrinsicContentSize();
}
void UISegmentedControl::removeSegmentAtIndex(int index, bool animated) {
  if (index < 0 || index >= numberOfSegments())
    throw std::out_of_range("Segment removal index");
  _segments[index].control->removeFromSuperview();
  _segments.erase(_segments.begin() + index);
  if (_selected == index)
    _selected = -1;
  else if (_selected > index)
    --_selected;
  updateSelection();
  invalidateIntrinsicContentSize();
}
void UISegmentedControl::removeAllSegments() {
  for (auto &item : _segments)
    item.control->removeFromSuperview();
  _segments.clear();
  _selected = -1;
  updateSelection();
  invalidateIntrinsicContentSize();
}
void UISegmentedControl::setSelectedSegmentIndex(int index) {
  if (index < -1 || index >= numberOfSegments())
    throw std::out_of_range("Selected segment index");
  _selected = index;
  updateSelection();
}
std::string UISegmentedControl::titleForSegmentAtIndex(int index) const {
  if (index < 0 || index >= numberOfSegments())
    throw std::out_of_range("Segment title index");
  return _segments[index].title;
}
void UISegmentedControl::setTitleForSegmentAtIndex(std::string title,
                                                   int index) {
  if (index < 0 || index >= numberOfSegments())
    throw std::out_of_range("Segment title index");
  _segments[index].title = title;
  _segments[index].label->setText(title);
  invalidateIntrinsicContentSize();
}
void UISegmentedControl::choose(const std::shared_ptr<UIControl> &control) {
  if (!isEnabled() || !control)
    return;
  for (size_t i = 0; i < _segments.size(); ++i)
    if (_segments[i].control == control) {
      if (int(i) != _selected) {
        setSelectedSegmentIndex(int(i));
        sendActions(UIControlEvent::valueChanged);
      }
      return;
    }
}
void UISegmentedControl::setEnabled(bool enabled) {
  UIControl::setEnabled(enabled);
  for (auto &item : _segments)
    item.control->setEnabled(enabled);
  setAlpha(enabled ? 1 : .4f);
}
void UISegmentedControl::updateSelection() {
  _selection->setHidden(_selected < 0);
  for (size_t i = 0; i < _segments.size(); ++i)
    _segments[i].label->setFontWeight(int(i) == _selected ? 600 : 400);
  setNeedsLayout();
}
NXSize UISegmentedControl::sizeThatFits(NXSize size) {
  NXFloat width = 0, height = 0;
  for (const auto &item : _segments) {
    auto s = item.label->sizeThatFits({10000, 1000});
    width = std::max(width, s.width + 24);
    height = std::max(height, s.height + 16);
  }
  return {width * numberOfSegments(), std::max(32.f, height)};
}
void UISegmentedControl::layoutSubviews() {
  UIControl::layoutSubviews();
  if (_segments.empty())
    return;
  const auto b = bounds();
  const auto width = b.width() / numberOfSegments();
  for (size_t i = 0; i < _segments.size(); ++i) {
    const auto x = NXFloat(i) * width;
    _segments[i].control->setFrame({x, 0, width, b.height()});
    _segments[i].label->setFrame(_segments[i].control->bounds());
  }
  if (_selected >= 0)
    _selection->setFrame({_selected * width + 2, 2, std::max(0.f, width - 4),
                          std::max(0.f, b.height() - 4)});
}
} // namespace NXKit
