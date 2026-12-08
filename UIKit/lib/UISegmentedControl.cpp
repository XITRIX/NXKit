#include <UISegmentedControl.h>

#include "LensOutsideMask.hpp"
#include "TVFocusAppearance.hpp"
#include <LensView.h>
#include <UIColor.h>
#include <UIImageView.h>
#include <UILabel.h>
#include <UINavigationBar.h>
#include <UIToolbar.h>
#include <UITouch.h>
#include <include/core/SkCanvas.h>
#include <tools/IBTools.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace NXKit {
namespace {

constexpr NXFloat minimumHeight = 32;
constexpr NXFloat defaultFontSize = 13;
constexpr NXFloat opticalInset = 2;
constexpr NXFloat liftedLensHorizontalOutset = 12;
constexpr NXFloat liftedLensVerticalOutset = 8;
constexpr NXFloat titlePadding = 20;
constexpr double motionDuration = .20;
constexpr auto motionOptions = static_cast<UIViewAnimationOptions>(
    UIViewAnimationOptions::allowUserInteraction |
    UIViewAnimationOptions::beginFromCurrentState |
    UIViewAnimationOptions::curveEaseOut);

template<class Map, class Key>
typename Map::mapped_type mapValue(const Map &map, const Key &key) {
  const auto found = map.find(key);
  return found == map.end() ? typename Map::mapped_type{} : found->second;
}

template<class T>
void setImageEntry(auto &map, T key, std::shared_ptr<UIImage> image) {
  if (image)
    map.insert_or_assign(key, std::move(image));
  else
    map.erase(key);
}

auto appearanceStates(UIControlState state) {
  return std::array{state, state & UIControlState::disabled,
                    state & UIControlState::highlighted, state & UIControlState::selected,
                    state & UIControlState::focused};
}

void configureLabel(UILabel &label, const std::string &title, UITextAttributes attributes) {
  // The actual title font supplies the line box, even when callers apply
  // extra attributes. A plain title uses UILabel's pixel-aligned baseline.
  label.setFontSize(attributes.fontSize.value_or(defaultFontSize));
  label.setFontWeight(attributes.fontWeight.value_or(UIFontWeightRegular));
  attributes.fontSize.reset();
  attributes.fontWeight.reset();
  const auto &current = label.attributedText();
  if (attributes == UITextAttributes{}) {
    if (current || label.text() != title)
      label.setText(title);
    return;
  }
  if (!current || current->string() != title ||
      (!title.empty() && current->attributesAtByteIndex(0) != attributes))
    label.setAttributedText(NSAttributedString(title, attributes));
}

class SegmentBackgroundLayer final : public CALayer {
public:
  SegmentBackgroundLayer() = default;
  explicit SegmentBackgroundLayer(SegmentBackgroundLayer *model)
      : CALayer(model), _image(model->_image) {}

  std::shared_ptr<CALayer> copy() override {
    return new_shared<SegmentBackgroundLayer>(this);
  }

  void setImage(std::shared_ptr<UIImage> image) {
    if (_image == image)
      return;
    _image = std::move(image);
    if (const auto presented = presentation())
      std::static_pointer_cast<SegmentBackgroundLayer>(presented)->_image = _image;
    setNeedsDisplay();
  }

  void draw(SkCanvas *canvas) override {
    const auto cgImage = _image ? _image->cgImage() : nullptr;
    if (!cgImage || !cgImage->pointee)
      return;

    const auto target = bounds().size;
    if (target.width <= 0 || target.height <= 0)
      return;

    const auto &image = cgImage->pointee;
    const auto sampling = SkSamplingOptions(SkFilterMode::kLinear);
    // Nonresizable UIKit artwork stretches its center column, preserving
    // both horizontal ends. A one-column image just fills the destination.
    const auto cap = static_cast<NXFloat>((image->width() - 1) / 2);
    const auto width = static_cast<NXFloat>(image->width());
    const auto height = static_cast<NXFloat>(image->height());
    const auto capWidth = std::min(cap / _image->scale(), target.width / 2);
    const std::array sourceX{0.f, cap, width - cap, width};
    const std::array targetX{0.f, capWidth, target.width - capWidth, target.width};
    for (int slice = 0; slice < 3; ++slice) {
      if (targetX[slice] == targetX[slice + 1])
        continue;
      canvas->drawImageRect(image, SkRect::MakeLTRB(sourceX[slice], 0, sourceX[slice + 1], height),
          SkRect::MakeLTRB(targetX[slice], 0, targetX[slice + 1], target.height),
          sampling, nullptr, SkCanvas::kStrict_SrcRectConstraint);
    }
  }

private:
  std::shared_ptr<UIImage> _image;
};

class SegmentedFocusItem final : public UIControl {
public:
  explicit SegmentedFocusItem(std::function<void()> changed) : _changed(std::move(changed)) {}

protected:
  NXFloat focusedRenderScaleForTV() const override { return 1; }
  void controlStateDidChange() override { _changed(); }

private:
  std::function<void()> _changed;
};

} // namespace

class UISegmentedControl::SegmentBackground final : public UIView {
public:
  SegmentBackground() : UIView({}, new_shared<SegmentBackgroundLayer>()) {
    setAutolayoutEnabled(false);
    setUserInteractionEnabled(false);
  }

  void setImage(const std::shared_ptr<UIImage> &image) {
    std::static_pointer_cast<SegmentBackgroundLayer>(layer())->setImage(image);
  }
};

