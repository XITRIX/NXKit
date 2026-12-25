#pragma once
#include <UIKit.h>
#include <cstdlib>

namespace SwipeComparison {
using namespace NXKit;

class Row : public UICollectionViewListCell {
  std::shared_ptr<UIView> marker = new_shared<UIView>();

public:
  NXFloat height = 0;
  Row() {
    marker->setBackgroundColor(UIColor::black);
    contentView()->addSubview(marker);
  }
  NXSize sizeThatFits(NXSize size) override { return {size.width, height}; }
  void layoutSubviews() override {
    UICollectionViewListCell::layoutSubviews();
    marker->setFrame({bounds().midX() - 6, bounds().midY() - 16, 12, 32});
  }
};

class Sample : public UIViewController {
  using Source = UICollectionViewDiffableDataSource<int, int>;
  std::shared_ptr<Source> source;
  std::shared_ptr<UICollectionView> collection;

public:
  void viewDidLoad() override {
    UIViewController::viewDidLoad();
    view()->setBackgroundColor(UIColor::white);
    UICollectionLayoutListConfiguration list(
        UICollectionLayoutListConfiguration::Appearance::plain);
    list.setShowsSeparators(false);
    list.trailingSwipeActionsConfigurationProvider = [](IndexPath) {
      auto remove = std::make_shared<UIContextualAction>(
          UIContextualActionStyle::destructive, "Удалить",
          [](auto, auto, auto done) { done(false); });
      if (std::getenv("SWIPE_SYMBOLS"))
        remove->setImage(UIImage::systemImageNamed("trash"));
      return std::make_shared<UISwipeActionsConfiguration>(std::vector{remove});
    };
    list.leadingSwipeActionsConfigurationProvider = [](IndexPath) {
      auto complete = [](auto, auto, auto done) { done(true); };
      auto flag = std::make_shared<UIContextualAction>(
          UIContextualActionStyle::normal, "Flag", complete);
      auto more = std::make_shared<UIContextualAction>(
          UIContextualActionStyle::normal, "More", complete);
      flag->setBackgroundColor(UIColor::systemOrange);
      more->setBackgroundColor(UIColor::systemBlue);
      auto actions = std::make_shared<UISwipeActionsConfiguration>(
          std::vector{flag, more});
      actions->setPerformsFirstActionWithFullSwipe(false);
      return actions;
    };
    collection = new_shared<UICollectionView>(
        view()->bounds(), UICollectionViewCompositionalLayout::list(list));
    collection->setContentInsetAdjustmentBehavior(
        UIScrollViewContentInsetAdjustmentBehavior::never);
    collection->setContentInset({160, 0, 0, 0});
    collection->setContentOffset({0, -160}, false);
    collection->registerClass([] { return new_shared<Row>(); }, "row");
    source = std::make_shared<Source>(collection, [](auto c, auto p, int) {
      const NXFloat heights[] = {100, 100, 44, 64, 160, 120};
      auto row = std::static_pointer_cast<Row>(
          c->dequeueReusableCellWithReuseIdentifier("row", p));
      row->height = heights[p.item()];
      return row;
    });
    collection->dataSource = source;
    view()->addSubview(collection);
    Source::Snapshot snapshot;
    snapshot.appendSections({0});
    snapshot.appendItems({1, 2, 3, 4, 5, 6});
    source->apply(snapshot, false);
  }
  void viewDidLayoutSubviews() override {
    UIViewController::viewDidLayoutSubviews();
    collection->setFrame(view()->bounds());
  }
};
} // namespace SwipeComparison
