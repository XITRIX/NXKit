#import <UIKit/UIKit.h>

typedef NS_ENUM(NSInteger, Detents) { large, mediumFirst, largeFirst, customFirst };
typedef NS_ENUM(NSInteger, Behavior) { Behavior_normal, Behavior_grabber, Behavior_locked, Behavior_undimmed, Behavior_scroll, Behavior_scrollFixed, Behavior_anchored };
enum { zoom = 100 };
#define SCENE(id, title, style, transition, detents, behavior) \
    @{@"id": @#id, @"title": @title, @"style": @(UIModalPresentationStyle_##style), \
      @"transition": @(Transition_##transition), @"detents": @(detents), @"behavior": @(Behavior_##behavior)},
#define UIModalPresentationStyle_automatic UIModalPresentationAutomatic
#define UIModalPresentationStyle_fullScreen UIModalPresentationFullScreen
#define UIModalPresentationStyle_pageSheet UIModalPresentationPageSheet
#define UIModalPresentationStyle_formSheet UIModalPresentationFormSheet
#define UIModalPresentationStyle_currentContext UIModalPresentationCurrentContext
#define UIModalPresentationStyle_overFullScreen UIModalPresentationOverFullScreen
#define UIModalPresentationStyle_overCurrentContext UIModalPresentationOverCurrentContext
#define UIModalPresentationStyle_popover UIModalPresentationPopover
#define UIModalPresentationStyle_custom UIModalPresentationCustom
#define Transition_coverVertical UIModalTransitionStyleCoverVertical
#define Transition_flipHorizontal UIModalTransitionStyleFlipHorizontal
#define Transition_crossDissolve UIModalTransitionStyleCrossDissolve
#define Transition_partialCurl UIModalTransitionStylePartialCurl
#define Transition_zoom zoom
static NSArray<NSDictionary *> *Cases(void) {
    return @[
#include "PresentationCases.def"
    ];
}
#undef SCENE

static UIColor *StageColor(void) { return [UIColor colorWithRed:0.15 green:0.25 blue:0.43 alpha:1]; }
static UIColor *MarkerColor(void) { return [UIColor colorWithRed:0.89 green:0.27 blue:0.49 alpha:1]; }

static void ReportInterfaceLevels(void) {
    NSDictionary<NSString *, UIColor *> *colors = @{
        @"systemBackground": UIColor.systemBackgroundColor,
        @"secondarySystemBackground": UIColor.secondarySystemBackgroundColor,
        @"tertiarySystemBackground": UIColor.tertiarySystemBackgroundColor,
        @"systemGroupedBackground": UIColor.systemGroupedBackgroundColor,
        @"secondarySystemGroupedBackground": UIColor.secondarySystemGroupedBackgroundColor,
        @"tertiarySystemGroupedBackground": UIColor.tertiarySystemGroupedBackgroundColor,
        @"label": UIColor.labelColor, @"secondaryLabel": UIColor.secondaryLabelColor,
        @"tertiaryLabel": UIColor.tertiaryLabelColor, @"quaternaryLabel": UIColor.quaternaryLabelColor,
        @"separator": UIColor.separatorColor, @"opaqueSeparator": UIColor.opaqueSeparatorColor,
        @"systemFill": UIColor.systemFillColor, @"secondarySystemFill": UIColor.secondarySystemFillColor,
        @"tertiarySystemFill": UIColor.tertiarySystemFillColor,
        @"quaternarySystemFill": UIColor.quaternarySystemFillColor,
        @"systemBlue": UIColor.systemBlueColor, @"systemGray6": UIColor.systemGray6Color,
        @"link": UIColor.linkColor, @"placeholderText": UIColor.placeholderTextColor,
    };
    for (NSNumber *style in @[@(UIUserInterfaceStyleLight), @(UIUserInterfaceStyleDark)]) {
        for (NSNumber *contrast in @[@(UIAccessibilityContrastNormal), @(UIAccessibilityContrastHigh)]) {
            NSMutableDictionary *palette = [NSMutableDictionary new];
            for (NSNumber *level in @[@(UIUserInterfaceLevelBase), @(UIUserInterfaceLevelElevated)]) {
                UITraitCollection *traits = [UITraitCollection traitCollectionWithTraitsFromCollections:@[
                    [UITraitCollection traitCollectionWithUserInterfaceStyle:style.integerValue],
                    [UITraitCollection traitCollectionWithAccessibilityContrast:contrast.integerValue],
                    [UITraitCollection traitCollectionWithUserInterfaceLevel:level.integerValue]
                ]];
                NSMutableDictionary *samples = [NSMutableDictionary new];
                for (NSString *name in colors) {
                    CGFloat r, g, b, a;
                    if ([[colors[name] resolvedColorWithTraitCollection:traits] getRed:&r green:&g blue:&b alpha:&a])
                        samples[name] = @[@(lround(r*255)), @(lround(g*255)), @(lround(b*255)), @(lround(a*255))];
                }
                palette[level.stringValue] = samples;
            }
            NSData *json = [NSJSONSerialization dataWithJSONObject:palette options:NSJSONWritingSortedKeys error:NULL];
            NSLog(@"NXKit interface palette %@ %@ %@", style, contrast, [[NSString alloc] initWithData:json encoding:NSUTF8StringEncoding]);
        }
    }
}

@interface ReferencePanel : UIViewController
@property (nonatomic) BOOL usesSheetMaterial;
@property BOOL transparent;
@property BOOL hasScroll;
@end

@implementation ReferencePanel {
    UIButton *_close;
    UIView *_marker;
    UIView *_paletteSwatch;
    UIScrollView *_scrollView;
    NSArray<UIView *> *_rows;
}
- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = self.usesSheetMaterial ? nil : self.transparent
        ? [UIColor colorWithWhite:1 alpha:.74] : UIColor.systemBackgroundColor;
    UIButtonConfiguration *configuration = UIButtonConfiguration.glassButtonConfiguration;
    configuration.title = @"Close";
    _close = [UIButton buttonWithConfiguration:configuration primaryAction:nil];
    [_close addTarget:self action:@selector(closePanel) forControlEvents:UIControlEventPrimaryActionTriggered];
    _close.accessibilityIdentifier = @"closePresentation";
    [self.view addSubview:_close];
    _marker = [UIView new];
    _marker.backgroundColor = MarkerColor();
    [self.view addSubview:_marker];
    if ([NSProcessInfo.processInfo.environment[@"NXKIT_PRESENTATION_PALETTE_SWATCH"] boolValue]) {
        _paletteSwatch = [UIView new];
        _paletteSwatch.backgroundColor = UIColor.systemBackgroundColor;
        [self.view addSubview:_paletteSwatch];
    }
    if (self.hasScroll) {
        _scrollView = [UIScrollView new];
        _scrollView.alwaysBounceVertical = YES;
        _scrollView.contentInsetAdjustmentBehavior = UIScrollViewContentInsetAdjustmentNever;
        [self.view addSubview:_scrollView];
        NSMutableArray *rows = [NSMutableArray new];
        for (NSInteger i = 0; i < 30; ++i) {
            UILabel *row = [UILabel new];
            row.text = [NSString stringWithFormat:@"Item %ld", (long)i + 1];
            [_scrollView addSubview:row];
            [rows addObject:row];
        }
        _rows = rows;
    }
}
- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    if ([NSProcessInfo.processInfo.environment[@"NXKIT_PRESENTATION_LEVEL_PROBE"] boolValue])
        _close.accessibilityValue = [NSString stringWithFormat:@"%ld/%ld",
            (long)self.traitCollection.userInterfaceLevel, (long)self.view.traitCollection.userInterfaceLevel];
    if (_paletteSwatch) {
        const UIColor *color = [UIColor.systemBackgroundColor resolvedColorWithTraitCollection:_paletteSwatch.traitCollection];
        CGFloat red, green, blue, alpha;
        if ([color getRed:&red green:&green blue:&blue alpha:&alpha]) {
            _paletteSwatch.backgroundColor = [UIColor colorWithRed:red green:green blue:blue alpha:alpha];
            _close.accessibilityValue = [NSString stringWithFormat:@"%ld/%ld/%ld",
                lround(red * 255), lround(green * 255), lround(blue * 255)];
        }
    }
}
- (void)closePanel { [self dismissViewControllerAnimated:YES completion:nil]; }
- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    CGRect bounds = self.view.bounds;
    CGFloat top = self.view.safeAreaInsets.top;
    _close.frame = CGRectMake(CGRectGetMidX(bounds) - 48, top + 24, 96, 44);
    _marker.frame = CGRectMake(CGRectGetMidX(bounds) - 60, top + 84, 120, 10);
    _paletteSwatch.frame = CGRectMake(bounds.size.width * .25, bounds.size.height * .45,
                                     bounds.size.width * .50, bounds.size.height * .44);
    if (_scrollView) {
        _scrollView.frame = CGRectMake(20, top + 108, MAX(0, bounds.size.width - 40),
                                       MAX(0, bounds.size.height - top - 108));
        _scrollView.contentSize = CGSizeMake(_scrollView.bounds.size.width, 30 * 40);
        [_rows enumerateObjectsUsingBlock:^(UIView *row, NSUInteger index, BOOL *stop) {
            row.frame = CGRectMake(0, index * 40, self->_scrollView.bounds.size.width, 40);
        }];
    }
}
@end