UISegmentedControl::UISegmentedControl(NXRect frame)
    : UIControl(frame), _track(new_shared<UIView>()),
      _regularRow(new_shared<UIView>()), _selectedRow(new_shared<UIView>()),
      _selection(new_shared<LensView>(LensView::Style::selection)) {
  _track->setAutolayoutEnabled(false);
  _track->setUserInteractionEnabled(false);
  _track->setBackgroundColor(UIColor::tertiarySystemFill);
  _track->setCornerConfiguration(UICornerConfiguration::capsule());
  _track->setClipsToBounds(true);
  addSubview(_track);

  _regularRow->setAutolayoutEnabled(false);
  addSubview(_regularRow);
  _selectedRow->setAutolayoutEnabled(false);
  _selectedRow->setUserInteractionEnabled(false);
  addSubview(_selectedRow);
  _regularRowMask = new_shared<UIView>(NXRect{}, new_shared<Internal::LensOutsideMask>(_selection));

  _selection->setAutolayoutEnabled(false);
  _selection->setUserInteractionEnabled(false);
  _selection->setInteractive(true);
  _selection->setInteractionSource(LensView::InteractionSource::viewMotion);
  _selection->setWarpsContentBelow(true);
  _selection->setRestingBackgroundColor(UIColor::_controlForegroundColor);
  _selection->setHidden(true);
  addSubview(_selection);
  _selection->setLiftedContentMode(LensView::LiftedContentMode::hideSource);
  _selection->setLiftedContentView(_selectedRow);
  _selection->_liftProgressChanged = [weak = weak_from_base<UISegmentedControl>()](NXFloat progress) {
    if (const auto control = weak.lock())
      control->updateLiftGeometry(progress);
  };
}

UISegmentedControl::UISegmentedControl(std::vector<std::string> items)
    : UISegmentedControl(NXRect{}) {
  for (auto &title : items)
    insertSegmentWithTitle(std::move(title), numberOfSegments());
  setFrame({{}, sizeThatFits({})});
}

UISegmentedControl::UISegmentedControl(std::vector<Item> items)
    : UISegmentedControl(NXRect{}) {
  for (auto &item : items) {
    std::visit([this](auto &&value) {
      using Value = std::decay_t<decltype(value)>;
      const auto index = numberOfSegments();
      if constexpr (std::is_same_v<Value, std::string>)
        insertSegmentWithTitle(std::move(value), index);
      else if constexpr (std::is_same_v<Value, std::shared_ptr<UIImage>>)
        insertSegmentWithImage(std::move(value), index);
      else if constexpr (std::is_same_v<Value, UIAction>)
        insertSegmentWithAction(value, index);
      else
        insertSegmentWithTitle(std::nullopt, index);
    }, std::move(item));
  }
  setFrame({{}, sizeThatFits({})});
}

UISegmentedControl::UISegmentedControl(NXRect frame, std::vector<UIAction> actions)
    : UISegmentedControl(frame) {
  for (const auto &action : actions)
    insertSegmentWithAction(action, numberOfSegments());
}

void UISegmentedControl::insertSegmentWithTitle(std::optional<std::string> title, int index, bool animated) {
  Segment segment;
  segment.title = std::move(title);
  insertSegment(std::move(segment), index, animated);
}

void UISegmentedControl::insertSegmentWithImage(std::shared_ptr<UIImage> image, int index, bool animated) {
  Segment segment;
  segment.image = std::move(image);
  insertSegment(std::move(segment), index, animated);
}

void UISegmentedControl::applyAction(Segment &segment, const UIAction &action) {
  segment.action = action;
  segment.image = action.image();
  segment.title = segment.image ? std::nullopt : std::optional(action.title());
  segment.enabled = (action.attributes() & UIMenuElementAttributes::disabled) == UIMenuElementAttributes::none;
}

void UISegmentedControl::insertSegmentWithAction(const UIAction &action, int index, bool animated) {
  index = std::clamp(index, 0, numberOfSegments());
  const auto existing = segmentIndexForActionIdentifier(action.identifier());
  if (existing == index) {
    setActionForSegmentAtIndex(action, index);
    return;
  }
  if (existing != actionIdentifierNotFound)
    removeSegmentAtIndex(existing, animated);
  Segment segment;
  applyAction(segment, action);
  insertSegment(std::move(segment), index, animated);
}

void UISegmentedControl::insertSegment(Segment segment, int index, bool animated) {
  index = std::clamp(index, 0, numberOfSegments());
  const auto weak = weak_from_base<UISegmentedControl>();
  segment.control = new_shared<SegmentedFocusItem>([weak] {
    if (auto self = weak.lock())
      self->setNeedsLayout();
  });
  segment.control->setAutolayoutEnabled(false);
  segment.control->setClipsToBounds(true);
  segment.control->setCornerConfiguration(UICornerConfiguration::capsule());
  segment.selectedContent = new_shared<UIView>();
  segment.selectedContent->setAutolayoutEnabled(false);
  segment.selectedContent->setClipsToBounds(true);
  segment.label = new_shared<UILabel>();
  segment.selectedLabel = new_shared<UILabel>();
  for (const auto &label : {segment.label, segment.selectedLabel}) {
    label->setAutolayoutEnabled(false);
    label->setUserInteractionEnabled(false);
    label->setTextAlignment(NSTextAlignment::center);
  }
  segment.imageView = new_shared<UIImageView>();
  segment.selectedImageView = new_shared<UIImageView>();
  for (const auto &image : {segment.imageView, segment.selectedImageView}) {
    image->setAutolayoutEnabled(false);
    image->setContentMode(UIViewContentMode::scaleAspectFit);
  }
  segment.background = new_shared<SegmentBackground>();
  segment.divider = new_shared<UIImageView>();
  segment.divider->setAutolayoutEnabled(false);
  segment.divider->setHidden(true);
  segment.control->addSubview(segment.label);
  segment.control->addSubview(segment.imageView);
  segment.selectedContent->addSubview(segment.selectedLabel);
  segment.selectedContent->addSubview(segment.selectedImageView);

  const std::weak_ptr<UIControl> weakControl = segment.control;
  segment.control->addAction(UIAction("", [weak, weakControl] {
    const auto self = weak.lock();
    const auto control = weakControl.lock();
    if (!self || !control)
      return;
    const auto found = std::find_if(self->_segments.begin(), self->_segments.end(),
        [&control](const Segment &candidate) { return candidate.control == control; });
    if (found != self->_segments.end())
      self->activateSegment(static_cast<int>(found - self->_segments.begin()), true);
  }), UIControlEvent::primaryActionTriggered);

  if (animated) {
    layoutIfNeeded();
    const auto x = index < numberOfSegments() ? _segments[index].control->frame().minX() : bounds().maxX();
    const NXRect start{x, bounds().minY(), 0, bounds().height()};
    segment.control->setFrame(start);
    segment.selectedContent->setFrame(start);
    segment.control->setAlpha(0);
    segment.selectedContent->setAlpha(0);
  }
  const auto &regularItems = _regularRow->subviews();
  const auto subviewIndex = index < numberOfSegments()
      ? std::find(regularItems.begin(), regularItems.end(), _segments[index].control) - regularItems.begin()
      : static_cast<std::ptrdiff_t>(regularItems.size());
  _regularRow->insertSubviewAt(segment.control, static_cast<int>(subviewIndex));
  _selectedRow->insertSubviewAt(segment.selectedContent, static_cast<int>(subviewIndex));
  _track->insertSubviewAt(segment.background, 0);
  _track->addSubview(segment.divider);
  _segments.insert(_segments.begin() + index, std::move(segment));
  if (_selected >= index)
    ++_selected;
  if (_trackingSegment >= index)
    ++_trackingSegment;
  finishSegmentMutation(animated, &_segments[index]);
}

