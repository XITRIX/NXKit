#include "../../UIKit/tests/RasterTestContext.hpp"
#include "include/core/SkSurface.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkPixmap.h"
#include <CGImage.h>
#include <UICollectionView.h>
#include <UICollectionViewDiffableDataSource.h>
#include <UICollectionViewFlowLayout.h>
#include <UIControl.h>
#include <UIEvent.h>
#include <UIImageView.h>
#include <UILayoutGuide.h>
#include <UIPinchGestureRecognizer.h>
#include <UIPress.h>
#include <UIPressesEvent.h>
#include <UITextField.h>
#include "../lib/TextInputInternal.hpp"
#include <UITextView.h>
#include <UITouch.h>
#include <UIViewController.h>
#include <UIWindow.h>
#include <iostream>
#include <stdexcept>
using namespace NXKit;
namespace NXKit {
class UIScrollViewPhysicsTestHarness {
public:
  static auto focusTimer(const std::shared_ptr<UIScrollView> &scroll) {
    return scroll->_focusScrollAnimation;
  }
  static void step(const std::shared_ptr<TimerAnimation> &timer, double seconds) {
    if (timer) timer->advanceTo(seconds);
  }
};
class UIScrollViewFocusTestHarness {
public:
  static void advance(const std::shared_ptr<UIScrollView>& scroll, double seconds) {
    scroll->advanceNaturalFocusScroll(seconds);
  }
};
class UIGestureRecognizerTestHarness {
public:
  static void send(const std::shared_ptr<UIWindow> &window,
                   const std::shared_ptr<UITouch> &touch, UITouchPhase phase,
                   NXPoint point) {
    touch->_window = window;
    touch->_phase = phase;
    touch->_timestamp = Timer();
    touch->updateAbsoluteLocation(point);
    auto event = new_shared<UIEvent>();
    event->_allTouches.insert(touch);
    window->sendEvent(event);
  }
  static std::shared_ptr<UIPressesEvent> beginPress(
      const std::shared_ptr<UIWindow>& window, UIPressType type) {
    auto press = new_shared<UIPress>();
    press->_type = type;
    press->setForWindow(window);
    auto event = std::shared_ptr<UIPressesEvent>(new UIPressesEvent(press));
    window->sendEvent(event);
    return event;
  }
  static void endPress(const std::shared_ptr<UIWindow>& window,
                       const std::shared_ptr<UIPressesEvent>& event) {
    (*event->allPresses().begin())->_phase = UIPressPhase::ended;
    window->sendEvent(event);
  }
  static void routePress(const std::shared_ptr<UIWindow>& window, UIPressType type) {
    endPress(window, beginPress(window, type));
  }
  static std::shared_ptr<UIPress> selectPress() {
    auto press = new_shared<UIPress>();
    press->_type = UIPressType::select;
    return press;
  }
  static void sendPress(const std::shared_ptr<UIWindow> &window,
                        const std::shared_ptr<UICollectionViewCell> &cell,
                        const std::shared_ptr<UIPress> &press,
                        UIPressPhase phase) {
    press->_window = window;
    press->_responder = cell;
    press->_phase = phase;
    auto event = std::shared_ptr<UIPressesEvent>(new UIPressesEvent(press));
    window->sendEvent(event);
  }
};
} // namespace NXKit

namespace {
int failures = 0;
void expect(bool value, const char *message) {
  if (!value) {
    ++failures;
    std::cerr << "FAIL: " << message << '\n';
  }
}
class Cell : public UICollectionViewCell {
public:
  int reused = 0;
  void prepareForReuse() override {
    UICollectionViewCell::prepareForReuse();
    ++reused;
  }
};
void selectionHandleSize() {
  auto surface = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(96, 96));
  auto canvas = surface->getCanvas();
  Internal::SelectionHandles handles;
  handles.color = UIColor::black;
  for (NXFloat height : {10.f, 18.f, 40.f}) {
    handles.edges[0] = {23, 24, 2, height};
    handles.edges[1] = {71, 24, 2, height};
    canvas->clear(SK_ColorTRANSPARENT);
    handles.draw(*canvas, {0, 0, 96, 96}, 1);
    SkPixmap pixels;
    if (!surface->peekPixels(&pixels)) {
      expect(false, "selection handle raster available");
      return;
    }
    for (int i = 0; i < 2; ++i) {
      const int y = i == 0 ? 18 : 30 + int(height);
      int diameter = 0;
      for (int x = 0; x < 96; ++x)
        diameter += SkColorGetA(pixels.getColor(x, y));
      expect(std::abs(diameter / 255.f - 17.f) < .5f,
             "selection circles stay 17 points across at every line height");
    }
  }
}
void multilineSelection() {
  auto view = new_shared<UITextView>();
  view->setFrame({0,0,180,180});
  view->setTextContainerInset({8,12,8,21});
  view->setText("Alpha\n\nBravo\nCharlie");
  const auto left = view->caretRectForPosition({0}).minX();
  const auto right = 180 - 21 - (left - 12);
  auto near = [](NXFloat a, NXFloat b) { return std::abs(a-b) < .1f; };
  for (auto alignment : {NSTextAlignment::left, NSTextAlignment::center}) {
    view->setTextAlignment(alignment);
    auto boxes = view->selectionRectsForRange({{2},{18}});
    expect(boxes.size() == 4 && boxes.front().containsStart && boxes.back().containsEnd &&
           near(boxes.front().rect.minX(), view->caretRectForPosition({2}).minX()) &&
           near(boxes.front().rect.maxX(), right) &&
           near(boxes[1].rect.minX(), left) && near(boxes[1].rect.maxX(), right) &&
           near(boxes[2].rect.minX(), left) && near(boxes[2].rect.maxX(), right) &&
           near(boxes.back().rect.minX(), left) &&
           near(boxes.back().rect.maxX(), view->caretRectForPosition({18}).minX()),
           "cross-line selection fills blank and interior lines within text padding");
  }
  view->setTextAlignment(NSTextAlignment::left);
  view->setText("Alpha\r\n");
  auto tight = view->selectionRectsForRange({{2},{5}});
  auto newline = view->selectionRectsForRange({{5},{7}});
  expect(tight.size() == 1 && newline.size() == 1 &&
         near(tight.front().rect.maxX(), newline.front().rect.minX()) &&
         near(newline.front().rect.maxX(), right), "only a selected CRLF fills trailing space");
  view->setTextAlignment(NSTextAlignment::right);
  view->setText("אבג\nדהו");
  auto rtl = view->selectionRectsForRange({{2},{5}});
  expect(rtl.size() >= 2 && near(rtl.front().rect.minX(), left) &&
         near(rtl.back().rect.maxX(), right), "RTL selection continues toward the left edge");
  view->setTextAlignment(NSTextAlignment::left);
  view->setText("word word word word word word word word word word word word");
  auto wrap = view->selectionRectsForRange({{2},view->endOfDocument()});
  expect(wrap.size() > 1 && near(wrap.front().rect.maxX(), right) &&
         near(wrap.back().rect.maxX(), view->caretRectForPosition(view->endOfDocument()).minX()),
         "soft wrap fills through the text column and stops at the last glyph");
}
void editingPrimitives() {
  multilineSelection();
  selectionHandleSize();
  auto field = new_shared<UITextField>();
  expect(field->inputPresentation() == UITextInputPresentation::automatic, "automatic input by default");
  field->setInputPresentation(UITextInputPresentation::overlay);
  expect(field->resolvedInputPresentation() == UITextInputPresentation::overlay, "explicit overlay");
  field->setInputPresentation(UITextInputPresentation::inline_);
  field->setFrame({0,0,350,48});
  field->setText("Alpha bravo charlie delta");
  auto word = field->tokenizer().rangeEnclosingPosition({8}, UITextGranularity::word, UITextStorageDirection::forward);
  expect(word == UITextRange{{6},{11}}, "native bravo double tap range");
  field->setSelectedTextRange({{6},{19}});
  expect(field->textInRange(field->selectedTextRange()) == "bravo charlie", "expanded word range");
  field->moveCaret(UITextLayoutDirection::left);
  expect(field->selectedTextRange() == UITextRange{{6},{6}}, "left collapses to start");
  field->moveCaret(UITextLayoutDirection::right,true,true);
  expect(field->selectedTextRange() == word, "shift word extends from anchor");
  field->setMarkedText("漢",{{1},{1}});
  expect(field->markedTextRange() == UITextRange{{6},{7}} && field->text()=="Alpha bravo charlie delta", "provisional replacement");
  field->unmarkText();
  expect(field->text()=="Alpha 漢 charlie delta" && !field->markedTextRange(), "composition committed once");
  field->selectAll();
  field->insertText("A\r\n👩🏽‍💻e\u0301");
  expect(field->endOfDocument().offset == 10, "UTF-16 offsets and single-line paste");
  field->deleteBackward();
  expect(field->text()=="A👩🏽‍💻", "delete combining sequence");
  field->moveCaret(UITextLayoutDirection::left);
  expect(field->selectedTextRange()==UITextRange{{1},{1}}, "arrow traverses whole emoji");
  field->deleteForward();
  expect(field->text()=="A", "delete whole emoji");
  field->setSecureTextEntry(true);
  field->selectAll();
  field->cut();
  expect(field->text()=="A", "secure cut blocked");
  auto view = new_shared<UITextView>();
  view->setFrame({0,0,320,160});
  view->setText("Alpha bravo\nSecond line");
  view->layoutIfNeeded();
  auto boxes = view->selectionRectsForRange({{1},{15}});
  expect(boxes.size()>=2 && boxes.front().containsStart && boxes.back().containsEnd, "multiline selection geometry");
  auto caret = view->caretRectForPosition({14});
  expect(view->closestPositionToPoint({caret.minX(),caret.midY()}).offset==14, "second line hit test");
  view->setSelectedTextRange({{14},{14}});
  view->moveCaret(UITextLayoutDirection::up);
  expect(view->selectedTextRange().end.offset<12, "vertical arrow follows layout");
  auto multiline = new_shared<UITextView>();
  multiline->setFrame({0,0,320,160});
  multiline->setText("Alpha 👋");
  auto before = multiline->caretRectForPosition(multiline->endOfDocument());
  auto first = multiline->caretRectForPosition({});
  for (int n=0; n<3; ++n) {
    auto previous = multiline->endOfDocument();
    multiline->insertText("\n");
    auto after = multiline->caretRectForPosition(multiline->endOfDocument());
    auto retained = multiline->caretRectForPosition(previous);
    expect(std::abs(retained.minX()-before.minX())<.5f && std::abs(retained.minY()-before.minY())<.5f,
           "caret before a newline stays on its line");
    expect(std::abs(after.minX()-first.minX())<.5f && after.minY()>before.minY(),
           "return places caret at start of next line");
    before = after;
  }
  multiline->setText("ab\r\n");
  auto crlf = multiline->caretRectForPosition({4});
  expect(crlf.minY()>first.minY() && crlf.minX()==first.minX(), "CRLF starts one empty line");
  multiline->insertText("next");
  expect(multiline->caretRectForPosition({4}).minX()==first.minX(), "line start survives typing");
  view->setEditable(false);
  view->selectAll();
  view->insertText("discard");
  expect(view->text()=="Alpha bravo\nSecond line", "read-only view rejects replacement");
}

