#import <UIKit/UIKit.h>

@interface Row : UICollectionViewListCell
@end
@implementation Row
- (instancetype)initWithFrame:(CGRect)frame {
  if ((self = [super initWithFrame:frame])) {
    UIView *marker = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 12, 32)];
    marker.backgroundColor = UIColor.blackColor;
    [self.contentView addSubview:marker];
  }
  return self;
}
- (void)layoutSubviews {
  [super layoutSubviews];
  self.contentView.subviews.firstObject.center =
      CGPointMake(CGRectGetMidX(self.bounds), CGRectGetMidY(self.bounds));
}
- (UICollectionViewLayoutAttributes *)
    preferredLayoutAttributesFittingAttributes:
        (UICollectionViewLayoutAttributes *)attributes {
  const CGFloat heights[] = {100, 100, 44, 64, 160, 120};
  attributes.size =
      CGSizeMake(attributes.size.width, heights[attributes.indexPath.item]);
  return attributes;
}
@end

@interface SwipeReference : UICollectionViewController
@end
@implementation SwipeReference
- (instancetype)init {
  UICollectionLayoutListConfiguration *list =
      [[UICollectionLayoutListConfiguration alloc]
          initWithAppearance:UICollectionLayoutListAppearancePlain];
  list.showsSeparators = NO;
  list.trailingSwipeActionsConfigurationProvider = ^(NSIndexPath *path) {
    UIContextualAction *remove = [UIContextualAction
        contextualActionWithStyle:UIContextualActionStyleDestructive
                            title:@"Удалить"
                          handler:^(UIContextualAction *action, UIView *source,
                                    void (^done)(BOOL)) {
                            done(NO);
                          }];
    if (getenv("SWIPE_SYMBOLS"))
      remove.image = [UIImage systemImageNamed:@"trash"];
    return [UISwipeActionsConfiguration configurationWithActions:@[ remove ]];
  };
  list.leadingSwipeActionsConfigurationProvider = ^(NSIndexPath *path) {
    UIContextualAction *flag = [UIContextualAction
        contextualActionWithStyle:UIContextualActionStyleNormal
                            title:@"Flag"
                          handler:^(UIContextualAction *action, UIView *source,
                                    void (^done)(BOOL)) {
                            done(YES);
                          }];
    flag.backgroundColor = UIColor.systemOrangeColor;
    UIContextualAction *more = [UIContextualAction
        contextualActionWithStyle:UIContextualActionStyleNormal
                            title:@"More"
                          handler:^(UIContextualAction *action, UIView *source,
                                    void (^done)(BOOL)) {
                            done(YES);
                          }];
    more.backgroundColor = UIColor.systemBlueColor;
    UISwipeActionsConfiguration *result =
        [UISwipeActionsConfiguration configurationWithActions:@[ flag, more ]];
    result.performsFirstActionWithFullSwipe = NO;
    return result;
  };
  return [super
      initWithCollectionViewLayout:[UICollectionViewCompositionalLayout
                                       layoutWithListConfiguration:list]];
}
- (void)viewDidLoad {
  [super viewDidLoad];
  self.collectionView.contentInsetAdjustmentBehavior =
      UIScrollViewContentInsetAdjustmentNever;
  self.collectionView.contentInset = UIEdgeInsetsMake(160, 0, 0, 0);
  self.collectionView.contentOffset = CGPointMake(0, -160);
  self.collectionView.backgroundColor = UIColor.whiteColor;
  [self.collectionView registerClass:Row.class
          forCellWithReuseIdentifier:@"row"];
}
- (NSInteger)collectionView:(UICollectionView *)collectionView
     numberOfItemsInSection:(NSInteger)section {
  return 6;
}
- (UICollectionViewCell *)collectionView:(UICollectionView *)collectionView
                  cellForItemAtIndexPath:(NSIndexPath *)indexPath {
  return [collectionView dequeueReusableCellWithReuseIdentifier:@"row"
                                                   forIndexPath:indexPath];
}
@end

@interface Scene : UIResponder <UIWindowSceneDelegate>
@property UIWindow *window;
@end
@implementation Scene
- (void)scene:(UIScene *)scene
    willConnectToSession:(UISceneSession *)session
                 options:(UISceneConnectionOptions *)options {
  self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
  self.window.rootViewController = [SwipeReference new];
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
      [[UISceneConfiguration alloc] initWithName:@"Swipe"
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
