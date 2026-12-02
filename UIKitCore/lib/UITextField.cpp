#include <SDL3/SDL_keyboard.h>
#include <DispatchQueue.h>
#include <UITextField.h>
#include <algorithm>
#include <tools/IBTools.h>
namespace NXKit {
namespace {
SDL_TextInputType inputType(UIKeyboardType type) {
  switch (type) {
  case UIKeyboardType::emailAddress:
    return SDL_TEXTINPUT_TYPE_TEXT_EMAIL;
  case UIKeyboardType::numberPad:
  case UIKeyboardType::decimalPad:
  case UIKeyboardType::phonePad:
  case UIKeyboardType::asciiCapableNumberPad:
    return SDL_TEXTINPUT_TYPE_NUMBER;
  default:
    return SDL_TEXTINPUT_TYPE_TEXT;
  }
}

SDL_Capitalization inputCapitalization(UITextAutocapitalizationType type) {
  switch (type) {
  case UITextAutocapitalizationType::words:
    return SDL_CAPITALIZE_WORDS;
  case UITextAutocapitalizationType::sentences:
    return SDL_CAPITALIZE_SENTENCES;
  case UITextAutocapitalizationType::allCharacters:
    return SDL_CAPITALIZE_LETTERS;
  default:
    return SDL_CAPITALIZE_NONE;
  }
}
} // namespace
UITextField::UITextField(NXRect frame)
    : UIControl(frame), _label(new_shared<UILabel>()),
      _caret(new_shared<UIView>()) {
  _label->setUserInteractionEnabled(false);
  _label->setContentMode(UIViewContentMode::left);
  _label->setClipsToBounds(true);
  _caret->setUserInteractionEnabled(false);
  _caret->setBackgroundColor(UIColor::tint);
  _caret->layer()->setCornerRadius(1);
  _caret->setHidden(true);
  addSubview(_label);
  addSubview(_caret);
  addAction(UIAction("",
                     [weak = weak_from_base<UITextField>()] {
                       if (auto field = weak.lock())
                         field->becomeFirstResponder();
                     }),
            UIControlEvent::primaryActionTriggered);
}
UITextField::~UITextField() {
  if (_editing && _window)
    SDL_StopTextInput(_window);
}
void UITextField::setText(std::string text) {
  _text = std::move(text);
  _marked.clear();
  updateText();
}
void UITextField::updateText() {
  const auto value = _text + _marked;
  if (value.empty() && _attributedPlaceholder)
    _label->setAttributedText(_attributedPlaceholder);
  else {
    _label->setAttributedText({});
    _label->setText(value.empty() ? _placeholder : value);
    _label->setTextColor(value.empty() ? UIColor::placeholderText : _textColor);
  }
  _caret->setHidden(!_editing);
  ++_caretBlinkGeneration;
  if (_editing)
    scheduleCaretBlink(_caretBlinkGeneration);
  setNeedsLayout();
}
void UITextField::scheduleCaretBlink(unsigned generation) {
  DispatchQueue::main()->asyncAfter(.5, [weak = weak_from_base<UITextField>(), generation] {
    const auto field = weak.lock();
    if (!field || field->_caretBlinkGeneration != generation)
      return;
    field->_caret->setHidden(!field->_caret->isHidden());
    field->scheduleCaretBlink(generation);
  });
}
bool UITextField::startTextInput() {
  if (!_window)
    return false;
  const auto properties = SDL_CreateProperties();
  if (!properties)
    return false;
  bool configured = SDL_SetNumberProperty(properties, SDL_PROP_TEXTINPUT_TYPE_NUMBER, inputType(_keyboardType));
  if (_autocapitalizationType)
    configured = configured && SDL_SetNumberProperty(
        properties, SDL_PROP_TEXTINPUT_CAPITALIZATION_NUMBER, inputCapitalization(*_autocapitalizationType));
  if (_autocorrectionType != UITextAutocorrectionType::default_)
    configured = configured && SDL_SetBooleanProperty(
        properties, SDL_PROP_TEXTINPUT_AUTOCORRECT_BOOLEAN, _autocorrectionType == UITextAutocorrectionType::yes);
  const bool started = configured && SDL_StartTextInputWithProperties(_window, properties);
  SDL_DestroyProperties(properties);
  return started;
}
bool UITextField::becomeFirstResponder() {
  if (isFirstResponder())
    return true;
  if (!UIResponder::becomeFirstResponder())
    return false;
  _window = SDL_GetKeyboardFocus();
  if (!startTextInput()) {
    _window = nullptr;
    UIResponder::resignFirstResponder();
    return false;
  }
  _editing = true;
  updateText();
  sendActions(UIControlEvent::editingDidBegin);
  if (auto observer = delegate.lock())
    observer->textFieldDidBeginEditing(shared_from_base<UITextField>());
  return true;
}
bool UITextField::resignFirstResponder() {
  if (!isFirstResponder())
    return true;
  if (!UIResponder::resignFirstResponder())
    return false;
  if (_window)
    SDL_StopTextInput(_window);
  _window = nullptr;
  _editing = false;
  _marked.clear();
  updateText();
  sendActions(UIControlEvent::editingDidEnd);
  if (auto observer = delegate.lock())
    observer->textFieldDidEndEditing(shared_from_base<UITextField>());
  return true;
}
void UITextField::insertText(const std::string &value) {
  _text += value;
  _marked.clear();
  updateText();
  sendActions(UIControlEvent::editingChanged);
}
void UITextField::deleteBackward() {
  if (_text.empty())
    return;
  size_t at = _text.size() - 1;
  while (at > 0 && (static_cast<unsigned char>(_text[at]) & 0xc0) == 0x80)
    --at;
  _text.erase(at);
  _marked.clear();
  updateText();
  sendActions(UIControlEvent::editingChanged);
}
void UITextField::setMarkedText(std::string text) {
  _marked = std::move(text);
  updateText();
}
void UITextField::insertReturn() {
  if (auto observer = delegate.lock();
      observer &&
      !observer->textFieldShouldReturn(shared_from_base<UITextField>()))
    return;
  sendActions(UIControlEvent::editingDidEndOnExit);
  resignFirstResponder();
}
void UITextField::layoutSubviews() {
  UIControl::layoutSubviews();
  const auto hasInput = !_text.empty() || !_marked.empty();
  const auto inkWidth = _label->sizeThatFits({100000, 1000}).width;
  auto labelFrame = bounds();
  // The placeholder uses an ink-sized backing image. A wider or narrower
  // field can reuse it, and the label's contents gravity keeps it unscaled.
  if (!hasInput)
    labelFrame.size.width = std::min(labelFrame.width(), inkWidth);
  _label->setFrame(labelFrame);
  constexpr NXFloat caretWidth = 2;
  const auto caretX = std::min(bounds().width() - caretWidth, hasInput ? inkWidth : 0.f);
  _caret->setFrame({std::max(0.f, caretX),
                    std::max(0.f, (bounds().height() - 22) / 2), caretWidth, 22});
}
NXSize UITextField::sizeThatFits(NXSize size) {
  auto measured = _label->sizeThatFits(size);
  return {measured.width, std::max(22.f, measured.height)};
}
bool UITextField::applyXMLAttribute(const std::string &name,
                                    const std::string &value) {
  if (UIControl::applyXMLAttribute(name, value))
    return true;
  if (name == "text") {
    setText(value);
    return true;
  }
  if (name == "placeholder") {
    setPlaceholder(value);
    return true;
  }
  return false;
}
} // namespace NXKit
