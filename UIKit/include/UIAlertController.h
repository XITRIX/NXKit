#pragma once
#include <UIButton.h>
#include <UILabel.h>
#include <UITextField.h>
#include <UIViewController.h>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace NXKit {
class UIScrollView;
class UIVisualEffectView;
class UISelectionFeedbackGenerator;
class UIAlertController;
enum class UIAlertControllerStyle { actionSheet, alert };
enum class UIAlertControllerSeverity { defaultStyle, critical };
enum class UIAlertActionStyle { defaultStyle, cancel, destructive };

class UIAlertAction {
public:
  using Handler = std::function<void(std::shared_ptr<UIAlertAction>)>;
  static std::shared_ptr<UIAlertAction> actionWithTitle(
      std::string title, UIAlertActionStyle style, Handler handler = {}) {
    return std::make_shared<UIAlertAction>(std::move(title), style, std::move(handler));
  }
  UIAlertAction(std::string title, UIAlertActionStyle style, Handler handler = {})
      : _title(std::move(title)), _style(style), _handler(std::move(handler)) {}
  std::shared_ptr<UIAlertAction> copy() const;
  const auto &title() const { return _title; }
  UIAlertActionStyle style() const { return _style; }
  bool isEnabled() const { return _enabled; }
  void setEnabled(bool);

private:
  friend class UIAlertController;
  std::string _title;
  UIAlertActionStyle _style;
  Handler _handler;
  std::weak_ptr<UIAlertController> _owner;
  bool _enabled = true;
};

// Empty strings represent absent text. An empty field vector represents nil.
class UIAlertController : public UIViewController {
public:
  using TextFieldConfigurationHandler =
      std::function<void(const std::shared_ptr<UITextField> &)>;
  static std::shared_ptr<UIAlertController> alertControllerWithTitle(
      std::string title, std::string message,
      UIAlertControllerStyle style = UIAlertControllerStyle::alert);
  UIAlertController(std::string title, std::string message, UIAlertControllerStyle);
  void addAction(std::shared_ptr<UIAlertAction>);
  const auto &actions() const { return _actions; }
  void setPreferredAction(std::shared_ptr<UIAlertAction>);
  std::shared_ptr<UIAlertAction> preferredAction() const { return _preferred; }
  void addTextFieldWithConfigurationHandler(TextFieldConfigurationHandler = {});
  void addTextField(TextFieldConfigurationHandler configure = {}) {
    addTextFieldWithConfigurationHandler(std::move(configure));
  }
  const auto &textFields() const { return _textFields; }
  void setTitle(std::string) override;
  const std::string &message() const { return _message; }
  void setMessage(std::string);
  UIAlertControllerStyle preferredStyle() const { return _style; }
  UIAlertControllerSeverity severity() const { return _severity; }
  void setSeverity(UIAlertControllerSeverity value) { _severity = value; }
  bool isSpringLoaded() const { return _springLoaded; }
  void setSpringLoaded(bool);
  void viewDidLoad() override;
  void viewWillAppear(bool) override;
  void viewDidAppear(bool) override;
  void viewWillDisappear(bool) override;
  void viewDidLayoutSubviews() override;

private:
  friend class UIAlertAction;
  class Transition;
  class ActionButton;
  class Panel;
  std::shared_ptr<UISelectionFeedbackGenerator> _feedback;
  std::shared_ptr<Transition> _transition;
  std::string _message;
  UIAlertControllerStyle _style;
  UIAlertControllerSeverity _severity = UIAlertControllerSeverity::defaultStyle;
  bool _springLoaded = false, _selecting = false;
  std::vector<std::shared_ptr<UIAlertAction>> _actions;
  std::shared_ptr<UIAlertAction> _preferred;
  std::shared_ptr<UIView> _dimmer;
  std::shared_ptr<Panel> _panel;
  std::shared_ptr<UIScrollView> _header, _rows;
  std::shared_ptr<UIView> _fieldGroup;
  std::vector<std::shared_ptr<UIView>> _separators;
  std::shared_ptr<void> _keyboardObserver;
  NXFloat _keyboardOverlap = 0;
  std::shared_ptr<UILabel> _titleLabel, _messageLabel;
  std::vector<std::shared_ptr<UIButton>> _buttons;
  std::vector<std::shared_ptr<UITextField>> _textFields;
  std::vector<std::shared_ptr<void>> _springTargets;
  void updateSpringTargets();
  void updateLabels();
  void appendButton(size_t);
  void updateButton(size_t);
  void attachField(size_t);
  void cancel();
  void submit();
  void select(size_t);
};
} // namespace NXKit
