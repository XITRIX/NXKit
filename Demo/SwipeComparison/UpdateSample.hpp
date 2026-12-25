#pragma once
#include <DispatchQueue.h>
#include <UIKit.h>

namespace UpdateComparison {
using namespace NXKit;

class Row : public UICollectionViewListCell {
  std::shared_ptr<UIView> marker = new_shared<UIView>();

public:
  int identifier = 0;
  NXFloat height = 0;
  Row() {
    setBackgroundColor(UIColor::white);
    marker->setBackgroundColor(UIColor::black);
    contentView()->addSubview(marker);
  }
  NXSize sizeThatFits(NXSize size) override { return {size.width, height}; }
  void layoutSubviews() override {
    UICollectionViewListCell::layoutSubviews();
    marker->setFrame({50.f + 34 * identifier, bounds().midY() - 10, 20, 20});
  }
};

class Sample : public UIViewController {
  using Source = UICollectionViewDiffableDataSource<int, int>;
  std::shared_ptr<Source> source;
  std::shared_ptr<UICollectionView> collection;
  std::shared_ptr<UIView> cue = new_shared<UIView>();
  int step = 0;
  bool tall = false;

  void advance() { cue->setFrame({10.f + 30 * ++step, 110, 12, 12}); }
  void run() {
    advance();
    auto s = source->snapshot();
    switch (step) {
    case 1:
      s.insertItemsBeforeItem({5}, 1);
      break;
    case 2:
      s.deleteItems({5});
      break;
    case 3:
      s.moveItemAfterItem(1, 3);
      break;
    case 4:
      s.deleteItems({2});
      s.insertItemsBeforeItem({6}, 3);
      break;
    case 5:
      tall = true;
      s.reconfigureItems({6});
      break;
    case 6:
      s.deleteItems({3});
      s.insertItemsBeforeItem({7}, 6);
      break;
    case 7:
      s.insertSectionsBeforeSection({1}, 0);
      s.appendItems({8}, 1);
      break;
    case 8:
      s.moveSectionAfterSection(1, 0);
      break;
    case 9:
      s.deleteItems({8});
      s.appendItems({9}, 1);
      s.reloadSections({1});
      break;
    case 10:
      s.deleteSections({1});
      break;
    }
    source->apply(std::move(s));
    if (step < 10)
      schedule(.85);
  }
  void schedule(double delay) {
    DispatchQueue::main()->asyncAfter(delay, [weak = weak_from_base<Sample>()] {
      if (auto self = weak.lock())
        self->run();
    });
  }

public:
  void viewDidLoad() override {
    UIViewController::viewDidLoad();
    auto weak = weak_from_base<Sample>();
    view()->setBackgroundColor(UIColor::white);
    UICollectionLayoutListConfiguration list(
        UICollectionLayoutListConfiguration::Appearance::plain);
    list.setShowsSeparators(false);
    list.trailingSwipeActionsConfigurationProvider = [weak](IndexPath path) {
      auto remove = std::make_shared<UIContextualAction>(
          UIContextualActionStyle::destructive, "Удалить",
          [weak, path](auto, auto, auto done) {
            auto self = weak.lock();
            if (!self)
              return done(false);
            self->advance();
            auto s = self->source->snapshot();
            s.deleteItems(
                {self->source->itemIdentifierForIndexPath(path).value()});
            self->source->apply(std::move(s));
            done(true);
          });
      return std::make_shared<UISwipeActionsConfiguration>(std::vector{remove});
    };
    collection = new_shared<UICollectionView>(
        view()->bounds(), UICollectionViewCompositionalLayout::list(list));
    collection->setContentInsetAdjustmentBehavior(
        UIScrollViewContentInsetAdjustmentBehavior::never);
    collection->setContentInset({160, 0, 0, 0});
    collection->setContentOffset({0, -160}, false);
    collection->registerClass([] { return new_shared<Row>(); }, "row");
    source =
        std::make_shared<Source>(collection, [weak](auto c, auto p, int i) {
          auto row = std::static_pointer_cast<Row>(
              c->dequeueReusableCellWithReuseIdentifier("row", p));
          auto owner = weak.lock();
          row->identifier = i;
          row->height = i == 6 && owner && owner->tall ? 144
                        : i == 5 || i == 7             ? 64
                                                       : 96;
          return row;
        });
    collection->dataSource = source;
    view()->addSubview(collection);
    cue->setBackgroundColor(UIColor::blue);
    cue->setFrame({10, 110, 12, 12});
    view()->addSubview(cue);
    Source::Snapshot s;
    s.appendSections({0});
    s.appendItems({0, 1, 2, 3, 4});
    source->apply(std::move(s), false);
    schedule(1);
  }
  void viewDidLayoutSubviews() override {
    UIViewController::viewDidLayoutSubviews();
    collection->setFrame(view()->bounds());
  }
};
} // namespace UpdateComparison
