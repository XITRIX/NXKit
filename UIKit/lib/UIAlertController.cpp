#include <UIAlertController.h>
#include <UIVisualEffectView.h>
#include <CABasicAnimation.h>
#include <UIPress.h>
#include <UITouch.h>
#include <UISelectionFeedbackGenerator.h>
#include <UIScrollView.h>
#include "CABackdropEffectLayer.hpp"
#include "LayerAnimationTimeline.hpp"
#include "KeyboardOcclusion.hpp"
#include "SpringLoading.hpp"
#include <UIWindow.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace NXKit {
namespace {
constexpr NXFloat actionInset = 16, actionGap = 8, labelInset = 30;
constexpr NXFloat minimumActionHeight = 48;
constexpr NXFloat panelRadius = 34;

UIGlassEffect alertGlass() {
  UIGlassEffect glass;
  glass.setInteractive(true);
  return glass;
}

UIColor actionFill() {
  return UIColorThemed(UIColor(120, 120, 128, 70), UIColor(120, 120, 128, 80), "alertFill");
}

std::shared_ptr<UIScrollView> makeScroll() {
  auto scroll = new_shared<UIScrollView>();
  scroll->setContentInsetAdjustmentBehavior(UIScrollViewContentInsetAdjustmentBehavior::never);
  scroll->setShowsHorizontalScrollIndicator(false);
  scroll->setScrollsToTop(false);
  scroll->topEdgeEffect()->setHidden(true);
  scroll->bottomEdgeEffect()->setHidden(true);
  scroll->setClipsToBounds(true);
  return scroll;
}
} // namespace

// Passive content forwards contacts up the responder chain. Controls such
// as text fields and action buttons retain their own tracking and cancellation.
class UIAlertController::Panel final : public UIVisualEffectView {
  std::weak_ptr<UIAlertController> owner;
  std::weak_ptr<UITouch> contact;
  using TouchSet = std::set<std::shared_ptr<UITouch>>;
public:
  explicit Panel(std::weak_ptr<UIAlertController> alert)
      : UIVisualEffectView(alertGlass()), owner(alert) {}
  bool trackingBackground() const { return !contact.expired(); }
  std::weak_ptr<UIButton> current;

  std::shared_ptr<UIButton> updateTarget(const std::shared_ptr<UITouch>& touch) {
    auto alert = owner.lock();
    if (!alert) return {};
    auto rows = alert->_rows;
    const auto location = touch->locationIn(rows);
    std::shared_ptr<UIButton> target;
    if (rows->bounds().contains(location)) {
      for (const auto& button : alert->_buttons) {
        if (button->isEnabled() && !button->isHidden() && button->frame().contains(location)) {
          target = button;
          break;
        }
      }
    }
    if (auto old = current.lock(); old != target) {
      if (old) old->setHighlighted(false);
      current = target;
      if (target) {
        target->setHighlighted(true);
        alert->_feedback->selectionChangedAtLocation(location);
      }
    }
    return target;
  }
  void clearTarget() {
    if (auto button = current.lock()) button->setHighlighted(false);
    current.reset();
  }

  void touchesBegan(TouchSet touches, std::shared_ptr<UIEvent>) override {
    auto alert = owner.lock();
    if (!alert || alert->_selecting || touches.empty() || trackingBackground()) return;
    for (const auto& button : alert->_buttons)
      if (button->isTracking()) return;
    contact = *touches.begin();
    alert->_feedback->prepare();
  }
  void touchesMoved(TouchSet touches, std::shared_ptr<UIEvent>) override {
    if (auto touch = contact.lock(); touch && touches.contains(touch)) updateTarget(touch);
  }
  void touchesEnded(TouchSet touches, std::shared_ptr<UIEvent>) override {
    auto touch = contact.lock();
    if (!touch || !touches.contains(touch)) return;
    auto target = updateTarget(touch);
    cancelContact();
    if (target) target->performPrimaryAction();
  }
  void touchesCancelled(TouchSet touches, std::shared_ptr<UIEvent>) override {
    if (auto touch = contact.lock(); touch && touches.contains(touch)) cancelContact();
  }
  void cancelContact() {
    contact.reset();
    clearTarget();
  }
};

