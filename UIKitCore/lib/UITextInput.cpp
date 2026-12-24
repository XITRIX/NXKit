#include "TextInputInternal.hpp"
#include "KeyboardOcclusion.hpp"
#include "ScrollViewContainerAccess.hpp"
#include <DispatchQueue.h>
#include <include/core/SkCanvas.h>
#include <UIControl.h>
#include <UILabel.h>
#include <UIPanGestureRecognizer.h>
#include <UIMenu.h>
#include <UIScrollView.h>
#include <UITouch.h>
#include <UIWindow.h>
#include <SDL3/SDL_clipboard.h>
#include <SDL3/SDL_keyboard.h>
#include <modules/skunicode/include/SkUnicode_icu.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace NXKit {
using namespace skia::textlayout;
Internal::TextInputChrome& Internal::textInputChrome() {
  static TextInputChrome chrome;
  return chrome;
}
namespace {
std::u16string utf16(const std::string& value) {
  if (value.size() > INT32_MAX) throw std::length_error("Text exceeds the layout index range");
  return SkUnicode::convertUtf8ToUtf16(value.data(), int(value.size()));
}
std::string utf8(const std::u16string& value) {
  const auto s = SkUnicode::convertUtf16ToUtf8(value);
  return {s.c_str(),s.size()};
}
std::vector<size_t> breaks(const std::u16string& value, SkUnicode::BreakType type) {
  static thread_local auto unicode = SkUnicodes::ICU::Make();
  std::vector<size_t> result{0};
  if (!value.empty()) {
    unicode->forEachBreak(value.data(),int(value.size()),type,[&](int i,int) {
      if (i > 0) result.push_back(size_t(i));
    });
    if (result.back() != value.size()) result.push_back(value.size());
  }
  return result;
}
bool backwards(UITextLayoutDirection d) {
  return d == UITextLayoutDirection::left || d == UITextLayoutDirection::up;
}
}

using Internal::SelectionHandles;
void SelectionHandles::draw(SkCanvas& canvas,NXRect viewport,NXFloat opacity) const {
  SkPaint paint;
  paint.setAntiAlias(true);
  paint.setColor(color.raw());
  paint.setAlphaf(paint.getAlphaf()*opacity);
  for (int i=0; i<2; ++i) {
    auto edge = edges[i];
    if (!visible(edge,viewport)) continue;
    auto dot = center(i);
    canvas.drawRect(SkRect::MakeXYWH(edge.minX(),edge.minY(),edge.width(),edge.height()),paint);
    canvas.drawCircle(dot.x,dot.y,radius,paint);
  }
}

Internal::KeyboardPan Internal::keyboardPanAt(UITextInput& editor,NXPoint point) {
  auto window = dynamic_cast<UIView&>(editor).window();
  if (!window) return KeyboardPan::none;
  for (auto hit = window->hitTest(point,nullptr); hit; hit = hit->superview().lock()) {
    auto scroll = std::dynamic_pointer_cast<UIScrollView>(hit);
    if (!scroll || !scroll->isScrollEnabled() || !scroll->panGestureRecognizer()->isEnabled()) continue;
    if (ScrollViewContainerAccess::motionBounds(*scroll).height() <= 0 && !scroll->bounceVertically()) continue;
    switch (scroll->keyboardDismissMode()) {
      case UIScrollViewKeyboardDismissMode::interactive: return KeyboardPan::interactive;
      case UIScrollViewKeyboardDismissMode::interactiveWithAccessory: return KeyboardPan::interactiveWithAccessory;
      default: return KeyboardPan::none;
    }
  }
  return KeyboardPan::none;
}

void Internal::revealTextInput(const std::shared_ptr<UIView>& inputView,NXRect caret,NXFloat keyboardOverlap,bool focus) {
  if (!inputView) return;
  auto& editor = *inputView;
  auto window = editor.window();
  if (!window) return;
  auto safe = window->safeAreaInsets();
  safe.bottom = std::max(safe.bottom,keyboardOverlap);
  const auto screen = window->bounds().insetBy({-safe.top,-safe.left,-safe.bottom,-safe.right});
  // Resolve inner scrolling first. Each outer conversion includes any
  // movement already made by the editor or another nested scroll view.
  for (auto view = inputView; view; view = view->superview().lock()) {
    auto scroll = std::dynamic_pointer_cast<UIScrollView>(view);
    if (!scroll || !scroll->isScrollEnabled() || scroll->isDragging()) continue;
    const auto inset = scroll->adjustedContentInset();
    auto viewport = scroll->bounds().insetBy({-inset.top,-inset.left,-inset.bottom,-inset.right});
    viewport.origin = scroll->convertToView(viewport.origin,window);
    auto cursor = caret;
    cursor.origin = editor.convertToView(caret.origin,window);
    auto input = editor.bounds();
    input.origin = editor.convertToView(input.origin,window);
    const auto limits = ScrollViewContainerAccess::motionBounds(*scroll);
    const auto offset = scroll->contentOffset();
    struct Span { NXFloat first,last; };
    auto reveal = [&](NXFloat current,auto axis) {
      auto range = axis(limits), local = axis(viewport), visible = axis(screen);
      visible.first = std::max(local.first,visible.first);
      visible.last = std::min(local.last,visible.last);
      auto move = [&](Span item,Span area) -> std::optional<NXFloat> {
        const auto minDelta = item.last-area.last, maxDelta = item.first-area.first;
        if (minDelta > maxDelta) return {};
        const auto desired = current + std::clamp(0.f,minDelta,maxDelta);
        if (desired < range.first || desired > range.last) return {};
        return desired;
      };
      if (focus && view != inputView) {
        if (auto result = move(axis(input),visible)) return *result;
      }
      if (auto result = move(axis(cursor),visible)) return *result;
      // A parent may clip the entire scroll view. Reveal the caret locally
      // before asking the parent to move it onto the screen.
      return move(axis(cursor),local).value_or(current);
    };
    NXPoint target{
      reveal(offset.x,[](NXRect r) { return Span{r.minX(),r.maxX()}; }),
      reveal(offset.y,[](NXRect r) { return Span{r.minY(),r.maxY()}; })
    };
    if (target != offset) scroll->setContentOffset(target,false);
    if (editor.window()!=window) return;
  }
}