void inputVisibility() {
  using Mode = UIScrollViewKeyboardDismissMode;
  auto window = new_shared<UIWindow>();
  window->setFrame({0,0,320,600});
  auto scroll = new_shared<UIScrollView>(NXRect{0,0,320,600});
  auto field = new_shared<UITextField>();
  window->addSubview(scroll);
  scroll->setContentSize({320,1200});
  scroll->addSubview(field);
  field->setFrame({20,470,280,50});
  window->layoutIfNeeded();
  expect(scroll->keyboardDismissMode()==Mode::none,"default keeps keyboard");
  expect(scroll->applyXMLAttribute("keyboardDismissMode","interactiveWithAccessory") &&
         scroll->keyboardDismissMode()==Mode::interactiveWithAccessory,"interactive accessory mode");
  expect(!scroll->applyXMLAttribute("keyboardDismissMode","unknown"),"unknown dismiss mode rejected");
  auto reveal = [&](bool focus) { Internal::revealTextInput(field,{20,10,2,20},200,focus); };
  reveal(true);
  expect(scroll->contentOffset().y==120,"focus reveals entire editor above keyboard");
  reveal(false);
  expect(scroll->contentOffset().y==120,"visible cursor leaves scroll position alone");
  scroll->setContentOffset({0,0},false);
  reveal(false);
  expect(scroll->contentOffset().y==100,"typing moves only enough to reveal caret");
  scroll->setContentInset({20,0,0,0});
  scroll->setContentOffset({0,500},false);
  reveal(false);
  expect(scroll->contentOffset().y==460,"upper edge includes adjusted inset");
  scroll->setContentOffset({0,0},false);
  scroll->setContentSize({320,650});
  reveal(false);
  expect(scroll->contentOffset().y==0,"unreachable caret does not force partial scroll or overscroll");
  scroll->setContentSize({320,1200});
  scroll->setScrollEnabled(false);
  reveal(true);
  expect(scroll->contentOffset().y==0,"disabled scroll view stays put");
  scroll->setScrollEnabled(true);
  auto inner = new_shared<UIScrollView>(NXRect{0,450,320,120});
  inner->setContentSize({320,500});
  scroll->addSubview(inner);
  inner->addSubview(field);
  field->setFrame({20,230,280,50});
  reveal(false);
  expect(inner->contentOffset().y==140 && scroll->contentOffset().y==170,
         "nested scrolling uses the caret's updated window position");
}