void UISegmentedControl::removeSegmentAtIndex(int index, bool animated) {
  if (index < 0 || index >= numberOfSegments())
    return;
  if (animated)
    layoutIfNeeded();
  auto removed = std::move(_segments[index]);
  _segments.erase(_segments.begin() + index);
  removed.background->removeFromSuperview();
  removed.divider->removeFromSuperview();
  if (_selected == index)
    _selected = UISegmentedControlNoSegment;
  else if (_selected > index)
    --_selected;
  if (_trackingSegment == index)
    finishTracking(true);
  else if (_trackingSegment > index)
    --_trackingSegment;
  finishSegmentMutation(animated, nullptr, &removed);
}

void UISegmentedControl::removeAllSegments() {
  finishTracking(true);
  for (auto &item : _segments) {
    item.control->removeFromSuperview();
    item.selectedContent->removeFromSuperview();
    item.background->removeFromSuperview();
    item.divider->removeFromSuperview();
  }
  _segments.clear();
  _selected = UISegmentedControlNoSegment;
  finishSegmentMutation(false);
}

void UISegmentedControl::finishSegmentMutation(bool animated, const Segment *inserted,
                                               const Segment *removed) {
  _measuredBarMetrics.reset();
  invalidateIntrinsicContentSize();
  const auto contentViews = [](const Segment *segment) -> std::array<std::shared_ptr<UIView>, 2> {
    return segment ? std::array<std::shared_ptr<UIView>, 2>{segment->control, segment->selectedContent}
                   : std::array<std::shared_ptr<UIView>, 2>{};
  };
  const auto insertedViews = contentViews(inserted);
  const auto removedViews = contentViews(removed);
  if (!animated) {
    for (const auto &view : removedViews)
      if (view)
        view->removeFromSuperview();
    updateSelection(false);
    return;
  }
  if (removed)
    removed->control->setUserInteractionEnabled(false);
  UIView::animate(motionDuration, 0, motionOptions, [this, insertedViews, removedViews] {
    layoutIfNeeded();
    for (const auto &view : insertedViews)
      if (view)
        view->setAlpha(1);
    for (const auto &view : removedViews) {
      if (!view)
        continue;
      auto frame = view->frame();
      frame.origin.x = frame.midX();
      frame.size.width = 0;
      view->setFrame(frame);
      view->setAlpha(0);
    }
  }, [removedViews](bool) {
    for (const auto &view : removedViews)
      if (view)
        view->removeFromSuperview();
  });
}

void UISegmentedControl::setSelectedSegmentIndex(int index) {
  const int selected = index >= 0 && index < numberOfSegments() ? index : UISegmentedControlNoSegment;
  if (_selected == selected)
    return;
  _selected = selected;
  updateSelection(false);
}

void UISegmentedControl::setMomentary(bool value) {
  if (_momentary == value)
    return;
  _momentary = value;
  finishTracking(true);
  updateSelection(false);
}

void UISegmentedControl::setApportionsSegmentWidthsByContent(bool value) {
  if (_apportions == value)
    return;
  _apportions = value;
  invalidateIntrinsicContentSize();
  setNeedsLayout();
}

std::optional<std::string> UISegmentedControl::titleForSegmentAtIndex(int index) const {
  return _segments.at(index).title;
}

void UISegmentedControl::setTitleForSegmentAtIndex(std::optional<std::string> title, int index) {
  auto &segment = _segments.at(index);
  segment.title = std::move(title);
  segment.image.reset();
  finishSegmentMutation(false);
}

std::shared_ptr<UIImage> UISegmentedControl::imageForSegmentAtIndex(int index) const {
  return _segments.at(index).image;
}

void UISegmentedControl::setImageForSegmentAtIndex(std::shared_ptr<UIImage> image, int index) {
  auto &segment = _segments.at(index);
  segment.image = std::move(image);
  segment.title.reset();
  finishSegmentMutation(false);
}

std::optional<UIAction> UISegmentedControl::actionForSegmentAtIndex(int index) const {
  return _segments.at(index).action;
}