struct UITextInput::State {
  explicit State(bool multiline) : multiline(multiline) {}
  const bool multiline;
  std::string committed;
  std::u16string document, marked;
  UITextRange selection{}, markedSelection{};
  std::optional<UITextPosition> fixed;
  mutable std::vector<size_t> clusters;
  const std::vector<size_t>& stops() const {
    if (clusters.empty()) clusters = breaks(document,SkUnicode::BreakType::kGraphemes);
    return clusters;
  }
  UITextInputPresentation presentation = UITextInputPresentation::automatic;
  bool active = false, overlay = false;
  bool revealStart = false, revealCaret = false, revealEditor = false;
  NXFloat keyboardOverlap = 0;
  std::shared_ptr<void> keyboardObserver;
  unsigned generation = 0;
  bool restartBlink = true, showCaret = false, magnifying = false;
  std::shared_ptr<unsigned> blinkToken;
  SDL_Window* window = nullptr;
  std::shared_ptr<Internal::TextSession> session;
  std::vector<std::shared_ptr<UIView>> highlights;
  std::shared_ptr<UIView> menu, lens, lensInk;
  std::function<void()> closeExpanded;
  std::shared_ptr<SelectionHandles> handles;
  std::weak_ptr<UIView> caret;
};
UITextInput::UITextInput(bool multiline) : _input(std::make_unique<State>(multiline)) {}
UITextInput::~UITextInput() { stopInput(); }
UITextInputPresentation UITextInput::inputPresentation() const { return _input->presentation; }
void UITextInput::setInputPresentation(UITextInputPresentation value) {
  if (value == _input->presentation) return;
  if (_input->active && !dynamic_cast<UIView&>(*this).resignFirstResponder()) return;
  _input->presentation = value;
}
UITextInputPresentation UITextInput::resolvedInputPresentation() const {
  if (_input->active) return _input->overlay ? UITextInputPresentation::overlay : UITextInputPresentation::inline_;
  if (_input->presentation != UITextInputPresentation::automatic) return _input->presentation;
#if defined(PLATFORM_SWITCH) || defined(__SWITCH__)
  if (!SDL_HasKeyboard()) return UITextInputPresentation::overlay;
#endif
  return UITextInputPresentation::inline_;
}
bool UITextInput::editingInline() const { return _input->active && !_input->overlay; }
UITextPosition UITextInput::selectionPositionToReveal() const {
  return _input->revealStart ? _input->selection.start : _input->selection.end;
}
const std::string& UITextInput::committedText() const { return _input->committed; }
bool UITextInput::hasText() const { return !_input->committed.empty(); }
UITextPosition UITextInput::endOfDocument() const { return {_input->document.size()}; }
UITextRange UITextInput::selectedTextRange() const { return _input->selection; }
std::optional<UITextRange> UITextInput::markedTextRange() const {
  if (_input->marked.empty()) return {};
  const auto start = _input->selection.start;
  return UITextRange{start,{start.offset + _input->marked.size()}};
}
void UITextInput::resetDocument(std::string text) {
  auto& s = *_input;
  s.document = utf16(text);
  s.committed = std::move(text);
  s.marked.clear();
  s.clusters.clear();
  s.fixed.reset();
  s.revealStart = false;
  s.revealCaret = editingInline();
  s.selection = {endOfDocument(),endOfDocument()};
  hideEditMenu();
  if (s.session) s.session->sync(*this);
}
std::string UITextInput::displayText() const {
  auto& s = *_input;
  if (s.marked.empty() && !isSecureTextEntry()) return s.committed;
  auto value = s.document;
  if (!s.marked.empty()) value.replace(s.selection.start.offset,s.selection.length(),s.marked);
  if (isSecureTextEntry()) value.assign(breaks(value,SkUnicode::BreakType::kGraphemes).size()-1,u'•');
  return utf8(value);
}
UITextPosition UITextInput::nearest(size_t value) const {
  const auto& stops = _input->stops();
  auto it = std::lower_bound(stops.begin(),stops.end(),value);
  if (it == stops.end()) return endOfDocument();
  if (it != stops.begin() && value - it[-1] < *it - value) --it;
  return {*it};
}
UITextRange UITextInput::textRangeFromPosition(UITextPosition a, UITextPosition b) const {
  if (a > endOfDocument() || b > endOfDocument()) throw std::out_of_range("Text position");
  return {std::min(a,b),std::max(a,b)};
}
std::ptrdiff_t UITextInput::offsetFromPosition(UITextPosition a, UITextPosition b) const {
  return std::ptrdiff_t(b.offset) - std::ptrdiff_t(a.offset);
}
int UITextInput::comparePosition(UITextPosition a, UITextPosition b) const { return (a>b)-(a<b); }
std::optional<UITextPosition> UITextInput::positionFromPosition(UITextPosition p, std::ptrdiff_t n) const {
  if (p > endOfDocument() || n < -std::ptrdiff_t(p.offset) || n > offsetFromPosition(p,endOfDocument())) return {};
  return UITextPosition{size_t(std::ptrdiff_t(p.offset)+n)};
}
std::optional<UITextPosition> UITextInput::positionFromPosition(UITextPosition p, UITextLayoutDirection d, int n) const {
  if (p > endOfDocument()) return {};
  if (d == UITextLayoutDirection::left || d == UITextLayoutDirection::right)
    return positionFromPosition(p,backwards(d) ? -std::ptrdiff_t(n) : n);
  auto& self = *const_cast<UITextInput*>(this);
  auto r = self.caretRectForPosition(p);
  return self.closestPositionToPoint({r.minX(),r.midY() + (backwards(d) ? -1.f : 1.f)*n*r.height()});
}
UITextPosition UITextInput::positionWithinRange(UITextRange r, UITextLayoutDirection d) const {
  return backwards(d) ? r.start : r.end;
}
std::optional<UITextRange> UITextInput::characterRangeByExtendingPosition(UITextPosition p, UITextLayoutDirection d) const {
  return rangeEnclosingPosition(p,UITextGranularity::character,backwards(d) ? UITextStorageDirection::backward : UITextStorageDirection::forward);
}
std::vector<size_t> UITextInput::boundaries(UITextGranularity g) const {
  auto& s = *_input;
  if (g == UITextGranularity::word) return breaks(s.document,SkUnicode::BreakType::kWords);
  if (g == UITextGranularity::sentence) return breaks(s.document,SkUnicode::BreakType::kSentences);
  std::vector<size_t> result{0};
  if (g == UITextGranularity::line) {
    auto geometry = const_cast<UITextInput*>(this)->textGeometry();
    if (geometry.paragraph && !isSecureTextEntry()) {
      std::vector<LineMetrics> lines;
      geometry.paragraph->getLineMetrics(lines);
      for (const auto& line : lines)
        if (line.fStartIndex > result.back() && line.fStartIndex < s.document.size()) result.push_back(line.fStartIndex);
    }
  } else if (g == UITextGranularity::paragraph) {
    for (size_t i=0; i<s.document.size(); ++i)
      if (s.document[i] == u'\n') result.push_back(i+1);
  }
  if (result.back() != s.document.size()) result.push_back(s.document.size());
  return result;
}
std::optional<UITextRange> UITextInput::rangeEnclosingPosition(UITextPosition p, UITextGranularity g, UITextStorageDirection d) const {
  if (p > endOfDocument()) return {};
  const auto units = g == UITextGranularity::character ? std::vector<size_t>{} : boundaries(g);
  const auto& edges = g == UITextGranularity::character ? _input->stops() : units;
  auto it = d == UITextStorageDirection::forward ? std::upper_bound(edges.begin(),edges.end(),p.offset)
                                                : std::lower_bound(edges.begin(),edges.end(),p.offset);
  if (it == edges.end() || it == edges.begin()) return {};
  return UITextRange{{it[-1]},{*it}};
}
std::optional<UITextPosition> UITextInput::positionToBoundary(UITextPosition p, UITextGranularity g, UITextStorageDirection d) const {
  auto unit = rangeEnclosingPosition(p,g,d);
  if (!unit) return {};
  return d == UITextStorageDirection::forward ? unit->end : unit->start;
}
bool UITextInput::isPositionAtBoundary(UITextPosition p, UITextGranularity g, UITextStorageDirection d) const {
  auto unit = rangeEnclosingPosition(p,g,d == UITextStorageDirection::forward ? UITextStorageDirection::backward : UITextStorageDirection::forward);
  return unit && (p == unit->start || p == unit->end);
}
bool UITextInput::isPositionWithinTextUnit(UITextPosition p, UITextGranularity g, UITextStorageDirection d) const {
  return rangeEnclosingPosition(p,g,d).has_value();
}
void UITextInput::notifyChange(bool committed, bool selection) {
  _input->restartBlink = true;
  _input->revealCaret = editingInline();
  hideEditMenu();
  if (auto session = _input->session) {
    if (committed) session->sync(*this);
    else if (selection) session->syncSelection(*this);
  }
  inputChanged(committed,selection);
  if (auto delegate = inputDelegate.lock()) {
    if (committed) delegate->textDidChange(*this);
    if (selection) delegate->selectionDidChange(*this);
  }
}
void UITextInput::setSelectedTextRange(UITextRange r) {
  auto& s = *_input;
  r = textRangeFromPosition(r.start,r.end);
  r = {nearest(r.start.offset),nearest(r.end.offset)};
  s.fixed.reset();
  if (r == s.selection && s.marked.empty()) return;
  if (auto delegate = inputDelegate.lock()) delegate->selectionWillChange(*this);
  s.marked.clear();
  if (!s.magnifying) s.revealStart = false;
  s.selection = r;
  notifyChange(false,true);
}
std::string UITextInput::textInRange(UITextRange r) const {
  r = textRangeFromPosition(r.start,r.end);
  return utf8(_input->document.substr(r.start.offset,r.length()));
}
void UITextInput::replaceRange(UITextRange r, const std::string& text) {
  applyReplacement(r,text,std::nullopt);
}
void UITextInput::applyReplacement(UITextRange r,const std::string& text,std::optional<UITextRange> selected) {
  if (!acceptsEdits()) return;
  auto& s = *_input;
  r = textRangeFromPosition(r.start,r.end);
  r = {nearest(r.start.offset),nearest(r.end.offset)};
  auto value = utf16(text);
  if (!s.multiline) std::erase_if(value,[](char16_t ch){return ch == u'\n' || ch == u'\r';});
  if (value.empty() && r.isEmpty() && s.marked.empty()) return;
  if (auto delegate = inputDelegate.lock()) {
    delegate->textWillChange(*this);
    delegate->selectionWillChange(*this);
  }
  if (r.end > endOfDocument()) return;
  s.document.replace(r.start.offset,r.length(),value);
  s.committed = utf8(s.document);
  s.marked.clear();
  s.clusters.clear();
  s.fixed.reset();
  auto caret = nearest(r.start.offset + value.size());
  s.revealStart = false;
  s.selection = selected ? UITextRange{nearest(selected->start.offset),nearest(selected->end.offset)}
                         : UITextRange{caret,caret};
  notifyChange(true,true);
}
void UITextInput::insertText(const std::string& value) { replaceRange(selectedTextRange(),value); }
void UITextInput::deleteBackward() {
  if (!_input->marked.empty() && editingInline()) { setMarkedText({}); return; }
  auto r = selectedTextRange();
  if (r.isEmpty()) r.start = positionToBoundary(r.start,UITextGranularity::character,UITextStorageDirection::backward).value_or(r.start);
  replaceRange(r,{});
}
void UITextInput::deleteForward() {
  auto r = selectedTextRange();
  if (r.isEmpty()) r.end = positionToBoundary(r.end,UITextGranularity::character,UITextStorageDirection::forward).value_or(r.end);
  replaceRange(r,{});
}
void UITextInput::setMarkedText(std::string text) {
  const auto n = utf16(text).size();
  setMarkedText(std::move(text),{{n},{n}});
}
void UITextInput::setMarkedText(std::string text, UITextRange selected) {
  if (!acceptsEdits()) return;
  auto value = utf16(text);
  if (selected.start > selected.end || selected.end.offset > value.size()) throw std::out_of_range("Marked selection");
  _input->marked = std::move(value);
  _input->markedSelection = selected;
  _input->revealCaret = editingInline();
  hideEditMenu();
  inputChanged(false,false);
}
void UITextInput::unmarkText() {
  if (!_input->marked.empty()) insertText(utf8(_input->marked));
}
void UITextInput::copy() {
  if (!isSecureTextEntry() && !selectedTextRange().isEmpty())
    SDL_SetClipboardText(textInRange(selectedTextRange()).c_str());
}
void UITextInput::cut() {
  if (!isSecureTextEntry() && acceptsEdits() && !selectedTextRange().isEmpty() &&
      SDL_SetClipboardText(textInRange(selectedTextRange()).c_str())) insertText({});
}
void UITextInput::paste() {
  if (!acceptsEdits()) return;
  if (char* text = SDL_GetClipboardText()) {
    const std::string copy(text);
    SDL_free(text);
    if (!copy.empty()) insertText(copy);
  }
}
void UITextInput::selectAll() { setSelectedTextRange({{},endOfDocument()}); }
void UITextInput::moveCaret(UITextLayoutDirection d, bool extend, bool word) {
  auto& s = *_input;
  auto r = s.selection;
  const bool back = backwards(d);
  auto fixed = s.fixed.value_or(back ? r.end : r.start);
  auto p = fixed == r.start ? r.end : r.start;
  if (!extend && !r.isEmpty()) p = back ? r.start : r.end;
  else if (d == UITextLayoutDirection::up || d == UITextLayoutDirection::down)
    p = positionFromPosition(p,d,1).value_or(p);
  else p = positionToBoundary(p,word ? UITextGranularity::word : UITextGranularity::character,
            back ? UITextStorageDirection::backward : UITextStorageDirection::forward).value_or(p);
  setSelectedTextRange({extend ? fixed : p,p});
  if (extend) s.fixed = fixed;
}

