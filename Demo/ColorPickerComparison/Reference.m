#import <UIKit/UIKit.h>
#import "SliderTrace.h"

// Only for comparing the system service's slider provider in this simulator
// fixture. The app-hosted picker itself lives in a separate process.
@interface UISlider (ReferenceStyle)
- (void)_setSliderStyle:(NSInteger)style;
- (void)_setSliderConfiguration:(id)configuration;
@end
@protocol ReferenceGradient
- (instancetype)initWithColors:(NSArray<UIColor *> *)colors;
@end

@interface Example : UIViewController <UIColorPickerViewControllerDelegate>
@end
@implementation Example
- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = UIColor.systemGroupedBackgroundColor;
    if ([NSProcessInfo.processInfo.arguments containsObject:@"--trace-sliders"]) {
        self.view.backgroundColor = UIColor.systemBackgroundColor;
        BOOL compact = [NSProcessInfo.processInfo.arguments containsObject:@"--compact"];
        for (NSInteger i = 0; i < 2; i++) {
            UISlider *slider = [UISlider new];
            slider.frame = CGRectMake(16, 200 + 120*i, compact ? 180 : self.view.bounds.size.width - 124, 34);
            slider.autoresizingMask = UIViewAutoresizingFlexibleWidth;
            if (i == 0) {
                Class config = NSClassFromString(@"_UISliderFluidColorConfiguration");
                if (![config instancesRespondToSelector:@selector(initWithColors:)] ||
                    ![slider respondsToSelector:@selector(_setSliderStyle:)] ||
                    ![slider respondsToSelector:@selector(_setSliderConfiguration:)]) {
                    NSLog(@"The color slider configuration is unavailable on this runtime");
                    return;
                }
                id<ReferenceGradient> colors = [config alloc];
                [slider _setSliderStyle:120];
                [slider _setSliderConfiguration:[colors initWithColors:@[UIColor.greenColor, UIColor.blueColor]]];
            }
            slider.value = compact ? 1 : .65;
            [self.view addSubview:slider];
        }
        return;
    }
    UIButton *button = [UIButton buttonWithType:UIButtonTypeSystem];
    [button setTitle:@"Choose Color" forState:UIControlStateNormal];
    button.frame = CGRectMake(20, 100, 160, 50);
    [button addTarget:self action:@selector(showPicker:) forControlEvents:UIControlEventTouchUpInside];
    [self.view addSubview:button];
    for (int i = 0; i < 4; ++i) {
        UIView *tile = [[UIView alloc] initWithFrame:CGRectMake(28+88*i,170,72,72)];
        tile.backgroundColor = @[UIColor.redColor,UIColor.greenColor,UIColor.blueColor,UIColor.blackColor][i];
        [self.view addSubview:tile];
    }
}
- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    if ([NSProcessInfo.processInfo.arguments containsObject:@"--trace-sliders"]) return;
    static BOOL opened;
    if (!opened) {
        opened = YES;
        [self showPicker:self.view.subviews.firstObject];
    }
}
// Read public presentation state after the system has adapted the sheet.
// A plain sheet distinguishes controller behavior from the picker service.
- (void)tracePresentation:(UIViewController *)presented {
    NSString *name = [presented isKindOfClass:UIColorPickerViewController.class] ? @"picker" :
                     presented.sheetPresentationController.prefersEdgeAttachedInCompactHeight ? @"edge" : @"plain";
    NSString *file = [NSString stringWithFormat:@"Documents/%@.txt", name];
    NSString *path = [NSHomeDirectory() stringByAppendingPathComponent:file];
    NSMutableArray<NSString *> *samples = [NSMutableArray new];
    __weak UIViewController *weak = presented;
    [NSTimer scheduledTimerWithTimeInterval:0.1 repeats:YES block:^(NSTimer *timer) {
        UIViewController *controller = weak;
        UIPresentationController *pc = controller.presentationController;
        if (!controller || !pc.containerView) {
            [timer invalidate];
            return;
        }
        UITraitCollection *traits = controller.traitCollection;
        UIColor *background = [UIColor.systemBackgroundColor resolvedColorWithTraitCollection:traits];
        NSString *line = [NSString stringWithFormat:
            @"%@ %@ style=%ld adaptive=%ld fullscreen=%d edge=%d heightClass=%ld level=%ld viewLevel=%ld background=%@",
            NSStringFromClass(controller.class), NSStringFromCGRect(controller.view.frame),
            (long)pc.presentationStyle, (long)pc.adaptivePresentationStyle, pc.shouldPresentInFullscreen,
            controller.sheetPresentationController.prefersEdgeAttachedInCompactHeight,
            (long)traits.verticalSizeClass, (long)traits.userInterfaceLevel,
            (long)controller.view.traitCollection.userInterfaceLevel, background];
        if ([line isEqualToString:samples.lastObject]) return;
        [samples addObject:line];
        [[samples componentsJoinedByString:@"\n"] writeToFile:path atomically:YES
            encoding:NSUTF8StringEncoding error:nil];
    }];
}
- (void)showPicker:(UIView *)source {
    UIColorPickerViewController *p = [UIColorPickerViewController new];
    NSArray *args = NSProcessInfo.processInfo.arguments;
    if ([args containsObject:@"--plain-sheet"] || [args containsObject:@"--edge-sheet"]) {
        UIViewController *plain = [UIViewController new];
        plain.modalPresentationStyle = UIModalPresentationPageSheet;
        plain.sheetPresentationController.prefersEdgeAttachedInCompactHeight =
            [args containsObject:@"--edge-sheet"];
        plain.view.backgroundColor = UIColor.systemBackgroundColor;
        [self presentViewController:plain animated:YES completion:^{ [self tracePresentation:plain]; }];
        return;
    }
    NSLog(@"Picker defaults %@ alpha=%d drop=%d exposure=%g",p.selectedColor,p.supportsAlpha,p.supportsEyedropper,p.maximumLinearExposure);
    p.delegate = self;
    p.selectedColor = [UIColor colorWithRed:0.2 green:0.8 blue:0.4 alpha:0.65];
    if ([args containsObject:@"--opaque"]) p.supportsAlpha = NO;
    if ([args containsObject:@"--no-dropper"]) p.supportsEyedropper = NO;
    if ([args containsObject:@"--hdr"]) p.maximumLinearExposure = 4;
    if ([args containsObject:@"--popover"]) {
        p.modalPresentationStyle = UIModalPresentationPopover;
        p.popoverPresentationController.sourceView = source;
        p.popoverPresentationController.sourceRect = source.bounds;
    }
    NSLog(@"Picker configured %@ alpha=%d drop=%d exposure=%g",p.selectedColor,p.supportsAlpha,p.supportsEyedropper,p.maximumLinearExposure);
    [self presentViewController:p animated:YES completion:^{
        if ([args containsObject:@"--trace-presentation"]) [self tracePresentation:p];
        NSLog(@"Picker presented %@, safe %@, selected %@, detents %@",NSStringFromCGRect(p.view.frame),NSStringFromUIEdgeInsets(p.view.safeAreaInsets),p.selectedColor,p.sheetPresentationController.detents);
    }];
}
- (void)colorPickerViewController:(UIColorPickerViewController *)p didSelectColor:(UIColor *)color continuously:(BOOL)continuous {
    NSLog(@"Picker selection %@ continuous=%d",color,continuous);
}
- (void)colorPickerViewControllerDidFinish:(UIColorPickerViewController *)p {
    NSLog(@"Picker finish dismissing=%d",p.isBeingDismissed);
}
@end
@interface Scene : UIResponder <UIWindowSceneDelegate>
@property(nonatomic,strong) UIWindow *window;
@end
@implementation Scene
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
    self.window = [[PickerWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
    self.window.rootViewController = [Example new];
    [self.window makeKeyAndVisible];
}
@end
@interface App : UIResponder <UIApplicationDelegate>
@end
@implementation App
- (UISceneConfiguration *)application:(UIApplication *)application configurationForConnectingSceneSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
    UISceneConfiguration *config = [[UISceneConfiguration alloc] initWithName:@"Reference" sessionRole:session.role];
    config.delegateClass = Scene.class;
    return config;
}
@end
int main(int argc, char **argv) {
    @autoreleasepool { return UIApplicationMain(argc, argv, nil, NSStringFromClass(App.class)); }
}