int UISegmentedControl::segmentIndexForActionIdentifier(const UIActionIdentifier &identifier) const {
  const auto found = std::find_if(_segments.begin(), _segments.end(), [&identifier](const Segment &segment) {
    return segment.action && segment.action->identifier() == identifier;
  });
  return found == _segments.end() ? actionIdentifierNotFound : static_cast<int>(found - _segments.begin());
}

void UISegmentedControl::setActionForSegmentAtIndex(const UIAction &action, int index) {
  auto &segment = _segments.at(index);
  const auto existing = segmentIndexForActionIdentifier(action.identifier());
  if (existing != actionIdentifierNotFound && existing != index)
    throw std::invalid_argument("Segment action identifiers must be unique");
  applyAction(segment, action);
  finishSegmentMutation(false);
}

NXFloat UISegmentedControl::widthForSegmentAtIndex(int index) const {
  return _segments.at(index).width;
}

void UISegmentedControl::setWidthForSegmentAtIndex(NXFloat width, int index) {
  if (!std::isfinite(width) || width < 0)
    throw std::invalid_argument("Segment width must be finite and nonnegative");
  auto &segment = _segments.at(index);
  if (segment.width == width)
    return;
  segment.width = width;
  invalidateIntrinsicContentSize();
  setNeedsLayout();
}

NXSize UISegmentedControl::contentOffsetForSegmentAtIndex(int index) const {
  return _segments.at(index).offset;
}

void UISegmentedControl::setContentOffsetForSegmentAtIndex(NXSize offset, int index) {
  if (!std::isfinite(offset.width) || !std::isfinite(offset.height))
    throw std::invalid_argument("Segment offset must be finite");
  _segments.at(index).offset = offset;
  setNeedsLayout();
}

bool UISegmentedControl::isEnabledForSegmentAtIndex(int index) const {
  return _segments.at(index).enabled;
}

void UISegmentedControl::setEnabledForSegmentAtIndex(bool enabled, int index) {
  auto &segment = _segments.at(index);
  if (segment.enabled == enabled)
    return;
  segment.enabled = enabled;
  if (!enabled && _trackingSegment == index)
    finishTracking(true);
  updateAppearance();
  setNeedsLayout();
}

void UISegmentedControl::setSelectedSegmentTintColor(std::optional<UIColor> color) {
  _selectedTint = std::move(color);
  _selection->setRestingBackgroundColor(_selectedTint.value_or(UIColor::_controlForegroundColor));
}

std::shared_ptr<UIImage> UISegmentedControl::backgroundImageForState(UIControlState state, UIBarMetrics metrics) const {
  return mapValue(_backgrounds, std::pair{state, metrics});
}

void UISegmentedControl::setBackgroundImage(std::shared_ptr<UIImage> image, UIControlState state, UIBarMetrics metrics) {
  setImageEntry(_backgrounds, std::pair{state, metrics}, std::move(image));
  _measuredBarMetrics.reset();
  invalidateIntrinsicContentSize();
  setNeedsLayout();
}

std::shared_ptr<UIImage> UISegmentedControl::dividerImageForLeftSegmentState(
    UIControlState left, UIControlState right, UIBarMetrics metrics) const {
  return mapValue(_dividers, std::tuple{left, right, metrics});
}

void UISegmentedControl::setDividerImage(std::shared_ptr<UIImage> image,
    UIControlState left, UIControlState right, UIBarMetrics metrics) {
  setImageEntry(_dividers, std::tuple{left, right, metrics}, std::move(image));
  setNeedsLayout();
}

std::optional<UITextAttributes> UISegmentedControl::titleTextAttributesForState(UIControlState state) const {
  const auto found = _titleAttributes.find(state);
  return found == _titleAttributes.end() ? std::nullopt : std::optional(found->second);
}

void UISegmentedControl::setTitleTextAttributes(std::optional<UITextAttributes> attributes, UIControlState state) {
  if (attributes) {
    attributes->validate();
    _titleAttributes.insert_or_assign(state, *attributes);
  } else {
    _titleAttributes.erase(state);
  }
  _measuredBarMetrics.reset();
  invalidateIntrinsicContentSize();
  setNeedsLayout();
}

UIOffset UISegmentedControl::contentPositionAdjustmentForSegmentType(
    UISegmentedControlSegment segment, UIBarMetrics metrics) const {
  return mapValue(_contentAdjustments, std::pair{segment, metrics});
}

void UISegmentedControl::setContentPositionAdjustment(
    UIOffset adjustment, UISegmentedControlSegment segment, UIBarMetrics metrics) {
  if (!std::isfinite(adjustment.horizontal) || !std::isfinite(adjustment.vertical))
    throw std::invalid_argument("Segment position adjustment must be finite");
  _contentAdjustments.insert_or_assign({segment, metrics}, adjustment);
  setNeedsLayout();
}

std::shared_ptr<UIImage> UISegmentedControl::effectiveBackgroundImage(UIControlState state, UIBarMetrics metrics) const {
  for (const auto metric : {metrics, UIBarMetrics::defaultMetrics}) {
    for (const auto candidate : appearanceStates(state)) {
      if (candidate == UIControlState::normal)
        continue;
      if (auto image = backgroundImageForState(candidate, metric))
        return image;
    }
    if (auto image = backgroundImageForState(UIControlState::normal, metric))
      return image;
  }
  return {};
}

std::shared_ptr<UIImage> UISegmentedControl::effectiveDividerImage(
    UIControlState left, UIControlState right, UIBarMetrics metrics) const {
  for (const auto metric : {metrics, UIBarMetrics::defaultMetrics}) {
    if (auto image = dividerImageForLeftSegmentState(left, right, metric))
      return image;
    if (auto image = dividerImageForLeftSegmentState(left & UIControlState::selected,
                                                     right & UIControlState::selected, metric))
      return image;
  }
  return {};
}