size_t UITextInput::displayIndex(UITextPosition p) const {
  auto& s = *_input;
  if (isSecureTextEntry()) {
    const auto& stops = s.stops();
    const auto i = !s.marked.empty() && p == s.selection.end ? s.selection.start : p;
    size_t index = size_t(std::lower_bound(stops.begin(),stops.end(),i.offset)-stops.begin());
    if (!s.marked.empty() && p == s.selection.end)
      index += breaks(s.marked.substr(0,s.markedSelection.end.offset),SkUnicode::BreakType::kGraphemes).size()-1;
    return index;
  }
  if (!s.marked.empty() && p == s.selection.end) return s.selection.start.offset+s.markedSelection.end.offset;
  return p.offset;
}
NXRect UITextInput::caretRectForPosition(UITextPosition p) {
  const auto g = textGeometry();
  NXRect result{g.origin.x,g.origin.y,2,g.lineHeight};
  if (!g.paragraph) return result;
  const auto i = displayIndex(nearest(p.offset));
  std::vector<LineMetrics> lines;
  g.paragraph->getLineMetrics(lines);
  if (lines.empty()) return result;
  auto line = lines.begin();
  auto start = line->fStartIndex;
  // SkParagraph's synthetic final empty line starts at the break cluster.
  // Its first insertion position is after the entire break (including CRLF).
  while (line+1 != lines.end()) {
    const auto next = std::max((line+1)->fStartIndex,line->fEndIncludingNewline);
    if (i < next) break;
    ++line;
    start = next;
  }
  if (!g.singleLine) {
    result.origin.y += line->fBaseline-line->fAscent;
    result.size.height = line->fAscent+line->fDescent;
  }
  if (i == start && line->fEndIndex <= start) {
    result.origin.x += line->fLeft;
    return result;
  }
  const bool trailing = i > start;
  size_t from = trailing ? i-1 : i;
  if (trailing && !isSecureTextEntry() && _input->marked.empty()) {
    const auto& stops = _input->stops();
    auto it = std::lower_bound(stops.begin(),stops.end(),i);
    if (it != stops.begin()) from = it[-1];
  }
  auto boxes = g.paragraph->getRectsForRange(from,trailing ? i : i+1,RectHeightStyle::kMax,RectWidthStyle::kTight);
  if (boxes.empty()) result.origin.x += line->fLeft + (trailing ? line->fWidth : 0);
  else {
    const auto& box = trailing ? boxes.back() : boxes.front();
    result.origin.x += (trailing != (box.direction == TextDirection::kRtl)) ? box.rect.right() : box.rect.left();
  }
  return result;
}
std::vector<UITextSelectionRect> UITextInput::selectionRectsForRange(UITextRange r) {
  std::vector<UITextSelectionRect> result;
  const auto g = textGeometry();
  if (!g.paragraph || r.isEmpty()) return result;
  r = textRangeFromPosition(r.start,r.end);
  for (const auto& box : g.paragraph->getRectsForRange(displayIndex(r.start),displayIndex(r.end),
                                                        RectHeightStyle::kMax,RectWidthStyle::kTight)) {
    const auto& b = box.rect;
    NXRect rect{g.origin.x+b.left(),g.origin.y+(g.singleLine ? 0 : b.top()),b.width(),g.singleLine ? g.lineHeight : b.height()};
    result.push_back({rect,box.direction == TextDirection::kRtl ? NSWritingDirection::rightToLeft : NSWritingDirection::leftToRight});
  }
  if (!g.singleLine && !result.empty()) {
    // Tight boxes retain the individual bidi runs. Extend only the outer
    // boxes, so the translucent selection never paints a run twice.
    const auto left = g.origin.x, right = left + g.paragraph->getMaxWidth();
    const auto last = _input->document[r.end.offset-1];
    const bool endsInBreak = !isSecureTextEntry() &&
        (last == u'\n' || last == u'\r' || last == u'\u2028' || last == u'\u2029');
    for (size_t first = 0, next; first < result.size(); first = next) {
      auto low = first, high = first;
      const auto mid = result[first].rect.midY();
      for (next = first+1; next < result.size() && result[next].rect.minY() < mid; ++next) {
        if (result[next].rect.minX() < result[low].rect.minX()) low = next;
        if (result[next].rect.maxX() > result[high].rect.maxX()) high = next;
      }
      const bool rtl = result[first].writingDirection == NSWritingDirection::rightToLeft;
      const bool fromPrevious = first != 0;
      const bool toNext = next < result.size() || endsInBreak;
      if (rtl ? toNext : fromPrevious) {
        auto& rect = result[low].rect;
        rect.size.width += std::max(0.f, rect.minX() - left);
        rect.origin.x = std::min(rect.minX(), left);
      }
      if (rtl ? fromPrevious : toNext) {
        auto& rect = result[high].rect;
        rect.size.width = std::max(rect.width(), right - rect.minX());
      }
    }
  }
  if (!result.empty()) { result.front().containsStart = true; result.back().containsEnd = true; }
  return result;
}
NXRect UITextInput::firstRectForRange(UITextRange r) {
  auto boxes = selectionRectsForRange(r);
  return boxes.empty() ? caretRectForPosition(r.start) : boxes.front().rect;
}
UITextPosition UITextInput::closestPositionToPoint(NXPoint point) {
  auto g = textGeometry();
  if (!g.paragraph) return {};
  auto local = point-g.origin;
  const auto hit = g.paragraph->getGlyphPositionAtCoordinate(local.x,g.singleLine ? g.lineHeight/2 : local.y);
  size_t index = size_t(std::max(0,hit.position));
  if (isSecureTextEntry()) {
    const auto& stops = _input->stops();
    return {stops[std::min(index,stops.size()-1)]};
  }
  return nearest(index);
}
UITextPosition UITextInput::closestPositionToPoint(NXPoint point, UITextRange range) {
  range = textRangeFromPosition(range.start,range.end);
  return std::clamp(closestPositionToPoint(point),range.start,range.end);
}
std::optional<UITextRange> UITextInput::characterRangeAtPoint(NXPoint point) {
  const auto p = closestPositionToPoint(point);
  return rangeEnclosingPosition(p,UITextGranularity::character,
      point.x < caretRectForPosition(p).minX() ? UITextStorageDirection::backward : UITextStorageDirection::forward);
}