// Custom presentation keeps the presenter live underneath the dimming view.
class UIAlertController::Transition final : public UIViewControllerTransitioningDelegate {
  class Animator final : public UIViewControllerAnimatedTransitioning {
    bool entering;
    std::shared_ptr<TimerAnimation> timer;

  public:
    explicit Animator(bool entering) : entering(entering) {}
    double transitionDuration(const std::shared_ptr<UIViewControllerContextTransitioning> &context) const override {
      return context->isAnimated() ? (entering ? .4 : .3) : 0;
    }
    void animateTransition(const std::shared_ptr<UIViewControllerContextTransitioning> &context) override {
      auto alert = std::static_pointer_cast<UIAlertController>(context->viewControllerForKey(
          entering ? UITransitionContextViewControllerKey::to : UITransitionContextViewControllerKey::from));
      const auto duration = transitionDuration(context);
      if (!duration) {
        context->completeTransition(true);
        return;
      }
      auto panel = alert->_panel;
      auto layer = std::static_pointer_cast<CABackdropEffectLayer>(panel->layer());
      if (entering) panel->setEffect(std::nullopt);
      auto timeline = std::make_shared<Internal::LayerAnimationTimeline>(layer, duration);
      UIView::animate(duration, 0, UIViewAnimationOptions::curveLinear, [panel, show = entering] {
        panel->setEffect(show ? UIVisualEffectView::Effect(alertGlass()) : std::nullopt);
      });
      timeline->capture(layer);
      auto dimmer = alert->_dimmer;
      // The sampled entrance settles from above identity. The exit fades
      // almost in place. Drive both layers from the same display-link time.
      auto sample = [panel, layer, timeline, dimmer, show = entering](float fraction, double seconds) {
        const auto t = NXFloat(seconds) * (show ? 25.f : 22.f);
        const auto residual = fraction == 1 ? 0.f : (1 + t) * std::exp(-t);
        const auto opacity = show ? 1 - residual : residual;
        dimmer->setAlpha(opacity);
        const auto glassTime = NXFloat(seconds) * (show ? 31.f : 22.f);
        const auto progress = fraction == 1 ? 1.f : 1 - (1 + glassTime) * std::exp(-glassTime);
        timeline->seek(progress);
        panel->setTransform(NXAffineTransform::scale(1 + (show ? .16f : -.02f) * (1 - opacity)));
        // Keep lettering sharp and fade only the content above the live backdrop.
        layer->setSurfaceTransition(CABackdropEffectLayer::SurfaceTransition{std::nullopt, 0, show ? progress : 1 - progress});
      };
      sample(0, 0);
      timer = std::make_shared<TimerAnimation>(duration, sample, [context, panel, layer, timeline](bool finished) {
        timeline->complete();
        layer->setSurfaceTransition(std::nullopt);
        if (!finished || context->transitionWasCancelled()) {
          panel->setEffect(alertGlass());
          panel->setTransform(NXAffineTransform::identity);
        }
        context->completeTransition(finished && !context->transitionWasCancelled());
      });
    }
    void animationEnded(bool) override { timer.reset(); }
  };
public:
  std::shared_ptr<UIViewControllerAnimatedTransitioning> animationControllerForPresented(
      const std::shared_ptr<UIViewController> &, const std::shared_ptr<UIViewController> &,
      const std::shared_ptr<UIViewController> &) override {
    return std::make_shared<Animator>(true);
  }
  std::shared_ptr<UIViewControllerAnimatedTransitioning> animationControllerForDismissed(
      const std::shared_ptr<UIViewController> &) override {
    return std::make_shared<Animator>(false);
  }
};

