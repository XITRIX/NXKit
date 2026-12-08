#pragma once
#include <UIButton.h>
#include <UILabel.h>
#include <UITextField.h>
#include <UIViewController.h>
namespace NXKit {
enum class UIAlertControllerStyle { actionSheet, alert };
enum class UIAlertActionStyle { defaultStyle, cancel, destructive };
class UIAlertAction {
public:
  using Handler = std::function<void(std::shared_ptr<UIAlertAction>)>;
  UIAlertAction(std::string title, UIAlertActionStyle style,
                Handler handler = {})
      : _title(std::move(title)), _style(style), _handler(std::move(handler)) {}
  const auto &title() const { return _title; }
  UIAlertActionStyle style() const { return _style; }
  bool isEnabled() const { return _enabled; }
  void setEnabled(bool value) {
    if (_enabled == value)
      return;
    _enabled = value;
    if (_changed)
      _changed();
  }

private:
  friend class UIAlertController;
  std::string _title;
  UIAlertActionStyle _style;
  Handler _handler;
  std::function<void()> _changed;
  bool _enabled = true;
};
/** Alert-style controller with inline text fields. Action sheets, popovers
    and native presentation/accessibility integration remain unsupported. */
class UIAlertController : public UIViewController {
public:
  static std::shared_ptr<UIAlertController> alertControllerWithTitle(
      std::string title, std::string message,
      UIAlertControllerStyle style = UIAlertControllerStyle::alert);
  UIAlertController(std::string title, std::string message,
                    UIAlertControllerStyle);
  void addAction(std::shared_ptr<UIAlertAction>);
  const auto &actions() const { return _actions; }
  void addTextField(std::function<void(const std::shared_ptr<UITextField> &)> configure = {});
  const auto &textFields() const { return _textFields; }
  void setPreferredAction(std::shared_ptr<UIAlertAction>);
  std::shared_ptr<UIAlertAction> preferredAction() const { return _preferred; }
  void viewDidLoad() override;
  void viewDidAppear(bool animated) override;
  void viewWillDisappear(bool animated) override;
  void viewDidLayoutSubviews() override;

private:
  std::string _message;
  std::vector<std::shared_ptr<UIAlertAction>> _actions;
  std::shared_ptr<UIAlertAction> _preferred;
  std::shared_ptr<UIView> _panel;
  std::shared_ptr<UILabel> _titleLabel, _messageLabel;
  std::vector<std::shared_ptr<UIButton>> _buttons;
  std::vector<std::shared_ptr<UITextField>> _textFields;
  void rebuild();
  void select(size_t);
};
} // namespace NXKit