bool UITextInput::usesSDLEvents() const { return !_input->session && !_input->overlay; }
bool UITextInput::startOverlay() {
  auto& s = *_input;
  s.overlay = true;
#if defined(PLATFORM_IOS) || defined(PLATFORM_MAC) || defined(PLATFORM_SWITCH) || defined(__SWITCH__) || defined(__ANDROID__)
    const auto generation = ++s.generation;
    std::weak_ptr<UITextInput> weak = std::dynamic_pointer_cast<UITextInput>(UIResponder::currentFirstResponder());
    auto finish = [weak,generation](std::optional<std::string> value) {
      DispatchQueue::main()->async([weak,generation,value = std::move(value)] {
        auto self = weak.lock();
        if (!self || !self->_input->active || self->_input->generation != generation) return;
        if (value) self->replaceRange({{},self->endOfDocument()},*value);
        if (self->_input->generation != generation) return;
        if (value && !self->_input->multiline) self->insertReturn();
        if (self->_input->generation == generation) dynamic_cast<UIView&>(*self).resignFirstResponder();
      });
    };
    if (Internal::showTextOverlay(*this,s.multiline,std::move(finish))) return true;
#endif
    s.active = false;
    return false;
}
bool UITextInput::startInput() {
  auto& s = *_input;
  s.overlay = resolvedInputPresentation() == UITextInputPresentation::overlay;
  s.active = true;
  if (s.overlay) return startOverlay();
  s.revealEditor = true;
#ifdef PLATFORM_IOS
  s.session = Internal::iosTextSession(*this,s.multiline);
  if (s.session) {
    s.keyboardOverlap = s.session->keyboardOverlap();
    std::weak_ptr<UITextInput> weak = std::dynamic_pointer_cast<UITextInput>(UIResponder::currentFirstResponder());
    s.keyboardObserver = Internal::observeKeyboard([weak](NXFloat overlap,double) {
      auto editor = weak.lock();
      if (!editor || !editor->editingInline()) return;
      auto& state = *editor->_input;
      if (overlap <= std::exchange(state.keyboardOverlap,overlap)) return;
      state.revealEditor = true;
      dynamic_cast<UIView&>(*editor).setNeedsLayout();
    });
    return true;
  }
#endif
  auto window = SDL_GetKeyboardFocus();
  if (window) {
    auto props = SDL_CreateProperties();
    auto type = SDL_TEXTINPUT_TYPE_TEXT;
    switch (keyboardType()) {
    case UIKeyboardType::emailAddress: type = SDL_TEXTINPUT_TYPE_TEXT_EMAIL; break;
    case UIKeyboardType::numberPad: case UIKeyboardType::decimalPad:
    case UIKeyboardType::phonePad: case UIKeyboardType::asciiCapableNumberPad:
      type = SDL_TEXTINPUT_TYPE_NUMBER; break;
    default: break;
    }
    const bool privateEntry = isSecureTextEntry() || textContentType() == UITextContentType::username;
    if (isSecureTextEntry()) type = SDL_TEXTINPUT_TYPE_TEXT_PASSWORD_HIDDEN;
    SDL_SetNumberProperty(props,SDL_PROP_TEXTINPUT_TYPE_NUMBER,type);
    SDL_SetBooleanProperty(props,SDL_PROP_TEXTINPUT_MULTILINE_BOOLEAN,s.multiline);
    if (privateEntry || autocorrectionType() != UITextAutocorrectionType::default_)
      SDL_SetBooleanProperty(props,SDL_PROP_TEXTINPUT_AUTOCORRECT_BOOLEAN,!privateEntry && autocorrectionType()==UITextAutocorrectionType::yes);
    const auto cap = privateEntry ? UITextAutocapitalizationType::none : autocapitalizationType();
    SDL_SetNumberProperty(props,SDL_PROP_TEXTINPUT_CAPITALIZATION_NUMBER,
        cap == UITextAutocapitalizationType::words ? SDL_CAPITALIZE_WORDS :
        cap == UITextAutocapitalizationType::sentences ? SDL_CAPITALIZE_SENTENCES :
        cap == UITextAutocapitalizationType::allCharacters ? SDL_CAPITALIZE_LETTERS : SDL_CAPITALIZE_NONE);
    const bool started = SDL_StartTextInputWithProperties(window,props);
    SDL_DestroyProperties(props);
    if (started) { s.window = window; return true; }
  }
  if (window && s.presentation == UITextInputPresentation::automatic) return startOverlay();
  s.active = false;
  return false;
}
void UITextInput::stopInput() {
  auto& s = *_input;
  ++s.generation;
  s.blinkToken.reset(); s.restartBlink = true; s.magnifying = false;
  s.active = false;
  s.keyboardObserver.reset();
  s.keyboardOverlap = 0;
  s.revealEditor = s.revealCaret = false;
  hideEditMenu();
  if (s.lens) s.lens->removeFromSuperview();
  s.lens.reset();
  s.lensInk.reset();
  s.session.reset();
  if (s.window) { SDL_SetTextInputArea(s.window,nullptr,0); SDL_StopTextInput(s.window); s.window = nullptr; }
  s.marked.clear();
  s.fixed.reset();
  if (auto caret = s.caret.lock()) caret->setHidden(true);
  for (auto& view : s.highlights) view->removeFromSuperview();
  s.highlights.clear();
  s.handles.reset();
}
void UITextInput::inputTraitsChanged() {
  if (editingInline()) {
    if (_input->session) _input->session->sync(*this,true);
    else { stopInput(); if (!startInput()) dynamic_cast<UIView&>(*this).resignFirstResponder(); }
  }
  inputChanged(false,false);
}
namespace {
void blinkCaret(std::weak_ptr<UIView> caret, std::weak_ptr<unsigned> token) {
  DispatchQueue::main()->asyncAfter(.5,[caret,token] {
    if (token.expired()) return;
    if (auto view = caret.lock()) {
      view->setHidden(!view->isHidden());
      blinkCaret(caret,token);
    }
  });
}
}
bool UITextInput::hitsSelectionHandle(NXPoint point) const {
  auto handles = _input->handles;
  if (!handles || !editingInline()) return false;
  auto viewport = dynamic_cast<const UIView&>(*this).bounds();
  for (int i=0; i<2; ++i) {
    auto dot = handles->center(i);
    if (SelectionHandles::visible(handles->edges[i],viewport) &&
        std::hypot(point.x-dot.x,point.y-dot.y) <= SelectionHandles::radius+4) return true;
  }
  return false;
}
void UITextInput::layoutInput(UIView& host,const std::shared_ptr<UIView>& caret) {
  auto& s = *_input;
  if (!editingInline()) { caret->setHidden(true); return; }
  if (s.session) {
    auto g = textGeometry();
    auto width = dynamic_cast<UIView&>(*this).bounds().width();
    s.session->layout(width,g.fontSize);
  }
  const auto r = s.selection;
  const bool collapsed = r.isEmpty() || !s.marked.empty();
  const auto end = caretRectForPosition(r.end);
  if (s.caret.lock() != caret || caret->frame() != end || s.showCaret != collapsed || s.restartBlink) {
    s.caret = caret;
    s.restartBlink = false;
    s.showCaret = collapsed;
    s.blinkToken.reset();
    caret->setFrame(end);
    caret->setHidden(!collapsed);
    if (collapsed && !s.magnifying) {
      s.blinkToken = std::make_shared<unsigned>(0);
      blinkCaret(caret,s.blinkToken);
    }
  }
  size_t count = 0;
  auto paint = [&](NXRect frame,UIColor color) {
    if (count == s.highlights.size()) {
      auto view = new_shared<UIView>();
      view->setUserInteractionEnabled(false);
      host.addSubview(view);
      s.highlights.push_back(view);
    }
    auto& view = s.highlights[count++];
    view->setBackgroundColor(color);
    view->setFrame(frame);
  };
  if (!collapsed) {
    for (const auto& box : selectionRectsForRange(r))
      paint(box.rect,host.tintColor().withAlphaComponent(.22f));
    auto& editor = dynamic_cast<UIView&>(*this);
    if (!s.handles) {
      s.handles = std::make_shared<SelectionHandles>();
      editor.layer()->_overflowDecoration = s.handles;
    }
    s.handles->edges[0] = caretRectForPosition(r.start);
    s.handles->edges[1] = end;
    s.handles->color = editor.tintColor();
  } else s.handles.reset();
  while (s.highlights.size()>count) {
    s.highlights.back()->removeFromSuperview();
    s.highlights.pop_back();
  }
  if (s.revealCaret || s.revealEditor) {
    s.revealCaret = false;
    const bool focus = std::exchange(s.revealEditor,false);
    auto cursor = s.revealStart ? caretRectForPosition(r.start) : end;
    Internal::revealTextInput(std::dynamic_pointer_cast<UIView>(UIResponder::currentFirstResponder()),
                              cursor,s.keyboardOverlap,focus);
  }
}