std::shared_ptr<UIAlertAction> UIAlertAction::copy() const {
  auto result = actionWithTitle(_title, _style, _handler);
  result->_enabled = _enabled;
  return result;
}
void UIAlertAction::setEnabled(bool enabled) {
  if (_enabled == enabled)
    return;
  _enabled = enabled;
  if (auto owner = _owner.lock(); owner && owner->viewIsLoaded()) {
    for (size_t i = 0; i < owner->_actions.size(); ++i)
      if (owner->_actions[i].get() == this)
        owner->updateButton(i);
  }
}

std::shared_ptr<UIAlertController> UIAlertController::alertControllerWithTitle(
    std::string title, std::string message, UIAlertControllerStyle style) {
  return new_shared<UIAlertController>(std::move(title), std::move(message), style);
}
UIAlertController::UIAlertController(std::string title, std::string message,
                                     UIAlertControllerStyle style)
    : _transition(std::make_shared<Transition>()), _message(std::move(message)), _style(style) {
  setTitle(std::move(title));
  setModalPresentationStyle(UIModalPresentationStyle::custom);
  setTransitioningDelegate(_transition);
  auto weak = weak_from_base<UIAlertController>();
  registerAction(UIResponderAction{
      .identifier = "UIKit.alert.cancel", .inputIdentifier = UIResponderActionInputMenu,
      .action = UIAction("Cancel", [weak] { if (auto alert = weak.lock()) alert->cancel(); }),
      .matches = [](const auto &press) {
        return press && (press->type() == UIPressType::menu ||
               (press->key() && press->key()->keyCode() == UIKeyboardHIDUsage::keyboardEscape));
      }});
  registerAction(UIResponderAction{
      .identifier = "UIKit.alert.submit",
      .action = UIAction("Return", [weak] { if (auto alert = weak.lock()) alert->submit(); }),
      .matches = [](const auto &press) {
        return press && press->key() &&
               press->key()->keyCode() == UIKeyboardHIDUsage::keyboardReturnOrEnter;
      }});
}
void UIAlertController::setTitle(std::string value) {
  UIViewController::setTitle(std::move(value));
  updateLabels();
}
void UIAlertController::setMessage(std::string value) {
  _message = std::move(value);
  updateLabels();
}
void UIAlertController::addAction(std::shared_ptr<UIAlertAction> action) {
  if (!action || !action->_owner.expired())
    throw std::invalid_argument("Alert actions must be non-null and distinct");
  if (action->style() == UIAlertActionStyle::cancel &&
      std::any_of(_actions.begin(), _actions.end(), [](const auto &a) {
        return a->style() == UIAlertActionStyle::cancel;
      }))
    throw std::invalid_argument("An alert has at most one cancel action");
  action->_owner = weak_from_base<UIAlertController>();
  _actions.push_back(std::move(action));
  if (_rows) {
    appendButton(_actions.size() - 1);
    updateSpringTargets();
  }
}
void UIAlertController::setSpringLoaded(bool enabled) {
  if (_springLoaded == enabled) return;
  _springLoaded = enabled;
  updateSpringTargets();
}
void UIAlertController::updateSpringTargets() {
  if (!_springTargets.empty())
    for (const auto &button : _buttons) button->setHighlighted(false);
  _springTargets.clear();
  if (!_springLoaded || !_panel || !_panel->window()) return;
  for (const auto &button : _buttons) {
    auto weak = std::weak_ptr<UIButton>(button);
    _springTargets.push_back(Internal::observeSpringLoading({
        [weak](NXPoint point) {
          auto button = weak.lock();
          auto window = button ? button->window() : nullptr;
          return window && button->isEnabled() && window->hitTest(point, nullptr) == button;
        },
        [weak](bool highlighted) {
          if (auto button = weak.lock()) button->setHighlighted(highlighted);
        },
        [weak] {
          if (auto button = weak.lock()) button->performPrimaryAction();
        }}));
  }
}
void UIAlertController::setPreferredAction(std::shared_ptr<UIAlertAction> action) {
  if (action && action->_owner.lock().get() != this)
    throw std::invalid_argument("Preferred action must belong to the alert");
  _preferred = std::move(action);
  for (size_t i = 0; i < _buttons.size(); ++i)
    updateButton(i);
}
void UIAlertController::addTextFieldWithConfigurationHandler(TextFieldConfigurationHandler configure) {
  if (_style != UIAlertControllerStyle::alert)
    throw std::invalid_argument("Action sheets cannot contain text fields");
  auto field = new_shared<UITextField>();
  field->setFont(UIFont::systemFontOfSize(17));
  if (configure)
    configure(field);
  _textFields.push_back(field);
  if (_header)
    attachField(_textFields.size() - 1);
}
void UIAlertController::attachField(size_t i) {
  auto field = _textFields[i];
  if (!_keyboardObserver) field->_inputAvoidanceView = _panel;
  field->addAction(UIAction("", [weak = weak_from_base<UIAlertController>()] {
    if (auto self = weak.lock()) self->view()->setNeedsLayout();
  }), UIControlEvent::editingDidBegin);
  field->addAction(UIAction("", [weak = weak_from_base<UIAlertController>(), i] {
    if (auto self = weak.lock()) {
      if (i + 1 < self->_textFields.size())
        self->_textFields[i + 1]->becomeFirstResponder();
      else
        self->submit();
    }
  }), UIControlEvent::editingDidEndOnExit);
  if (!_fieldGroup) {
    _fieldGroup = new_shared<UIView>();
    _fieldGroup->setBackgroundColor(actionFill());
    _fieldGroup->layer()->setCornerRadius(minimumActionHeight / 2);
    _header->addSubview(_fieldGroup);
  } else {
    auto divider = new_shared<UIView>();
    divider->setBackgroundColor(UIColor::separator);
    _fieldGroup->addSubview(divider);
    _separators.push_back(divider);
  }
  _fieldGroup->addSubview(field);
  view()->setNeedsLayout();
}
void UIAlertController::viewDidLoad() {
  UIViewController::viewDidLoad();
  view()->setBackgroundColor(UIColor::clear);
  auto dimmer = new_shared<UIControl>();
  dimmer->setBackgroundColor(UIColor::black.withAlphaComponent(.2f));
  if (_style == UIAlertControllerStyle::actionSheet)
    dimmer->addAction(UIAction("", [weak = weak_from_base<UIAlertController>()] {
      if (auto self = weak.lock()) self->cancel();
    }), UIControlEvent::touchUpInside);
  _dimmer = dimmer;
  view()->addSubview(_dimmer);
  _panel = new_shared<Panel>(weak_from_base<UIAlertController>());
  view()->addSubview(_panel);
  _header = makeScroll();
  _rows = makeScroll();
  _feedback = UISelectionFeedbackGenerator::feedbackGeneratorForView(_rows);
  _panel->contentView()->addSubview(_header);
  _panel->contentView()->addSubview(_rows);
  _titleLabel = new_shared<UILabel>();
  _messageLabel = new_shared<UILabel>();
  for (auto label : {_titleLabel, _messageLabel}) {
    label->setNumberOfLines(0);
    label->setLineBreakMode(NSLineBreakMode::byWordWrapping);
    _header->addSubview(label);
  }
  updateLabels();
  for (size_t i = 0; i < _textFields.size(); ++i)
    attachField(i);
  for (size_t i = 0; i < _actions.size(); ++i)
    appendButton(i);
}
void UIAlertController::updateLabels() {
  if (!_titleLabel) return;
  const bool pair = !title().empty() && !_message.empty();
  _titleLabel->setText(title());
  _titleLabel->setFont(UIFont::systemFontOfSize(17, pair ? UIFontWeightSemibold : UIFontWeightRegular));
  _messageLabel->setText(_message);
  _messageLabel->setFont(UIFont::systemFontOfSize(pair ? 15 : 17));
  _messageLabel->setTextColor(pair ? UIColor::secondaryLabel : UIColor::label);
  for (auto label : {_titleLabel, _messageLabel})
    label->setTextAlignment(pair ? NSTextAlignment::left : NSTextAlignment::center);
  view()->setNeedsLayout();
}
// The initiating control owns the contact until release. Siblings only
// borrow the highlight, so a pan cancellation cannot activate an action.
class UIAlertController::ActionButton final : public UIButton {
  std::weak_ptr<UIAlertController> owner;
public:
  ActionButton(std::weak_ptr<UIAlertController> owner, UIAction action)
      : UIButton(UIButtonConfiguration::filledButtonConfiguration(), std::move(action)), owner(owner) {}