void resizePosition() {
  auto plain = new_shared<UIScrollView>(NXRect{0, 0, 300, 600});
  plain->setContentInset({20, 10, 30, 0});
  plain->setContentSize({2000, 10000});
  plain->layoutIfNeeded();
  plain->setContentOffset({990, 4980}, false);
  plain->setFrame({0, 0, 600, 300});
  plain->setContentSize({1600, 5000});
  plain->layoutIfNeeded();
  expect(plain->contentOffset() == NXKit::NXPoint(790, 2480),
         "resize preserves content fractions on both axes including insets");
  plain->setContentSize({1600, 9000});
  plain->layoutIfNeeded();
  expect(plain->contentOffset().y == 2480, "pagination does not shift the viewport");

  auto flow = std::make_shared<UICollectionViewFlowLayout>();
  flow->setMinimumInteritemSpacing(0);
  flow->setMinimumLineSpacing(10);
  flow->setItemSize({100, 200});
  auto grid = new_shared<UICollectionView>(NXRect{0, 0, 300, 600}, flow);
  grid->setContentInset({30, 0, 20, 0});
  using Source = UICollectionViewDiffableDataSource<int, int>;
  auto source = std::make_shared<Source>(grid, [](auto, auto, const int &) {
    return new_shared<Cell>();
  });
  grid->dataSource = source;
  Source::Snapshot snapshot;
  snapshot.appendSections({0});
  std::vector<int> ids;
  for (int i = 0; i < 300; ++i) ids.push_back(i);
  snapshot.appendItems(ids);
  source->apply(snapshot, false);
  grid->layoutIfNeeded();
  grid->setContentOffset({0, 41 * 210 + 50 - 30}, false);
  grid->layoutIfNeeded();
  // Item 123 moves from row 41 to row 24. A flat percentage lands on row 25.
  flow->setItemSize({120, 240});
  grid->setFrame({0, 0, 600, 300});
  grid->layoutIfNeeded();
  expect(grid->contentOffset().y == 24 * 250 + 60 - 30 &&
             grid->cellForItemAtIndexPath({123, 0}),
         "three-to-five column reflow keeps the first visible item one quarter clipped");
  grid->setContentOffset({0, grid->contentSize().height + 20 - 300}, false);
  grid->layoutIfNeeded();
  grid->setFrame({0, 0, 300, 600});
  flow->setItemSize({100, 200});
  grid->layoutIfNeeded();
  expect(grid->contentOffset().y == grid->contentSize().height + 20 - 600,
         "bottom remains pinned after rotation");
  grid->setContentOffset({0, -30}, false);
  grid->layoutIfNeeded();
  grid->setFrame({0, 0, 600, 300});
  grid->layoutIfNeeded();
  expect(grid->contentOffset().y == -30, "top remains pinned after rotation");
}
void collection() {
  auto flow = std::make_shared<UICollectionViewFlowLayout>();
  flow->setItemSize({112, 200});
  flow->setMinimumInteritemSpacing(16);
  flow->setSectionInsetReference(
      UICollectionViewFlowLayoutSectionInsetReference::layoutMargins);
  auto view = new_shared<UICollectionView>(NXRect{0, 0, 402, 300}, flow);
  view->setLayoutMargins({0, 16, 0, 16});
  int created = 0;
  view->registerClass(
      [&] {
        ++created;
        return new_shared<Cell>();
      },
      "Cell");
  using Source = UICollectionViewDiffableDataSource<int, int>;
  auto source =
      std::make_shared<Source>(view, [](auto view, auto path, const int &) {
        return view->dequeueReusableCellWithReuseIdentifier("Cell", path);
      });
  view->dataSource = source;
  Source::Snapshot snapshot;
  snapshot.appendSections({0});
  std::vector<int> ids;
  for (int i = 0; i < 300; ++i)
    ids.push_back(i);
  snapshot.appendItems(ids);
  source->apply(snapshot, false);
  view->layoutIfNeeded();
  expect(view->numberOfItemsInSection(0) == 300, "snapshot item count");
  auto a = flow->layoutAttributesForItemAtIndexPath({0, 0});
  auto b = flow->layoutAttributesForItemAtIndexPath({1, 0});
  auto c = flow->layoutAttributesForItemAtIndexPath({2, 0});
  expect(a && b && c && a->frame.minX() == 16 && b->frame.minX() == 145 &&
             c->frame.minX() == 274,
         "minimum spacing distributes remaining row width");
  expect(view->indexPathsForVisibleItems().size() <= 6 && created <= 12,
         "collection materializes viewport plus bounded prefetch");
  view->setLayoutMargins({8, 16, 8, 16});
  view->layoutIfNeeded();
  expect(flow->layoutAttributesForItemAtIndexPath({0, 0})->frame.minY() == 8,
         "layout-margin reference retains scrolling-axis content margins");
  view->setContentInset({20, 0, 20, 0});
  flow->invalidateLayout();
  view->layoutIfNeeded();
  expect(flow->layoutAttributesForItemAtIndexPath({0, 0})->frame.minY() == 0,
         "adjusted scroll insets are not counted twice as layout margins");
  view->setContentInset({});
  view->setLayoutMargins({0, 16, 0, 16});
  flow->setItemSize({112, 199.92f});
  view->layoutIfNeeded();
  expect(std::abs(flow->layoutAttributesForItemAtIndexPath({0, 0})
                      ->frame.height() - 199.92f) < .001f,
         "explicit flow sizes retain native fractional-point geometry");
  flow->setItemSize({112, 200});
  view->layoutIfNeeded();
  view->selectItemAtIndexPath({0, 0});
  expect(view->cellForItemAtIndexPath({0, 0})->isSelected(),
         "selection reaches visible cell");
  view->setContentOffset({0, 9000}, false);
  view->layoutIfNeeded();
  expect(created <= 18, "distant scroll reuses recycled cells");
  bool reused = false;
  for (auto &child : view->subviews())
    for (auto &cell : child->subviews())
      if (auto test = std::dynamic_pointer_cast<Cell>(cell))
        reused |= test->reused > 0;
  expect(reused, "reuse invokes prepareForReuse");
  Source::Snapshot empty;
  empty.appendSections({0});
  source->apply(empty, false);
  view->layoutIfNeeded();
  expect(view->numberOfItemsInSection(0) == 0 &&
             view->indexPathsForVisibleItems().empty(),
         "empty snapshot removes cells");
  bool rejected = false;
  try {
    empty.appendItems({1, 1});
  } catch (const std::invalid_argument &) {
    rejected = true;
  }
  expect(rejected, "snapshot rejects duplicate identifiers");
  expect(empty.itemIdentifiersInSection(0).empty(),
         "failed append does not partially mutate a snapshot");
  empty.appendSections({1});
  empty.appendItems({1, 2}, 0);
  rejected = false;
  try {
    empty.appendItems({3, 2}, 1);
  } catch (const std::invalid_argument &) {
    rejected = true;
  }
  expect(rejected && empty.itemIdentifiersInSection(1).empty(),
         "a duplicate in another section rolls back the entire append");

  struct Identifier {
    int value;
    bool operator==(const Identifier &) const = default;
  };
  NSDiffableDataSourceSnapshot<int, Identifier> equalityOnly;
  equalityOnly.appendSections({0});
  equalityOnly.appendItems({{1}});
  rejected = false;
  try {
    equalityOnly.appendItems({{2}, {1}});
  } catch (const std::invalid_argument &) {
    rejected = true;
  }
  expect(rejected && equalityOnly.itemIdentifiersInSection(0).size() == 1,
         "equality-only identifiers retain transactional validation");
  bool fail = true;
  auto reentrant =
      std::make_shared<Source>(view, [&](auto view, auto path, const int &) {
        if (fail)
          throw std::runtime_error("provider failure");
        return view->dequeueReusableCellWithReuseIdentifier("Cell", path);
      });
  view->dataSource = reentrant;
  Source::Snapshot one;
  one.appendSections({0});
  one.appendItems({1});
  reentrant->apply(one, false);
  view->setContentOffset({}, false);
  try {
    view->layoutIfNeeded();
  } catch (const std::runtime_error &) {
  }
  fail = false;
  view->setNeedsLayout();
  view->layoutIfNeeded();
  expect(view->cellForItemAtIndexPath({0, 0}) != nullptr,
         "provider exception does not poison layout guard");
}
void appendKeepsVisibleCells() {
  auto flow = std::make_shared<UICollectionViewFlowLayout>();
  flow->setItemSize({100, 40});
  auto view = new_shared<UICollectionView>(NXRect{0, 0, 105, 300}, flow);
  view->registerClass([] { return new_shared<Cell>(); }, "Cell");
  struct Source : UICollectionViewDiffableDataSource<int, int> {
    using UICollectionViewDiffableDataSource::UICollectionViewDiffableDataSource;
    using UICollectionViewDiffableDataSource::appendItemsToLastSection;
  };
  auto source = std::make_shared<Source>(view, [](auto view, auto path, const int &) {
    return view->dequeueReusableCellWithReuseIdentifier("Cell", path);
  });
  view->dataSource = source;
  Source::Snapshot snapshot;
  snapshot.appendSections({0});
  snapshot.appendItems({1, 2});
  source->apply(std::move(snapshot), false);
  view->layoutIfNeeded();
  auto first = view->cellForItemAtIndexPath({0, 0});
  view->selectItemAtIndexPath({0, 0});
  const auto originalHeight = view->contentSize().height;
  source->appendItemsToLastSection({3, 4});
  view->layoutIfNeeded();
  expect(first && view->cellForItemAtIndexPath({0, 0}) == first &&
             first->isSelected() && view->contentSize().height > originalHeight &&
             view->cellForItemAtIndexPath({3, 0}),
         "appending flat snapshot items preserves mounted cells and selection");
}
void collectionUpdates() {
  struct Data : UICollectionViewDataSource {
    std::vector<int> counts{4, 1};
    int calls = 0;
    int numberOfSectionsInCollectionView(
        const std::shared_ptr<UICollectionView> &) override {
      return counts.size();
    }
    int collectionViewNumberOfItemsInSection(
        const std::shared_ptr<UICollectionView> &, int s) override {
      return counts.at(s);
    }
    std::shared_ptr<UICollectionViewCell> collectionViewCellForItemAtIndexPath(
        const std::shared_ptr<UICollectionView> &view,
        IndexPath path) override {
      ++calls;
      return view->dequeueReusableCellWithReuseIdentifier("Cell", path);
    }
  };
  auto window = new_shared<UIWindow>();
  window->setFrame({0, 0, 320, 640});
  auto controller = new_shared<UIViewController>();
  window->setRootViewController(controller);
  auto flow = std::make_shared<UICollectionViewFlowLayout>();
  flow->setItemSize({300, 60});
  auto list = new_shared<UICollectionView>(NXRect{0, 0, 320, 580}, flow);
  list->registerClass([] { return new_shared<Cell>(); }, "Cell");
  auto data = std::make_shared<Data>();
  list->dataSource = data;
  controller->view()->addSubview(list);
  controller->view()->setFrame(window->bounds());
  window->addSubview(controller->view());
  window->layoutIfNeeded();
  auto cell = [&](int i, int s = 0) {
    return list->cellForItemAtIndexPath({i, s});
  };
  auto a = cell(0), b = cell(1), c = cell(2), d = cell(3), e = cell(0, 1);
  list->selectItemAtIndexPath({1, 0});
  int completions = 0;
  auto done = [&](bool ok) {
    expect(ok, "batch completed normally");
    ++completions;
  };
  list->performBatchUpdates(
      [&] {
        data->counts = {3, 2};
        list->insertItemsAtIndexPaths({{1, 0}});
        list->performBatchUpdates(
            [&] {
              list->moveItemAtIndexPath({1, 0}, {1, 1});
              list->deleteItemsAtIndexPaths({{0, 0}});
            },
            done);
      },
      done);
  expect(cell(0) == c && cell(2) == d && cell(0, 1) == e && cell(1, 1) == b &&
             b->isSelected() &&
             list->indexPathsForSelectedItems() ==
                 std::vector<IndexPath>{{1, 1}},
         "mixed batch maps old sources and new destinations across sections");
  expect(a->superview().lock() && a != cell(1) &&
             !a->hitTest({1, 1}, nullptr) && !completions &&
             a->layer()->presentation() && b->layer()->presentation() &&
             cell(1)->layer()->presentation(),
         "outgoing cell is inert, retained and animated alongside survivors "
         "and inserts");
  UIView::completePendingAnimations();
  expect(!a->superview().lock() && completions == 2 &&
             !b->layer()->presentation(),
         "both completions follow retirement of the outgoing cell");
  auto calls = data->calls;
  list->reconfigureItemsAtIndexPaths({{1, 1}});
  expect(data->calls == calls + 1 && cell(1, 1) == b &&
             std::static_pointer_cast<Cell>(b)->reused == 0,
         "reconfigure revisits the provider in place without reuse");
  list->reloadItemsAtIndexPaths({{1, 1}});
  expect(cell(1, 1) != b && cell(1, 1)->isSelected() && b->superview().lock(),
         "reload replaces the cell while preserving selection");
  UIView::completePendingAnimations();
  int interrupted = 0;
  list->performBatchUpdates([&] { list->moveItemAtIndexPath({0, 0}, {2, 0}); },
                            [&](bool ok) {
                              if (!ok)
                                ++interrupted;
                            });
  list->performBatchUpdates([&] {
    data->counts = {2, 3};
    list->moveSection(1, 0);
  });
  expect(interrupted == 1 && cell(2, 1) == c && cell(0) == e,
         "a new update interrupts the old group once");
  UIView::completePendingAnimations();
  UIView::performWithoutAnimation([&] {
    data->counts = {1, 2, 3};
    list->insertSections({0});
    expect(cell(2, 2) == c && !c->layer()->presentation(),
           "disabled animations update synchronously");
    data->counts = {2, 3};
    list->deleteSections({0});
    data->counts = {1, 3};
    list->reloadSections({0});
    expect(cell(0) != e && cell(2, 1) == c,
           "section reload only replaces the requested section");
  });
  bool rejected = false;
  try {
    list->deleteItemsAtIndexPaths({{0, 1}});
  } catch (const std::invalid_argument &) {
    rejected = true;
  }
  expect(rejected && cell(2, 1) == c,
         "unbalanced batch leaves mounted state intact");

  using Source = UICollectionViewDiffableDataSource<int, int>;
  auto source = std::make_shared<Source>(list, [](auto v, auto p, int) {
    return v->dequeueReusableCellWithReuseIdentifier("Cell", p);
  });
  list->dataSource = source;
  Source::Snapshot s;
  s.appendSections({1, 2});
  s.appendItems({1, 2, 3}, 1);
  s.appendItems({4}, 2);
  source->apply(s, false);
  window->layoutIfNeeded();
  a = cell(0);
  b = cell(1);
  c = cell(2);
  d = cell(0, 1);
  list->selectItemAtIndexPath({1, 0});
  s.deleteItems({1});
  s.moveItemAfterItem(2, 4);
  s.insertItemsBeforeItem({5}, 3);
  s.reloadItems({3});
  s.reconfigureItems({4});
  bool finished = false;
  source->apply(s, true, [&] { finished = true; });
  expect(!finished && cell(1, 1) == b && b->isSelected() && cell(1) != c &&
             cell(0, 1) == d && a->superview().lock(),
         "diffable mixed changes use the same presentation path");
  UIView::completePendingAnimations();
  expect(finished && !a->superview().lock(),
         "diffable completion runs after deletion");
  s = source->snapshot();
  s.moveSectionBeforeSection(2, 1);
  source->apply(s, false);
  expect(cell(1) == b && !b->layer()->presentation(),
         "nonanimated diff still preserves identity");
  std::vector<int> tail;
  for (int i = 10; i < 80; ++i)
    tail.push_back(i);
  s.appendItems(tail, 2);
  source->apply(s, false);
  const auto start = b->layer()->position();
  s.moveItemAfterItem(2, 79);
  source->apply(s);
  expect(cell(71) == b && b->layer()->presentation(),
         "a move beyond prefetch retains its source");
  b->layer()->animateAt(Timer());
  b->layer()->animateAt(Timer(90));
  auto mid = b->layer()->presentationOrSelf()->position();
  expect(mid.y > start.y && mid.y < b->layer()->position().y,
         "an in-flight row has intermediate presentation geometry");
  UIView::completePendingAnimations();
  window->layoutIfNeeded();
  expect(!cell(71) && !b->superview().lock(),
         "a distant move reenters normal virtualization on completion");
}