void UITextInput::hideEditMenu() {
  if (_input->session) _input->session->hideMenu();
  if (auto close = std::exchange(_input->closeExpanded,{})) close();
  if (auto menu = std::exchange(_input->menu,{})) menu->removeFromSuperview();
}
void UITextInput::showEditMenu() {
  auto& host = dynamic_cast<UIView&>(*this);
  auto window = host.window();
  if (!editingInline() || !window) return;
  hideEditMenu();
  const auto r = selectedTextRange();
  auto rect = firstRectForRange(r);
  rect.origin = host.convertToView(rect.origin,window);
  if (_input->session && _input->session->showMenu(rect)) return;
  std::weak_ptr<UITextInput> weak = std::dynamic_pointer_cast<UITextInput>(UIResponder::currentFirstResponder());
  auto action = [weak](std::string title,void (UITextInput::*method)()) {
    return std::make_shared<UIAction>(std::move(title),[weak,method] {
      if (auto self = weak.lock()) {
        ((*self).*method)();
        if (method == &UITextInput::selectAll) self->showEditMenu();
      }
    });
  };
  UIMenu::Children actions, extra;
  if (!r.isEmpty() && !isSecureTextEntry()) {
    if (acceptsEdits()) actions.push_back(action("Cut",&UITextInput::cut));
    actions.push_back(action("Copy",&UITextInput::copy));
  }
  if (acceptsEdits() && SDL_HasClipboardText()) actions.push_back(action("Paste",&UITextInput::paste));
  if (hasText() && r.length()!=endOfDocument().offset)
    (r.isEmpty() ? actions : extra).push_back(action("Select All",&UITextInput::selectAll));
  if (!r.isEmpty() && acceptsEdits()) extra.push_back(std::make_shared<UIAction>("Delete",[weak] {
    if (auto self = weak.lock(); self && !self->selectedTextRange().isEmpty()) self->insertText({});
  }));
  if (!extra.empty()) actions.push_back(UIMenu::menuWithChildren(std::move(extra)));
  if (!actions.empty()) presentEditActions(UIMenu::menuWithChildren(std::move(actions)),rect);
}
void UITextInput::presentEditActions(const std::shared_ptr<UIMenu>& model,NXRect rect) {
  auto window = dynamic_cast<UIView&>(*this).window();
  if (!window || !editingInline()) return;
  const auto& actions = model->children();
  auto menu = _input->menu = new_shared<UIView>();
  menu->setBackgroundColor(UIColor::secondarySystemBackground);
  const auto insets = window->safeAreaInsets();
  const auto safe = window->bounds().insetBy({-insets.top,-insets.left,-insets.bottom,-insets.right});
  const auto h = 44.f;
  menu->layer()->setCornerRadius(h/2);
  menu->setClipsToBounds(true);
  NXFloat x = 0;
  std::weak_ptr<UITextInput> weak = std::dynamic_pointer_cast<UITextInput>(UIResponder::currentFirstResponder());
  for (const auto& action : actions) {
    auto submenu = std::dynamic_pointer_cast<UIMenu>(action);
    const auto name = submenu ? std::string("›") : action->title();
    auto title = new_shared<UILabel>();
    title->setText(name);
    title->setFontSize(submenu ? 26 : 15);
    title->setTextAlignment(NSTextAlignment::center);
    title->setUserInteractionEnabled(false);
    const auto w = std::min(safe.width()/actions.size(),title->sizeThatFits({safe.width(),h}).width+26);
    auto button = new_shared<UIControl>();
    button->setFrame({x,0,w,h});
    title->setFrame(button->bounds());
    button->addSubview(title);
    auto invoke = [weak,action,rect,anchor=std::weak_ptr(button)] {
      auto self = weak.lock();
      auto source = anchor.lock();
      if (!self || !source || !source->window()) return;
      auto more = std::dynamic_pointer_cast<UIMenu>(action);
      if (more && Internal::textInputChrome().expand) {
        self->_input->closeExpanded = Internal::textInputChrome().expand(source,more);
        if (self->_input->closeExpanded) return;
      }
      self->hideEditMenu();
      if (more) self->presentEditActions(more,rect);
      else if (auto leaf = std::dynamic_pointer_cast<UIAction>(action)) leaf->perform();
    };
    button->addAction(UIAction(name,invoke),UIControlEvent::primaryActionTriggered);
    if (submenu) {
      auto pan = new_shared<UIPanGestureRecognizer>();
      pan->onStateChanged = [invoke,arrow=std::weak_ptr(title),w](const auto& recognizer) {
        auto icon = arrow.lock();
        if (!icon) return;
        auto gesture = std::static_pointer_cast<UIPanGestureRecognizer>(recognizer);
        auto travel = -gesture->translationInView(icon->window()).x;
        auto progress = std::clamp(travel/std::max(w,1.f),0.f,1.f);
        auto state = gesture->state();
        bool released = state == UIGestureRecognizerState::ended;
        if (released || state == UIGestureRecognizerState::cancelled || state == UIGestureRecognizerState::failed)
          icon->setTransform(NXAffineTransform::identity);
        else icon->setTransform(NXAffineTransform::rotationBy(progress*1.57079633f));
        if (released && progress >= .75f) invoke();
      };
      menu->addGestureRecognizer(pan);
    }
    menu->addSubview(button);
    x+=w;
  }
  const auto y = rect.minY()-h-10 >= safe.minY() ? rect.minY()-h-10 : rect.maxY()+10;
  menu->setFrame({std::clamp(rect.midX()-x/2,safe.minX(),std::max(safe.minX(),safe.maxX()-x)),
                  std::clamp(y,safe.minY(),std::max(safe.minY(),safe.maxY()-h)),x,h});
  window->addSubview(menu);
}

