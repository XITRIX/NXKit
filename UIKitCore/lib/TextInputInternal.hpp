#pragma once
#include "LayerDecoration.hpp"
#include <UITextInput.h>
#include <UIColor.h>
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

struct SelectionHandles final : LayerDecoration {
  NXRect edges[2];
  UIColor color = UIColor::tint;
  static constexpr NXFloat radius = 8.5f;
  static bool visible(NXRect edge,NXRect viewport) {
    return edge.minX() >= viewport.minX()-edge.width() && edge.minX() <= viewport.maxX()
        && edge.midY() >= viewport.minY() && edge.midY() <= viewport.maxY();
  }
  NXPoint center(int i) const {
    const auto& edge = edges[i];
    return {edge.midX(), i == 0 ? edge.minY()-radius*.7f : edge.maxY()+radius*.7f};
  }
  void draw(SkCanvas&, NXRect viewport, NXFloat opacity) const override;
};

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
