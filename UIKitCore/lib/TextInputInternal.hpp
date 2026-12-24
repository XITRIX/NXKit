#pragma once
#include <UITextInput.h>
#include <functional>
#include <modules/skparagraph/include/Paragraph.h>

namespace NXKit::Internal {
// Registered by the appearance kit. Core-only builds keep a plain lens
// and still expose the complete set of local editing commands.
struct TextInputChrome {
  std::shared_ptr<UIView> (*lens)(const std::shared_ptr<UIView>& ink) = nullptr;
  std::function<void()> (*expand)(const std::shared_ptr<UIView>& anchor,
                                  const std::shared_ptr<UIMenu>& menu) = nullptr;
};
TextInputChrome& textInputChrome();

struct TextGeometry {
  skia::textlayout::Paragraph* paragraph;
  NXPoint origin;
  NXFloat lineHeight;
  bool singleLine;
  NXFloat fontSize;
};
void revealTextInput(const std::shared_ptr<UIView>& inputView, NXRect caret, NXFloat keyboardOverlap, bool focus);
enum class KeyboardPan { none, interactive, interactiveWithAccessory };
KeyboardPan keyboardPanAt(UITextInput&, NXPoint windowPoint);
struct TextSession {
  static void commit(UITextInput& input, const std::string& value, UITextRange selection) {
    input.applyReplacement({{},input.endOfDocument()},value,selection);
  }
  virtual ~TextSession() = default;
  virtual void sync(UITextInput&, bool traitsChanged = false) = 0;
  virtual void syncSelection(UITextInput&) = 0;
  virtual void setSelectionDragging(bool) = 0;
  virtual NXFloat keyboardOverlap() const { return 0; }
  virtual void layout(NXFloat, NXFloat) {}
  virtual bool showMenu(NXRect) { return false; }
  virtual void hideMenu() {}
  virtual bool magnify(NXPoint, NXRect) { return false; }
  virtual void endMagnification() {}
};
using TextCompletion = std::function<void(std::optional<std::string>)>;
#ifdef PLATFORM_IOS
std::shared_ptr<TextSession> iosTextSession(UITextInput&, bool multiline);
#endif
#if defined(PLATFORM_IOS) || defined(PLATFORM_MAC) || defined(PLATFORM_SWITCH) || defined(__SWITCH__) || defined(__ANDROID__)
bool showTextOverlay(UITextInput&, bool multiline, TextCompletion);
#endif
}
