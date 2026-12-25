#include "RasterTestContext.hpp"
#include "FeedbackGeneratorTestHarness.hpp"
#include "../../UIKitCore/lib/PresentationViewAccess.hpp"
#include <DispatchQueue.h>
#include <UIEvent.h>
#include <UIKit.h>
#include <UITouch.h>
#include <UIWindow.h>
#include <iostream>
#include <limits>
#include <thread>
#include <chrono>
using namespace NXKit;
namespace NXKit {
class GlassMaterialTestHarness {
public:
  static std::shared_ptr<UITraitCollection> traits(NXFloat scale) {
    auto traits = std::make_shared<UITraitCollection>();
    traits->_displayScale = scale;
    return traits;
  }
};
class DispatchQueueTestHarness {
public:
  static void drain() { DispatchQueue::main()->performAll(); }
};
class UIScrollViewPhysicsTestHarness {
public:
  static void finish(const std::shared_ptr<UIScrollView> &scroll) {
    if (const auto timer = scroll->_timerAnimation)
      timer->advanceTo(8);
  }
};
class UIGestureRecognizerTestHarness {
public:
  static void send(const std::shared_ptr<UIWindow> &w,
                   const std::shared_ptr<UITouch> &t, UITouchPhase phase,
                   NXKit::NXPoint p) {
    t->_window = w;
    t->_phase = phase;
    t->_timestamp = Timer();
    t->updateAbsoluteLocation(p);
    auto e = new_shared<UIEvent>();
    e->_allTouches.insert(t);
    w->sendEvent(e);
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
void feedbackAndSliding() {
  using Internal::FeedbackEvent;
  using Send = UIGestureRecognizerTestHarness;
  using namespace std::chrono_literals;
  auto window = new_shared<UIWindow>();
  window->setFrame({0,0,402,874});
  auto root = new_shared<UIViewController>();
  window->setRootViewController(root);
  window->addSubview(root->view());
  window->layoutIfNeeded();
  auto host = new_shared<UIView>(NXRect{10,20,90,90});
  root->view()->addSubview(host);
  auto impact = UIImpactFeedbackGenerator::feedbackGeneratorWithStyle(UIImpactFeedbackStyle::rigid, host);
  auto log = FeedbackGeneratorTestHarness::record(*impact);
  impact->prepare();
  impact->impactOccurred();
  impact->impactOccurredAtLocation({1,2});
  impact->impactOccurredWithIntensity(-1);
  impact->impactOccurredWithIntensity(2, {3,4});
  expect(log->size()==5 && log->front().event==FeedbackEvent::prepare &&
         !log->at(1).intensity && log->at(2).location==NXKit::NXPoint(11,22) &&
         log->at(3).intensity==0 && log->back().intensity==1 &&
         log->back().location==NXKit::NXPoint(13,24), "feedback maps location and clamps intensity");
  root->view()->addInteraction(impact);
  expect(host->interactions().empty() && impact->view().lock()==root->view(), "feedback moves with its interaction");
  root->view()->removeInteraction(impact);
  expect(impact->view().expired(), "feedback detaches");
  auto notice = UINotificationFeedbackGenerator::feedbackGeneratorForView(host);
  log = FeedbackGeneratorTestHarness::record(*notice);
  notice->notificationOccurred(UINotificationFeedbackType::success);
  notice->notificationOccurred(UINotificationFeedbackType::warning, {1,2});
  notice->notificationOccurred(UINotificationFeedbackType::error);
  expect(log->size()==3 && log->at(0).event==FeedbackEvent::success &&
         log->at(1).event==FeedbackEvent::warning && log->at(2).event==FeedbackEvent::error, "notification mapping");
  auto canvas = UICanvasFeedbackGenerator::feedbackGeneratorForView(host);
  log = FeedbackGeneratorTestHarness::record(*canvas);
  canvas->alignmentOccurredAtLocation({1,2});
  canvas->pathCompletedAtLocation({2,3});
  expect(log->size()==2 && log->front().event==FeedbackEvent::alignment &&
         log->back().event==FeedbackEvent::path, "canvas feedback mapping");

  for (int count : {2,3}) {
    int selected = 0;
    auto alert = UIAlertController::alertControllerWithTitle("Select", "Slide across the actions");
    for (int i=0; i<count; ++i)
      alert->addAction(UIAlertAction::actionWithTitle(std::to_string(i),
          i == 0 ? UIAlertActionStyle::destructive : UIAlertActionStyle::defaultStyle,
          [&,i](const auto&){ selected += i+1; }));
    root->present(alert,false);
    window->layoutIfNeeded();
    auto plate = std::dynamic_pointer_cast<UIVisualEffectView>(alert->view()->subviews().back());
    auto rows = plate->contentView()->subviews().back();
    std::vector<std::shared_ptr<UIButton>> buttons;
    for (auto child : rows->subviews())
      if (auto b=std::dynamic_pointer_cast<UIButton>(child)) buttons.push_back(b);
    auto feedback = std::dynamic_pointer_cast<UISelectionFeedbackGenerator>(rows->interactions().back());
    log = FeedbackGeneratorTestHarness::record(*feedback);
    auto center = [&](size_t i) { return rows->convertToView(buttons.at(i)->center(),window); };
    auto checkInk = [&] {
      window->layoutIfNeeded();
      auto title = buttons.at(0)->titleLabel();
      const auto& text = title->attributedText();
      expect(title->textColor() == UIColor::systemRed && text && !text->runs().empty() &&
             text->runs().back().attributes.foregroundColor == UIColor::systemRed,
             "destructive action retains semantic glass ink throughout tracking");
    };
    auto a=center(0), b=center(1);
    auto touch = new_shared<UITouch>(811,a,Timer());
    auto send = [&](UITouchPhase phase,NXKit::NXPoint point){ Send::send(window,touch,phase,point); };
    send(UITouchPhase::began,a);
    expect(buttons[0]->isHighlighted() && log->size()==1 && log->front().event==FeedbackEvent::prepare,
           "first contact highlights and prepares without firing");
    checkInk();
    send(UITouchPhase::moved,(a+b)*.5f);
    send(UITouchPhase::moved,b);
    send(UITouchPhase::moved,b);
    expect(!buttons[0]->isHighlighted() && buttons[1]->isHighlighted() && log->size()==2 &&
           log->back().event==FeedbackEvent::selection && log->back().location==b, "slide transfers highlight with one tick");
    checkInk();
    send(UITouchPhase::moved,a);
    expect(buttons[0]->isHighlighted() && !buttons[1]->isHighlighted() && log->size()==3, "reverse slide ticks once");
    send(UITouchPhase::moved,(a+b)*.5f);
    send(UITouchPhase::moved,a);
    send(UITouchPhase::moved,a);
    expect(buttons[0]->isHighlighted() && log->size()==4 && log->back().location==a,
           "leaving and reentering the same action ticks exactly once");
    checkInk();
    send(UITouchPhase::cancelled,a);
    expect(!buttons[0]->isHighlighted() && !buttons[1]->isHighlighted() && !selected, "cancel clears the action");
    checkInk();
    alert->actions()[1]->setEnabled(false);
    touch = new_shared<UITouch>(812,a,Timer());
    send(UITouchPhase::began,a);
    send(UITouchPhase::moved,b);
    send(UITouchPhase::ended,b);
    expect(!buttons[1]->isHighlighted() && log->size()==5 && !alert->isBeingDismissed(), "disabled destination does not select or tick");
    alert->actions()[1]->setEnabled(true);
    auto header = plate->contentView()->subviews().front();
    auto start = header->convertToView({header->bounds().midX(),header->bounds().midY()},window);
    touch = new_shared<UITouch>(814,NXKit::NXPoint{2,2},Timer());
    send(UITouchPhase::began,{2,2});
    send(UITouchPhase::moved,a);
    send(UITouchPhase::ended,a);
    expect(!buttons[0]->isHighlighted() && !selected && log->size()==5, "dimmer cannot initiate action tracking");
    touch = new_shared<UITouch>(815,start,Timer());
    send(UITouchPhase::began,start);
    send(UITouchPhase::moved,a);
    expect(buttons[0]->isHighlighted() && log->size()==7 && log->back().event==FeedbackEvent::selection,
           "header drag highlights and ticks on entry");
    send(UITouchPhase::cancelled,a);
    expect(!buttons[0]->isHighlighted() && !selected, "cancel header drag clears highlight");
    if (count == 2) start = (a+b)*.5f;
    touch = new_shared<UITouch>(813,start,Timer());
    send(UITouchPhase::began,start);
    send(UITouchPhase::moved,b);
    send(UITouchPhase::ended,b);
    std::this_thread::sleep_for(320ms);
    DispatchQueueTestHarness::drain();
    expect(selected==2 && !root->presentedViewController(), "release dispatches only the destination action");
  }
}
void alerts() {
  auto alert = UIAlertController::alertControllerWithTitle(
      "Confirm", "A message that can wrap without fixed device geometry");
  auto cancel = std::make_shared<UIAlertAction>("Cancel",
                                                UIAlertActionStyle::cancel),
       pay = std::make_shared<UIAlertAction>("Continue",
                                             UIAlertActionStyle::destructive);
  alert->addAction(cancel);
  alert->addAction(pay);
  alert->setPreferredAction(pay);
  alert->view()->setFrame({0, 0, 402, 874});
  alert->view()->layoutIfNeeded();
  expect(alert->preferredAction() == pay && alert->actions().size() == 2,
         "alert retains its validated preferred action");
  bool rejected = false;
  try {
    alert->addAction(
        std::make_shared<UIAlertAction>("Other", UIAlertActionStyle::cancel));
  } catch (const std::invalid_argument &) {
    rejected = true;
  }
  expect(rejected, "alert rejects a second cancel action");
  pay->setEnabled(false);
  expect(!pay->isEnabled(), "alert actions support live enabled state");

  auto copy = pay->copy();
  copy->setEnabled(true);
  expect(copy->title() == pay->title() && copy->style() == pay->style() &&
         copy->isEnabled() && !pay->isEnabled(), "action copies have independent state");
  auto window = new_shared<UIWindow>();
  window->setFrame({0, 0, 402, 874});
  auto root = new_shared<UIViewController>();
  window->setRootViewController(root);
  window->addSubview(root->view());
  window->layoutIfNeeded();
  auto sheet = UIAlertController::alertControllerWithTitle(
      "Delete chapter?", "You can download it again later.", UIAlertControllerStyle::actionSheet);
  expect(sheet->preferredStyle() == UIAlertControllerStyle::actionSheet &&
         !sheet->isSpringLoaded() && sheet->severity() == UIAlertControllerSeverity::defaultStyle,
         "sheet style and alert defaults");
  rejected = false;
  try {
    sheet->addTextField();
  } catch (const std::invalid_argument &) {
    rejected = true;
  }
  expect(rejected && sheet->textFields().empty(), "sheets reject text fields");
  int cancelled = 0;
  auto close = UIAlertAction::actionWithTitle("Cancel", UIAlertActionStyle::cancel,
      [&](const auto &) { ++cancelled; });
  sheet->addAction(close);
  sheet->addAction(copy);
  root->present(sheet, false);
  window->layoutIfNeeded();
  auto panel = std::dynamic_pointer_cast<UIVisualEffectView>(sheet->view()->subviews().back());
  expect(panel && panel->effect() && panel->effect()->isInteractive(), "alert uses interactive glass");
  auto rows = panel->contentView()->subviews().back();
  auto buttons = [&] {
    std::vector<std::shared_ptr<UIButton>> result;
    for (auto child : rows->subviews())
      if (auto button = std::dynamic_pointer_cast<UIButton>(child))
        result.push_back(button);
    return result;
  }();
  expect(panel->bounds().width() == 320 && std::abs(panel->bounds().height() - 152) < 2,
         "native short-header panel dimensions");
  expect(buttons.size() == 2 && buttons[0]->frame().width() == 140 &&
         buttons[0]->frame().height() == 48 && buttons[1]->frame().minX() == 164,
         "short actions share a row with an eight point gap");
  expect(buttons.size() == 2 && buttons[1]->titleLabel()->textColor() == UIColor::systemRed,
         "destructive action preserves semantic foreground through button configuration");
  close->setEnabled(false);
  expect(!buttons.empty() && !buttons.front()->isEnabled(), "live action update retains button identity");
  close->setEnabled(true);
  sheet->addAction(UIAlertAction::actionWithTitle("Other", UIAlertActionStyle::defaultStyle));
  window->layoutIfNeeded();
  expect(buttons.size() == 2 && buttons[0]->frame().minY() > buttons[1]->frame().minY() &&
         sheet->actions().front() == close, "cancel moves last without reordering actions");
  auto dim = std::dynamic_pointer_cast<UIControl>(sheet->view()->subviews().front());
  dim->sendActions(UIControlEvent::touchUpInside);
  dim->sendActions(UIControlEvent::touchUpInside);
  using namespace std::chrono_literals;
  std::this_thread::sleep_for(320ms);
  DispatchQueueTestHarness::drain();
  expect(cancelled == 1 && !root->presentedViewController(), "outside sheet tap cancels once");

  int configured = 0;
  alert->addTextFieldWithConfigurationHandler([&](auto field) {
    ++configured;
    field->setText("Saved");
  });
  alert->setMessage("");
  std::shared_ptr<UIViewController> base = alert;
  base->setTitle("Rename");
  alert->setPreferredAction(nullptr);
  alert->setSeverity(UIAlertControllerSeverity::critical);
  alert->setSpringLoaded(true);
  alert->view()->layoutIfNeeded();
  expect(configured == 1 && alert->textFields().front()->text() == "Saved" &&
         alert->message().empty() && alert->title() == "Rename" && !alert->preferredAction() &&
         alert->severity() == UIAlertControllerSeverity::critical && alert->isSpringLoaded(),
         "live alert changes preserve configured fields");
  alert->setMessage(std::string(2000, 'x'));
  alert->view()->setFrame({0, 0, 280, 180});
  alert->view()->layoutIfNeeded();
  auto compactPanel = std::dynamic_pointer_cast<UIVisualEffectView>(alert->view()->subviews().back());
  auto header = std::dynamic_pointer_cast<UIScrollView>(compactPanel->contentView()->subviews().front());
  expect(compactPanel->bounds().width() <= 280 && compactPanel->bounds().height() <= 180 &&
         header->contentSize().height > header->bounds().height(), "overflow scrolls within compact bounds");

  auto credentials = UIAlertController::alertControllerWithTitle("Sign in", "");
  credentials->addTextField([](const auto &field) {
    field->setTextContentType(UITextContentType::username);
    field->setPlaceholder("Email");
  });
  credentials->view()->setFrame({0, 0, 402, 874});
  credentials->addTextField([](const auto &field) {
    field->setTextContentType(UITextContentType::password);
    field->setSecureTextEntry(true);
  });
  credentials->addAction(std::make_shared<UIAlertAction>("Continue", UIAlertActionStyle::defaultStyle));
  credentials->view()->layoutIfNeeded();
  const auto &fields = credentials->textFields();
  expect(fields.size() == 2 && fields[0]->frame().maxY() <= fields[1]->frame().minY() &&
         fields[1]->bounds().height() > 0, "alert places fields in order even when added after loading");
  auto password = fields[1];
  auto label = std::dynamic_pointer_cast<UILabel>(password->subviews().front());
  password->insertText("aé");
  password->setMarkedText("字");
  expect(password->text() == "aé" && label && label->text() == "•••",
         "secure entry masks committed and composing Unicode without changing the submitted text");
  password->deleteBackward();
  expect(password->text() == "a" && label && label->text() == "•",
         "secure delete removes a complete UTF-8 character");
}
void toolbar() {
  class TallTitle : public UIView {
  public:
    float height = 49;
    NXKit::NXSize sizeThatFits(NXKit::NXSize) override { return {180, height}; }
  };
  auto nav = new_shared<UINavigationBar>(NXKit::NXRect{0, 0, 402, 54});
  auto title = new_shared<TallTitle>();
  auto item = std::make_shared<UINavigationItem>();
  item->setTitleView(title);
  nav->setItems({item});
  nav->layoutIfNeeded();
  expect(title->frame().height() == 49 && title->frame().minY() == -2.5f,
         "a fitting custom navigation title retains its height centered in the "
         "inline content row");
  title->height = std::numeric_limits<float>::quiet_NaN();
  nav->setNeedsLayout();
  nav->layoutIfNeeded();
  expect(title->frame().height() == 44,
         "an invalid custom fitting size cannot propagate nonfinite navigation "
         "geometry");
  auto close = std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::close);
  expect(bool(close), "close system bar item passes public validation");
  auto bar = new_shared<UIToolbar>(NXKit::NXRect{0, 0, 402, 48});
  class ToolbarControl : public UIButton {
  public:
    NXKit::NXSize sizeThatFits(NXKit::NXSize) override { return {80, 38}; }
  };
  auto left = new_shared<ToolbarControl>(),
       right = new_shared<ToolbarControl>();
  left->setText("Left");
  right->setText("Right");
  auto li = std::make_shared<UIBarButtonItem>(left),
       ri = std::make_shared<UIBarButtonItem>(right);
  bar->setItems(
      {li,
       std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::flexibleSpace),
       ri});
  bar->layoutIfNeeded();
  expect(left->tintColor() == UIColor::label &&
             bar->sizeThatFits({402, 100}).height == 48,
         "toolbar custom controls inherit label ink and the measured modern "
         "bar height");
  auto capsule = right->superview().lock();
  expect(capsule->bounds().width() - right->bounds().width() == 10 &&
             capsule->bounds().height() == 48 &&
             right->frame() == NXKit::NXRect{5, 5, 80, 38},
         "toolbar shared capsule adds the observed system padding around "
         "custom content");
  const auto x = capsule->frame().minX();
  bar->setFrame({0, 0, 600, 48});
  bar->layoutIfNeeded();
  expect(capsule->frame().minX() > x && capsule->bounds().height() == 48 &&
             right->frame() == NXKit::NXRect{5, 5, 80, 38},
         "toolbar flexible space follows current bounds while preserving "
         "custom control fitting height");
  auto fixed =
      std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::fixedSpace);
  fixed->setWidth(16);
  bar->setItems({li, fixed, ri});
  bar->layoutIfNeeded();
  auto leftCapsule = left->superview().lock();
  auto rightCapsule = right->superview().lock();
  expect(rightCapsule->frame().minX() - leftCapsule->frame().maxX() == 28,
         "explicit sixteen-point toolbar space retains twelve-point intergroup "
         "spacing");
  bar->setFrame({0, 0, 500, 48});
  bar->layoutIfNeeded();
  expect(rightCapsule->frame().minX() - leftCapsule->frame().maxX() == 28 &&
             right->frame() == NXKit::NXRect{5, 5, 80, 38},
         "fixed toolbar spacing and natural custom height survive resize");
  li->setEnabled(false);
  expect(!left->isUserInteractionEnabled(),
         "toolbar live item metadata updates a custom control");
}
std::vector<std::shared_ptr<UIButton>>
swipeButtons(const std::shared_ptr<UICollectionViewCell> &row) {
  std::vector<std::shared_ptr<UIButton>> result;
  for (const auto &strip : row->subviews()) {
    if (strip == row->contentView())
      break;
    for (const auto &child : strip->subviews())
      if (auto b = std::dynamic_pointer_cast<UIButton>(child);
          b && !b->isHidden()) {
        const auto dx = row->contentView()->transform().tX;
        const auto exposed = strip->frame();
        expect(strip->clipsToBounds() &&
                   std::abs(exposed.width() - std::abs(dx)) < .01f &&
                   std::abs(exposed.minX() -
                            (dx > 0 ? 0 : row->bounds().width() + dx)) < .01f,
               "actions are clipped below the cell to the exposed edge");
        result.push_back(b);
      }
  }
  return result;
}
void swipe() {
  auto window = new_shared<UIWindow>();
  window->setFrame({0, 0, 402, 300});
  auto layout = std::make_shared<UICollectionViewFlowLayout>();
  layout->setItemSize({402, 80});
  auto collection =
      new_shared<UICollectionView>(NXKit::NXRect{0, 0, 402, 300}, layout);
  window->addSubview(collection);
  using Source = UICollectionViewDiffableDataSource<int, int>;
  int performed = 0;
  collection->registerClass(
      [] { return new_shared<UICollectionViewListCell>(); }, "List");
  auto source = std::make_shared<Source>(collection, [&](auto c, auto p,
                                                         const int &) {
    auto cell = std::dynamic_pointer_cast<UICollectionViewListCell>(
        c->dequeueReusableCellWithReuseIdentifier("List", p));
    cell->setTrailingSwipeActionsConfigurationProvider([&] {
      auto action = std::make_shared<UIContextualAction>(
          UIContextualActionStyle::destructive, "Delete",
          [&](auto, auto, auto done) {
            ++performed;
            done(true);
          });
      return std::make_shared<UISwipeActionsConfiguration>(std::vector{action});
    });
    return cell;
  });
  collection->dataSource = source;
  Source::Snapshot snapshot;
  snapshot.appendSections({0});
  snapshot.appendItems({1});
  source->apply(snapshot, false);
  window->layoutIfNeeded();
  auto touch = new_shared<UITouch>(500, NXKit::NXPoint{300, 40}, Timer());
  UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::began,
                                       {300, 40});
  UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::moved,
                                       {260, 40});
  UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::moved,
                                       {150, 40});
  UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::ended,
                                       {150, 40});
  std::this_thread::sleep_for(std::chrono::milliseconds(60));
  DispatchQueueTestHarness::drain();
  auto cell = collection->cellForItemAtIndexPath({0, 0});
  auto actions = swipeButtons(cell);
  expect(actions.size() == 1,
         "horizontal row swipe reveals its configured UIKit action");
  if (!actions.empty())
    actions.front()->performPrimaryAction();
  expect(performed == 1, "revealed swipe action dispatches once and completes");
  cell->prepareForReuse();
  expect(cell->contentView()->transform().isIdentity(),
         "reused list cell clears its swipe translation");
}
void directionalSwipes() {
  using namespace std::chrono_literals;
  using Send = UIGestureRecognizerTestHarness;
  using Source = UICollectionViewDiffableDataSource<int, int>;
  using List = UICollectionLayoutListConfiguration;
  struct Delegate : UICollectionViewDelegate {
    bool editable = true;
    int selected = 0, highlights = 0;
    void collectionViewDidHighlightItemAtIndexPath(
        const std::shared_ptr<UICollectionView> &, IndexPath) override {
      ++highlights;
    }
    bool collectionViewCanEditItemAtIndexPath(
        const std::shared_ptr<UICollectionView> &, IndexPath) override {
      return editable;
    }
    void collectionViewDidSelectItemAtIndexPath(
        const std::shared_ptr<UICollectionView> &, IndexPath) override {
      ++selected;
    }
  };
  auto delegate = std::make_shared<Delegate>();
  auto window = new_shared<UIWindow>();
  window->setFrame({0, 0, 402, 400});
  int left = 0, right = 0, performed = 0;
  std::function<void(bool)> completion;
  UIContextualActionHandler handler = [&](auto action, auto source, auto done) {
    expect(action->title() == "Delete" &&
               bool(std::dynamic_pointer_cast<UIButton>(source)),
           "action and source are the selected contextual button");
    ++performed;
    completion = done;
  };
  auto remove = UIContextualAction::contextualActionWithStyle(
      UIContextualAction::Style::destructive, std::nullopt, handler);
  expect(!remove->title() && bool(remove->handler()),
         "nullable title and public handler");
  remove->setTitle("Delete");
  remove->setBackgroundColor(UIColor::blue);
  expect(remove->backgroundColor() == UIColor::blue,
         "custom contextual background");
  remove->setBackgroundColor(std::nullopt);
  expect(remove->backgroundColor() == UIColor::systemRed,
         "reset to destructive color");
  int secondary = 0;
  auto more = UIContextualAction::contextualActionWithStyle(
      UIContextualActionStyle::normal, "More",
      [&](auto action, auto source, auto done) {
        ++secondary;
        done(true);
      });
  const auto surface = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(16, 16));
  const auto icon = std::make_shared<UIImage>(
      std::make_shared<NXKit::CGImage>(surface->makeImageSnapshot()), 1);
  more->setImage(icon);
  expect(more->image() == icon, "image assignment is retained");
  auto leading =
      UISwipeActionsConfiguration::configurationWithActions({remove, more});
  expect(leading->performsFirstActionWithFullSwipe(), "full swipe defaults on");
  leading->setPerformsFirstActionWithFullSwipe(false);
  List list(List::Appearance::plain);
  list.leadingSwipeActionsConfigurationProvider = [&](IndexPath path) {
    ++left;
    return path.item() == 0 ? leading : nullptr;
  };
  list.trailingSwipeActionsConfigurationProvider = [&](IndexPath path) {
    ++right;
    if (path.item() == 1)
      return UISwipeActionsConfiguration::configurationWithActions({});
    return UISwipeActionsConfiguration::configurationWithActions(
        {remove, more});
  };
  auto c = new_shared<UICollectionView>(
      window->bounds(), UICollectionViewCompositionalLayout::list(list));
  window->addSubview(c);
  c->delegate = delegate;
  c->registerClass([] { return new_shared<UICollectionViewListCell>(); },
                   "row");
  auto source = std::make_shared<Source>(c, [](auto c, auto p, int) {
    return c->dequeueReusableCellWithReuseIdentifier("row", p);
  });
  c->dataSource = source;
  Source::Snapshot snapshot;
  snapshot.appendSections({0});
  snapshot.appendItems({1, 2, 3, 4});
  source->apply(snapshot, false);
  window->layoutIfNeeded();
  auto row = c->cellForItemAtIndexPath({0, 0});
  auto visibleSeparator = [&](int item) {
    auto cell = c->cellForItemAtIndexPath({item, 0});
    cell->layoutIfNeeded();
    for (auto &view : cell->subviews())
      if (view->frame().height() > 0 && view->frame().height() <= 1 &&
          view->frame().maxY() == cell->bounds().maxY())
        return !view->isHidden() && view->alpha() > 0;
    return false;
  };
  auto drag = [&](float start, float end, float y,
                  UITouchPhase phase = UITouchPhase::ended) {
    auto touch = new_shared<UITouch>(600, NXPoint{start, y}, Timer());
    Send::send(window, touch, UITouchPhase::began, {start, y});
    Send::send(window, touch, UITouchPhase::moved,
               {start + (end > start ? 16 : -16), y});
    Send::send(window, touch, UITouchPhase::moved, {end, y});
    Send::send(window, touch, phase, {end, y});
  };
  auto settle = [] {
    DispatchQueueTestHarness::drain();
    std::this_thread::sleep_for(950ms);
    DispatchQueueTestHarness::drain();
  };
  expect(left == 0 && right == 0,
         "providers remain lazy during sizing and display");
  delegate->editable = false;
  drag(20, 360, 22);
  expect(!left && !performed, "edit gate rejects before requesting actions");
  delegate->editable = true;
  drag(20, 360, 66);
  drag(360, 20, 66);
  expect(left == 1 && right == 1 && !performed,
         "nil and empty configurations do not activate");
  expect(visibleSeparator(0) && visibleSeparator(1) && visibleSeparator(2) &&
             !visibleSeparator(3), "only interior lines start visible");
  drag(360, 260, 110);
  settle();
  expect(visibleSeparator(0) && !visibleSeparator(1) && !visibleSeparator(2),
         "open middle row hides only the two adjoining separators");
  drag(360, 260, 154);
  settle();
  expect(visibleSeparator(1) && !visibleSeparator(2) && !visibleSeparator(3),
         "closing the previous swipe keeps the shared separator suppressed");
  c->setEditing(true);
  c->setEditing(false);
  expect(visibleSeparator(2) && !visibleSeparator(3),
         "clearing the swipe restores only configured separators");
  drag(20, 360, 22);
  settle();
  auto buttons = swipeButtons(row);
  expect(left == 2 && !performed && buttons.size() == 2 && !visibleSeparator(0) &&
             row->contentView()->transform().tX > 0,
         "disabled full swipe settles leading actions");
  if (buttons.size() != 2)
    return;
  expect(buttons.front()->frame().minX() < buttons.back()->frame().minX(),
         "first leading action nearest edge");
  for (auto height : {44.f, 64.f, 100.f, 160.f, 44.f}) {
    row->setFrame({0, 0, 402, height});
    row->layoutIfNeeded();
    auto b = buttons.front()->frame();
    const auto &symbol = buttons.back();
    const auto configuration = symbol->configuration();
    const auto metrics = configuration
                             ? configuration->preferredSymbolConfigurationForImage()
                             : std::nullopt;
    expect(metrics && metrics->scale() == UIImageSymbolScale::medium &&
               metrics->pointSize() == (height == 44 ? 13 : 18),
           "action symbol metrics follow the live caption placement");
    expect(configuration && configuration->image() == icon &&
               configuration->title().has_value() == (height == 44),
           "compact action moves caption inline and restores it on resize");
    expect(std::abs(symbol->frame().midY() - height / 2) < .1f &&
               symbol->frame().height() <= height,
           "symbol and caption remain centered inside resized row");
    expect(std::abs(b.midY() - height / 2) < .1f &&
               std::abs(b.height() - std::min(80.f, height - 8)) < .1f,
           "open action fits live height and stays centered");
  }
  // Reverse before the scale spring can follow. The second button is
  // still full-sized but must no longer paint or receive touches here.
  auto reversal = new_shared<UITouch>(609, NXPoint{300, 22}, Timer());
  Send::send(window, reversal, UITouchPhase::began, {300, 22});
  Send::send(window, reversal, UITouchPhase::moved, {280, 22});
  Send::send(window, reversal, UITouchPhase::moved, {190, 22});
  DispatchQueueTestHarness::drain();
  auto strip = buttons.back()->superview().lock();
  auto center = buttons.back()->center();
  expect(swipeButtons(row).size() == 2 && strip &&
             center.x > strip->bounds().width() &&
             !strip->hitTest(center, nullptr),
         "reversal clips the spring and its hit region on the next frame");
  Send::send(window, reversal, UITouchPhase::cancelled, {190, 22});
  expect(!visibleSeparator(0), "separator stays hidden during spring return");
  settle();
  expect(strip && !strip->superview().lock() && visibleSeparator(0),
         "dismissal detaches the action strip");
  drag(20, 100, 22);
  settle();
  auto tap = [&](NXPoint p, bool expectHighlight = false) {
    const auto previous = delegate->highlights;
    auto touch = new_shared<UITouch>(610, p, Timer());
    Send::send(window, touch, UITouchPhase::began, p);
    expect(row->isHighlighted() == expectHighlight &&
               delegate->highlights == previous + int(expectHighlight),
           "only a resting row starts a selection highlight on touch down");
    Send::send(window, touch, UITouchPhase::ended, p);
    DispatchQueueTestHarness::drain();
  };
  tap({260, 22});
  settle();
  expect(row->contentView()->transform().isIdentity() && !delegate->selected,
         "content tap dismisses leading actions without selecting");
  drag(360, 260, 22);
  settle();
  expect(row->contentView()->transform().tX < 0, "trailing actions are open");
  tap({100, 22});
  settle();
  expect(row->contentView()->transform().isIdentity() && !delegate->selected,
         "content tap dismisses trailing actions without selecting");
  tap({100, 22}, true);
  expect(!row->isHighlighted() && delegate->selected == 1,
         "a fresh tap after dismissal selects normally");
  c->deselectItemAtIndexPath({0, 0}, false);
  drag(20, 100, 22);
  settle();
  for (auto &b : swipeButtons(row))
    if (b->configuration()->image() == icon)
      tap(b->superview().lock()->convertToView(b->center(), window));
  expect(secondary == 1 && !performed,
         "tapping the second action dispatches its own handler");
  settle();
  drag(360, 20, 22, UITouchPhase::cancelled);
  settle();
  expect(!performed && row->contentView()->transform().isIdentity(),
         "cancelled full swipe cannot commit");
  const auto initialInteractions = row->interactions().size();
  auto retreat = new_shared<UITouch>(611, NXPoint{360, 22}, Timer());
  Send::send(window, retreat, UITouchPhase::began, {360, 22});
  Send::send(window, retreat, UITouchPhase::moved, {300, 22});
  Send::send(window, retreat, UITouchPhase::moved, {20, 22});
  settle();
  const auto expanded = -row->contentView()->transform().tX;
  expect(expanded > 360, "holding an armed action expands the row");
  Send::send(window, retreat, UITouchPhase::moved, {185, 22});
  DispatchQueueTestHarness::drain();
  const auto first = -row->contentView()->transform().tX;
  std::this_thread::sleep_for(35ms);
  DispatchQueueTestHarness::drain();
  const auto intermediate = -row->contentView()->transform().tX;
  expect(first > expanded - 15 && intermediate < first && intermediate > 150,
         "disarming springs from the displayed position toward the finger");
  settle();
  expect(std::abs(row->contentView()->transform().tX + 150) < .1f,
         "disarmed swipe catches up to the held finger");
  Send::send(window, retreat, UITouchPhase::moved, {20, 22});
  settle();
  Send::send(window, retreat, UITouchPhase::moved, {360, 22});
  Send::send(window, retreat, UITouchPhase::ended, {360, 22});
  settle();
  expect(!performed && row->contentView()->transform().isIdentity() &&
             row->interactions().size() == initialInteractions,
         "release during return uses finger travel and leaves no feedback behind");
  drag(360, 20, 22);
  expect(performed == 1, "full swipe performs first action once");
  if (!completion)
    return;
  auto stale = completion;
  c->reloadData();
  window->layoutIfNeeded();
  row = c->cellForItemAtIndexPath({0, 0});
  c->setSemanticContentAttribute(UISemanticContentAttribute::forceRightToLeft);
  drag(20, 360, 22);
  expect(performed == 2, "RTL maps a rightward swipe to trailing");
  stale(true);
  DispatchQueueTestHarness::drain();
  drag(20, 360, 22);
  expect(performed == 2,
         "stale completion cannot release pending action on reused row");
  completion(false);
  completion(true);
  settle();
  expect(row->contentView()->transform().isIdentity(),
         "unsuccessful action returns to rest and ignores second completion");
  c->setEditing(true);
  drag(20, 360, 22);
  expect(performed == 2, "editing suppresses swipe");
  c->setEditing(false);
  drag(20, 360, 22);
  expect(performed == 3, "leaving editing restores provider");
  if (completion)
    completion(true);
  row->prepareForReuse();
  DispatchQueueTestHarness::drain();
}
void rejectedControlAdmission() {
  class RejectingControl : public UIControl {
  public:
    int cancellations = 0, feedbackCancellations = 0;
    bool beginTracking(const std::shared_ptr<UITouch> &,
                       const std::shared_ptr<UIEvent> &) override {
      return false;
    }
    void
    cancelTracking(const std::shared_ptr<UIEvent> &event = nullptr) override {
      ++cancellations;
      UIControl::cancelTracking(event);
    }
    void contactFeedbackCancelled() override { ++feedbackCancellations; }
  };
  auto window = new_shared<UIWindow>();
  window->setFrame({0, 0, 200, 100});
  auto control = new_shared<RejectingControl>();
  control->setFrame({0, 0, 100, 50});
  window->addSubview(control);
  int actions = 0;
  control->addAction(UIAction("Action", [&] { ++actions; }),
                     UIControlEvent::primaryActionTriggered);
  auto touch = new_shared<UITouch>(509, NXKit::NXPoint{30, 20}, Timer());
  UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::began,
                                       {30, 20});
  expect(!control->isTracking() && control->feedbackCancellations == 1,
         "declining tracking retires early contact feedback immediately");
  UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::ended,
                                       {30, 20});
  DispatchQueueTestHarness::drain();
  expect(control->cancellations == 0 && actions == 0,
         "an unaccepted control contact does not receive a late tracking "
         "cancellation or action");
}
void listAccessoryGeometry() {
  auto cell = new_shared<UICollectionViewListCell>();
  cell->setFrame({0, 0, 370, 48});
  cell->setListAppearance(
      UICollectionLayoutListConfiguration::Appearance::insetGrouped, true, true,
      false);
  cell->setAccessories({UICellAccessory::disclosureIndicator()});
  cell->layoutIfNeeded();
  std::shared_ptr<UIImageView> disclosure;
  std::shared_ptr<UIView> separator;
  for (const auto &view : cell->subviews()) {
    if (auto image = std::dynamic_pointer_cast<UIImageView>(view))
      disclosure = image;
    if (!view->isHidden() && view->frame().height() == 1)
      separator = view;
  }
  expect(
      disclosure && disclosure->frame() == NXKit::NXRect(340, 17, 14, 14) &&
          disclosure->contentMode() == UIViewContentMode::center,
      "disclosure keeps its native square slot without enlarging its symbol");
  expect(cell->contentView()->frame().width() == 340,
         "trailing disclosure reserves the native content width");
  expect(
      separator && separator->frame() == NXKit::NXRect(16, 47, 338, 1),
      "inset-grouped separator respects both live margins and point thickness");
  cell->setLayoutMargins({0, 22, 0, 30});
  cell->setFrame({0, 0, 260, 60});
  cell->layoutIfNeeded();
  expect(disclosure && disclosure->frame() == NXKit::NXRect(216, 23, 14, 14) &&
             separator && separator->frame() == NXKit::NXRect(22, 59, 208, 1),
         "list accessory and separator geometry follows resized bounds and "
         "margins");
  cell->setEditing(true);
  cell->layoutIfNeeded();
  bool visibleDisclosure = false;
  for (const auto &view : cell->subviews())
    visibleDisclosure |= bool(std::dynamic_pointer_cast<UIImageView>(view));
  expect(!visibleDisclosure && cell->contentView()->frame().width() == 260,
         "editing removes the conditional disclosure and releases its space");

  class TraitRoot : public UIView {
  public:
    std::shared_ptr<UITraitCollection> inherited =
        GlassMaterialTestHarness::traits(3);
    std::shared_ptr<UITraitCollection> traitsForSubviews() const override {
      return inherited;
    }
  };
  auto traitRoot = new_shared<TraitRoot>();
  traitRoot->setFrame({0, 0, 370, 44});
  traitRoot->addSubview(cell);
  cell->setLayoutMargins({0,16,0,16});
  cell->setEditing(false);
  cell->setFrame({0,0,370,44});
  cell->setListAppearance(UICollectionLayoutListConfiguration::Appearance::sidebar,true,false,false);
  cell->setAccessories({UICellAccessory::multiselect(UICellAccessory::Displayed::always)});
  cell->setSelected(false);cell->layoutIfNeeded();
  std::shared_ptr<UIImageView> unchecked;
  std::shared_ptr<UIView> sidebarSeparator;
  for(auto child:cell->subviews()) {
    if(auto image=std::dynamic_pointer_cast<UIImageView>(child))unchecked=image;
    if(child->frame().height()==1)sidebarSeparator=child;
  }
  expect(unchecked && unchecked->tintColor()==UIColor::tertiaryLabel &&
             std::abs(unchecked->frame().midX()-30)<.01f &&
             unchecked->bounds().size==unchecked->image()->size(),
         "unchecked multiselect retains natural glyph size and native leading alignment with tertiary ink");
  expect(sidebarSeparator && sidebarSeparator->frame()==NXKit::NXRect{52,43,302,1},
         "sidebar separator follows actual content after the leading accessory");
  cell->setSelected(true);cell->layoutIfNeeded();
  bool checkedTint=false;
  for(auto child:cell->subviews())if(auto image=std::dynamic_pointer_cast<UIImageView>(child))checkedTint=image->tintColor()==cell->tintColor();
  expect(checkedTint,"selected multiselect uses the current accent tint");
  cell->setSelected(false);
  cell->setFrame({0, 0, 370, 44});
  cell->setLayoutMargins({0, 16, 0, 16});
  cell->setAccessories({UICellAccessory::popUpMenu(std::make_shared<UIMenu>(
      "", std::vector<std::shared_ptr<UIMenuElement>>{
              std::make_shared<UIAction>("Choice", [] {})}))});
  cell->layoutIfNeeded();
  std::shared_ptr<UIView> popupSlot;
  std::shared_ptr<UIButton> popup;
  for (const auto &view : cell->subviews()) {
    if (view->frame() != NXKit::NXRect(340, 15, 14, 14))
      continue;
    popupSlot = view;
    for (const auto &child : view->subviews())
      if (auto button = std::dynamic_pointer_cast<UIButton>(child))
        popup = button;
  }
  auto metrics =
      popup && popup->configuration()
          ? popup->configuration()->preferredSymbolConfigurationForImage()
          : std::optional<UIImageSymbolConfiguration>{};
  expect(popupSlot && popup && metrics && metrics->pointSize() == 13 &&
             metrics->weight() == UIImageSymbolWeight::semibold &&
             metrics->scale() == UIImageSymbolScale::medium &&
             (!popup->currentImage() || popup->currentImage()->scale() == 3),
         "popup preserves its explicit list symbol metrics in the native "
         "square slot");
  if (popup) {
    const auto fitted = popup->sizeThatFits({14, 10000});
    expect(popup->bounds().height() >= fitted.height,
           "a tall popup glyph retains fitting height instead of shrinking "
           "into its slot");
    int opened = 0;
    popup->addAction(UIAction("Observe menu", [&] { ++opened; }),
                     UIControlEvent::menuActionTriggered);
    auto window = new_shared<UIWindow>();
    window->setFrame({0, 0, 402, 300});
    window->addSubview(traitRoot);
    window->layoutIfNeeded();
    const auto point = popup->convertToView(
        {popup->bounds().midX(), popup->bounds().midY()}, window);
    const auto hit = window->hitTest(point, nullptr);
    expect(hit && (hit == popup || hit->isDescendantOf(popup)),
           "list popup's visible center reaches its embedded control");
    auto touch = new_shared<UITouch>(510, point, Timer());
    UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::began,
                                         point);
    UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::ended,
                                         point);
    // Menu installation is deferred out of input arbitration. Advance the
    // main queue after the complete tap, including same-frame quick taps.
    DispatchQueueTestHarness::drain();
    window->layoutIfNeeded();
    expect(opened == 1 && popup->isHeld(),
           "a routed tap opens a popup menu inside a list cell exactly once");
    DispatchQueueTestHarness::drain();
    expect(opened == 1,
           "one quick popup contact cannot install the menu twice");
    popup->setMenu(nullptr);
  }
}
void lists() {
  auto view = new_shared<UICollectionView>(
      NXKit::NXRect{0, 0, 402, 400},
      std::make_shared<UICollectionViewFlowLayout>());
  view->setLayoutMargins({0, 16, 0, 16});
  view->registerClass([] { return new_shared<UICollectionViewListCell>(); },
                      "List");
  using Source = UICollectionViewDiffableDataSource<int, int>;
  int cellRequests = 0;
  auto source = std::make_shared<Source>(view, [&cellRequests](auto collection, auto path,
                                                  const int &id) {
    ++cellRequests;
    auto cell = std::dynamic_pointer_cast<UICollectionViewListCell>(
        collection->dequeueReusableCellWithReuseIdentifier("List", path));
    auto config = cell->defaultContentConfiguration();
    config.text =
        id == 1 ? "A long collection item that must grow when its available "
                  "width becomes smaller and wrap across several lines"
                : "Short";
    cell->setContentConfiguration(config);
    return cell;
  });
  view->dataSource = source;
  source->supplementaryViewProvider = [](auto, const auto &, auto) {
    auto cell = new_shared<UICollectionViewListCell>();
    auto config = UIListContentConfiguration::header();
    config.text = "Header";
    cell->setContentConfiguration(config);
    return cell;
  };
  auto c = UICollectionLayoutListConfiguration(
      UICollectionLayoutListConfiguration::Appearance::insetGrouped);
  c.setHeaderMode(
      UICollectionLayoutListConfiguration::HeaderMode::supplementary);
  view->setCollectionViewLayout(UICollectionViewCompositionalLayout::list(c));
  Source::Snapshot snapshot;
  snapshot.appendSections({0, 1});
  snapshot.appendItems({1, 2}, 0);
  snapshot.appendItems({3}, 1);
  source->apply(snapshot, false);
  view->layoutIfNeeded();
  const auto layout = view->collectionViewLayout();
  auto a = layout->layoutAttributesForItemAtIndexPath({0, 0});
  auto b = layout->layoutAttributesForItemAtIndexPath({1, 0});
  expect(a && b && a->frame.minX() == 16 && a->frame.width() == 370 &&
             a->frame.maxY() == b->frame.minY(),
         "list rows use live margins and adjacent self-sized frames");
  auto height = a->frame.height();
  const auto requestsBeforeExpansion = cellRequests;
  view->setFrame({0, 0, 402, 700});
  view->layoutIfNeeded();
  const auto expanded = layout->layoutAttributesForItemAtIndexPath({0, 0});
  expect(cellRequests == requestsBeforeExpansion && a && expanded && expanded->frame == a->frame,
         "a taller viewport keeps the same measured list rows");
  view->setFrame({0, 0, 220, 400});
  view->layoutIfNeeded();
  a = layout->layoutAttributesForItemAtIndexPath({0, 0});
  expect(a && a->frame.width() == 188 && a->frame.height() > height,
         "estimated list height responds to narrower bounds");
  int headers = 0;
  for (auto attr :
       layout->layoutAttributesForElementsInRect({0, 0, 1000, 1000}))
    headers += !attr.representedElementKind.empty();
  expect(headers == 2,
         "each configured section emits its supplementary header");

  auto responsive = std::make_shared<UICollectionViewCompositionalLayout>(
      [c](int, const NSCollectionLayoutEnvironment& environment) {
        const auto plain = UICollectionLayoutListConfiguration(
            UICollectionLayoutListConfiguration::Appearance::plain);
        return NSCollectionLayoutSection::list(
            environment.effectiveContentSize().height > 500 ? plain : c, environment);
      });
  view->setCollectionViewLayout(responsive);
  view->layoutIfNeeded();
  const auto shortRow = responsive->layoutAttributesForItemAtIndexPath({0, 0});
  expect(shortRow && shortRow->frame.minX() == 16,
         "custom section provider sees the smaller viewport");
  view->setFrame({0, 0, 220, 700});
  view->layoutIfNeeded();
  const auto tallRow = responsive->layoutAttributesForItemAtIndexPath({0, 0});
  expect(tallRow && tallRow->frame.minX() == 0,
         "custom section provider sees a height-only viewport change");
  view->selectItemAtIndexPath({0, 0});
  Source::Snapshot reordered;
  reordered.appendSections({0});
  reordered.appendItems({2, 1, 3});
  source->apply(reordered, false);
  expect(view->indexPathsForSelectedItems() == std::vector<IndexPath>{{1, 0}},
         "diffable selection follows a reordered identifier");
}
void collectionBackgroundControls() {
  auto flow = std::make_shared<UICollectionViewFlowLayout>();
  flow->setItemSize({100, 40});
  auto collection = new_shared<UICollectionView>(
      NXKit::NXRect{0, 0, 100, 150}, flow);
  collection->setContentInsetAdjustmentBehavior(
      UIScrollViewContentInsetAdjustmentBehavior::never);
  auto background = new_shared<UIView>();
  auto control = new_shared<UIControl>();
  control->setFrame({0, 0, 100, 150});
  background->addSubview(control);
  collection->setBackgroundView(background);
  collection->registerClass([] { return new_shared<UICollectionViewCell>(); },
                            "Cell");
  using Source = UICollectionViewDiffableDataSource<int, int>;
  auto source = std::make_shared<Source>(
      collection, [](auto view, auto path, const int &) {
        return view->dequeueReusableCellWithReuseIdentifier("Cell", path);
      });
  collection->dataSource = source;
  Source::Snapshot snapshot;
  snapshot.appendSections({0});
  snapshot.appendItems({1, 2}, 0);
  source->apply(snapshot, false);
  collection->layoutIfNeeded();

  const auto cell = collection->cellForItemAtIndexPath({0, 0});
  const auto hit = collection->hitTest({25, 20}, nullptr);
  expect(cell && hit && (hit == cell || hit->isDescendantOf(cell)),
         "interactive collection cells stay in front of background controls");
  if (cell)
    cell->setUserInteractionEnabled(false);
  expect(collection->hitTest({25, 20}, nullptr) == control &&
             collection->hitTest({25, 45}, nullptr) == control,
         "noninteractive cells and gaps pass hits to background controls");
}
void delegateSizedFlowSpacing() {
  class Delegate : public UICollectionViewDelegateFlowLayout {
    NXKit::NXSize collectionViewLayoutSizeForItemAtIndexPath(
        const std::shared_ptr<UICollectionView> &,
        const std::shared_ptr<UICollectionViewLayout> &, IndexPath path) override {
      constexpr NXFloat widths[]{110, 95, 115, 100, 100};
      return {widths[path.item()], 40};
    }
  };
  auto flow = std::make_shared<UICollectionViewFlowLayout>();
  flow->setMinimumInteritemSpacing(20);
  flow->setSectionInset({0, 20, 0, 20});
  auto collection = new_shared<UICollectionView>(
      NXKit::NXRect{0, 0, 440, 150}, flow);
  auto delegate = std::make_shared<Delegate>();
  collection->delegate = delegate;
  collection->registerClass([] { return new_shared<UICollectionViewCell>(); },
                            "Cell");
  using Source = UICollectionViewDiffableDataSource<int, int>;
  auto source = std::make_shared<Source>(
      collection, [](auto view, auto path, const int &) {
        return view->dequeueReusableCellWithReuseIdentifier("Cell", path);
      });
  collection->dataSource = source;
  Source::Snapshot snapshot;
  snapshot.appendSections({0});
  snapshot.appendItems({1, 2, 3, 4, 5}, 0);
  source->apply(snapshot, false);
  collection->layoutIfNeeded();

  const auto full = flow->layoutAttributesForItemAtIndexPath({1, 0});
  const auto last = flow->layoutAttributesForItemAtIndexPath({4, 0});
  expect(full && last && full->frame.minX() == 170 && last->frame.minX() == 140,
         "delegate-sized flow layouts justify wrapping rows and keep minimum spacing in the last row");
}
void shortCollectionListBounces() {
  const UICollectionLayoutListConfiguration configuration(
      UICollectionLayoutListConfiguration::Appearance::insetGrouped);
  const auto listLayout = [&] {
    return std::make_shared<UICollectionViewCompositionalLayout>(
        [configuration](int, const NSCollectionLayoutEnvironment &environment) {
          return NSCollectionLayoutSection::list(configuration, environment);
        });
  };
  const NXKit::NXRect frame{0, 0, 402, 500};
  auto window = new_shared<UIWindow>();
  window->setFrame(frame);
  auto collection = new_shared<UICollectionView>(
      frame, std::make_shared<UICollectionViewFlowLayout>());
  window->addSubview(collection);
  collection->setDragSmoothingEnabled(false);

  int touchId = 560;
  const auto pull = [&](bool shouldBounce) {
    window->layoutIfNeeded();
    const auto rest = collection->contentOffset();
    auto touch = new_shared<UITouch>(++touchId, NXKit::NXPoint{160, 130}, Timer());
    UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::began, {160, 130});
    UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::moved, {161, 152});
    UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::moved, {164, 180});
    UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::moved, {174, 245});
    const auto offset = collection->contentOffset();
    expect(collection->isDragging() == shouldBounce &&
               (shouldBounce ? offset.y < rest.y - 20 : offset.y == rest.y),
           "short collection content rubber-bands only with the applicable policy");
    expect(offset.x == rest.x, "a vertical list pull keeps the fitting horizontal axis fixed");
    UIGestureRecognizerTestHarness::send(window, touch, UITouchPhase::ended, {174, 245});
    UIScrollViewPhysicsTestHarness::finish(collection);
    expect(collection->contentOffset() == rest, "the vertical pull settles back to the resting offset");
  };

  expect(!collection->alwaysBounceVertical(), "a plain flow layout leaves short-content bounce off");
  pull(false);
  collection->setCollectionViewLayout(listLayout());
  expect(collection->alwaysBounceVertical() && !collection->alwaysBounceHorizontal(),
         "installing a list layout enables short-content bounce only on the vertical axis");
  pull(true);

  using Source = UICollectionViewDiffableDataSource<int, int>;
  auto source = std::make_shared<Source>(collection, [](auto, auto, const int &) {
    return new_shared<UICollectionViewListCell>();
  });
  collection->dataSource = source;
  Source::Snapshot snapshot;
  snapshot.appendSections({0});
  snapshot.appendItems({1});
  source->apply(snapshot, false);
  pull(true);
  collection->setCollectionViewLayout(std::make_shared<UICollectionViewFlowLayout>());
  expect(collection->alwaysBounceVertical(), "UIKit retains the list default after a later flow layout");

  collection->setBounces(false);
  collection->setCollectionViewLayout(listLayout());
  expect(collection->alwaysBounceVertical() && !collection->bounces(),
         "the list default preserves an explicit bounce opt-out");
  pull(false);

  auto optedOut = new_shared<UICollectionView>(frame, std::make_shared<UICollectionViewFlowLayout>());
  optedOut->setAlwaysBounceVertical(false);
  optedOut->setCollectionViewLayout(listLayout());
  expect(!optedOut->alwaysBounceVertical(), "a preexisting explicit false takes priority over the list default");
  auto directList = new_shared<UICollectionView>(frame, UICollectionViewCompositionalLayout::list(configuration));
  expect(directList->alwaysBounceVertical(), "a collection initialized with a list also receives the default");
}
void shrinkingListKeepsHorizontalInsetsStable() {
  std::vector<NXFloat> widths;
  const UICollectionLayoutListConfiguration configuration(
      UICollectionLayoutListConfiguration::Appearance::plain);
  auto layout = std::make_shared<UICollectionViewCompositionalLayout>(
      [&](int, const NSCollectionLayoutEnvironment &environment) {
        widths.push_back(environment.effectiveContentSize().width);
        return NSCollectionLayoutSection::list(configuration, environment);
      });
  auto list = new_shared<UICollectionView>(NXRect{0, 0, 600, 500}, layout);
  Internal::PresentationViewAccess::setSafeAreaOverride(*list, UIEdgeInsets{0, 40, 0, 30});
  using Source = UICollectionViewDiffableDataSource<int, int>;
  auto source = std::make_shared<Source>(list, [](auto, auto, const int &) {
    return new_shared<UICollectionViewCell>();
  });
  list->dataSource = source;
  Source::Snapshot snapshot;
  snapshot.appendSections({0});
  snapshot.appendItems({1}, 0);
  source->apply(snapshot, false);
  list->layoutIfNeeded();
  widths.clear();

  list->setFrame({0, 0, 360, 500});
  list->layoutIfNeeded();
  expect(widths == std::vector<NXFloat>{290},
         "a shrinking list measures once at the new safe width");
  expect(list->adjustedContentInset().left == 0 &&
             list->adjustedContentInset().right == 0,
         "a fitted list has no automatic horizontal scroll insets");
  list->setAlwaysBounceHorizontal(true);
  list->layoutIfNeeded();
  expect(list->adjustedContentInset().left == 40 &&
             list->adjustedContentInset().right == 30,
         "horizontal bouncing still opts in to automatic horizontal insets");
}
void tree() {
  auto view = new_shared<UICollectionView>(
      NXKit::NXRect{0, 0, 300, 300},
      std::make_shared<UICollectionViewFlowLayout>());
  using Source = UICollectionViewDiffableDataSource<int, int>;
  auto source = std::make_shared<Source>(view, [](auto, auto, const int &) {
    return new_shared<UICollectionViewCell>();
  });
  view->dataSource = source;
  Source::SectionSnapshot section;
  section.append({10});
  section.append({11, 12}, 10);
  section.append({13}, 12);
  source->apply(section, 0, false);
  expect(view->numberOfItemsInSection(0) == 1,
         "section descendants initially collapse");
  int expanded = 0;
  source->sectionSnapshotHandlers.willExpandItem = [&](const int &) {
    ++expanded;
  };
  expect(source->collectionViewToggleExpansionAtIndexPath({0, 0}) &&
             view->numberOfItemsInSection(0) == 3 && expanded == 1,
         "outline expansion emits its hook and exposes direct children");
  source->collectionViewToggleExpansionAtIndexPath({2, 0});
  expect(view->numberOfItemsInSection(0) == 4 &&
             source->itemIdentifierForIndexPath({3, 0}) == 13,
         "nested expansion preserves depth-first order");
  source->collectionViewToggleExpansionAtIndexPath({0, 0});
  expect(view->numberOfItemsInSection(0) == 1,
         "parent collapse hides all expanded descendants");
}
class SearchObserver : public UISearchControllerDelegate,
                       public UISearchResultsUpdating {
public:
  int will = 0, did = 0, updates = 0;
  void willPresentSearchController(
      const std::shared_ptr<UISearchController> &) override {
    ++will;
  }
  void didDismissSearchController(
      const std::shared_ptr<UISearchController> &) override {
    ++did;
  }
  void updateSearchResultsForSearchController(
      const std::shared_ptr<UISearchController> &) override {
    ++updates;
  }
};
void sidebarLayout() {
  auto layout = UICollectionViewCompositionalLayout::list([] {
    UICollectionLayoutListConfiguration c(UICollectionLayoutListConfiguration::Appearance::sidebar);
    c.setHeaderMode(UICollectionLayoutListConfiguration::HeaderMode::firstItemInSection);
    return c;
  }());
  auto collection = new_shared<UICollectionView>(NXKit::NXRect{0,0,402,400}, layout);
  collection->setLayoutMargins({0,16,0,16});
  collection->registerClass([] { return new_shared<UICollectionViewListCell>(); }, "sidebar");
  bool configuredBeforeProvider = true;
  using Source = UICollectionViewDiffableDataSource<int,int>;
  auto source = std::make_shared<Source>(collection, [&](auto view, auto path, const int&) {
    auto cell = std::dynamic_pointer_cast<UICollectionViewListCell>(view->dequeueReusableCellWithReuseIdentifier("sidebar", path));
    auto c = cell->defaultContentConfiguration();
    configuredBeforeProvider &= c.textProperties.color == UIColor::secondaryLabel;
    c.text = "Header";cell->setContentConfiguration(c);return cell;
  });
  collection->dataSource = source;
  Source::Snapshot snapshot;snapshot.appendSections({0,1});
  snapshot.appendItems({10},0);snapshot.appendItems({20},1);source->apply(snapshot,false);
  collection->layoutIfNeeded();
  const auto first = layout->layoutAttributesForItemAtIndexPath({0,0});
  const auto second = layout->layoutAttributesForItemAtIndexPath({0,1});
  if (!(configuredBeforeProvider && first && second && first->frame == NXKit::NXRect{16,0,370,44} && second->frame == NXKit::NXRect{16,54,370,44} && collection->contentSize().height == 108)) {
    std::cerr << "Sidebar measured beforeProvider=" << configuredBeforeProvider;
    if(first)std::cerr << " first=" << first->frame.minX() << "," << first->frame.minY() << "," << first->frame.width() << "," << first->frame.height();
    if(second)std::cerr << " second=" << second->frame.minX() << "," << second->frame.minY() << "," << second->frame.width() << "," << second->frame.height();
    std::cerr << " content=" << collection->contentSize().height << '\n';
  }
  expect(configuredBeforeProvider && first && second &&
             first->frame == NXKit::NXRect{16,0,370,44} &&
             second->frame == NXKit::NXRect{16,54,370,44} &&
             collection->contentSize().height == 108,
         "sidebar headers inherit context before provider setup and retain native section spacing");
}
void search() {
  auto controller = new_shared<UISearchController>();
  expect(controller->searchBar()->sizeThatFits({402, 1000}).height == 54,
         "search bar reserves its native navigation row height");
  auto observer = std::make_shared<SearchObserver>();
  controller->delegate = observer;
  controller->searchResultsUpdater = observer;
  controller->searchBar()->setPlaceholder("Поиск");
  const auto field=controller->searchBar()->searchTextField();
  controller->searchBar()->setFrame({0,0,402,54});field->layoutIfNeeded();
  const auto caret=field->subviews().back();
  expect(caret->frame().minX()==0&&caret->frame().width()==2,
         "the empty field's caret starts before the attributed placeholder");
  controller->setActive(true);
  controller->setActive(true);
  expect(observer->will == 1 && controller->searchBar()->showsCancelButton(),
         "search activates once with cancel chrome");
  field->insertText("манга");field->layoutIfNeeded();
  expect(caret->frame().minX()>0,"typed text moves the caret beyond the insertion origin");
  expect(observer->updates == 1 && controller->searchBar()->text() == "манга",
         "portable text events reach the results updater");
  controller->setActive(false);
  expect(observer->did == 1 && controller->searchBar()->text().empty() &&
             !controller->searchBar()->showsCancelButton(),
         "dismissal clears search and cancel state");
}
void searchBarAppearanceAndDelegate() {
  struct Observer final : UISearchBarDelegate {
    bool allowEdits = false;
    int changes = 0;
    UISearchBarTextRange lastRange;
    bool searchBarShouldChangeTextInRange(const std::shared_ptr<UISearchBar> &,
                                         UISearchBarTextRange range,
                                         const std::string &) override {
      lastRange = range;
      return allowEdits;
    }
    void searchBarTextDidChange(const std::shared_ptr<UISearchBar> &,
                               const std::string &) override {
      ++changes;
    }
  };

  auto bar = new_shared<UISearchBar>(NXRect{0, 0, 402, 64});
  bar->setPlaceholder("Search");
  auto field = bar->searchTextField();
  bar->layoutIfNeeded();
  auto capsule = field->superview().lock();
  auto label = std::dynamic_pointer_cast<UILabel>(field->subviews().front());
  expect(bar->sizeThatFits({402, 200}).height == 64 && capsule->bounds().height() == 44 &&
             label && label->font()->pointSize() == 17 && label->fontWeight() == UIFontWeightMedium &&
             field->frame().minX() == 40,
         "standalone search uses the measured field height, font and text inset");
  const auto emptyWidth = field->frame().width();
  const auto fieldMaterial = capsule->superview().lock();
  const auto glassOpacity = [&] {
    const auto value = fieldMaterial->layer()->value("backdropOpacity");
    return value ? std::any_cast<NXFloat>(*value) : 0.f;
  };
  bar->setSearchBarStyle(UISearchBarStyle::minimal);
  bar->layoutIfNeeded();
  expect(glassOpacity() == 1 && !bar->showsCancelButton(),
         "minimal standalone search retains its material with cancel hidden");
  bar->setSearchBarStyle(UISearchBarStyle::prominent);
  bar->layoutIfNeeded();
  expect(glassOpacity() == 1,
         "prominent standalone search also retains its field material");
  bar->setEnabled(false);
  bar->layoutIfNeeded();
  expect(glassOpacity() == 0, "disabled search suspends the interactive field material");
  const auto surface = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(2, 2));
  const auto custom = std::make_shared<UIImage>(std::make_shared<NXKit::CGImage>(surface->makeImageSnapshot()), 1);
  bar->setSearchFieldBackgroundImage(custom, UIControlState::disabled);
  bar->layoutIfNeeded();
  const auto background = std::dynamic_pointer_cast<UIImageView>(capsule->subviews().front());
  expect(background && background->image() == custom && glassOpacity() == 0,
         "an explicit disabled background image overrides the disabled field fill");
  bar->setSearchFieldBackgroundImage(nullptr, UIControlState::disabled);
  bar->setEnabled(true);
  bar->setSearchBarStyle(UISearchBarStyle::minimal);
  expect(bar->keyboardType() == UIKeyboardType::default_ &&
             bar->autocapitalizationType() == UITextAutocapitalizationType::none &&
             bar->autocorrectionType() == UITextAutocorrectionType::default_,
         "search initializes its portable keyboard traits");
  bar->setKeyboardType(UIKeyboardType::emailAddress);
  bar->setAutocapitalizationType(UITextAutocapitalizationType::words);
  bar->setAutocorrectionType(UITextAutocorrectionType::no);
  expect(field->keyboardType() == UIKeyboardType::emailAddress &&
             field->autocapitalizationType() == UITextAutocapitalizationType::words &&
             field->autocorrectionType() == UITextAutocorrectionType::no,
         "custom keyboard traits route to the editable field");

  auto observer = std::make_shared<Observer>();
  bar->delegate = observer;
  field->insertText("м");
  expect(bar->text().empty() && observer->changes == 0,
         "editing veto blocks a text update and notification");
  observer->allowEdits = true;
  field->insertText("м");
  bar->layoutIfNeeded();
  expect(bar->text() == "м" && emptyWidth - field->frame().width() == 37,
         "populated search reserves space for the clear accessory");
  auto activeAccessory = [&] {
    for (const auto &sibling : capsule->subviews())
      if (auto control = std::dynamic_pointer_cast<UIControl>(sibling);
          control && control != field && !control->isHidden())
        return control;
    return std::shared_ptr<UIControl>{};
  };
  auto clear = activeAccessory();
  expect(clear && clear->bounds().width() == 37 &&
             clear->subviews().front()->bounds().size == NXKit::NXSize{20, 20},
         "clear glyph size and touch area stay independent");
  clear->sendActions(UIControlEvent::primaryActionTriggered);
  expect(bar->text().empty() && observer->changes == 2 &&
             observer->lastRange.location == 0 && observer->lastRange.length == 2,
         "clear dispatches one editing change and reports the full UTF-8 range");
  bar->setEnabled(false);
  field->insertText("ignored");
  expect(bar->text().empty() && !field->isEnabled() && !bar->canBecomeFirstResponder(),
         "disabling search prevents direct editing and focus");
  bar->setEnabled(true);

  bar->setSearchTextPositionAdjustment({2, -1});
  bar->setPositionAdjustment({1, 2}, UISearchBarIcon::search);
  bar->layoutIfNeeded();
  expect(field->frame().minX() == 42 && field->frame().minY() == -1 &&
             bar->positionAdjustmentForSearchBarIcon(UISearchBarIcon::search) == UIOffset{1, 2},
         "position customization changes layout and round trips");
  bar->setPrompt("Find");
  bar->setScopeButtonTitles({"All", "Favorites"});
  bar->setShowsScopeBar(true);
  bar->setSelectedScopeButtonIndex(1);
  bar->setSelectedScopeButtonIndex(5);
  bar->setFrame({0, 0, 402, 145});
  bar->layoutIfNeeded();
  expect(bar->sizeThatFits({402, 200}).height == 145 &&
             bar->selectedScopeButtonIndex() == 1 && bar->prompt() == "Find",
         "prompt and scope are included in fitting size and invalid selection is ignored");
  auto scopeHit = false;
  for (const auto &subview : bar->subviews()) {
    if (!std::dynamic_pointer_cast<UISegmentedControl>(subview))
      continue;
    auto target = bar->hitTest(subview->center(), nullptr);
    while (target && target != subview)
      target = target->superview().lock();
    scopeHit = target == subview;
  }
  expect(scopeHit, "the scope control is reachable below the search field");

  auto controller = new_shared<UISearchController>();
  controller->searchBar()->setShowsCancelButton(false);
  controller->searchBar()->setShowsScopeBar(false);
  controller->setActive(true);
  expect(!controller->automaticallyShowsCancelButton() && !controller->searchBar()->showsCancelButton() &&
             !controller->automaticallyShowsScopeBar() && !controller->searchBar()->showsScopeBar(),
         "explicit search chrome visibility opts out of controller management");
}