  bool trackingContainsPoint(NXPoint p, UIEvent*) override {
    // UIButton's normal drag tolerance overlaps adjacent alert actions.
    return bounds().contains(p);
  }
  bool beginTracking(const std::shared_ptr<UITouch>& touch, const std::shared_ptr<UIEvent>& event) override {
    auto alert = owner.lock();
    if (!alert || alert->_selecting || alert->_panel->trackingBackground()) return false;
    for (const auto& button : alert->_buttons)
      if (button.get() != this && button->isTracking()) return false;
    if (!UIButton::beginTracking(touch, event)) return false;
    alert->_panel->current = weak_from_base<UIButton>();
    alert->_feedback->prepare();
    return true;
  }
  bool continueTracking(const std::shared_ptr<UITouch>& touch, const std::shared_ptr<UIEvent>& event) override {
    if (auto alert = owner.lock()) alert->_panel->updateTarget(touch);
    return UIButton::continueTracking(touch, event);
  }
  void endTracking(const std::shared_ptr<UITouch>& touch, const std::shared_ptr<UIEvent>& event) override {
    auto alert = owner.lock();
    auto target = alert ? alert->_panel->updateTarget(touch) : nullptr;
    if (alert) alert->_panel->clearTarget();
    UIButton::endTracking(touch, event);
    // UIControl dispatches the ordinary inside release itself.
    if (target && target.get() != this) target->performPrimaryAction();
  }
  void cancelTracking(const std::shared_ptr<UIEvent>& event) override {
    if (auto alert = owner.lock()) alert->_panel->clearTarget();
    UIButton::cancelTracking(event);
  }
};

