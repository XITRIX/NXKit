#pragma once
#include <SDL3/SDL_video.h>
#include <UIControl.h>
#include <UITextInput.h>
#include <UILabel.h>

namespace NXKit {
class UITextField;
class UITextFieldDelegate {
public:
  virtual void textFieldDidChangeSelection(const std::shared_ptr<UITextField>&) {}
  virtual ~UITextFieldDelegate() = default;
  virtual void textFieldDidBeginEditing(const std::shared_ptr<UITextField> &) {}
  virtual void textFieldDidEndEditing(const std::shared_ptr<UITextField> &) {}
  virtual bool textFieldShouldReturn(const std::shared_ptr<UITextField> &) {
    return true;
  }
};
class UITextField : public UIControl, public UITextInput {
public:
  static std::shared_ptr<UIView> init() { return new_shared<UITextField>(); }
  explicit UITextField(NXRect frame = {});
  ~UITextField() override;
  bool point(NXPoint p, UIEvent* event) override {
    return UIControl::point(p,event) || hitsSelectionHandle(p);
  }
  std::weak_ptr<UITextFieldDelegate> delegate;
  std::string text() const { return committedText(); }
  void setText(std::string text);
  std::string placeholder() const { return _placeholder; }
  void setPlaceholder(std::string value) {
    _placeholder = std::move(value);
    updateText();
  }
  void setAttributedPlaceholder(std::optional<NSAttributedString> value) {
    _attributedPlaceholder = std::move(value);
    if (_attributedPlaceholder)
      _placeholder = _attributedPlaceholder->string();
    updateText();
  }
  void setFont(std::shared_ptr<UIFont> font) {
    _label->setFont(font);
    setNeedsLayout();
  }
  void setTextColor(UIColor color) {
    _textColor = color;
    updateText();
  }
  bool isEditing() const { return _editing; }
  bool canBecomeFirstResponder() const override {
    return isEnabled() && !isHidden();
  }
  bool becomeFirstResponder() override;
  bool resignFirstResponder() override;
  void insertReturn() override;
  void layoutSubviews() override;
  NXSize sizeThatFits(NXSize size) override;
  bool applyXMLAttribute(const std::string &, const std::string &) override;

private:
  friend class UIAlertController;
  std::weak_ptr<UIView> _inputAvoidanceView;
  std::shared_ptr<UILabel> _label;
  std::shared_ptr<UIView> _caret;
  std::string _placeholder;
  std::optional<NSAttributedString> _attributedPlaceholder;
  UIColor _textColor = UIColor::label;
  bool _editing = false;
  NXFloat _scrollX = 0;
  bool acceptsEdits() const override { return isEnabled(); }
  void inputChanged(bool committed, bool selection) override;
  Internal::TextGeometry textGeometry() override;
  void updateTextInputArea();
  void updateText();

protected:
  bool hasPrimaryActionForPress() const override { return true; }
  void performPrimaryActionFromPress() override { becomeFirstResponder(); }

protected:
  void interactionDidBecomeUnavailable() override {
    UIControl::interactionDidBecomeUnavailable();
    resignFirstResponder();
  }
};
} // namespace NXKit