UITextAttributes UISegmentedControl::effectiveTitleTextAttributes(UIControlState state) const {
  auto result = titleTextAttributesForState(UIControlState::normal).value_or(UITextAttributes{});
  if (!result.fontSize)
    result.fontSize = defaultFontSize;
  if (!result.fontWeight)
    result.fontWeight = (state & UIControlState::selected) == UIControlState::selected
                            ? UIFontWeightMedium : UIFontWeightRegular;
  for (const auto candidate : appearanceStates(state)) {
    if (candidate != UIControlState::normal) {
      if (const auto attributes = titleTextAttributesForState(candidate))
        return result.merging(*attributes);
    }
  }
  return result;
}

UIBarMetrics UISegmentedControl::effectiveBarMetrics() const {
  const auto traits = traitCollection();
  if (traits && traits->verticalSizeClass() == UIUserInterfaceSizeClass::compact) {
    for (auto parent = superview().lock(); parent; parent = parent->superview().lock()) {
      if (std::dynamic_pointer_cast<UINavigationBar>(parent) || std::dynamic_pointer_cast<UIToolbar>(parent))
        return UIBarMetrics::compact;
    }
  }
  return UIBarMetrics::defaultMetrics;
}

UIControlState UISegmentedControl::segmentState(int index) const {
  auto state = UIControlState::normal;
  const auto &segment = _segments[index];
  if (!isEnabled() || !segment.enabled)
    state |= UIControlState::disabled;
  if (displayedSegmentIndex() == index)
    state |= UIControlState::selected;
  if (_trackingSegment == index || segment.control->isHighlighted())
    state |= UIControlState::highlighted;
  if (segment.control->isFocused())
    state |= UIControlState::focused;
  return state;
}

void UISegmentedControl::updateAppearance() {
  for (int index = 0; index < numberOfSegments(); ++index) {
    auto &segment = _segments[index];
    const auto state = segmentState(index);
    const bool enabled = (state & UIControlState::disabled) != UIControlState::disabled;
    const bool focused = (state & UIControlState::focused) == UIControlState::focused;
    const bool highlighted = (state & UIControlState::highlighted) == UIControlState::highlighted;
    const bool selected = (state & UIControlState::selected) == UIControlState::selected;
    segment.control->setEnabled(enabled);
    segment.control->setSelected(selected);
    segment.label->setAlpha(enabled ? 1.f : .45f);
    segment.imageView->setAlpha(enabled ? 1.f : .45f);
    segment.selectedLabel->setAlpha(enabled ? 1.f : .45f);
    segment.selectedImageView->setAlpha(enabled ? 1.f : .45f);
    const bool outline = focused && !Internal::usesTVFocusAppearance(*this);
    segment.control->layer()->setBorderColor(outline ? std::optional(tintColor()) : std::nullopt);
    segment.control->layer()->setBorderWidth(outline ? 2 : 0);
    const auto feedback = focused || (_momentary && highlighted)
                              ? std::optional(UIColor::quaternarySystemFill) : std::nullopt;
    segment.control->setBackgroundColor(feedback);
  }
}

const std::vector<NXFloat> &UISegmentedControl::naturalWidths(UIBarMetrics metrics) {
  if (_measuredBarMetrics == metrics)
    return _naturalWidths;
  const auto sizer = SkiaCtx::main() ? new_shared<UILabel>() : nullptr;
  const auto titleAttributes = effectiveTitleTextAttributes(UIControlState::normal);
  const auto artwork = effectiveBackgroundImage(UIControlState::normal, metrics);
  const auto padding = artwork ? std::max(0.f, artwork->size().width - 1 / artwork->scale()) : titlePadding;
  _naturalWidths.clear();
  _naturalWidths.reserve(_segments.size());
  for (const auto &segment : _segments) {
    NXFloat contentWidth = 0;
    if (segment.title) {
      if (sizer) {
        configureLabel(*sizer, *segment.title, titleAttributes);
        contentWidth = sizer->sizeThatFits({10000, 1000}).width;
      } else {
        const auto characters = std::count_if(segment.title->begin(), segment.title->end(), [](unsigned char byte) {
          return (byte & 0xC0) != 0x80;
        });
        contentWidth = static_cast<NXFloat>(characters) * titleAttributes.fontSize.value_or(defaultFontSize) / 2;
      }
    } else if (segment.image) {
      contentWidth = segment.image->size().width;
    }
    _naturalWidths.push_back(std::max(1.f, std::ceil(contentWidth + padding)));
  }
  if (sizer)
    _measuredBarMetrics = metrics;
  return _naturalWidths;
}

NXSize UISegmentedControl::sizeThatFits(NXSize) {
  if (_segments.empty())
    return {0, minimumHeight};
  const auto &widths = naturalWidths(effectiveBarMetrics());
  NXFloat equalWidth = 0;
  for (int index = 0; index < numberOfSegments(); ++index) {
    if (_segments[index].width == 0)
      equalWidth = std::max(equalWidth, widths[index]);
  }
  NXFloat width = 0;
  NXFloat height = minimumHeight;
  const auto fontSize = effectiveTitleTextAttributes(UIControlState::normal).fontSize.value_or(defaultFontSize);
  height = std::max(height, std::ceil(fontSize + 16));
  for (int index = 0; index < numberOfSegments(); ++index) {
    const auto &segment = _segments[index];
    width += segment.width > 0 ? segment.width : (_apportions ? widths[index] : equalWidth);
    if (segment.image)
      height = std::max(height, std::ceil(segment.image->size().height + 8));
  }
  return {width, height};
}

int UISegmentedControl::displayedSegmentIndex() const {
  // Momentary input changes the index visible to handlers for that action
  // only. A programmatically selected segment remains selected on screen.
  return !_momentary && _trackingSegment >= 0 ? _trackingSegment : _selected;
}

