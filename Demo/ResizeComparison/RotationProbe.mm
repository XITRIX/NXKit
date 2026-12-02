// Native UIKit transition test of the production geometry bridge, without a
// simulator Skia archive. UIKit controls here are test fixtures.
#import <UIKit/UIKit.h>
#import <QuartzCore/QuartzCore.h>
#import <Metal/Metal.h>
#include "../../UIKitCore/lib/platforms/apple/ios/IOSWindowGeometry.hpp"
#include <algorithm>
#include <cmath>

@interface RotationProbeMetalView : UIView @end
@implementation RotationProbeMetalView
+ (Class)layerClass {return CAMetalLayer.class;}
@end

@interface RotationProbeController : UIViewController {
    std::unique_ptr<NXKit::Internal::IOSWindowGeometry> _geometry;
    RotationProbeMetalView* _metalView;
    id<MTLCommandQueue> _queue;
    int _drawableErrors, _drawables;
    UILabel* _status;
    NSMutableArray* _samples;
    int _completed, _geometryErrors, _scaleErrors, _rootFrameErrors;
    int _intermediateDrawables, _timestampErrors;
    double _previousTarget;
    BOOL _reportedLandscape;
}
@end
@implementation RotationProbeController
- (void)viewDidLoad {
    [super viewDidLoad];self.view.backgroundColor=UIColor.systemBlueColor;
    _samples=[NSMutableArray array];
    _metalView=[[RotationProbeMetalView alloc] initWithFrame:self.view.bounds];
    _metalView.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
    CAMetalLayer* layer=(CAMetalLayer*)_metalView.layer;
    layer.device=MTLCreateSystemDefaultDevice();layer.pixelFormat=MTLPixelFormatBGRA8Unorm;
    layer.contentsGravity=kCAGravityResize;_queue=[layer.device newCommandQueue];
    [self.view addSubview:_metalView];
    auto field = [[UITextField alloc] initWithFrame:CGRectMake(70, 50, 180, 44)];
    field.borderStyle = UITextBorderStyleRoundedRect;
    field.accessibilityIdentifier = @"rotation-input";
    [self.view addSubview:field];
    _status=[[UILabel alloc] initWithFrame:CGRectMake(70,100,250,220)];_status.numberOfLines=0;
    _status.textColor=UIColor.whiteColor;_status.accessibilityIdentifier=@"rotation-status";[self.view addSubview:_status];
}
- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    if(_geometry)return;
    // Reproduce a keyboard host with a displaced, old-orientation root view.
    const auto original = self.view.frame;
    const auto window = self.view.window;
    self.view.frame = CGRectMake(0, -30, original.size.height, original.size.width);
    const auto sample = NXKit::Internal::sampleIOSWindowFrame((__bridge void*)window);
    if (sample.width != window.bounds.size.width || sample.height != window.bounds.size.height)
        ++_rootFrameErrors;
    self.view.frame = original;
    __weak RotationProbeController* weakSelf = self;
    _geometry = std::make_unique<NXKit::Internal::IOSWindowGeometry>(
        (__bridge void*)window, [] {}, [weakSelf](double target) { [weakSelf drawAt:target]; });
    _geometry->setDisplayRate(_geometry->maximumFrameRate());
    [self updateReport];
}
- (void)viewWillTransitionToSize:(CGSize)size withTransitionCoordinator:(id<UIViewControllerTransitionCoordinator>)coordinator {
    [super viewWillTransitionToSize:size withTransitionCoordinator:coordinator];
    if (_geometry) {
        [NSNotificationCenter.defaultCenter postNotificationName:@"NXKitSDLUIKitSizeTransition"
            object:self.view.window userInfo:@{@"size": [NSValue valueWithCGSize:size], @"coordinator": coordinator}];
    }
    [coordinator animateAlongsideTransition:nil completion:^(id<UIViewControllerTransitionCoordinatorContext> context) {
        ++self->_completed;[self updateReport];
    }];
}
- (void)drawAt:(double)target {
    auto window = self.view.window;
    const auto frame = _geometry->sample(target);
    if (!window || !frame.foreground) return;
    if (target <= _previousTarget) ++_timestampErrors;
    _previousTarget = target;
    const bool transitioning = _geometry->hasTransition();
    const auto native = window.bounds.size;
    const auto safe = window.safeAreaInsets;
    if (!transitioning && (frame.width != native.width || frame.height != native.height ||
        frame.top != safe.top || frame.left != safe.left ||
        frame.bottom != safe.bottom || frame.right != safe.right)) ++_geometryErrors;
    if(std::abs(frame.scale-window.screen.nativeScale)>.0001)++_scaleErrors;
    CAMetalLayer* layer=(CAMetalLayer*)_metalView.layer;
    const int width=int(std::lround(frame.width*frame.scale)),height=int(std::lround(frame.height*frame.scale));
    [CATransaction begin];[CATransaction setDisableActions:YES];
    layer.contentsScale=frame.scale;layer.drawableSize=CGSizeMake(width,height);[CATransaction commit];
    id<CAMetalDrawable> drawable=[layer nextDrawable];
    if(!drawable || drawable.texture.width!=width || drawable.texture.height!=height)++_drawableErrors;
    if(drawable && _queue) {
        ++_drawables;
        if (transitioning && std::abs(frame.width - native.width) > 1) ++_intermediateDrawables;
        MTLRenderPassDescriptor* pass=[MTLRenderPassDescriptor renderPassDescriptor];
        pass.colorAttachments[0].texture=drawable.texture;
        pass.colorAttachments[0].loadAction=MTLLoadActionClear;pass.colorAttachments[0].storeAction=MTLStoreActionStore;
        pass.colorAttachments[0].clearColor=MTLClearColorMake(.05,.2,.45,1);
        id<MTLCommandBuffer> command=[_queue commandBuffer];
        [[command renderCommandEncoderWithDescriptor:pass] endEncoding];
        [command presentDrawable:drawable atTime:target];
        [command commit];
    }
    [_samples addObject:@{@"targetTimestamp":@(target),@"width":@(frame.width),@"height":@(frame.height),
        @"modelWidth":@(native.width),@"modelHeight":@(native.height),@"scale":@(frame.scale),
        @"transitioning":@(transitioning),
        @"top":@(frame.top),@"left":@(frame.left),@"bottom":@(frame.bottom),@"right":@(frame.right)}];
    if (width != int(std::lround(layer.bounds.size.width * frame.scale)) ||
        height != int(std::lround(layer.bounds.size.height * frame.scale))) return;
    if (_reportedLandscape != (frame.width > frame.height)) [self updateReport];
}
- (void)updateReport {
    const auto frame = NXKit::Internal::sampleIOSWindowFrame((__bridge void*)self.view.window);
    _reportedLandscape = frame.width > frame.height;
    NSDictionary* summary=@{@"completed":@(_completed),@"landscape":@(_reportedLandscape),
        @"geometryErrors":@(_geometryErrors),@"rootFrameErrors":@(_rootFrameErrors),
        @"intermediateDrawables":@(_intermediateDrawables),@"timestampErrors":@(_timestampErrors),
        @"scaleErrors":@(_scaleErrors),@"drawableErrors":@(_drawableErrors),@"drawables":@(_drawables)};
    _status.text=[[NSString alloc] initWithData:[NSJSONSerialization dataWithJSONObject:summary options:0 error:nil] encoding:NSUTF8StringEncoding];
    NSString* directory=NSSearchPathForDirectoriesInDomains(NSDocumentDirectory,NSUserDomainMask,YES).firstObject;
    [[NSJSONSerialization dataWithJSONObject:@{@"summary":summary,@"samples":_samples} options:NSJSONWritingPrettyPrinted error:nil]
        writeToFile:[directory stringByAppendingPathComponent:@"rotation.json"] atomically:YES];
}
@end
@interface RotationProbeScene : UIResponder<UIWindowSceneDelegate>
@property(nonatomic,strong) UIWindow* window;
@end
@implementation RotationProbeScene
- (void)scene:(UIScene*)scene willConnectToSession:(UISceneSession*)session options:(UISceneConnectionOptions*)options {
    self.window=[[UIWindow alloc] initWithWindowScene:(UIWindowScene*)scene];
    self.window.rootViewController=[[RotationProbeController alloc] init];[self.window makeKeyAndVisible];
}
@end
@interface RotationProbeDelegate : UIResponder<UIApplicationDelegate> @end
@implementation RotationProbeDelegate
- (UISceneConfiguration*)application:(UIApplication*)application configurationForConnectingSceneSession:(UISceneSession*)session options:(UISceneConnectionOptions*)options {
    UISceneConfiguration* configuration=[[UISceneConfiguration alloc] initWithName:@"Rotation" sessionRole:session.role];
    configuration.delegateClass=RotationProbeScene.class;return configuration;
}
@end
int main(int argc,char**argv) {@autoreleasepool{return UIApplicationMain(argc,argv,nil,NSStringFromClass(RotationProbeDelegate.class));}}
