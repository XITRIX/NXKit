#include <UIAlertController.h>
#include <UICornerConfiguration.h>
#include <algorithm>
#include <stdexcept>
using namespace NXKit;
std::shared_ptr<UIAlertController> UIAlertController::alertControllerWithTitle(
    std::string title, std::string message, UIAlertControllerStyle style) {
  return new_shared<UIAlertController>(std::move(title), std::move(message),
                                       style);
}
UIAlertController::UIAlertController(std::string title, std::string message,
                                     UIAlertControllerStyle style)
    : _message(std::move(message)) {
  if (style != UIAlertControllerStyle::alert)
    throw std::invalid_argument("Only alert-style presentation is implemented");
  setTitle(title);
  setModalPresentationStyle(UIModalPresentationStyle::overFullScreen);
}
void UIAlertController::addAction(std::shared_ptr<UIAlertAction> action) {
  if (!action ||
      std::find(_actions.begin(), _actions.end(), action) != _actions.end())
    throw std::invalid_argument("Alert actions must be non-null and distinct");
  if (action->style() == UIAlertActionStyle::cancel &&
      std::any_of(_actions.begin(), _actions.end(), [](auto a) {
        return a->style() == UIAlertActionStyle::cancel;
      }))
    throw std::invalid_argument("An alert has at most one cancel action");
  action->_changed = [weak = weak_from_base<UIAlertController>()] {
    if (auto self = weak.lock(); self && self->viewIsLoaded())
      self->rebuild();
  };
  _actions.push_back(std::move(action));
  if (viewIsLoaded())
    rebuild();
}
void UIAlertController::setPreferredAction(
    std::shared_ptr<UIAlertAction> action) {
  if (action &&
      std::find(_actions.begin(), _actions.end(), action) == _actions.end())
    throw std::invalid_argument("Preferred action must belong to the alert");
  _preferred = std::move(action);
  if (viewIsLoaded())
    rebuild();
}
void UIAlertController::addTextField(
    std::function<void(const std::shared_ptr<UITextField> &)> configure) {
  auto field = new_shared<UITextField>();
  field->setFont(UIFont::systemFontOfSize(13));
  field->setBackgroundColor(UIColor::tertiarySystemFill);
  if (configure)
    configure(field);
  _textFields.push_back(field);
  if (_panel) {
    field->_inputAvoidanceView = _panel;
    _panel->addSubview(field);
    view()->setNeedsLayout();
  }
}
void UIAlertController::viewDidLoad() {
  UIViewController::viewDidLoad();
  view()->setBackgroundColor(UIColor::black.withAlphaComponent(.4));
  _panel = new_shared<UIView>();
  _panel->setBackgroundColor(UIColor::secondarySystemBackground);
  _panel->setCornerConfiguration(
      UICornerConfiguration::corners(UICornerRadius::fixed(14)));
  _panel->setClipsToBounds(true);
  view()->addSubview(_panel);
  _titleLabel = new_shared<UILabel>();
  _titleLabel->setFont(UIFont::systemFontOfSize(17, UIFontWeightSemibold));
  _titleLabel->setTextAlignment(NSTextAlignment::center);
  _titleLabel->setNumberOfLines(0);
  _titleLabel->setText(title());
  _messageLabel = new_shared<UILabel>();
  _messageLabel->setFont(UIFont::systemFontOfSize(13));
  _messageLabel->setTextAlignment(NSTextAlignment::center);
  _messageLabel->setNumberOfLines(0);
  _messageLabel->setText(_message);
  _panel->addSubview(_titleLabel);
  _panel->addSubview(_messageLabel);
  for (const auto &field : _textFields) {
    field->_inputAvoidanceView = _panel;
    _panel->addSubview(field);
  }
  rebuild();
}
void UIAlertController::viewDidAppear(bool animated) {
  UIViewController::viewDidAppear(animated);
  if (!_textFields.empty())
    _textFields.front()->becomeFirstResponder();
}
void UIAlertController::viewWillDisappear(bool animated) {
  for (const auto &field : _textFields)
    field->resignFirstResponder();
  UIViewController::viewWillDisappear(animated);
}
void UIAlertController::rebuild() {
  for (auto button : _buttons)
    button->removeFromSuperview();
  _buttons.clear();
  for (size_t i = 0; i < _actions.size(); ++i) {
    auto action = _actions[i];
    auto c = UIButtonConfiguration::plainButtonConfiguration();
    c.setTitle(action->title());
    c.setBaseForegroundColor(action->style() == UIAlertActionStyle::destructive
                                 ? UIColor::systemRed
                                 : UIColor::tint);
    const bool preferred =
        action == _preferred || action->style() == UIAlertActionStyle::cancel;
    c.setTitleTextAttributesTransformer([preferred](auto a) {
      a.fontSize = 17;
      a.fontWeight = preferred ? 600 : 400;
      return a;
    });
    auto button = UIButton::buttonWithConfiguration(
        c, UIAction("", [weak = weak_from_base<UIAlertController>(), i] {
          if (auto self = weak.lock())
            self->select(i);
        }));
    button->setEnabled(action->isEnabled());
    _panel->addSubview(button);
    _buttons.push_back(button);
  }
  view()->setNeedsLayout();
}
void UIAlertController::viewDidLayoutSubviews() {
  UIViewController::viewDidLayoutSubviews();
  const auto b = view()->bounds();
  const auto safe = view()->safeAreaInsets();
  auto measure = new_shared<UILabel>();
  measure->setFont(UIFont::systemFontOfSize(17));
  measure->setText("abcdefghijklmnopqrstuvwxyz");
  const auto preferred = measure->sizeThatFits({10000, 1000}).width / 26 * 34;
  const auto width = std::min(
      std::max(0.f, b.width() - safe.left - safe.right) * .85f, preferred);
  const auto inside = std::max(0.f, width - 32);
  const auto titleSize = _titleLabel->sizeThatFits({inside, 10000}),
             messageSize = _messageLabel->sizeThatFits({inside, 10000});
  const auto labelHeight =
      32 + titleSize.height + (_message.empty() ? 0 : 8 + messageSize.height);
  constexpr NXFloat fieldHeight = 32, fieldSpacing = 1;
  const auto textHeight = labelHeight + _textFields.size() * (fieldHeight + fieldSpacing);
  const bool horizontal = _actions.size() == 2;
  NXFloat actionHeight = 44;
  for (auto button : _buttons)
    actionHeight = std::max(
        actionHeight,
        button->sizeThatFits({horizontal ? width / 2 : width, 10000}).height);
  const auto total =
      textHeight + actionHeight * (horizontal ? 1 : _actions.size());
  _panel->setFrame(
      {b.minX() + safe.left + (b.width() - safe.left - safe.right - width) / 2,
       b.minY() + safe.top + (b.height() - safe.top - safe.bottom - total) / 2,
       width, total});
  _titleLabel->setFrame({16, 16, inside, titleSize.height});
  _messageLabel->setFrame(
      {16, 24 + titleSize.height, inside, messageSize.height});
  for (size_t i = 0; i < _textFields.size(); ++i)
    _textFields[i]->setFrame({16, labelHeight - 8 + i * (fieldHeight + fieldSpacing),
                             inside, fieldHeight});
  for (size_t i = 0; i < _buttons.size(); ++i)
    _buttons[i]->setFrame(
        {horizontal ? NXFloat(i) * width / 2 : 0,
         textHeight + (horizontal ? 0 : NXFloat(i) * actionHeight),
         horizontal ? width / 2 : width, actionHeight});
}
void UIAlertController::select(size_t index) {
  if (index >= _actions.size() || !_actions[index]->isEnabled() ||
      !isActionDispatchAllowed())
    return;
  auto action = _actions[index];
  for (auto button : _buttons)
    button->setEnabled(false);
  dismiss(true, [action] {
    if (action->_handler)
      action->_handler(action);
  });
}