@interface ReferenceCard : UIPresentationController
@end
@implementation ReferenceCard
- (CGRect)frameOfPresentedViewInContainerView {
    CGRect available = UIEdgeInsetsInsetRect(self.containerView.bounds, self.containerView.safeAreaInsets);
    CGSize size = CGSizeMake(MIN(320, MAX(0, available.size.width - 32)),
                             MIN(280, MAX(0, available.size.height - 32)));
    return CGRectMake(CGRectGetMidX(available) - size.width / 2, CGRectGetMidY(available) - size.height / 2,
                      size.width, size.height);
}
@end

@interface ReferenceController : UIViewController <UIViewControllerTransitioningDelegate, UIPopoverPresentationControllerDelegate>
@end
@implementation ReferenceController {
    NSDictionary *_scene;
    UIButton *_button;
    UIButton *_presets;
    UIBarButtonItem *_barSource;
    UIView *_stage;
    UIViewController *_context;
}
- (void)viewDidLoad {
    [super viewDidLoad];
    if ([NSProcessInfo.processInfo.environment[@"NXKIT_PRESENTATION_LEVEL_PROBE"] boolValue])
        ReportInterfaceLevels();
    self.title = @"Presentation";
    self.navigationItem.largeTitleDisplayMode = UINavigationItemLargeTitleDisplayModeNever;
    self.view.backgroundColor = UIColor.systemGroupedBackgroundColor;
    NSString *preset = NSProcessInfo.processInfo.environment[@"NXKIT_PRESENTATION_CASE"];
    _scene = Cases().firstObject;
    NSMutableArray *actions = [NSMutableArray new];
    __weak typeof(self) weakSelf = self;
    for (NSDictionary *entry in Cases()) {
        if ([entry[@"id"] isEqualToString:preset]) _scene = entry;
        [actions addObject:[UIAction actionWithTitle:entry[@"title"] image:nil identifier:nil
                                            handler:^(__kindof UIAction *action) {
            typeof(self) strongSelf = weakSelf;
            if (strongSelf) {
                strongSelf->_scene = entry;
                [strongSelf->_presets setTitle:entry[@"title"] forState:UIControlStateNormal];
            }
        }]];
    }
    _presets = [UIButton buttonWithType:UIButtonTypeSystem];
    [_presets setTitle:_scene[@"title"] forState:UIControlStateNormal];
    _presets.menu = [UIMenu menuWithChildren:actions];
    _presets.showsMenuAsPrimaryAction = YES;
    [self.view addSubview:_presets];

    _context = [UIViewController new];
    _context.definesPresentationContext = YES;
    [self addChildViewController:_context];
    _stage = _context.view;
    _stage.backgroundColor = StageColor();
    [self.view addSubview:_stage];
    [_context didMoveToParentViewController:self];

    UIButtonConfiguration *configuration = UIButtonConfiguration.glassButtonConfiguration;
    configuration.title = @"Present";
    _button = [UIButton buttonWithConfiguration:configuration primaryAction:
               [UIAction actionWithHandler:^(__kindof UIAction *action) {
        [weakSelf presentFromBar:NO];
    }]];
    _button.accessibilityIdentifier = @"presentFromButton";
    [_stage addSubview:_button];

    _barSource = [[UIBarButtonItem alloc] initWithPrimaryAction:
                  [UIAction actionWithTitle:@"Present" image:nil identifier:nil handler:^(__kindof UIAction *action) {
        [weakSelf presentFromBar:YES];
    }]];
    _barSource.accessibilityIdentifier = @"presentFromBar";
    self.navigationItem.rightBarButtonItem = _barSource;
}
- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    CGRect bounds = self.view.bounds;
    CGFloat top = self.view.safeAreaInsets.top;
    _presets.frame = CGRectMake(16, top + 12, bounds.size.width - 32, 44);
    _stage.frame = CGRectMake(16, top + 72, bounds.size.width - 32, MIN(290, bounds.size.height - top - 88));
    _button.frame = CGRectMake(CGRectGetMidX(_stage.bounds) - 65, 30, 130, 48);
}
- (void)presentFromBar:(BOOL)bar {
    ReferencePanel *panel = [ReferencePanel new];
    UIModalPresentationStyle style = [_scene[@"style"] integerValue];
    Behavior behavior = [_scene[@"behavior"] integerValue];
    Detents detents = [_scene[@"detents"] integerValue];
    NSInteger transition = [_scene[@"transition"] integerValue];
    panel.modalPresentationStyle = style;
    panel.usesSheetMaterial = [_scene[@"id"] isEqualToString:@"pageMedium"];
    panel.transparent = style == UIModalPresentationOverFullScreen || style == UIModalPresentationOverCurrentContext;
    panel.hasScroll = behavior == Behavior_scroll || behavior == Behavior_scrollFixed;
    panel.preferredContentSize = CGSizeMake(320, 280);
    panel.modalInPresentation = behavior == Behavior_locked;
    if (style == UIModalPresentationCustom) panel.transitioningDelegate = self;
    if (transition == zoom) {
        __weak UIView *source = _button;
        __weak UIBarButtonItem *sourceItem = _barSource;
        panel.preferredTransition = bar
            ? [UIViewControllerTransition zoomWithOptions:nil sourceBarButtonItemProvider:^UIBarButtonItem *(UIZoomTransitionSourceViewProviderContext *context) { return sourceItem; }]
            : [UIViewControllerTransition zoomWithOptions:nil sourceViewProvider:^UIView *(UIZoomTransitionSourceViewProviderContext *context) { return source; }];
    } else {
        panel.modalTransitionStyle = (UIModalTransitionStyle)transition;
    }

    UIPopoverPresentationController *popover = panel.popoverPresentationController;
    if (popover) {
        if (bar) popover.sourceItem = _barSource;
        else { popover.sourceView = _button; popover.sourceRect = _button.bounds; }
        if (behavior == Behavior_anchored) popover.delegate = self;
    }
    UISheetPresentationController *sheet = popover ? popover.adaptiveSheetPresentationController : panel.sheetPresentationController;
    if (sheet && detents != large) {
        if (detents == customFirst) {
            UISheetPresentationControllerDetent *custom =
                [UISheetPresentationControllerDetent customDetentWithIdentifier:@"short" resolver:^CGFloat(id<UISheetPresentationControllerDetentResolutionContext> context) {
                    if ([NSProcessInfo.processInfo.environment[@"NXKIT_PRESENTATION_MEASURE"] isEqualToString:@"1"])
                        NSLog(@"detent reference maximum=%.3f medium=%.3f large=%.3f",
                              context.maximumDetentValue,
                              [UISheetPresentationControllerDetent.mediumDetent resolvedValueInContext:context],
                              [UISheetPresentationControllerDetent.largeDetent resolvedValueInContext:context]);
                    return MIN(240, context.maximumDetentValue * 0.6);
                }];
            sheet.detents = @[custom, UISheetPresentationControllerDetent.mediumDetent, UISheetPresentationControllerDetent.largeDetent];
        } else {
            sheet.detents = @[UISheetPresentationControllerDetent.mediumDetent, UISheetPresentationControllerDetent.largeDetent];
            if (detents == largeFirst) sheet.selectedDetentIdentifier = UISheetPresentationControllerDetentIdentifierLarge;
        }
        sheet.prefersGrabberVisible = YES;
        if (behavior == Behavior_undimmed) sheet.largestUndimmedDetentIdentifier = UISheetPresentationControllerDetentIdentifierMedium;
        sheet.prefersScrollingExpandsWhenScrolledToEdge = behavior != Behavior_scrollFixed;
    }
    UIViewController *presenter = (style == UIModalPresentationCurrentContext || style == UIModalPresentationOverCurrentContext) ? _context : self;
    [presenter presentViewController:panel animated:YES completion:nil];
}
- (UIModalPresentationStyle)adaptivePresentationStyleForPresentationController:(UIPresentationController *)controller
                                                                traitCollection:(UITraitCollection *)traits {
    return UIModalPresentationNone;
}
- (UIPresentationController *)presentationControllerForPresentedViewController:(UIViewController *)presented
                                                      presentingViewController:(UIViewController *)presenting
                                                          sourceViewController:(UIViewController *)source {
    return [[ReferenceCard alloc] initWithPresentedViewController:presented presentingViewController:presenting];
}
@end

@interface ReferenceScene : UIResponder <UIWindowSceneDelegate>
@property (nonatomic, strong) UIWindow *window;
@end
@implementation ReferenceScene
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
    self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
    self.window.overrideUserInterfaceStyle = [NSProcessInfo.processInfo.environment[@"NXKIT_PRESENTATION_DARK"] isEqualToString:@"1"]
        ? UIUserInterfaceStyleDark : UIUserInterfaceStyleLight;
    self.window.rootViewController = [[UINavigationController alloc] initWithRootViewController:[ReferenceController new]];
    [self.window makeKeyAndVisible];
}
@end

@interface ReferenceApp : UIResponder <UIApplicationDelegate>
@end
@implementation ReferenceApp
- (UISceneConfiguration *)application:(UIApplication *)application configurationForConnectingSceneSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
    UISceneConfiguration *configuration = [[UISceneConfiguration alloc] initWithName:nil sessionRole:session.role];
    configuration.delegateClass = ReferenceScene.class;
    return configuration;
}
@end

int main(int argc, char **argv) {
    @autoreleasepool { return UIApplicationMain(argc, argv, nil, NSStringFromClass(ReferenceApp.class)); }
}
