#import <UIKit/UIKit.h>

@interface UpdateRow : UICollectionViewListCell
@property NSInteger identifier;
@property CGFloat height;
@property UIView *marker;
@end
@implementation UpdateRow
- (instancetype)initWithFrame:(CGRect)frame {
  if ((self = [super initWithFrame:frame])) {
    _marker = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 20, 20)];
    _marker.backgroundColor = UIColor.blackColor;
    [self.contentView addSubview:_marker];
  }
  return self;
}
- (void)layoutSubviews {
  [super layoutSubviews];
  self.marker.center =
      CGPointMake(60 + 34 * self.identifier, self.bounds.size.height / 2);
}
- (UICollectionViewLayoutAttributes *)
    preferredLayoutAttributesFittingAttributes:
        (UICollectionViewLayoutAttributes *)a {
  a.size = CGSizeMake(a.size.width, self.height);
  return a;
}
@end

@interface UpdateReference : UICollectionViewController
@property NSMutableArray<NSMutableArray<NSNumber *> *> *rows;
@property NSInteger step;
@property UIView *cue;
@property BOOL tall;
@end
@implementation UpdateReference
- (instancetype)init {
  UICollectionLayoutListConfiguration *list =
      [[UICollectionLayoutListConfiguration alloc]
          initWithAppearance:UICollectionLayoutListAppearancePlain];
  list.showsSeparators = NO;
  __weak typeof(self) weakSelf = self;
  list.trailingSwipeActionsConfigurationProvider = ^(NSIndexPath *path) {
    UIContextualAction *remove = [UIContextualAction
        contextualActionWithStyle:UIContextualActionStyleDestructive
                            title:@"Удалить"
                          handler:^(UIContextualAction *action, UIView *source,
                                    void (^done)(BOOL)) {
                            UpdateReference *owner = weakSelf;
                            [owner advance];
                            [owner.rows[path.section]
                                removeObjectAtIndex:path.item];
                            [owner.collectionView
                                deleteItemsAtIndexPaths:@[ path ]];
                            done(YES);
                          }];
    return [UISwipeActionsConfiguration configurationWithActions:@[ remove ]];
  };
  return [super
      initWithCollectionViewLayout:[UICollectionViewCompositionalLayout
                                       layoutWithListConfiguration:list]];
}
- (void)viewDidLoad {
  [super viewDidLoad];
  self.rows =
      [NSMutableArray arrayWithObject:[@[ @0, @1, @2, @3, @4 ] mutableCopy]];
  self.collectionView.contentInsetAdjustmentBehavior =
      UIScrollViewContentInsetAdjustmentNever;
  self.collectionView.contentInset = UIEdgeInsetsMake(160, 0, 0, 0);
  self.collectionView.contentOffset = CGPointMake(0, -160);
  self.collectionView.backgroundColor = UIColor.whiteColor;
  [self.collectionView registerClass:UpdateRow.class
          forCellWithReuseIdentifier:@"row"];
  self.cue = [[UIView alloc] initWithFrame:CGRectMake(10, 110, 12, 12)];
  self.cue.backgroundColor = UIColor.blueColor;
}
- (void)viewDidAppear:(BOOL)animated {
  [super viewDidAppear:animated];
  [self.view.window addSubview:self.cue];
  [self performSelector:@selector(run) withObject:nil afterDelay:1];
}
- (void)advance {
  self.step++;
  self.cue.frame = CGRectMake(10 + 30 * self.step, 110, 12, 12);
}
- (void)run {
  [self advance];
  UICollectionView *c = self.collectionView;
  NSMutableArray *s = self.rows.firstObject;
  NSIndexPath *p = [NSIndexPath indexPathForItem:1 inSection:0];
  NSIndexSet *first = [NSIndexSet indexSetWithIndex:0];
  switch (self.step) {
  case 1:
    [s insertObject:@5 atIndex:1];
    [c insertItemsAtIndexPaths:@[ p ]];
    break;
  case 2:
    [s removeObjectAtIndex:1];
    [c deleteItemsAtIndexPaths:@[ p ]];
    break;
  case 3:
    [s removeObjectAtIndex:1];
    [s insertObject:@1 atIndex:3];
    [c moveItemAtIndexPath:p
               toIndexPath:[NSIndexPath indexPathForItem:3 inSection:0]];
    break;
  case 4:
    s[1] = @6;
    [c reloadItemsAtIndexPaths:@[ p ]];
    break;
  case 5:
    self.tall = YES;
    [c reconfigureItemsAtIndexPaths:@[ p ]];
    break;
  case 6: {
    [c
        performBatchUpdates:^{
          [s removeObjectAtIndex:2];
          [s insertObject:@7 atIndex:1];
          [c deleteItemsAtIndexPaths:@[ [NSIndexPath indexPathForItem:2
                                                            inSection:0] ]];
          [c insertItemsAtIndexPaths:@[ p ]];
        }
                 completion:nil];
    break;
  }
  case 7:
    [self.rows insertObject:[@[ @8 ] mutableCopy] atIndex:0];
    [c insertSections:first];
    break;
  case 8:
    [self.rows exchangeObjectAtIndex:0 withObjectAtIndex:1];
    [c moveSection:0 toSection:1];
    break;
  case 9:
    self.rows[1][0] = @9;
    [c reloadSections:[NSIndexSet indexSetWithIndex:1]];
    break;
  case 10:
    [self.rows removeLastObject];
    [c deleteSections:[NSIndexSet indexSetWithIndex:1]];
    return;
  }
  [self performSelector:@selector(run) withObject:nil afterDelay:0.85];
}
- (NSInteger)numberOfSectionsInCollectionView:(UICollectionView *)c {
  return self.rows.count;
}
- (NSInteger)collectionView:(UICollectionView *)c
     numberOfItemsInSection:(NSInteger)s {
  return self.rows[s].count;
}
- (UICollectionViewCell *)collectionView:(UICollectionView *)c
                  cellForItemAtIndexPath:(NSIndexPath *)p {
  UpdateRow *row = [c dequeueReusableCellWithReuseIdentifier:@"row"
                                                forIndexPath:p];
  NSInteger i = self.rows[p.section][p.item].integerValue;
  row.identifier = i;
  row.height = i == 6 && self.tall ? 144 : i == 5 || i == 7 ? 64 : 96;
  return row;
}
@end

@interface Scene : UIResponder <UIWindowSceneDelegate>
@property(nonatomic) UIWindow *window;
@end
@implementation Scene
- (void)scene:(UIScene *)scene
    willConnectToSession:(UISceneSession *)session
                 options:(UISceneConnectionOptions *)options {
  self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
  self.window.rootViewController = [UpdateReference new];
  [self.window makeKeyAndVisible];
}
@end
@interface App : UIResponder <UIApplicationDelegate>
@end
@implementation App
- (UISceneConfiguration *)application:(UIApplication *)application
    configurationForConnectingSceneSession:(UISceneSession *)session
                                   options:(UISceneConnectionOptions *)options {
  UISceneConfiguration *configuration =
      [[UISceneConfiguration alloc] initWithName:@"Updates"
                                     sessionRole:session.role];
  configuration.delegateClass = Scene.class;
  return configuration;
}
@end
int main(int argc, char **argv) {
  @autoreleasepool {
    return UIApplicationMain(argc, argv, nil, NSStringFromClass(App.class));
  }
}