void segments() {
  auto control = new_shared<UISegmentedControl>(
      std::vector<std::string>{"Описание", "Главы", "Коментарии"});
  int changes = 0;
  control->addAction(UIAction("", [&] { ++changes; }),
                     UIControlEvent::valueChanged);
  control->setSelectedSegmentIndex(0);
  expect(changes == 0,
         "programmatic segment selection does not send valueChanged");
  std::vector<std::shared_ptr<UIControl>> buttons;
  for (const auto &row : control->subviews())
    for (const auto &view : row->subviews())
      if (auto button = std::dynamic_pointer_cast<UIControl>(view))
        buttons.push_back(button);
  buttons[1]->performPrimaryAction();
  buttons[1]->performPrimaryAction();
  expect(changes == 1 && control->selectedSegmentIndex() == 1,
         "user segment changes emit once");
  control->insertSegmentWithTitle("New", 0);
  expect(control->selectedSegmentIndex() == 2,
         "inserting before selection preserves selected segment");
  control->removeSegmentAtIndex(2);
  expect(control->selectedSegmentIndex() == -1,
         "removing selected segment clears selection");
  control->setEnabled(false);
  buttons[0]->performPrimaryAction();
  expect(changes == 1, "disabled segments suppress actions");
}
void labelStrategy() {
  auto label = new_shared<UILabel>();
  label->setFont(UIFont::systemFontOfSize(12, UIFontWeightSemibold));
  label->setNumberOfLines(2);
  label->setText("Начало после конца");
  label->setLineBreakStrategy(NSLineBreakStrategy::none);
  auto greedy = label->sizeThatFits({104, 1000});
  label->setLineBreakStrategy(NSLineBreakStrategy::standard);
  auto standard = label->sizeThatFits({104, 1000});
  expect(standard.height == greedy.height && standard.width < greedy.width,
         "standard label strategy avoids a short orphan without adding a line");
}
} // namespace
int main() {
  SkiaCtx::_main = std::make_shared<Internal::RasterTestContext>();
  feedbackAndSliding();
  alerts();
  toolbar();
  rejectedControlAdmission();
  listAccessoryGeometry();
  swipe();
  directionalSwipes();
  lists();
  collectionBackgroundControls();
  delegateSizedFlowSpacing();
  shortCollectionListBounces();
  shrinkingListKeepsHorizontalInsetsStable();
  tree();
  sidebarLayout();
  search();
  searchBarAppearanceAndDelegate();
  segments();
  labelStrategy();
  if (!failures)
    std::cout
        << "Collection list, tree, search, segment and label tests passed\n";
  return failures ? 1 : 0;
}
