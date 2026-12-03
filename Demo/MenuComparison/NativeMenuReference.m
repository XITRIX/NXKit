#import <UIKit/UIKit.h>

static UIMenu *referenceMenu(NSUInteger index) {
    NSArray *titles = @[@"Copy", @"Share", @"Rename", @"Duplicate", @"Move", @"Delete"];
    NSArray *symbols = @[@"doc.on.doc", @"square.and.arrow.up", @"pencil", @"plus.square.on.square", @"folder", @"trash"];
    NSUInteger count = ((NSUInteger[]){2, 4, 6})[index];
    NSMutableArray *actions = [NSMutableArray array];
    for (NSUInteger i = 0; i < count; ++i) {
        UIAction *action = [UIAction actionWithTitle:titles[i] image:[UIImage systemImageNamed:symbols[i]]
                                         identifier:nil handler:^(__unused UIAction *item) {}];
        if (i == 5) action.attributes = UIMenuElementAttributesDestructive;
        [actions addObject:action];
    }
    UIMenu *menu = [UIMenu menuWithChildren:actions];
    menu.preferredElementSize = UIMenuElementSizeLarge;
    return menu;
}

@interface MenuReferenceController : UIViewController
@property (nonatomic, strong) UILabel *result;
- (nullable UIMenu *)parityMenu:(NSString *)name;
@end

@implementation MenuReferenceController
- (UIAction *)item:(NSString *)title symbol:(NSString *)symbol {
    __weak MenuReferenceController *controller = self;
    UIAction *action = [UIAction actionWithTitle:title image:symbol ? [UIImage systemImageNamed:symbol] : nil
                                     identifier:title handler:^(UIAction *item) {
        controller.result.text = [@"Action: " stringByAppendingString:item.title];
        NSLog(@"menu-reference action %@", item.title);
    }];
    action.accessibilityIdentifier = title;
    action.highlightStateUpdateHandler = ^(UIMenuElement *element, BOOL highlighted) {
        NSLog(@"menu-reference highlight %@ %d", element.title, highlighted);
    };
    return action;
}