NXRect UISegmentedControl::selectionFrame() const {
  const int index = displayedSegmentIndex();
  if (index < 0)
    return {};
  const auto segment = _segments[index].control->frame();
  auto centerX = segment.midX();
  auto width = segment.width();
  const auto travellingCenter = _selection->trackingTravelPosition();
  const auto trackingCenter = travellingCenter ? travellingCenter : _trackingLensCenterX;
  if (trackingCenter || (_selection->isLifted() && !_selection->isHidden())) {
    auto previous = _segments.front().control->frame();
    const auto presentationX = _selection->layer()->presentationOrSelf()->position().x;
    const auto widthCenter = clampedLensCenter(trackingCenter.value_or(presentationX));
    if (trackingCenter)
      centerX = *trackingCenter;
    width = previous.width();
    for (size_t i = 1; i < _segments.size(); ++i) {
      const auto next = _segments[i].control->frame();
      if (widthCenter <= next.midX()) {
        const auto distance = next.midX() - previous.midX();
        if (distance > 0)
          width = std::lerp(previous.width(), next.width(), (widthCenter - previous.midX()) / distance);
        break;
      }
      previous = next;
    }
  }
  const auto x = std::min(opticalInset, width / 2);
  const auto y = std::min(opticalInset, segment.height() / 2);
  const auto dx = width > 0 ? _liftProgress * liftedLensHorizontalOutset : 0.f;
  const auto dy = segment.height() > 0 ? _liftProgress * liftedLensVerticalOutset : 0.f;
  return {centerX - width / 2 + x - dx, segment.minY() + y - dy,
          width - 2 * x + 2 * dx, segment.height() - 2 * y + 2 * dy};
}

void UISegmentedControl::updateLiftGeometry(NXFloat progress) {
  _liftProgress = progress;
  if (!_selection->isHidden())
    UIView::performWithoutAnimation([this] { _selection->setFrame(selectionFrame()); });
}

void UISegmentedControl::updateSelection(bool animated) {
  setNeedsLayout();
  if (animated) {
    UIView::animate(motionDuration, 0, motionOptions, [this] { layoutIfNeeded(); });
  } else if (displayedSegmentIndex() < 0) {
    _selection->setHidden(true);
  }
}

void UISegmentedControl::layoutSegmentContent(Segment &segment, const NXRect &frame,
                                              int index, UIBarMetrics metrics, bool usesLens) {
  const auto state = segmentState(index);
  auto artwork = effectiveBackgroundImage(state, metrics);
  segment.background->setImage(artwork);
  segment.background->setHidden(!artwork);
  segment.background->setFrame(frame.offsetBy(-bounds().minX(), -bounds().minY()));

  auto type = UISegmentedControlSegment::center;
  if (numberOfSegments() == 1)
    type = UISegmentedControlSegment::alone;
  else if (index == 0)
    type = UISegmentedControlSegment::left;
  else if (index == numberOfSegments() - 1)
    type = UISegmentedControlSegment::right;
  UIOffset adjustment{};
  for (const auto metric : {UIBarMetrics::defaultMetrics, metrics}) {
    for (const auto segmentType : {UISegmentedControlSegment::any, type}) {
      const auto found = _contentAdjustments.find({segmentType, metric});
      if (found != _contentAdjustments.end())
        adjustment = found->second;
    }
  }
  const auto horizontal = segment.offset.width + adjustment.horizontal;
  const auto vertical = segment.offset.height + adjustment.vertical;
  const auto contentWidth = std::max(0.f, frame.width() - 2 * opticalInset);
  const auto contentHeight = frame.height();
  for (const bool lensContent : {false, true}) {
    if (lensContent && !usesLens)
      continue;
    auto contentState = state;
    if (usesLens)
      contentState = lensContent ? state | UIControlState::selected : state & ~UIControlState::selected;
    const auto &label = lensContent ? segment.selectedLabel : segment.label;
    const auto &imageView = lensContent ? segment.selectedImageView : segment.imageView;
    label->setHidden(!segment.title);
    if (segment.title) {
      configureLabel(*label, *segment.title, effectiveTitleTextAttributes(contentState));
      label->setFrame({opticalInset + horizontal, vertical, contentWidth, contentHeight});
    }
    imageView->setHidden(!segment.image);
    if (segment.image) {
      const auto size = segment.image->size();
      imageView->setImage(segment.image);
      const auto width = std::min(contentWidth, size.width);
      const auto height = std::min(contentHeight, size.height);
      imageView->setFrame({(frame.width() - width) / 2 + horizontal,
                            (frame.height() - height) / 2 + vertical, width, height});
      const bool selected = (contentState & UIControlState::selected) == UIControlState::selected;
      imageView->setTintColor(selected ? std::optional(UIColor::label) : std::nullopt);
    }
  }
}