namespace Internal {
class TextGesture final : public UIGestureRecognizer {
  class LensLayer final : public CALayer {
  public:
    std::weak_ptr<UITextInput> editor;
    UITextPosition position;
    LensLayer() = default;
    explicit LensLayer(LensLayer* layer) : CALayer(layer), editor(layer->editor), position(layer->position) {}
    std::shared_ptr<CALayer> copy() override { return new_shared<LensLayer>(this); }
    void draw(SkCanvas* canvas) override {
      auto input = editor.lock();
      if (!input) return;
      auto caret = input->caretRectForPosition(position);
      auto g = input->textGeometry();
      canvas->save();
      canvas->translate(bounds().midX(),bounds().midY());
      canvas->scale(1.25f,1.25f);
      if (g.paragraph) g.paragraph->paint(canvas,g.origin.x-caret.midX(),g.origin.y-caret.midY());
      SkPaint ink;
      ink.setColor(UIColor::tint.raw());
      canvas->drawRect(SkRect::MakeXYWH(-caret.width()/2,-caret.height()/2,caret.width(),caret.height()),ink);
      canvas->restore();
    }
  };
  struct LensView final : UIView {
    LensView() : UIView(NXRect(),new_shared<LensLayer>()) {}
  };
  enum class Mode { tap, precise, start, end, words, all };
  Mode mode = Mode::tap;
  NXPoint origin, lastTap, handleOffset;
  NXRect activeLine;
  std::optional<Timer> lastTime;
  bool lastWasWord = false;
  unsigned menuTicket = 0;
  UITextRange initial;
  std::shared_ptr<UITouch> contact;
  unsigned generation = 0;