- (UIMenu *)parityMenu:(NSString *)name {
    if ([name isEqualToString:@"long-pull"]) {
        NSMutableArray<UIAction *> *actions = [NSMutableArray array];
        for (NSString *title in @[@"Copy", @"Share", @"Rename", @"Duplicate", @"Move", @"Open", @"Print", @"Save"]) {
            UIAction *action = [self item:title symbol:nil];
            action.attributes = UIMenuElementAttributesKeepsMenuPresented;
            [actions addObject:action];
        }
        return [UIMenu menuWithChildren:actions];
    }
    if ([name isEqualToString:@"text"]) {
        return [UIMenu menuWithChildren:@[[self item:@"Copy" symbol:nil], [self item:@"Share" symbol:nil],
                                          [self item:@"Rename" symbol:nil], [self item:@"Duplicate" symbol:nil]]];
    }
    if ([name isEqualToString:@"states"]) {
        UIAction *copy = [self item:@"Copy" symbol:@"doc.on.doc"];
        UIAction *selected = [self item:@"Selected" symbol:@"star"];
        selected.state = UIMenuElementStateOn;
        selected.attributes = UIMenuElementAttributesKeepsMenuPresented;
        UIAction *mixed = [self item:@"Mixed" symbol:nil];
        mixed.state = UIMenuElementStateMixed;
        UIAction *disabled = [self item:@"Disabled" symbol:@"lock"];
        disabled.attributes = UIMenuElementAttributesDisabled;
        UIAction *hidden = [self item:@"Hidden" symbol:@"eye.slash"];
        hidden.attributes = UIMenuElementAttributesHidden;
        UIAction *remove = [self item:@"Delete" symbol:@"trash"];
        remove.attributes = UIMenuElementAttributesDestructive;
        return [UIMenu menuWithChildren:@[copy, selected, mixed, disabled, hidden, remove]];
    }
    if ([name isEqualToString:@"nested"]) {
        UIAction *share = [self item:@"Share" symbol:nil];
        share.subtitle = @"Send a link";
        UIAction *newest = [self item:@"Newest first" symbol:nil];
        newest.state = UIMenuElementStateOn;
        UIMenu *order = [UIMenu menuWithTitle:@"Sort by" image:[UIImage systemImageNamed:@"list.bullet"]
                                   identifier:nil options:UIMenuOptionsSingleSelection
                                     children:@[newest, [self item:@"Oldest first" symbol:nil]]];
        UIMenu *group = [UIMenu menuWithTitle:@"Tools" image:nil identifier:nil options:UIMenuOptionsDisplayInline
                                    children:@[[self item:@"Duplicate" symbol:@"plus.square.on.square"], order]];
        UIMenu *menu = [UIMenu menuWithTitle:@"Document" children:@[share, group, [self item:@"Move" symbol:@"folder"]]];
        menu.subtitle = @"Menu subtitle";
        return menu;
    }
    if ([name isEqualToString:@"loading"]) {
        __weak MenuReferenceController *controller = self;
        UIDeferredMenuElement *deferred = [UIDeferredMenuElement elementWithUncachedProvider:^(void (^completion)(NSArray<UIMenuElement *> *)) {
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 3 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
                UIAction *loaded = [controller item:@"Loaded action" symbol:@"checkmark.circle"];
                completion(loaded ? @[loaded] : @[]);
            });
        }];
        return [UIMenu menuWithChildren:@[[self item:@"Copy" symbol:@"doc.on.doc"], deferred, [self item:@"Move" symbol:nil]]];
    }
    if ([name isEqualToString:@"scroll"]) {
        NSMutableArray *actions = [NSMutableArray array];
        for (NSUInteger i = 1; i <= 30; ++i) {
            [actions addObject:[self item:[NSString stringWithFormat:@"Item %02lu", (unsigned long)i] symbol:nil]];
        }
        return [UIMenu menuWithChildren:actions];
    }
    NSArray *items = @[[self item:@"Copy" symbol:@"doc.on.doc"], [self item:@"Share" symbol:@"square.and.arrow.up"],
                       [self item:@"Rename" symbol:@"pencil"], [self item:@"Duplicate" symbol:@"plus.square.on.square"],
                       [self item:@"Move" symbol:@"folder"]];
    UIMenu *menu = [UIMenu menuWithChildren:items];
    if ([name isEqualToString:@"small"]) menu.preferredElementSize = UIMenuElementSizeSmall;
    if ([name isEqualToString:@"medium"]) menu.preferredElementSize = UIMenuElementSizeMedium;
    if ([name isEqualToString:@"icons"]) menu.preferredElementSize = UIMenuElementSizeLarge;
    return menu;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    self.title = @"Menu comparison";
    self.view.backgroundColor = UIColor.systemGroupedBackgroundColor;
    const char *testCase = getenv("NXKIT_MENU_CASE");
    if (testCase) {
        if (strcmp(testCase, "long-pull") == 0) self.view.backgroundColor = [UIColor colorWithWhite:24.0 / 255.0 alpha:1];
        if (strcmp(testCase, "glass-pull") == 0) {
            self.view.backgroundColor = [UIColor colorWithWhite:24.0 / 255.0 alpha:1];
            for (NSValue *frame in @[[NSValue valueWithCGRect:CGRectMake(146, 340, 110, 82)],
                                     [NSValue valueWithCGRect:CGRectMake(76, 500, 250, 220)]]) {
                UIGlassEffect *effect = [UIGlassEffect effectWithStyle:UIGlassEffectStyleRegular];
                effect.interactive = YES;
                UIVisualEffectView *surface = [[UIVisualEffectView alloc] initWithEffect:effect];
                surface.frame = frame.CGRectValue;
                surface.cornerConfiguration = [UICornerConfiguration configurationWithUniformRadius:[UICornerRadius fixedRadius:25]];
                [self.view addSubview:surface];
            }
            UIButtonConfiguration *configuration = UIButtonConfiguration.glassButtonConfiguration;
            configuration.title = @"Glass menu";
            UIButton *standalone = [UIButton buttonWithConfiguration:configuration primaryAction:nil];
            standalone.frame = CGRectMake(131, 185, 140, 44);
            standalone.menu = [self parityMenu:@(testCase)];
            standalone.showsMenuAsPrimaryAction = YES;
            standalone.accessibilityIdentifier = @"glassPullMenu";
            [self.view addSubview:standalone];
        }
        UIBarButtonItem *source = [[UIBarButtonItem alloc] initWithImage:[UIImage systemImageNamed:@"ellipsis"]
                                                                  menu:[self parityMenu:@(testCase)]];
        source.accessibilityIdentifier = @"parityMenu";
        self.navigationItem.rightBarButtonItem = source;
        self.result = [UILabel new];
        self.result.text = @"Action: none";
        self.result.font = [UIFont systemFontOfSize:17];
        self.result.accessibilityIdentifier = @"menuResult";
        self.result.translatesAutoresizingMaskIntoConstraints = NO;
        [self.view addSubview:self.result];
        [NSLayoutConstraint activateConstraints:@[
            [self.result.centerXAnchor constraintEqualToAnchor:self.view.centerXAnchor],
            [self.result.bottomAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.bottomAnchor constant:-20]
        ]];
        if (strcmp(testCase, "outside-pan") == 0) {
            UIScrollView *scroll = [UIScrollView new];
            scroll.translatesAutoresizingMaskIntoConstraints = NO;
            scroll.contentSize = CGSizeMake(340, 900);
            [self.view addSubview:scroll];
            [NSLayoutConstraint activateConstraints:@[
                [scroll.leadingAnchor constraintEqualToAnchor:self.view.leadingAnchor],
                [scroll.trailingAnchor constraintEqualToAnchor:self.view.trailingAnchor],
                [scroll.topAnchor constraintEqualToAnchor:self.view.centerYAnchor],
                [scroll.bottomAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.bottomAnchor constant:-40]
            ]];
            NSArray<UIColor *> *colors = @[UIColor.systemBlueColor, UIColor.systemGreenColor, UIColor.systemOrangeColor];
            for (NSUInteger row = 0; row < 12; ++row) {
                UIView *stripe = [[UIView alloc] initWithFrame:CGRectMake(24, row * 74 + 6, 310, 62)];
                stripe.backgroundColor = colors[row % colors.count];
                stripe.userInteractionEnabled = NO;
                [scroll addSubview:stripe];
            }
            UIButton *underneath = [UIButton buttonWithType:UIButtonTypeSystem];
            underneath.frame = CGRectMake(32, 90, 112, 52);
            [underneath setTitle:@"Underlying" forState:UIControlStateNormal];
            underneath.backgroundColor = UIColor.systemGroupedBackgroundColor;
            __weak UILabel *result = self.result;
            [underneath addAction:[UIAction actionWithHandler:^(__unused UIAction *action) {
                result.text = @"Action: Underlying";
            }] forControlEvents:UIControlEventPrimaryActionTriggered];
            [scroll addSubview:underneath];
        }
        return;
    }
    NSArray *symbols = @[@"ellipsis", @"line.3.horizontal.decrease", @"slider.horizontal.3"];
    NSMutableArray *items = [NSMutableArray array];
    for (NSUInteger i = 0; i < symbols.count; ++i) {
        UIBarButtonItem *item = [[UIBarButtonItem alloc] initWithImage:[UIImage systemImageNamed:symbols[i]]
                                                        menu:referenceMenu(i)];
        item.accessibilityIdentifier = [NSString stringWithFormat:@"menu%lu", (unsigned long)i];
        item.sharesBackground = getenv("NXKIT_MENU_SEPARATE") == NULL;
        [items addObject:item];
    }
    self.navigationItem.rightBarButtonItems = items;
    UIButton *standalone = [UIButton buttonWithConfiguration:UIButtonConfiguration.glassButtonConfiguration primaryAction:nil];
    UIButtonConfiguration *configuration = standalone.configuration;
    configuration.title = @"Glass menu";
    standalone.configuration = configuration;
    standalone.menu = referenceMenu(1);
    standalone.showsMenuAsPrimaryAction = YES;
    standalone.accessibilityIdentifier = @"standalone";
    UIButton *zoom = [UIButton buttonWithConfiguration:UIButtonConfiguration.glassButtonConfiguration primaryAction:nil];
    configuration = zoom.configuration;
    configuration.title = @"Glass zoom";
    zoom.configuration = configuration;
    zoom.accessibilityIdentifier = @"zoom";
    __weak UIButton *source = zoom;
    __weak MenuReferenceController *presenter = self;
    [zoom addAction:[UIAction actionWithHandler:^(__unused UIAction *action) {
        UIViewController *detail = [UIViewController new];
        UIGlassEffect *glass = [UIGlassEffect effectWithStyle:UIGlassEffectStyleRegular];
        UIVisualEffectView *surface = [[UIVisualEffectView alloc] initWithEffect:glass];
        detail.view = surface;
        detail.modalPresentationStyle = UIModalPresentationOverFullScreen;
        detail.preferredTransition = [UIViewControllerTransition zoomWithOptions:nil sourceViewProvider:^UIView *(__unused UIZoomTransitionSourceViewProviderContext *context) { return source; }];
        UIButton *close = [UIButton buttonWithConfiguration:UIButtonConfiguration.glassButtonConfiguration primaryAction:nil];
        UIButtonConfiguration *configuration = close.configuration;
        configuration.title = @"Close";
        close.configuration = configuration;
        close.accessibilityIdentifier = @"closeZoom";
        __weak UIViewController *weakDetail = detail;
        [close addAction:[UIAction actionWithHandler:^(__unused UIAction *item) {
            [weakDetail dismissViewControllerAnimated:YES completion:nil];
        }] forControlEvents:UIControlEventPrimaryActionTriggered];
        [surface.contentView addSubview:close];
        close.translatesAutoresizingMaskIntoConstraints = NO;
        [NSLayoutConstraint activateConstraints:@[
            [close.centerXAnchor constraintEqualToAnchor:surface.centerXAnchor],
            [close.centerYAnchor constraintEqualToAnchor:surface.centerYAnchor]
        ]];
        [presenter presentViewController:detail animated:YES completion:nil];
    }] forControlEvents:UIControlEventPrimaryActionTriggered];
    UIStackView *stack = [[UIStackView alloc] initWithArrangedSubviews:@[standalone, zoom]];
    stack.axis = UILayoutConstraintAxisVertical;
    stack.spacing = 16;
    stack.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:stack];
    [NSLayoutConstraint activateConstraints:@[
        [stack.centerXAnchor constraintEqualToAnchor:self.view.centerXAnchor],
        [stack.centerYAnchor constraintEqualToAnchor:self.view.centerYAnchor]
    ]];
}
@end

@interface MenuReferenceScene : UIResponder <UIWindowSceneDelegate>
@property (nonatomic, strong) UIWindow *window;
@end
@implementation MenuReferenceScene
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
    self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
    self.window.overrideUserInterfaceStyle = getenv("NXKIT_MENU_DARK") ?
        UIUserInterfaceStyleDark : UIUserInterfaceStyleLight;
    self.window.rootViewController = [[UINavigationController alloc] initWithRootViewController:[MenuReferenceController new]];
    [self.window makeKeyAndVisible];
}
@end

@interface MenuReferenceApp : UIResponder <UIApplicationDelegate>
@end
@implementation MenuReferenceApp
- (UISceneConfiguration *)application:(UIApplication *)application configurationForConnectingSceneSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
    UISceneConfiguration *configuration = [[UISceneConfiguration alloc] initWithName:nil sessionRole:session.role];
    configuration.delegateClass = MenuReferenceScene.class;
    return configuration;
}
@end

int main(int argc, char **argv) {
    @autoreleasepool {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass(MenuReferenceApp.class));
    }
}