void UISegmentedControl::layoutSubviews() {
  UIControl::layoutSubviews();
  _track->setFrame(bounds());
  _track->setAlpha(isEnabled() || !_backgrounds.empty() ? 1.f : .53f);
  updateAppearance();
  const auto b = bounds();
  for (const auto &row : {_regularRow, _selectedRow, _regularRowMask}) {
    row->setFrame(b);
    row->setBounds(b);
  }
  const auto metrics = effectiveBarMetrics();
  const int visibleSelection = displayedSegmentIndex();
  const bool usesLens = visibleSelection >= 0 &&
      !effectiveBackgroundImage(segmentState(visibleSelection), metrics);
  const auto *widths = _apportions ? &naturalWidths(metrics) : nullptr;
  NXFloat fixedWidth = 0;
  NXFloat autoUnits = 0;
  for (int index = 0; index < numberOfSegments(); ++index) {
    const auto width = _segments[index].width;
    if (width > 0)
      fixedWidth += width;
    else
      autoUnits += widths ? (*widths)[index] : 1;
  }
  const auto fixedScale = fixedWidth > b.width() && fixedWidth > 0 ? b.width() / fixedWidth : 1.f;
  const auto autoSpace = std::max(0.f, b.width() - fixedWidth) / std::max(1.f, autoUnits);
  NXFloat accumulated = 0;
  NXFloat x = b.minX();
  for (int index = 0; index < numberOfSegments(); ++index) {
    auto &segment = _segments[index];
    accumulated += segment.width > 0 ? segment.width * fixedScale : autoSpace * (widths ? (*widths)[index] : 1);
    const auto edge = (index == numberOfSegments() - 1 && autoUnits > 0)
                          ? b.maxX() : b.minX() + std::floor(accumulated);
    const NXRect frame{x, b.minY(), std::max(0.f, edge - x), b.height()};
    segment.control->setFrame(frame);
    segment.selectedContent->setFrame(frame);
    layoutSegmentContent(segment, frame, index, metrics, usesLens);
    x = edge;
  }

  if (!usesLens)
    _selection->stopTrackingTravel();
  else if (!_trackingLensCenterX)
    _selection->retargetTrackingTravel(_segments[visibleSelection].control->frame().midX());
  const auto selectedFrame = selectionFrame();
  const bool showsLens = usesLens && selectedFrame.width() > 0;
  _selection->setHidden(!showsLens);
  _regularRow->setMask(showsLens ? _regularRowMask : nullptr);
  if (!_selection->isHidden()) {
    if ((_selection->isLifted() || _liftProgress > 0) &&
        _selection->bounds().size != selectedFrame.size) {
      UIView::performWithoutAnimation([this, selectedFrame] {
        _selection->setBounds({_selection->bounds().origin, selectedFrame.size});
      });
    }
    _selection->setFrame(selectedFrame);
    _selection->setAlpha(isEnabled() ? 1.f : .53f);
  }

  for (int index = 0; index < numberOfSegments(); ++index) {
    auto &segment = _segments[index];
    if (index + 1 == numberOfSegments()) {
      segment.divider->setHidden(true);
      break;
    }
    const auto left = segmentState(index);
    const auto right = segmentState(index + 1);
    const auto divider = effectiveDividerImage(left, right, metrics);
    segment.divider->setHidden(!divider);
    segment.divider->setImage(divider);
    if (!divider)
      continue;
    const auto width = divider->size().width;
    const auto edge = segment.control->frame().maxX() - b.minX();
    segment.divider->setFrame({edge - width / 2, 0, width, b.height()});
  }
}

bool UISegmentedControl::canBecomeFocused() {
  // Individual segments are focus candidates while pointer input has a
  // single tracking owner across the full segmented row.
  return false;
}

int UISegmentedControl::segmentAtPoint(NXPoint point) const {
  if (!bounds().contains(point))
    return UISegmentedControlNoSegment;
  for (int index = 0; index < numberOfSegments(); ++index) {
    if (_segments[index].control->frame().contains(point))
      return index;
  }
  return UISegmentedControlNoSegment;
}

NXFloat UISegmentedControl::clampedLensCenter(NXFloat x) const {
  return std::clamp(x, _segments.front().control->frame().midX(),
                    _segments.back().control->frame().midX());
}

int UISegmentedControl::trackingSegmentAtPoint(NXPoint point) const {
  if (_trackingLensCenterX)
    point = {clampedLensCenter(point.x - _trackingLensGrabOffsetX), bounds().midY()};
  return segmentAtPoint(point);
}

bool UISegmentedControl::isInteractiveSegment(int index) const {
  return isEnabled() && index >= 0 && index < numberOfSegments() && _segments[index].enabled;
}

std::shared_ptr<UIView> UISegmentedControl::hitTest(NXPoint point, UIEvent *event) {
  return UIControl::hitTest(point, event) ? shared_from_this() : nullptr;
}

bool UISegmentedControl::trackingContainsPoint(NXPoint point, UIEvent *) {
  return isInteractiveSegment(trackingSegmentAtPoint(point));
}

bool UISegmentedControl::capturesUndelayedDrag(const std::shared_ptr<UITouch> &touch) const {
  return !_momentary && touch &&
      isInteractiveSegment(segmentAtPoint(touch->locationIn(const_cast<UISegmentedControl *>(this)->shared_from_this())));
}

bool UISegmentedControl::shouldClaimUndelayedDrag(NXPoint travel) const {
  return std::abs(travel.x) > std::abs(travel.y);
}

std::optional<double> UISegmentedControl::stationaryDragHoldDuration() const {
  return .18;
}

bool UISegmentedControl::allowsScrollViewCancellation() const {
  return !_momentary && !_trackingLensCenterX;
}

void UISegmentedControl::undelayedDragBegan(NXPoint origin, NXPoint location) {
  const auto index = segmentAtPoint(origin);
  if (_momentary || _trackingLensCenterX || !isInteractiveSegment(index))
    return;
  _trackingSegment = index;
  const auto visible = _selection->layer()->presentationOrSelf()->getFrame();
  const bool hadVisibleSelection = !_selection->isHidden() && visible.width() > 0;
  const bool grabsSelection = hadVisibleSelection && visible.contains(origin);
  _trackingLensGrabOffsetX = grabsSelection ? origin.x - visible.midX() : 0;
  _trackingLensCenterX = clampedLensCenter(location.x - _trackingLensGrabOffsetX);
  _selection->layer()->removeAnimation("bounds");
  _selection->layer()->removeAnimation("position");
  _selection->holdLift();
  if (hadVisibleSelection)
    _selection->beginTrackingTravel(visible.midX(), *_trackingLensCenterX);
  setNeedsLayout();
  UIView::performWithoutAnimation([this] { layoutIfNeeded(); });
}