  std::shared_ptr<UITextInput> input() const {
    return std::dynamic_pointer_cast<UITextInput>(const_cast<TextGesture*>(this)->view().lock());
  }
  UITextRange word(UITextInput& editor, NXPoint point) {
    auto p = editor.closestPositionToPoint(point);
    if (editor.isSecureTextEntry()) return {{},editor.endOfDocument()};
    auto direction = point.x < editor.caretRectForPosition(p).minX() || p == editor.endOfDocument()
        ? UITextStorageDirection::backward : UITextStorageDirection::forward;
    auto r = editor.rangeEnclosingPosition(p,UITextGranularity::word,direction);
    return r.value_or(UITextRange{p,p});
  }
  std::weak_ptr<TextSession> dragSession;
  void finishDrag() {
    if (auto session = std::exchange(dragSession,{}).lock())
      session->setSelectionDragging(false);
    if (auto editor = input()) {
      auto& s = *editor->_input;
      if (!std::exchange(s.magnifying,false)) return;
      s.restartBlink = true;
      if (auto host = view().lock()) host->setNeedsLayout();
      if (s.session) s.session->endMagnification();
      if (auto lens = std::exchange(s.lens,{})) lens->removeFromSuperview();
      s.lensInk.reset();
    }
  }
  void magnify(UITextInput& editor, NXPoint point, UITextPosition p) {
    auto host = view().lock();
    auto window = host ? host->window() : nullptr;
    if (!window) return;
    auto& s = *editor._input;
    if (!std::exchange(s.magnifying,true)) {
      s.blinkToken.reset();
      s.restartBlink = true;
      host->setNeedsLayout();
    }
    auto caret = editor.caretRectForPosition(p);
    caret.origin = host->convertToView(caret.origin,window);
    point = host->convertToView(point,window);
    if (s.session && s.session->magnify(point,caret)) return;
    const auto insets = window->safeAreaInsets();
    const auto safe = window->bounds().insetBy({-insets.top,-insets.left,-insets.bottom,-insets.right});
    const auto height = std::min(safe.height(),caret.height()*3.5f);
    const auto width = std::min(safe.width(),height*1.35f);
    if (width <= 0 || height <= 0) return;
    if (!s.lens) {
      s.lensInk = new_shared<LensView>();
      s.lensInk->setBackgroundColor(host->backgroundColor().value_or(UIColor::systemBackground));
      auto factory = textInputChrome().lens;
      s.lens = factory ? factory(s.lensInk) : s.lensInk;
      s.lens->setUserInteractionEnabled(false);
      if (!factory) {
        s.lens->setClipsToBounds(true);
        s.lens->layer()->setCornerRadius(height/2);
      }
      window->addSubview(s.lens);
    }
    s.lens->setFrame({std::clamp(caret.midX()-width/2,safe.minX(),safe.maxX()-width),
                      std::clamp(caret.minY()-height-caret.height()*.75f,safe.minY(),safe.maxY()-height),width,height});
    if (s.lens != s.lensInk) s.lensInk->setFrame(s.lens->bounds());
    auto layer = std::static_pointer_cast<LensLayer>(s.lensInk->layer());
    layer->editor = input();
    layer->position = p;
    layer->setNeedsDisplay();
  }
  void update(UITextInput& editor,NXPoint point) {
    const auto touch = point;
    const bool handle = mode == Mode::start || mode == Mode::end;
    if (handle) {
      point = point + handleOffset;
      // The finger covers the handle and part of the neighbouring line.
      // Keep tracking the current line until the handle clears that overlap.
      const auto radius = SelectionHandles::radius;
      if (std::abs(point.y-activeLine.midY()) < activeLine.height()+radius)
        point.y = activeLine.midY();
      else point.y += point.y > activeLine.midY() ? -radius : radius;
    }
    auto p = editor.closestPositionToPoint(point);
    auto range = UITextRange{p,p};
    if (mode == Mode::words) {
      auto next = word(editor,point);
      range = {std::min(initial.start,next.start),std::min(editor.endOfDocument(),std::max(initial.end,next.end))};
    } else if (handle) {
      activeLine = editor.caretRectForPosition(p);
      auto other = mode == Mode::start ? initial.end : initial.start;
      // A replacement may shorten the document while a handle is held.
      if (other > editor.endOfDocument()) {
        initial = editor.selectedTextRange();
        other = mode == Mode::start ? initial.end : initial.start;
      }
      // Keep a word edge when a drag ends in the narrow gap between words.
      // Moving into the next word continues with character precision.
      auto& text = editor._input->document;
      if (p > other && p.offset && text[p.offset-1] == u' ' && p.offset > other.offset+1) --p.offset;
      if (p < other && text[p.offset] == u' ' && p.offset+1 < other.offset) ++p.offset;
      // Reveal the moving edge even after crossing the fixed endpoint.
      editor._input->revealStart = p < other;
      range = editor.textRangeFromPosition(other,p);
    }
    editor.setSelectedTextRange(range);
    if (mode != Mode::words) magnify(editor,touch,p);
  }
  void begin(Mode next) {
    auto editor = input();
    auto host = view().lock();
    if (!editor || !host || !contact || !host->becomeFirstResponder() || !editor->editingInline()) return;
    mode = next;
    editor->_input->revealStart = next == Mode::start;
    setState(UIGestureRecognizerState::began);
    if (state() != UIGestureRecognizerState::began) return;
    if (next != Mode::all) {
      if (auto session = editor->_input->session) {
        dragSession = session;
        session->setSelectionDragging(true);
      }
    }
    if (next == Mode::all) editor->selectAll();
    else if (next == Mode::words) {
      initial = word(*editor,origin);
      editor->setSelectedTextRange(initial);
    } else if (next == Mode::precise) update(*editor,origin);
    else magnify(*editor,origin,next == Mode::start ? initial.start : initial.end);
  }
public:
  void touchesBegan(std::vector<std::shared_ptr<UITouch>> touches,std::shared_ptr<UIEvent> event) override {
    UIGestureRecognizer::touchesBegan(touches,event);
    auto editor = input();
    if (!editor || touches.empty() || contact) return;
    ++menuTicket;
    setCancelsTouchesInView(true);
    contact = touches.front();
    origin = contact->locationIn(view().lock());
    if (editor->resolvedInputPresentation() == UITextInputPresentation::overlay) return;
    editor->hideEditMenu();
    initial = editor->selectedTextRange();
    const auto elapsed = lastTime ? contact->timestamp()-*lastTime : 1000.;
    // SDL can timestamp a release and the next press identically. Mapping
    // both samples into Timer's clock can reverse them by a few microseconds.
    const bool twice = elapsed >= -1 && elapsed < 420 && std::hypot(origin.x-lastTap.x,origin.y-lastTap.y) < 24;
    const bool triple = (twice && lastWasWord) || contact->tapCount() == 3;
    lastTime.reset();
    lastWasWord = false;
    if (triple) { begin(Mode::all); return; }
    if (twice || contact->tapCount() == 2) { begin(Mode::words); return; }
    if (editor->editingInline() && !initial.isEmpty()) {
      auto a = editor->caretRectForPosition(initial.start), b = editor->caretRectForPosition(initial.end);
      const auto da = std::hypot(a.midX()-origin.x,a.minY()-origin.y);
      const auto db = std::hypot(b.midX()-origin.x,b.maxY()-origin.y);
      if (std::min(da,db) < 24) {
        const auto edge = da <= db ? a : b;
        activeLine = edge;
        handleOffset = NXPoint{edge.midX(),edge.midY()} - origin;
        begin(da <= db ? Mode::start : Mode::end);
        return;
      }
    }
    const auto ticket = ++generation;
    DispatchQueue::main()->asyncAfter(.42,[weak = weak_from_base<TextGesture>(),ticket] {
      if (auto self = weak.lock(); self && self->generation == ticket && self->contact &&
          self->state()==UIGestureRecognizerState::possible) self->begin(Mode::precise);
    });
  }
  void touchesMoved(std::vector<std::shared_ptr<UITouch>> touches,std::shared_ptr<UIEvent> event) override {
    UIGestureRecognizer::touchesMoved(touches,event);
    if (!contact || mode == Mode::all || std::find(touches.begin(),touches.end(),contact) == touches.end()) return;
    auto point = contact->locationIn(view().lock());
    if (mode == Mode::tap) {
      if (std::hypot(point.x-origin.x,point.y-origin.y)>10) setState(UIGestureRecognizerState::failed);
      return;
    }
    if (auto editor = input(); editor && editor->editingInline()) {
      update(*editor,point);
      if (state() == UIGestureRecognizerState::began || state() == UIGestureRecognizerState::changed)
        setState(UIGestureRecognizerState::changed);
    }
  }
  void touchesEnded(std::vector<std::shared_ptr<UITouch>> touches,std::shared_ptr<UIEvent> event) override {
    UIGestureRecognizer::touchesEnded(touches,event);
    auto editor = input();
    auto host = view().lock();
    if (!contact || !editor || !host || std::find(touches.begin(),touches.end(),contact) == touches.end()) return;
    ++generation;
    if (mode == Mode::tap) {
      // A single field tap also completes the control's primary action.
      // Selection drags and multi-taps keep exclusive gesture delivery.
      if (std::dynamic_pointer_cast<UIControl>(host)) setCancelsTouchesInView(false);
      auto active = editor->editingInline();
      if (host->becomeFirstResponder() && editor->editingInline()) {
        auto p = editor->closestPositionToPoint(origin);
        auto r = word(*editor,origin);
        if (!editor->isSecureTextEntry() && !r.isEmpty()) {
          auto a = editor->caretRectForPosition(r.start), b = editor->caretRectForPosition(r.end);
          p = std::hypot(a.minX()-origin.x,a.midY()-origin.y) <
              std::hypot(b.minX()-origin.x,b.midY()-origin.y) ? r.start : r.end;
        }
        editor->setSelectedTextRange({p,p});
        lastTap = origin;
        lastTime = contact->timestamp();
        if (active && initial.isEmpty() && initial.start == p) editor->showEditMenu();
      }
    } else {
      finishDrag();
      const auto delta = contact->locationIn(host)-origin;
      if (mode == Mode::words && std::hypot(delta.x,delta.y)<10 && initial == editor->selectedTextRange()) {
        lastTap = origin;
        lastTime = contact->timestamp();
        lastWasWord = true;
        // A system menu takes over hit testing. Keep the third tap in this
        // recognizer while the word highlight is already on screen.
        const auto ticket = ++menuTicket;
        const auto session = editor->_input->generation;
        DispatchQueue::main()->asyncAfter(.32,[weak=weak_from_base<TextGesture>(),ticket,session,range=initial] {
          auto gesture = weak.lock();
          if (!gesture || gesture->menuTicket != ticket) return;
          auto editor = gesture->input();
          if (editor && editor->editingInline() && editor->_input->generation == session &&
              editor->selectedTextRange() == range && !range.isEmpty()) editor->showEditMenu();
        });
      } else if (!editor->selectedTextRange().isEmpty()) editor->showEditMenu();
    }
    setState(UIGestureRecognizerState::ended);
  }
  void touchesCancelled(std::vector<std::shared_ptr<UITouch>> touches,std::shared_ptr<UIEvent> e) override {
    UIGestureRecognizer::touchesCancelled(touches,e);
    if (std::find(touches.begin(),touches.end(),contact) == touches.end()) return;
    lastTime.reset();
    finishDrag();
    setState(state()==UIGestureRecognizerState::possible ? UIGestureRecognizerState::failed : UIGestureRecognizerState::cancelled);
  }
  void reset() override {
    ++generation;
    contact.reset();
    mode = Mode::tap;
    finishDrag();
  }
};
}
void UITextInput::installTextGestures(UIView& view) {
  view.addGestureRecognizer(new_shared<Internal::TextGesture>());
}
} // namespace NXKit
