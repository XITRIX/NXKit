#include "TextInputInternal.hpp"
#include <UITextField.h>
#include <UIWindow.h>
#include <SDL3/SDL_keyboard.h>
#include <algorithm>
#include <tools/IBTools.h>

namespace NXKit {
UITextField::UITextField(NXRect frame)
    : UIControl(frame), UITextInput(false), _label(new_shared<UILabel>()),
      _caret(new_shared<UIView>()) {
  _label->setClipsToBounds(true);
  _label->setUserInteractionEnabled(false);
  _label->setLineBreakMode(NSLineBreakMode::byClipping);
  installTextGestures(*this);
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
UITextField::~UITextField() = default;
void UITextField::setText(std::string text) {
  resetDocument(std::move(text));
  updateText();
}
void UITextField::inputChanged(bool committed, bool selection) {
  updateText();
  if (committed) sendActions(UIControlEvent::editingChanged);
  if (selection) if (auto d = delegate.lock()) d->textFieldDidChangeSelection(shared_from_base<UITextField>());
}
void UITextField::updateText() {
  const auto value = displayText();
  if (value.empty() && _attributedPlaceholder)
    _label->setAttributedText(_attributedPlaceholder);
  else {
    _label->setText(value.empty() ? _placeholder : value);
    _label->setTextColor(value.empty() ? UIColor::placeholderText : _textColor);
  }
  setNeedsLayout();
}
void UITextField::updateTextInputArea() {
  auto _window = SDL_GetKeyboardFocus();
  const auto container = _inputAvoidanceView.lock();
  const auto owner = container ? container->window() : nullptr;
  if (!_window || !owner)
    return;
  const auto bounds = container->bounds();
  const auto origin = container->convertToView(bounds.origin, owner);
  const auto end = container->convertToView({bounds.maxX(), bounds.maxY()}, owner);
  const SDL_Rect area{int(origin.x), int(origin.y),
      int(std::max(0.f, end.x - origin.x)), int(std::max(0.f, end.y - origin.y))};
  SDL_SetTextInputArea(_window, &area, 0);
}
bool UITextField::becomeFirstResponder() {
  if (isFirstResponder())
    return true;
  if (!UIResponder::becomeFirstResponder())
    return false;
  if (!startInput()) {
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
  stopInput();
  _editing = false;
  _scrollX = 0;
  updateText();
  sendActions(UIControlEvent::editingDidEnd);
  if (auto observer = delegate.lock())
    observer->textFieldDidEndEditing(shared_from_base<UITextField>());
  return true;
}
void UITextField::insertReturn() {
  if (enablesReturnKeyAutomatically() && !hasText()) return;
  if (auto observer = delegate.lock();
      observer &&
      !observer->textFieldShouldReturn(shared_from_base<UITextField>()))
    return;
  sendActions(UIControlEvent::editingDidEndOnExit);
  resignFirstResponder();
}
Internal::TextGeometry UITextField::textGeometry() {
  auto size = _label->sizeThatFits({100000,1000});
  auto height = size.height > 0 ? size.height : _label->fontSize()*1.2f;
  return {hasText() || markedTextRange() ? _label->paragraph.get() : nullptr,
          {bounds().minX()-_scrollX,bounds().midY()-height/2},height,true,_label->fontSize()};
}
void UITextField::layoutSubviews() {
  UIControl::layoutSubviews();
  auto width = bounds().width();
  if (editingInline()) {
    const auto rect = caretRectForPosition(selectionPositionToReveal());
    const auto ink = _label->sizeThatFits({100000,1000}).width;
    _scrollX = std::clamp(_scrollX + std::min(0.f,rect.minX()-bounds().minX()) +
                            std::max(0.f,rect.maxX()-bounds().maxX()),0.f,std::max(0.f,ink+rect.width()-width));
    width = std::max(width,ink);
    updateTextInputArea();
  }
  // Keep short placeholder ink at its natural width while the field
  // animates to make room for accessories. The field retains its hit area.
  if (!hasText() && !markedTextRange() && !_placeholder.empty())
    width = std::min(width, _label->sizeThatFits({width, bounds().height()}).width);
  setClipsToBounds(width > bounds().width());
  _label->setFrame({bounds().minX()-_scrollX,bounds().minY(),width,bounds().height()});
  if (!editingInline()) _caret->setFrame(caretRectForPosition(selectedTextRange().end));
  layoutInput(*this,_caret);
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