bool UISegmentedControl::beginTracking(const std::shared_ptr<UITouch> &touch, const std::shared_ptr<UIEvent> &) {
  const auto point = touch->locationIn(shared_from_this());
  const auto index = segmentAtPoint(point);
  if (!isInteractiveSegment(index))
    return false;
  if (_momentary) {
    _trackingSegment = index;
    updateSelection(true);
  }
  return true;
}

bool UISegmentedControl::continueTracking(const std::shared_ptr<UITouch> &touch, const std::shared_ptr<UIEvent> &) {
  const auto point = touch->locationIn(shared_from_this());
  const auto candidate = trackingSegmentAtPoint(point);
  if (_momentary) {
    const auto index = isInteractiveSegment(candidate) ? candidate : UISegmentedControlNoSegment;
    if (std::exchange(_trackingSegment, index) != index)
      updateSelection(true);
    return true;
  }
  if (!_trackingLensCenterX)
    return true;

  // Capture belongs to the initial touch even outside the row. Disabled
  // segments do not replace the last valid preview or receive a commit.
  const bool changedSegment = isInteractiveSegment(candidate) &&
      std::exchange(_trackingSegment, candidate) != candidate;
  _trackingLensCenterX = clampedLensCenter(point.x - _trackingLensGrabOffsetX);
  const bool approaching = _selection->retargetTrackingTravel(*_trackingLensCenterX);

  // The initial approach keeps its velocity as the finger moves. Once it
  // catches up, follow the contact directly on either side of the row.
  if (changedSegment) {
    setNeedsLayout();
    layoutIfNeeded();
  } else if (!approaching && !_selection->isHidden()) {
    _selection->setFrame(selectionFrame());
  }
  return true;
}

void UISegmentedControl::finishTracking(bool cancelled) {
  const bool hasTrackingLens = _trackingLensCenterX.has_value();
  _trackingLensCenterX.reset();
  _trackingLensGrabOffsetX = 0;
  if (_trackingSegment < 0 && !hasTrackingLens)
    return;
  _trackingSegment = UISegmentedControlNoSegment;
  if (hasTrackingLens) {
    _selection->endInteraction({}, cancelled);
    if (!cancelled && _selected >= 0 && !_selection->isHidden() &&
        _selection->retargetTrackingTravel(_segments[_selected].control->frame().midX())) {
      _selection->landAfterSelectionTravel();
      updateSelection(false);
      return;
    }
    _selection->stopTrackingTravel();
    if (cancelled && _selection->isLifted())
      _selection->performLiftTransition(false, true, {}, {});
    else
      _selection->setLifted(false, true);
  }
  updateSelection(true);
}

void UISegmentedControl::endTracking(const std::shared_ptr<UITouch> &touch, const std::shared_ptr<UIEvent> &) {
  const auto index = trackingSegmentAtPoint(touch->locationIn(shared_from_this()));
  if (isInteractiveSegment(index))
    activateSegment(index, false, !_trackingLensCenterX);
  finishTracking(false);
}

void UISegmentedControl::cancelTracking(const std::shared_ptr<UIEvent> &event) {
  finishTracking(true);
  UIControl::cancelTracking(event);
}

void UISegmentedControl::activateSegment(int index, bool dispatchPrimaryAction, bool animateTap) {
  if (!isInteractiveSegment(index))
    return;
  const auto action = _segments[index].action;
  if (_momentary) {
    const auto previous = std::exchange(_momentarySelection, index);
    sendActions(UIControlEvent::valueChanged);
    if (action)
      sendAction(*action);
    if (dispatchPrimaryAction)
      UIControl::performPrimaryAction();
    _momentarySelection = previous;
    return;
  }
  if (_selected != index) {
    const bool travelsLifted = animateTap && !_selection->isHidden() &&
        !effectiveBackgroundImage(segmentState(index) | UIControlState::selected, effectiveBarMetrics());
    const auto from = _selection->layer()->presentationOrSelf()->position();
    if (travelsLifted) {
      _selection->layer()->removeAnimation("bounds");
      _selection->holdLift();
    }
    _selected = index;
    if (!_trackingLensCenterX) {
      _selection->stopTrackingTravel();
      updateSelection(true);
      if (travelsLifted && !_selection->isHidden()) {
        _selection->animateSelectionTravel(from);
        _selection->landAfterSelectionTravel();
      }
    }
    sendActions(UIControlEvent::valueChanged);
    if (action)
      sendAction(*action);
  }
  if (dispatchPrimaryAction)
    UIControl::performPrimaryAction();
}

void UISegmentedControl::controlStateDidChange() {
  if (_selection)
    setNeedsLayout();
}

void UISegmentedControl::traitCollectionDidChange(std::shared_ptr<UITraitCollection> previous) {
  UIControl::traitCollectionDidChange(std::move(previous));
  _measuredBarMetrics.reset();
  invalidateIntrinsicContentSize();
  setNeedsLayout();
}

bool UISegmentedControl::applyXMLAttribute(const std::string &name, const std::string &value) {
  if (name == "momentary") {
    if (const auto parsed = valueToBool(value)) {
      setMomentary(*parsed);
      return true;
    }
    return false;
  }
  if (name == "apportionsSegmentWidthsByContent") {
    if (const auto parsed = valueToBool(value)) {
      setApportionsSegmentWidthsByContent(*parsed);
      return true;
    }
    return false;
  }
  if (name == "selectedSegmentIndex") {
    int index;
    const auto *end = value.data() + value.size();
    const auto result = std::from_chars(value.data(), end, index);
    if (result.ec != std::errc{} || result.ptr != end)
      return false;
    setSelectedSegmentIndex(index);
    return true;
  }
  return UIControl::applyXMLAttribute(name, value);
}

} // namespace NXKit
