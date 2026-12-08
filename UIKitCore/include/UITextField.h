#pragma once
#include <SDL3/SDL_video.h>
#include <UIControl.h>
#include <UIKeyInput.h>
#include <UILabel.h>

namespace NXKit {
enum class UIKeyboardType {
  default_, asciiCapable, numbersAndPunctuation, url, numberPad, phonePad,
  namePhonePad, emailAddress, decimalPad, twitter, webSearch, asciiCapableNumberPad,
  alphabet = asciiCapable
};
enum class UITextAutocapitalizationType { none, words, sentences, allCharacters };
enum class UITextAutocorrectionType { default_, no, yes };
enum class UITextContentType { username, password };
class UITextField;
class UITextFieldDelegate {
public:
  virtual ~UITextFieldDelegate() = default;
  virtual void textFieldDidBeginEditing(const std::shared_ptr<UITextField> &) {}
  virtual void textFieldDidEndEditing(const std::shared_ptr<UITextField> &) {}
  virtual bool textFieldShouldReturn(const std::shared_ptr<UITextField> &) {
    return true;
  }
};
/** Initial SDL-backed single-line text field. Appending/deleting UTF-8,
    composition display, editing control events, focus and return work.
    Selection, clipboard, credential autofill and full UITextInput remain incomplete.
 */
class UITextField : public UIControl, public UIKeyInput {
public:
  static std::shared_ptr<UIView> init() { return new_shared<UITextField>(); }
  explicit UITextField(NXRect frame = {});
  ~UITextField() override;
  std::weak_ptr<UITextFieldDelegate> delegate;
  std::string text() const { return _text; }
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
  UIKeyboardType keyboardType() const { return _keyboardType; }
  void setKeyboardType(UIKeyboardType type) { _keyboardType = type; }
  std::optional<UITextContentType> textContentType() const { return _textContentType; }
  void setTextContentType(std::optional<UITextContentType> type) { _textContentType = type; }
  bool isSecureTextEntry() const { return _secureTextEntry; }
  void setSecureTextEntry(bool secure);
  UITextAutocapitalizationType autocapitalizationType() const {
    return _autocapitalizationType.value_or(UITextAutocapitalizationType::sentences);
  }
  void setAutocapitalizationType(UITextAutocapitalizationType type) { _autocapitalizationType = type; }
  UITextAutocorrectionType autocorrectionType() const { return _autocorrectionType; }
  void setAutocorrectionType(UITextAutocorrectionType type) { _autocorrectionType = type; }
  bool isEditing() const { return _editing; }
  bool canBecomeFirstResponder() const override {
    return isEnabled() && !isHidden();
  }
  bool becomeFirstResponder() override;
  bool resignFirstResponder() override;
  void insertText(const std::string &) override;
  void deleteBackward() override;
  bool hasText() const override { return !_text.empty(); }
  void setMarkedText(std::string text) override;
  void insertReturn() override;
  void layoutSubviews() override;
  NXSize sizeThatFits(NXSize size) override;
  bool applyXMLAttribute(const std::string &, const std::string &) override;

private:
  friend class UIAlertController;
  std::shared_ptr<UILabel> _label;
  std::shared_ptr<UIView> _caret;
  std::string _text, _placeholder, _marked;
  std::optional<NSAttributedString> _attributedPlaceholder;
  UIColor _textColor = UIColor::label;
  UIKeyboardType _keyboardType = UIKeyboardType::default_;
  std::optional<UITextContentType> _textContentType;
  std::weak_ptr<UIView> _inputAvoidanceView;
  bool _secureTextEntry = false;
  std::optional<UITextAutocapitalizationType> _autocapitalizationType;
  UITextAutocorrectionType _autocorrectionType = UITextAutocorrectionType::default_;
  SDL_Window *_window = nullptr;
  bool _editing = false;
  unsigned _caretBlinkGeneration = 0;
  bool startTextInput();
  void updateTextInputArea();
  void updateText();
  void scheduleCaretBlink(unsigned generation);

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