void directionalCollectionFocus() {
  auto window = new_shared<UIWindow>();
  window->setFrame({0, 0, 340, 250});
  auto controller = new_shared<UIViewController>();
  window->setRootViewController(controller);
  auto root = controller->view();
  auto flow = std::make_shared<UICollectionViewFlowLayout>();
  flow->setItemSize({90, 60});
  auto list = new_shared<UICollectionView>(NXRect{0, 45, 340, 153}, flow);
  list->setRemembersLastFocusedIndexPath(true);
  auto toolbar = new_shared<UIControl>(NXRect{0, 206, 80, 36});
  auto header = new_shared<UIControl>(NXRect{0, 0, 80, 36});
  auto hidden = new_shared<UIView>(NXRect{90, 0, 80, 36});
  hidden->addSubview(new_shared<UIControl>(NXRect{0, 0, 80, 36}));
  hidden->setHidden(true);
  root->addSubview(toolbar);
  root->addSubview(list);
  root->addSubview(hidden);
  root->addSubview(header);
  int activates = 0;
  header->addAction(UIAction("Header", [&] { ++activates; }), UIControlEvent::primaryActionTriggered);
  list->registerClass([] { return new_shared<Cell>(); }, "Cell");
  using Source = UICollectionViewDiffableDataSource<int, int>;
  auto source = std::make_shared<Source>(list, [](auto view, auto path, const int &) {
    return view->dequeueReusableCellWithReuseIdentifier("Cell", path);
  });
  struct Delegate : UICollectionViewDelegate {
    int selections = 0, updates = 0;
    bool veto = false;
    std::optional<bool> collectionViewCanFocusItemAtIndexPath(const std::shared_ptr<UICollectionView> &, IndexPath path) override {
      if (path.item() == 1) return false;
      return {};
    }
    void collectionViewDidSelectItemAtIndexPath(const std::shared_ptr<UICollectionView> &, IndexPath) override {
      ++selections;
    }
    bool collectionViewShouldUpdateFocusInContext(const std::shared_ptr<UICollectionView> &,
                                                const UICollectionViewFocusUpdateContext &) override {
      return !veto;
    }
    void collectionViewDidUpdateFocusInContext(const std::shared_ptr<UICollectionView> &,
                                             const UICollectionViewFocusUpdateContext &,
                                             UIFocusAnimationCoordinator *) override { ++updates; }
  };
  auto delegate = std::make_shared<Delegate>();
  list->delegate = delegate;
  list->dataSource = source;
  Source::Snapshot snapshot;
  snapshot.appendSections({0});
  std::vector<int> items(60);
  for (int i = 0; i < int(items.size()); ++i) items[i] = i;
  snapshot.appendItems(items);
  source->apply(snapshot, false);
  root->setFrame(window->bounds());
  window->addSubview(root);
  window->layoutIfNeeded();
  window->updateFocus();
  auto press = [&](UIPressType type) { UIGestureRecognizerTestHarness::routePress(window, type); };
  auto focused = [&] { return window->focusSystem()->focusedItem().lock(); };
  window->focusSystem()->requestFocusUpdate(header);
  press(UIPressType::select);
  expect(activates == 1, "select press delivers the action once");
  press(UIPressType::rightArrow);
  expect(focused() == header, "a hidden branch is excluded from directional search");
  press(UIPressType::downArrow);
  expect(focused() == list->cellForItemAtIndexPath({0, 0}), "down enters the grid in the same column");
  const auto updates = delegate->updates;
  press(UIPressType::rightArrow);
  expect(focused() == list->cellForItemAtIndexPath({2, 0}), "right traverses grid columns and skips an ineligible cell");
  expect(delegate->updates == updates + 1 && delegate->selections == 0, "one focus update, with no selection");
  delegate->veto = true;
  press(UIPressType::downArrow);
  expect(focused() == list->cellForItemAtIndexPath({2, 0}), "the collection delegate can veto a move");
  delegate->veto = false;
  press(UIPressType::select);
  expect(delegate->selections == 1, "select explicitly activates the focused cell");
  auto before = list->cellForItemAtIndexPath({2, 0});
  source->applySnapshotUsingReloadData(snapshot);
  window->layoutIfNeeded();
  expect(focused() == list->cellForItemAtIndexPath({2, 0}) && focused() != before,
         "reloading data keeps the path, without focusing the recycled cell");
  const auto contentSize = list->contentSize();
  const auto retainedCell = list->cellForItemAtIndexPath({8, 0});
  const auto cellFrame = retainedCell->frame();
  const auto start = list->contentOffset();
  for (int i = 0; i < 4; ++i) press(UIPressType::downArrow);
  expect(list->contentOffset() == start, "directional focus does not jump to its scroll destination");
  auto animation = UIScrollViewPhysicsTestHarness::focusTimer(list);
  UIScrollViewPhysicsTestHarness::step(animation, .06);
  const auto intermediate = list->contentOffset();
  expect(intermediate.y > start.y, "focus scrolling advances through an intermediate viewport");
  window->layoutIfNeeded();
  expect(list->contentOffset() == intermediate, "collection layout preserves the intermediate viewport");
  press(UIPressType::downArrow);
  expect(list->contentOffset() == intermediate, "rapid directional moves retarget from the current scroll offset");
  UIScrollViewPhysicsTestHarness::step(animation, .24);
  expect(list->contentOffset() == intermediate, "a replaced focus timer cannot move the viewport");
  UIScrollViewPhysicsTestHarness::step(UIScrollViewPhysicsTestHarness::focusTimer(list), .24);
  window->layoutIfNeeded();
  expect(list->contentOffset().y > 150 && focused() == list->cellForItemAtIndexPath({17, 0}),
         "directional focus reveals virtualized rows and keeps the column");
  expect(list->contentSize() == contentSize && list->cellForItemAtIndexPath({8, 0}) == retainedCell
             && retainedCell->frame() == cellFrame,
         "moving collection focus preserves content size and cell frames");
  window->focusSystem()->requestFocusUpdate(toolbar);
  press(UIPressType::upArrow);
  expect(focused() == list->cellForItemAtIndexPath({17, 0}), "returning to a collection restores its remembered path");
  list->setAllowsFocus(false);
  const auto lastCell = list->cellForItemAtIndexPath({17, 0});
  expect(lastCell && !lastCell->canBecomeFocused(), "collection opt-out disables cell focus");

  window->focusSystem()->requestFocusUpdate(toolbar);
  auto modal = new_shared<UIViewController>();
  auto modalControl = new_shared<UIControl>(NXRect{30, 30, 100, 50});
  modal->view()->addSubview(modalControl);
  controller->present(modal, false);
  expect(focused() == modalControl, "modal presentation contains focus");
  modal->dismiss(false);
  expect(focused() == toolbar, "modal dismissal restores the previous focused item");
}
void naturalCollectionFocus() {
  const auto window = new_shared<UIWindow>();
  const auto controller = new_shared<UIViewController>();
  window->setRootViewController(controller);
  window->setFrame({0, 0, 300, 180});
  const auto root = controller->view();
  root->setFrame(window->bounds());
  window->addSubview(root);
  const auto flow = std::make_shared<UICollectionViewFlowLayout>();
  flow->setItemSize({300, 60});
  const auto list = new_shared<UICollectionView>(window->bounds(), flow);
  list->setFocusTrackingMode(UIScrollViewFocusTrackingMode::natural);
  list->setContentInsetAdjustmentBehavior(UIScrollViewContentInsetAdjustmentBehavior::never);
  root->addSubview(list);
  list->registerClass([] { return new_shared<Cell>(); }, "row");
  using Source = UICollectionViewDiffableDataSource<int, int>;
  const auto source = std::make_shared<Source>(list, [](auto collection, auto path, const int&) {
    return collection->dequeueReusableCellWithReuseIdentifier("row", path);
  });
  struct Delegate final : UICollectionViewDelegate {
    std::optional<bool> collectionViewCanFocusItemAtIndexPath(
        const std::shared_ptr<UICollectionView>&, IndexPath path) override {
      return path.item() == 0 || path.item() == 15;
    }
  };
  const auto delegate = std::make_shared<Delegate>();
  list->dataSource = source;
  list->delegate = delegate;
  Source::Snapshot snapshot;
  snapshot.appendSections({0});
  std::vector<int> items(30);
  for (int i = 0; i < int(items.size()); ++i) items[i] = i;
  snapshot.appendItems(std::move(items));
  source->apply(std::move(snapshot), false);
  window->layoutIfNeeded();
  window->updateFocus();
  const auto focused = [&] { return window->focusSystem()->focusedItem().lock(); };
  const auto begin = [&](UIPressType type) { return UIGestureRecognizerTestHarness::beginPress(window, type); };
  const auto end = [&](const auto& event) { UIGestureRecognizerTestHarness::endPress(window, event); };
  const auto advance = [&](double seconds) {
    UIScrollViewFocusTestHarness::advance(list, seconds);
    window->layoutIfNeeded();
  };
  expect(focused() == list->cellForItemAtIndexPath({0, 0}) && !list->cellForItemAtIndexPath({15, 0}),
         "the next focusable cell starts beyond the prefetch range");
  const auto down = begin(UIPressType::downArrow);
  advance(.12);
  expect(list->contentOffset().y > 115 && list->contentOffset().y < 125 && focused() == list,
         "a held direction scrolls gradually across passive rows");
  for (int i = 0; i < 80 && focused() == list; ++i) advance(1.0 / 60);
  const auto nextCell = list->cellForItemAtIndexPath({15, 0});
  expect(nextCell && focused() == nextCell, "a newly mounted cell receives focus as it becomes visible");
  const auto handoff = list->contentOffset();
  advance(.1);
  expect(list->contentOffset() == handoff, "the current scroll stops when focus reaches a cell");
  end(down);

  const auto towardBottom = begin(UIPressType::downArrow);
  for (int i = 0; i < 120; ++i) advance(1.0 / 60);
  const auto bottom = list->contentOffset();
  expect(std::abs(bottom.y - (list->contentSize().height - list->bounds().height())) < 1.f && focused() == list,
         "a passive tail scrolls to the bottom limit");
  end(towardBottom);
  const auto up = begin(UIPressType::upArrow);
  advance(.10);
  expect(list->contentOffset().y < bottom.y, "the scroll can reverse from the bottom");
  end(up);
  const auto released = list->contentOffset();
  advance(.1);
  expect(list->contentOffset() == released, "releasing the direction stops the scroll");
}
void embeddedCollectionFocus() {
  const auto window = new_shared<UIWindow>();
  const auto controller = new_shared<UIViewController>();
  const auto root = controller->view();
  window->setRootViewController(controller);
  window->setFrame({0, 0, 300, 240});
  root->setFrame(window->bounds());
  window->addSubview(root);
  const auto flow = std::make_shared<UICollectionViewFlowLayout>();
  flow->setItemSize({300, 50});
  const auto list = new_shared<UICollectionView>(window->bounds(), flow);
  root->addSubview(list);
  const auto firstTag = new_shared<UIControl>(NXRect{90, 5, 65, 40});
  const auto nextTag = new_shared<UIControl>(NXRect{166, 5, 65, 40});
  int tagActivations = 0;
  nextTag->addAction(UIAction("Tag", [&] { ++tagActivations; }), UIControlEvent::primaryActionTriggered);
  list->registerClass([] { return new_shared<Cell>(); }, "row");
  list->registerClass([&] {
    const auto row = new_shared<Cell>();
    row->contentView()->addSubview(firstTag);
    row->contentView()->addSubview(nextTag);
    return row;
  }, "tags");
  using Source = UICollectionViewDiffableDataSource<int, int>;
  const auto source = std::make_shared<Source>(list, [](auto collection, auto path, const int& item) {
    return collection->dequeueReusableCellWithReuseIdentifier(item == 2 ? "tags" : "row", path);
  });
  struct Delegate final : UICollectionViewDelegate {
    std::optional<bool> collectionViewCanFocusItemAtIndexPath(
        const std::shared_ptr<UICollectionView>&, IndexPath path) override {
      return path.item() == 0 || path.item() == 3;
    }
  };
  const auto delegate = std::make_shared<Delegate>();
  list->dataSource = source;
  list->delegate = delegate;
  Source::Snapshot snapshot;
  snapshot.appendSections({0});
  snapshot.appendItems({0, 1, 2, 3});
  source->apply(std::move(snapshot), false);
  window->layoutIfNeeded();
  window->focusSystem()->requestFocusUpdate(list->cellForItemAtIndexPath({0, 0}));
  const auto press = [&](UIPressType type) { UIGestureRecognizerTestHarness::routePress(window, type); };
  const auto focused = [&] { return window->focusSystem()->focusedItem().lock(); };
  press(UIPressType::downArrow);
  expect(focused() == firstTag, "Down skips read-only text and enters the tag's button instead of its row");
  press(UIPressType::rightArrow);
  expect(focused() == nextTag, "Right moves between embedded tag buttons");
  press(UIPressType::select);
  expect(tagActivations == 1, "Confirm activates the focused tag");
  press(UIPressType::downArrow);
  expect(focused() == list->cellForItemAtIndexPath({3, 0}), "Down leaves the tag row for the next eligible item");
}
void images() {
  auto surface = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(600, 900));
  auto image = std::make_shared<UIImage>(
      std::make_shared<NXKit::CGImage>(surface->makeImageSnapshot()), 1);
  auto view = new_shared<UIImageView>(NXRect{4, 5, 112, 158});
  auto frame = view->frame();
  auto bounds = view->bounds();
  view->setImage(image);
  expect(view->frame() == frame && view->bounds() == bounds,
         "assigning image preserves existing view geometry");
  view->setImage(nullptr);
  expect(view->frame() == frame, "clearing image preserves frame");
  auto initialized = new_shared<UIImageView>(image);
  expect(initialized->bounds().size == image->size(),
         "init(image) starts at intrinsic image size");
}
void routedSelection() {
  auto window = new_shared<UIWindow>();
  window->setFrame({0, 0, 402, 300});
  auto flow = std::make_shared<UICollectionViewFlowLayout>();
  flow->setItemSize({100, 100});
  auto view = new_shared<UICollectionView>(NXRect{0, 0, 402, 300}, flow);
  window->addSubview(view);
  using Source = UICollectionViewDiffableDataSource<int, int>;
  view->registerClass([] { return new_shared<UICollectionViewCell>(); },
                      "Cell");
  auto source = std::make_shared<Source>(view, [](auto c, auto p, const int &) {
    return c->dequeueReusableCellWithReuseIdentifier("Cell", p);
  });
  view->dataSource = source;
  class Observer : public UICollectionViewDelegate {
  public:
    int selected = 0;
    void collectionViewDidSelectItemAtIndexPath(
        const std::shared_ptr<UICollectionView> &, IndexPath) override {
      ++selected;
    }
  };
  auto observer = std::make_shared<Observer>();
  view->delegate = observer;
  Source::Snapshot snapshot;
  snapshot.appendSections({0});
  std::vector<int> ids;
  for (int i = 0; i < 100; ++i)
    ids.push_back(i);
  snapshot.appendItems(ids);
  source->apply(snapshot, false);
  window->layoutIfNeeded();
  auto tap = new_shared<UITouch>(10001, NXKit::NXPoint{50, 50}, Timer());
  UIGestureRecognizerTestHarness::send(window, tap, UITouchPhase::began,
                                       {50, 50});
  UIGestureRecognizerTestHarness::send(window, tap, UITouchPhase::ended,
                                       {50, 50});
  expect(observer->selected == 1,
         "routed tap selects a collection cell exactly once");
  auto drag = new_shared<UITouch>(10002, NXKit::NXPoint{50, 90}, Timer());
  UIGestureRecognizerTestHarness::send(window, drag, UITouchPhase::began,
                                       {50, 90});
  UIGestureRecognizerTestHarness::send(window, drag, UITouchPhase::moved,
                                       {50, 10});
  UIGestureRecognizerTestHarness::send(window, drag, UITouchPhase::ended,
                                       {50, 10});
  expect(observer->selected == 1,
         "scroll drag cancels collection cell activation");
}
class HighlightObserver : public UICollectionViewDelegate {
public:
  bool allowHighlight = true, allowSelect = true;
  int highlightQueries = 0, highlights = 0, unhighlights = 0;
  int selectQueries = 0, selections = 0;
  std::function<void(const std::shared_ptr<UICollectionView> &)>
      onHighlightQuery;
  std::function<void(const std::shared_ptr<UICollectionView> &)> onHighlight;
  bool collectionViewShouldHighlightItemAtIndexPath(
      const std::shared_ptr<UICollectionView> &view, IndexPath) override {
    ++highlightQueries;
    if (onHighlightQuery)
      onHighlightQuery(view);
    return allowHighlight;
  }
  void collectionViewDidHighlightItemAtIndexPath(
      const std::shared_ptr<UICollectionView> &view, IndexPath) override {
    ++highlights;
    if (onHighlight)
      onHighlight(view);
  }
  void collectionViewDidUnhighlightItemAtIndexPath(
      const std::shared_ptr<UICollectionView> &, IndexPath) override {
    ++unhighlights;
  }
  bool collectionViewShouldSelectItemAtIndexPath(
      const std::shared_ptr<UICollectionView> &, IndexPath) override {
    ++selectQueries;
    return allowSelect;
  }
  void collectionViewDidSelectItemAtIndexPath(
      const std::shared_ptr<UICollectionView> &, IndexPath) override {
    ++selections;
  }
};
struct HighlightFixture {
  using Source = UICollectionViewDiffableDataSource<int, int>;
  std::shared_ptr<UIWindow> window = new_shared<UIWindow>();
  std::shared_ptr<UICollectionView> view;
  std::shared_ptr<Source> source;
  std::shared_ptr<HighlightObserver> observer =
      std::make_shared<HighlightObserver>();
  HighlightFixture() {
    window->setFrame({0, 0, 402, 300});
    auto flow = std::make_shared<UICollectionViewFlowLayout>();
    flow->setItemSize({100, 100});
    view = new_shared<UICollectionView>(NXRect{0, 0, 402, 300}, flow);
    window->addSubview(view);
    view->registerClass([] { return new_shared<UICollectionViewCell>(); },
                        "Cell");
    source = std::make_shared<Source>(view, [](auto collection, auto path,
                                               const int &) {
      return collection->dequeueReusableCellWithReuseIdentifier("Cell", path);
    });
    view->dataSource = source;
    view->delegate = observer;
    Source::Snapshot snapshot;
    snapshot.appendSections({0});
    snapshot.appendItems({0});
    source->apply(snapshot, false);
    window->layoutIfNeeded();
  }
  std::shared_ptr<UICollectionViewCell> cell() {
    return view->cellForItemAtIndexPath({0, 0});
  }
  std::shared_ptr<UITouch> begin(unsigned long id = 11000,
                                 NXKit::NXPoint point = {50, 50}) {
    auto touch = new_shared<UITouch>(id, point, Timer());
    UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::began,
                                         point);
    return touch;
  }
  void end(const std::shared_ptr<UITouch> &touch, NXKit::NXPoint point = {50, 50}) {
    UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::ended,
                                         point);
  }
};
void collectionHighlighting() {
  {
    HighlightFixture f;
    auto cell = f.cell();
    cell->setHighlighted(true);
    cell->setHighlighted(false);
    expect(f.observer->highlightQueries == 0 && f.observer->highlights == 0 &&
               f.observer->unhighlights == 0,
           "programmatic highlighting does not notify collection delegate");
    auto touch = f.begin();
    expect(cell->isHighlighted() && f.observer->highlightQueries == 1 &&
               f.observer->highlights == 1 && f.observer->selectQueries == 0,
           "contact begins delegate-approved highlighting before selection");
    f.end(touch);
    expect(!cell->isHighlighted() && f.observer->unhighlights == 1 &&
               f.observer->selectQueries == 1 && f.observer->selections == 1,
           "completed tap unhighlights and selects exactly once");
  }
  {
    HighlightFixture f;
    f.observer->allowHighlight = false;
    auto touch = f.begin();
    expect(!f.cell()->isHighlighted(),
           "highlight veto leaves the cell unhighlighted");
    f.end(touch);
    expect(f.observer->highlightQueries == 1 && f.observer->highlights == 0 &&
               f.observer->unhighlights == 0 &&
               f.observer->selectQueries == 0 && f.observer->selections == 0,
           "highlight veto skips the entire user selection process");
  }
  {
    HighlightFixture f;
    f.observer->allowSelect = false;
    auto touch = f.begin();
    expect(f.cell()->isHighlighted(),
           "selection veto still permits highlighting");
    f.end(touch);
    expect(f.observer->highlights == 1 && f.observer->unhighlights == 1 &&
               f.observer->selectQueries == 1 && f.observer->selections == 0,
           "selection and highlighting have separate delegate hooks");
  }
  {
    HighlightFixture f;
    auto touch = f.begin();
    UIGestureRecognizerTestHarness::send(f.window, touch,
                                         UITouchPhase::cancelled, {50, 50});
    expect(!f.cell()->isHighlighted() && f.observer->unhighlights == 1 &&
               f.observer->selectQueries == 0,
           "cancelled contact pairs unhighlight without selection");
    auto drag = f.begin(11001);
    UIGestureRecognizerTestHarness::send(f.window, drag, UITouchPhase::moved,
                                         {50, 20});
    f.end(drag, {50, 20});
    expect(!f.cell()->isHighlighted() && f.observer->unhighlights == 2 &&
               f.observer->selections == 0,
           "scroll recognition ends highlighting without activation");
  }
  {
    HighlightFixture f;
    auto oldCell = f.cell();
    auto touch = f.begin();
    f.view->reloadData();
    expect(!oldCell->isHighlighted() && f.observer->unhighlights == 1,
           "reload ends active highlighting before reuse");
    f.window->layoutIfNeeded();
    expect(f.cell() == oldCell,
           "reload exercises reuse of the highlighted cell");
    f.end(touch);
    expect(f.observer->selections == 0 && !f.cell()->isHighlighted() &&
               f.observer->unhighlights == 1,
           "old contact cannot activate the reused cell");
    auto next = f.begin(11002);
    f.end(next);
    expect(f.observer->selections == 1 && f.observer->unhighlights == 2,
           "reused cell accepts a fresh interaction");
  }
  {
    HighlightFixture f;
    f.observer->onHighlightQuery = [](auto view) { view->reloadData(); };
    auto touch = f.begin();
    f.window->layoutIfNeeded();
    f.end(touch);
    expect(f.observer->highlights == 0 && f.observer->unhighlights == 0 &&
               f.observer->selections == 0,
           "reload from shouldHighlight does not highlight a replacement cell");
  }
  {
    HighlightFixture f;
    auto cell = f.cell();
    f.observer->onHighlight = [cell](auto) { cell->removeFromSuperview(); };
    auto touch = f.begin();
    f.end(touch);
    expect(!cell->isHighlighted() && f.observer->highlights == 1 &&
               f.observer->unhighlights == 1 && f.observer->selections == 0,
           "removal from didHighlight balances callbacks and blocks stale "
           "selection");
  }
}
void embeddedCollectionControls() {
  HighlightFixture f;
  auto control = new_shared<UIControl>(NXRect{10, 10, 70, 70});
  auto nestedHit = new_shared<UIView>(NXRect{0, 0, 70, 70});
  control->addSubview(nestedHit);
  f.cell()->contentView()->addSubview(control);
  int actions = 0;
  control->addAction(UIAction("", [&] { ++actions; }),
                     UIControlEvent::touchUpInside);
  auto touch = f.begin(12000, {30, 30});
  f.end(touch, {30, 30});
  expect(actions == 1 && f.observer->highlightQueries == 0 &&
             f.observer->selectQueries == 0 && f.observer->selections == 0,
         "nested child control owns its tap without cell highlighting or "
         "selection");
}
void collectionControllerHighlighting() {
  HighlightFixture f;
  auto cell = f.cell();
  auto press = UIGestureRecognizerTestHarness::selectPress();
  UIGestureRecognizerTestHarness::sendPress(f.window, cell, press,
                                            UIPressPhase::began);
  expect(cell->isHighlighted() && f.observer->highlights == 1,
         "controller select begins approved cell highlighting");
  UIGestureRecognizerTestHarness::sendPress(f.window, cell, press,
                                            UIPressPhase::ended);
  expect(!cell->isHighlighted() && f.observer->selections == 1 &&
             f.observer->unhighlights == 1,
         "controller select completes once without a competing cell gesture");
  f.observer->allowHighlight = false;
  press = UIGestureRecognizerTestHarness::selectPress();
  UIGestureRecognizerTestHarness::sendPress(f.window, cell, press,
                                            UIPressPhase::began);
  UIGestureRecognizerTestHarness::sendPress(f.window, cell, press,
                                            UIPressPhase::ended);
  expect(!cell->isHighlighted() && f.observer->highlightQueries == 2 &&
             f.observer->selectQueries == 1 && f.observer->selections == 1,
         "controller highlight veto also skips selection");
  f.observer->allowHighlight = true;
  press = UIGestureRecognizerTestHarness::selectPress();
  UIGestureRecognizerTestHarness::sendPress(f.window, cell, press,
                                            UIPressPhase::began);
  UIGestureRecognizerTestHarness::sendPress(f.window, cell, press,
                                            UIPressPhase::cancelled);
  expect(!cell->isHighlighted() && f.observer->unhighlights == 2 &&
             f.observer->selections == 1,
         "controller cancellation clears highlighting without selection");
  press = UIGestureRecognizerTestHarness::selectPress();
  UIGestureRecognizerTestHarness::sendPress(f.window, cell, press,
                                            UIPressPhase::began);
  cell->removeFromSuperview();
  UIGestureRecognizerTestHarness::sendPress(f.window, cell, press,
                                            UIPressPhase::ended);
  expect(!cell->isHighlighted() && f.observer->unhighlights == 3 &&
             f.observer->selections == 1,
         "removed controller target cannot remain highlighted or activate");
}
void margins() {
  auto ordinary = new_shared<UIView>();
  expect(ordinary->layoutMargins() == UIEdgeInsets{8, 8, 8, 8},
         "ordinary views default to eight-point margins");
  auto parent = new_shared<UIView>(NXRect{0, 0, 370, 100});
  parent->setLayoutMargins({0, 16, 0, 16});
  parent->setInsetsLayoutMarginsFromSafeArea(false);
  expect(
      parent->layoutMargins().left == 16,
      "layoutMargins getter resolves a just-set value without a layout pass");
  auto child = new_shared<UIView>(NXRect{0, 0, 340, 100});
  child->setLayoutMargins({0, 8, 0, 8});
  child->setInsetsLayoutMarginsFromSafeArea(false);
  child->setPreservesSuperviewLayoutMargins(true);
  parent->addSubview(child);
  parent->layoutIfNeeded();
  expect(child->layoutMargins().left == 16 && child->layoutMargins().right == 8,
         "inherited margins are minima reduced by child edge distance");
  auto guide = child->layoutMarginsGuide();
  expect(guide->layoutFrame() == NXRect{16, 0, 316, 100},
         "margin guide reads current built-in geometry");
  child->setFrame({20, 0, 330, 100});
  parent->layoutIfNeeded();
  expect(child->layoutMargins().left == 8 && child->layoutMargins().right == 8,
         "repositioning a child recomputes inherited margins");
  expect(guide->layoutFrame() == NXRect{8, 0, 314, 100},
         "retained guide follows frame/margin changes");
}
void explicitInsets() {
  auto scroll = new_shared<UIScrollView>(NXRect{0, 0, 370, 54});
  scroll->setContentInsetAdjustmentBehavior(
      UIScrollViewContentInsetAdjustmentBehavior::never);
  scroll->setContentSize({470, 54});
  scroll->setContentInset({0, 16, 0, 16});
  expect(scroll->contentOffset().x == -16,
         "setting explicit leading inset preserves the initial leading rest "
         "position");
  scroll->setContentOffset({20, 0}, false);
  scroll->setContentInset({0, 24, 0, 24});
  expect(scroll->contentOffset().x == 20,
         "changing inset preserves an independently scrolled viewport");
}
void paragraphs() {
  auto label = new_shared<UILabel>();
  label->setNumberOfLines(0);
  UITextAttributes attrs;
  attrs.fontSize = 17;
  label->setAttributedText(NSAttributedString("First\nSecond", attrs));
  const auto plain = label->sizeThatFits({300, 1000}).height;
  attrs.paragraphSpacing = 17;
  label->setAttributedText(NSAttributedString("First\nSecond", attrs));
  expect(std::abs(label->sizeThatFits({300, 1000}).height - plain - 17) < .01,
         "attributed paragraph spacing contributes between paragraphs only");
  attrs.paragraphSpacing.reset();
  label->setAttributedText(
      NSAttributedString("Первый 😀\n第二段\nТретий", attrs));
  const auto multilingual = label->sizeThatFits({300, 1000}).height;
  attrs.paragraphSpacing = 17;
  label->setAttributedText(
      NSAttributedString("Первый 😀\n第二段\nТретий", attrs));
  expect(std::abs(label->sizeThatFits({300, 1000}).height - multilingual - 34) <
             .01,
         "paragraph spacing translates UTF-16 line indices to attributed UTF-8 "
         "bytes including surrogate pairs");
  label->setNumberOfLines(1);
  auto size = label->sizeThatFits({300, 1000});
  expect(size.height < plain,
         "paragraph spacing is absent after the last visible truncated line");
}
void traits() {
  class Controller : public UIViewController {
  public:
    void apply(std::shared_ptr<UITraitCollection> traits) {
      auto previous = _traitCollection;
      _traitCollection = traits;
      traitCollectionDidChange(previous);
    }
  };
  auto parent = new_shared<Controller>(), child = new_shared<Controller>();
  parent->addChild(child);
  auto dark = UITraitCollection::traitCollectionWithUserInterfaceStyle(
      UIUserInterfaceStyle::dark);
  parent->apply(dark);
  parent->setOverrideTraitCollection(
      UITraitCollection::traitCollectionWithUserInterfaceLevel(
          UIUserInterfaceLevel::elevated),
      child);
  expect(child->traitCollection()->userInterfaceStyle() ==
                 UIUserInterfaceStyle::dark &&
             child->traitCollection()->userInterfaceLevel() ==
                 UIUserInterfaceLevel::elevated,
         "child level override preserves inherited style");
  parent->view()->addSubview(child->view());
  auto descendant = new_shared<UILabel>();
  child->view()->addSubview(descendant);
  expect(child->view()->traitCollection()->userInterfaceLevel() ==
                 UIUserInterfaceLevel::elevated &&
             descendant->traitCollection()->userInterfaceLevel() ==
                 UIUserInterfaceLevel::elevated,
         "attaching a controller root preserves its child override through "
         "descendants");
  parent->apply(UITraitCollection::traitCollectionWithUserInterfaceStyle(
      UIUserInterfaceStyle::light));
  expect(child->traitCollection()->userInterfaceStyle() ==
                 UIUserInterfaceStyle::light &&
             child->traitCollection()->userInterfaceLevel() ==
                 UIUserInterfaceLevel::elevated,
         "child override survives subsequent parent trait propagation");
  parent->setOverrideTraitCollection(nullptr, child);
  expect(child->traitCollection()->userInterfaceLevel() ==
             UIUserInterfaceLevel::base,
         "clearing trait override restores inheritance");
  auto holder = new_shared<UIView>();
  auto label = new_shared<UILabel>();
  holder->addSubview(label);
  label->setOverrideUserInterfaceStyle(UIUserInterfaceStyle::dark);
  expect(label->traitCollection()->userInterfaceStyle() ==
             UIUserInterfaceStyle::dark,
         "view style override resolves while inheriting all other traits");
  label->setOverrideUserInterfaceStyle(UIUserInterfaceStyle::unspecified);
  auto previous = UITraitCollection::current();
  auto elevated = dark->traitsByApplyingTraits(
      UITraitCollection::traitCollectionWithUserInterfaceLevel(
          UIUserInterfaceLevel::elevated));
  UITraitCollection::setCurrent(elevated);
  expect(UIColor::systemBackground.raw() == 0xff1c1c1e,
         "elevated dark system background resolves semantically");
  UITraitCollection::setCurrent(previous);
}
void pinch() {
  auto view = new_shared<UIView>();
  auto recognizer = new_shared<UIPinchGestureRecognizer>();
  view->addGestureRecognizer(recognizer);
  int primary = 0, secondary = 0;
  recognizer->onStateChanged = [&](auto) { ++primary; };
  auto token = recognizer->addTarget(view, [&](auto) { ++secondary; });
  auto a = new_shared<UITouch>(9, NXKit::NXPoint{0, 0}, Timer()),
       b = new_shared<UITouch>(10, NXKit::NXPoint{100, 0}, Timer());
  recognizer->touchesBegan({a, b}, nullptr);
  b->updateAbsoluteLocation({200, 0});
  recognizer->touchesMoved({b}, nullptr);
  expect(recognizer->state() == UIGestureRecognizerState::began &&
             recognizer->scale() == 2,
         "two-touch pinch delivers scale");
  expect(primary == 1 && secondary == 1,
         "gesture target preserves existing action");
  recognizer->setScale(1);
  b->updateAbsoluteLocation({300, 0});
  recognizer->touchesMoved({b}, nullptr);
  expect(recognizer->scale() == 1.5f,
         "setting pinch scale rebases subsequent movement");
  recognizer->removeTarget(token);
  recognizer->touchesEnded({b}, nullptr);
  expect(
      recognizer->state() == UIGestureRecognizerState::ended &&
          secondary == 2 && primary == 3,
      "pinch ends when tracked finger leaves and removed target stays removed");
}
void input() {
  auto text = new_shared<UITextView>();
  class Observer : public UITextViewDelegate {
  public:
    int changes = 0;
    void textViewDidChange(const std::shared_ptr<UITextView> &) override {
      ++changes;
    }
  };
  auto observer = std::make_shared<Observer>();
  text->delegate = observer;
  text->setText("Пр");
  text->insertText("ивет");
  text->insertReturn();
  text->insertText("!");
  text->deleteBackward();
  expect(text->text() == "Привет\n" && observer->changes == 4,
         "multiline input preserves newlines and emits delegate changes only "
         "for user edits");
  text->setEditable(false);
  text->insertText("x");
  expect(text->text() == "Привет\n", "readonly text views reject editing");
  auto field = new_shared<UITextField>();
  int changes = 0;
  field->addAction(UIAction("", [&] { ++changes; }),
                   UIControlEvent::editingChanged);
  field->setText("Пр");
  expect(changes == 0, "programmatic text does not emit editingChanged");
  field->insertText("ивет");
  field->deleteBackward();
  expect(field->text() == "Приве" && changes == 2,
         "portable UTF8 input and backspace emit editingChanged");
  field->setMarkedText("т");
  expect(field->text() == "Приве", "marked text is not committed early");
  field->insertText("т");
  expect(field->text() == "Привет", "IME commit inserts once");
}
} // namespace
int main() {
  SkiaCtx::_main = std::make_shared<Internal::RasterTestContext>();
  editingPrimitives();
  inputVisibility();
  resizePosition();
  collection();
  appendKeepsVisibleCells();
  collectionUpdates();
  directionalCollectionFocus();
  naturalCollectionFocus();
  embeddedCollectionFocus();
  images();
  routedSelection();
  collectionHighlighting();
  embeddedCollectionControls();
  collectionControllerHighlighting();
  margins();
  explicitInsets();
  paragraphs();
  traits();
  pinch();
  input();
  if (!failures)
    std::cout << "Collection, image and text-input tests passed\n";
  return failures ? 1 : 0;
}