void UIAlertController::appendButton(size_t i) {
  auto button = new_shared<ActionButton>(weak_from_base<UIAlertController>(),
      UIAction("", [weak = weak_from_base<UIAlertController>(), i] {
        if (auto self = weak.lock()) self->select(i);
      }));
  _buttons.push_back(button);
  _rows->addSubview(button);
  updateButton(i);
}
void UIAlertController::updateButton(size_t i) {
  auto action = _actions[i];
  const bool preferred = action == _preferred;
  const bool tinted = preferred && action->style() == UIAlertActionStyle::defaultStyle;
  auto c = UIButtonConfiguration::filledButtonConfiguration();
  c.setTitle(action->title());
  c.setCornerStyle(UIButtonConfigurationCornerStyle::capsule);
  c.setTitleLineBreakMode(NSLineBreakMode::byWordWrapping);
  c.setTitleAlignment(UIButtonConfigurationTitleAlignment::center);
  c.setContentInsets({8, 16, 8, 16});
  c.setBaseBackgroundColor(tinted ? UIColor::tint : actionFill());
  const auto foreground = tinted ? UIColor::white :
      action->style() == UIAlertActionStyle::destructive ? UIColor::systemRed : UIColor::label;
  c.setBaseForegroundColor(foreground);
  if (!action->isEnabled())
    c.background().setBackgroundColor(actionFill());
  c.setTitleTextAttributesTransformer([preferred, foreground, enabled = action->isEnabled()](auto attributes) {
    // Keep the semantic glass color when UIButton resolves its highlighted state.
    attributes.foregroundColor = enabled ? foreground : UIColor::secondaryLabel;
    attributes.fontSize = 17;
    attributes.fontWeight = preferred ? UIFontWeightSemibold : UIFontWeightMedium;
    return attributes;
  });
  _buttons[i]->setConfiguration(c);
  _buttons[i]->setEnabled(action->isEnabled());
  view()->setNeedsLayout();
}
void UIAlertController::viewDidLayoutSubviews() {
  UIViewController::viewDidLayoutSubviews();
  const auto b = view()->bounds();
  const auto safe = view()->safeAreaInsets();
  _dimmer->setFrame(b);
  const auto availableWidth = std::max(0.f, b.width() - safe.left - safe.right);
  const auto availableHeight = std::max(0.f, b.height() - safe.top - std::max(safe.bottom, _keyboardOverlap));
  const auto width = std::min(320.f, std::max(0.f, availableWidth - 2 * actionInset));
  const auto textWidth = std::max(0.f, width - 2 * labelInset);
  const auto rowWidth = std::max(0.f, width - 2 * actionInset);
  const bool pair = !title().empty() && !_message.empty();
  NXFloat headerHeight = 0;
  auto layoutLabel = [&](const std::shared_ptr<UILabel> &label, bool visible) {
    label->setHidden(!visible);
    if (!visible) return;
    const auto height = std::max(label->fontSize() * 1.2f,
                                 label->sizeThatFits({textWidth, 100000}).height);
    headerHeight += headerHeight ? 7.333333f : 22.f;
    label->setFrame({labelInset, headerHeight, textWidth, height});
    headerHeight += height;
  };
  layoutLabel(_titleLabel, !title().empty());
  layoutLabel(_messageLabel, !_message.empty());
  if (headerHeight)
    headerHeight = std::round(headerHeight + (pair ? 4.333333f : 4.f));
  if (_fieldGroup) {
    const auto groupHeight = minimumActionHeight * _textFields.size();
    const auto traits = view()->traitCollection();
    const auto scale = traits ? traits->displayScale() : view()->layer()->contentsScale();
    headerHeight += headerHeight ? 12 : actionInset;
    _fieldGroup->setFrame({labelInset / 2, headerHeight,
                           std::max(0.f, width - labelInset), groupHeight});
    for (size_t i = 0; i < _textFields.size(); ++i) {
      auto y = minimumActionHeight * i;
      _textFields[i]->setFrame({labelInset / 2, y + 7, textWidth, minimumActionHeight - 13});
      if (i)
        _separators[i - 1]->setFrame({labelInset / 2, y, textWidth, 1 / std::max(1.f, scale)});
    }
    headerHeight += groupHeight + 4;
  }

  const auto half = std::max(0.f, (rowWidth - actionGap) / 2);
  const bool horizontal = _buttons.size() == 2 &&
      std::all_of(_buttons.begin(), _buttons.end(), [half](const auto &button) {
        return button->sizeThatFits({100000, 100000}).width <= half;
      });

  // Preserve public insertion order. Cancel leads a pair and trails a stack.
  std::vector<size_t> order;
  for (size_t i = 0; i < _actions.size(); ++i)
    if (_actions[i]->style() != UIAlertActionStyle::cancel)
      order.push_back(i);
  for (size_t i = 0; i < _actions.size(); ++i)
    if (_actions[i]->style() == UIAlertActionStyle::cancel)
      order.insert(horizontal ? order.begin() : order.end(), i);
  NXFloat rowHeight = actionInset;
  for (size_t position = 0; position < order.size(); ++position) {
    auto button = _buttons[order[position]];
    const auto w = horizontal ? half : rowWidth;
    const auto h = std::max(minimumActionHeight, button->sizeThatFits({w, 100000}).height);
    const auto x = actionInset + (horizontal ? position * (half + actionGap) : 0);
    button->setFrame({x, horizontal ? actionInset : rowHeight, w, h});
    if (horizontal)
      rowHeight = std::max(rowHeight, actionInset + h);
    else
      rowHeight += h + actionGap;
  }
  if (!_buttons.empty())
    rowHeight += actionInset - (horizontal ? 0 : actionGap);
  const auto height = std::min(headerHeight + rowHeight,
                               std::max(0.f, availableHeight - 2 * actionInset));
  const auto headerViewport = std::clamp(std::max(height - rowHeight,
      std::min(height / 2, height - minimumActionHeight - actionInset)), 0.f, headerHeight);
  _panel->setBounds({0, 0, width, height});
  _panel->setCenter({b.minX() + safe.left + availableWidth / 2,
                     b.minY() + safe.top + availableHeight / 2});
  _panel->layer()->setCornerRadius(std::min({panelRadius, width / 2, height / 2}));
  _header->setFrame({0, 0, width, headerViewport});
  _header->setContentSize({width, headerHeight});
  if (_fieldGroup && headerHeight > headerViewport) {
    // Keep the active row reachable even with a long message or a short viewport.
    for (const auto &field : _textFields) {
      if (!field->isEditing()) continue;
      const auto top = _fieldGroup->frame().minY() + field->frame().minY();
      const auto bottom = top + field->frame().height();
      const auto offset = _header->contentOffset().y;
      if (top < offset || bottom > offset + headerViewport)
        _header->setContentOffset({0, std::max(0.f, std::min(top, bottom - headerViewport))}, false);
    }
  }
  _rows->setFrame({0, headerViewport, width, height - headerViewport});
  _rows->setContentSize({width, rowHeight});
  _rows->setScrollEnabled(rowHeight > _rows->bounds().height());
}
void UIAlertController::viewWillAppear(bool animated) {
  UIViewController::viewWillAppear(animated);
  _selecting = false;
  _panel->setEffect(alertGlass());
  _panel->setTransform(NXAffineTransform::identity);
  _dimmer->setAlpha(1);
}
void UIAlertController::viewDidAppear(bool animated) {
  UIViewController::viewDidAppear(animated);
  updateSpringTargets();
  if (_textFields.empty()) return;
  _keyboardObserver = Internal::observeKeyboard(
      [weak = weak_from_base<UIAlertController>()](NXFloat overlap, double duration) {
        auto self = weak.lock();
        if (!self || self->_keyboardOverlap == overlap) return;
        self->_keyboardOverlap = overlap;
        UIView::animate(duration, 0, UIViewAnimationOptions::beginFromCurrentState, [self] {
          self->view()->setNeedsLayout();
          self->view()->layoutIfNeeded();
        });
      });
  // SDL's fallback pans the whole window. Use it only when the platform
  // cannot report the actual keyboard frame to the alert.
  for (auto &field : _textFields)
    field->_inputAvoidanceView = _keyboardObserver ? nullptr : _panel;
  _textFields.front()->becomeFirstResponder();
}
void UIAlertController::viewWillDisappear(bool animated) {
  _panel->cancelContact();
  for (const auto& button : _buttons) if (button->isTracking()) button->cancelTracking();
  _springTargets.clear();
  _keyboardObserver.reset();
  _keyboardOverlap = 0;
  view()->setNeedsLayout();
  for (auto &field : _textFields)
    field->resignFirstResponder();
  UIViewController::viewWillDisappear(animated);
}
void UIAlertController::cancel() {
  for (size_t i = 0; i < _actions.size(); ++i)
    if (_actions[i]->style() == UIAlertActionStyle::cancel)
      return select(i);
  if (_style == UIAlertControllerStyle::actionSheet && !_selecting)
    dismiss(true);
}
void UIAlertController::submit() {
  for (size_t i = 0; i < _actions.size(); ++i)
    if (_actions[i] == _preferred || (!_preferred && _actions.size() == 1 &&
                                     _actions[i]->style() == UIAlertActionStyle::defaultStyle))
      return select(i);
}
void UIAlertController::select(size_t index) {
  if (_selecting || isBeingPresented() || isBeingDismissed() ||
      index >= _actions.size() || !_actions[index]->isEnabled() ||
      !isActionDispatchAllowed() || !presentingViewController())
    return;
  _selecting = true;
  auto action = _actions[index];
  dismiss(true, [action] {
    if (action->_handler)
      action->_handler(action);
  });
}
} // namespace NXKit
