#include "IOSWindowGeometry.hpp"
#include <UIEdgeInsets.h>
#import <UIKit/UIKit.h>
#import <UIKit/UIGestureRecognizerSubclass.h>
#import <QuartzCore/QuartzCore.h>
#import <objc/message.h>

namespace NXKit::Internal { void dispatchStatusBarTap(); }

static CGRect NXStatusBarBounds(UIWindow* window) {
    auto scene = window.windowScene;
    auto manager = scene.statusBarManager;
    if (!manager || manager.statusBarHidden) return CGRectZero;
    id<UICoordinateSpace> space;
    if (@available(iOS 26.0, *)) space = scene.effectiveGeometry.coordinateSpace;
    else space = scene.coordinateSpace;
    return [window convertRect:manager.statusBarFrame fromCoordinateSpace:space];
}

// Observe the original contact before SDL queues its button event. This
// recognizer never wins a gesture or delays delivery to the app.
@interface NXStatusBarContactObserver : UIGestureRecognizer {
@public
    NXKit::Internal::IOSStatusBarTapGate gate;
}
@end

@implementation NXStatusBarContactObserver
- (BOOL)canPreventGestureRecognizer:(UIGestureRecognizer*)other { return NO; }
- (BOOL)canBePreventedByGestureRecognizer:(UIGestureRecognizer*)other { return NO; }
- (void)touchesBegan:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {
    auto window = self.view.window;
    const auto bar = NXStatusBarBounds(window);
    gate.began(touches.count == 1 && CGRectContainsPoint(bar, [touches.anyObject locationInView:window]));
}
- (void)touchesEnded:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {
    gate.ended(CACurrentMediaTime());
    self.state = UIGestureRecognizerStateFailed;
}
- (void)touchesCancelled:(NSSet<UITouch*>*)touches withEvent:(UIEvent*)event {
    gate.ended(CACurrentMediaTime());
    self.state = UIGestureRecognizerStateFailed;
}
@end

// UIKit delivers the system gesture only to an eligible native scroll view.
// This transparent event receiver never handles touches or scrolls itself.
@interface NXStatusBarTapReceiver : UIScrollView <UIScrollViewDelegate>
@property(nonatomic, strong) NXStatusBarContactObserver* contactObserver;
@end

@implementation NXStatusBarTapReceiver
- (UIView*)hitTest:(CGPoint)point withEvent:(UIEvent*)event { return nil; }
- (void)layoutSubviews {
    [super layoutSubviews];
    const CGFloat height = self.bounds.size.height;
    if (height <= 0) return;
    self.contentSize = CGSizeMake(self.bounds.size.width, height * 2);
    if (self.contentOffset.y != height) self.contentOffset = CGPointMake(0, height);
}
- (BOOL)scrollViewShouldScrollToTop:(UIScrollView*)scrollView {
    if (CGRectIsEmpty(NXStatusBarBounds(self.window)) || !self.contactObserver->gate.allows(CACurrentMediaTime()))
        return NO;
    // Finish delivering this event before acting on the system callback.
    dispatch_async(dispatch_get_main_queue(), ^{
        if (self.window && self.contactObserver->gate.allows(CACurrentMediaTime()))
            NXKit::Internal::dispatchStatusBarTap();
    });
    return NO;
}
@end
#include <optional>
#include <utility>

@interface NXIOSDisplayLinkTarget : NSObject {
@public
    std::function<void(double)> callback;
}
- (void)tick:(CADisplayLink*)link;
@end

@implementation NXIOSDisplayLinkTarget
- (void)tick:(CADisplayLink*)link {
    callback(link.targetTimestamp);
}
@end

@interface NXOverlayInsetsObserver : UIViewController {
    UIEdgeInsets _nxOverlayInsets;
}
- (void)setNXOverlayInsets:(UIEdgeInsets)insets;
@end

@implementation NXOverlayInsetsObserver
- (void)loadView {
    UIView* probe = [[UIView alloc] initWithFrame:CGRectZero];
    probe.userInteractionEnabled = NO;
    probe.opaque = NO;
    probe.backgroundColor = UIColor.clearColor;
    self.view = probe;
}
- (UIEdgeInsets)_overlayInsetsAdjustment {
    // UIKit adds this contribution to the window's overlay insets without
    // changing the safe area of the SDL view.
    return _nxOverlayInsets;
}
- (void)invalidateNXOverlayInsets {
    const auto selector = NSSelectorFromString(@"_setAvoidanceInsetsNeedsUpdate");
    if ([self respondsToSelector:selector]) {
        reinterpret_cast<void(*)(id, SEL)>(objc_msgSend)(self, selector);
    }
}
- (void)setNXOverlayInsets:(UIEdgeInsets)insets {
    if (UIEdgeInsetsEqualToEdgeInsets(_nxOverlayInsets, insets)) return;
    _nxOverlayInsets = insets;
    [self invalidateNXOverlayInsets];
}
- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    if (!UIEdgeInsetsEqualToEdgeInsets(_nxOverlayInsets, UIEdgeInsetsZero)) {
        [self invalidateNXOverlayInsets];
    }
}
@end

namespace NXKit::Internal {

IOSWindowFrame sampleIOSWindowFrame(void* nativeWindow) {
    auto window = (__bridge UIWindow*)nativeWindow;
    IOSWindowFrame frame;
    if (!window) return frame;

    // SDL's text input host can move its root view to avoid the keyboard.
    // The scene window remains the source of the app's layout geometry.
    const auto bounds = window.bounds;
    const auto insets = window.safeAreaInsets;
    frame.width = NXFloat(bounds.size.width);
    frame.height = NXFloat(bounds.size.height);
    frame.top = NXFloat(insets.top);
    frame.left = NXFloat(insets.left);
    frame.bottom = NXFloat(insets.bottom);
    frame.right = NXFloat(insets.right);
    frame.foreground = window.windowScene
        ? window.windowScene.activationState != UISceneActivationStateBackground
        : UIApplication.sharedApplication.applicationState != UIApplicationStateBackground;

    auto screen = window.screen;
    const auto scale = screen.nativeScale;
    if (std::isfinite(scale) && scale > 0) frame.scale = NXFloat(scale);

    // UIScreen can provide the raw physical display radius. Only corners
    // touching both screen edges inherit it (a floating window does not).
    const auto selector = NSSelectorFromString(@"_displayCornerRadius");
    if ([screen respondsToSelector:selector]) {
        const auto radius = reinterpret_cast<CGFloat(*)(id, SEL)>(objc_msgSend)(screen, selector);
        if (std::isfinite(radius) && radius > 0) {
            auto space = screen.coordinateSpace;
            const auto display = space.bounds;
            const auto rect = [window convertRect:bounds toCoordinateSpace:space];
            const auto tolerance = 1.0 / frame.scale;
            const bool left = std::abs(CGRectGetMinX(rect) - CGRectGetMinX(display)) <= tolerance;
            const bool right = std::abs(CGRectGetMaxX(rect) - CGRectGetMaxX(display)) <= tolerance;
            const bool top = std::abs(CGRectGetMinY(rect) - CGRectGetMinY(display)) <= tolerance;
            const bool bottom = std::abs(CGRectGetMaxY(rect) - CGRectGetMaxY(display)) <= tolerance;
            frame.cornerRadii = {top && left ? NXFloat(radius) : 0,
                                 top && right ? NXFloat(radius) : 0,
                                 bottom && left ? NXFloat(radius) : 0,
                                 bottom && right ? NXFloat(radius) : 0};
        }
    }
    return frame;
}

namespace {
struct ResizeState {
    IOSWindowFrame previous;
    std::optional<IOSWindowTransition> transition;
    unsigned generation = 0;
    std::function<void()> started;
    std::function<void(const IOSWindowTransition&)> timed;
};

std::array<float, 4> timingForTransition(id<UIViewControllerTransitionCoordinatorContext> context) {
    auto function = CATransaction.animationTimingFunction;
    if (!function) {
        switch (context.completionCurve) {
            case UIViewAnimationCurveEaseIn: function = [CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionEaseIn]; break;
            case UIViewAnimationCurveEaseOut: function = [CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionEaseOut]; break;
            case UIViewAnimationCurveLinear: function = [CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionLinear]; break;
            default: function = [CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionEaseInEaseOut]; break;
        }
    }
    std::array<float, 4> points{};
    [function getControlPointAtIndex:1 values:points.data()];
    [function getControlPointAtIndex:2 values:points.data() + 2];
    return points;
}
}

struct IOSWindowGeometry::Impl {
    NXStatusBarTapReceiver* statusBarReceiver;
    __weak UIWindow* window;
    NXOverlayInsetsObserver* overlayObserver;
    CADisplayLink* displayLink;
    id resizeObserver;
    std::shared_ptr<ResizeState> resize = std::make_shared<ResizeState>();
};

IOSWindowGeometry::IOSWindowGeometry(void* nativeWindow, std::function<void()> transitionStarted,
                                     std::function<void(double)> displayTick,
                                     std::function<void(const IOSWindowTransition&)> transitionTimed)
    : _impl(std::make_unique<Impl>()) {
    auto window = (__bridge UIWindow*)nativeWindow;
    _impl->window = window;
    if (window) {
        auto receiver = [[NXStatusBarTapReceiver alloc] initWithFrame:window.bounds];
        receiver.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
        receiver.contentInsetAdjustmentBehavior = UIScrollViewContentInsetAdjustmentNever;
        receiver.showsVerticalScrollIndicator = NO;
        receiver.backgroundColor = UIColor.clearColor;
        receiver.opaque = NO;
        receiver.accessibilityElementsHidden = YES;
        receiver.delegate = receiver;
        auto observer = [[NXStatusBarContactObserver alloc] initWithTarget:nil action:nil];
        observer.cancelsTouchesInView = NO;
        observer.delaysTouchesBegan = NO;
        observer.delaysTouchesEnded = NO;
        [window addGestureRecognizer:observer];
        receiver.contactObserver = observer;
        [window addSubview:receiver];
        _impl->statusBarReceiver = receiver;
    }
    if (!window) return;
    _impl->resize->previous = sampleIOSWindowFrame(nativeWindow);
    _impl->resize->started = std::move(transitionStarted);
    _impl->resize->timed = std::move(transitionTimed);

    auto target = [[NXIOSDisplayLinkTarget alloc] init];
    target->callback = std::move(displayTick);
    // On older systems the window's screen supplies the display clock.
#if __IPHONE_OS_VERSION_MAX_ALLOWED >= 270000
    if (@available(iOS 27.0, *))
        _impl->displayLink = [window.windowScene displayLinkWithTarget:target selector:@selector(tick:)];
#endif
    if (!_impl->displayLink)
        _impl->displayLink = [window.screen displayLinkWithTarget:target selector:@selector(tick:)];
    if (!_impl->displayLink) return;
    _impl->displayLink.paused = YES;
    [_impl->displayLink addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];

    const std::weak_ptr<ResizeState> weak = _impl->resize;
    _impl->resizeObserver = [NSNotificationCenter.defaultCenter
        addObserverForName:@"NXKitSDLUIKitSizeTransition" object:window queue:nil
        usingBlock:^(NSNotification* note) {
            const auto state = weak.lock();
            if (!state) return;
            id<UIViewControllerTransitionCoordinator> coordinator = note.userInfo[@"coordinator"];
            const auto size = [note.userInfo[@"size"] CGSizeValue];
            const NXSize destination{NXFloat(size.width), NXFloat(size.height)};
            const auto source = state->previous;
            const auto generation = ++state->generation;
            state->transition.reset();
            if (!coordinator.isAnimated || !source.foreground || coordinator.transitionDuration <= 0 ||
                source.width <= 0 || source.height <= 0 || destination.width <= 0 || destination.height <= 0 ||
                (source.width == destination.width && source.height == destination.height)) return;

            state->transition = IOSWindowTransition{source, destination, CACurrentMediaTime(),
                                                    coordinator.transitionDuration};
            const auto registered = [coordinator animateAlongsideTransition:
                ^(id<UIViewControllerTransitionCoordinatorContext> context) {
                    if (const auto current = weak.lock(); current && current->generation == generation) {
                        auto& transition = *current->transition;
                        transition.start = CACurrentMediaTime();
                        transition.timing = timingForTransition(context);
                        if (current->timed) current->timed(transition);
                    }
                } completion:^(id<UIViewControllerTransitionCoordinatorContext>) {
                    if (const auto current = weak.lock(); current && current->generation == generation)
                        // A late display link may never deliver another usable
                        // animation sample. Resume normal frames at the model size.
                        current->transition.reset();
                }];
            if (registered) state->started();
            else state->transition.reset();
        }];
}

IOSWindowGeometry::~IOSWindowGeometry() {
    if (auto observer = _impl->statusBarReceiver.contactObserver)
        [observer.view removeGestureRecognizer:observer];
    [_impl->statusBarReceiver removeFromSuperview];
    if (auto observer = _impl->overlayObserver) {
        [observer setNXOverlayInsets:UIEdgeInsetsZero];
        [observer willMoveToParentViewController:nil];
        [observer.view removeFromSuperview];
        [observer removeFromParentViewController];
    }
    [_impl->displayLink invalidate];
    if (_impl->resizeObserver)
        [NSNotificationCenter.defaultCenter removeObserver:_impl->resizeObserver];
}

void IOSWindowGeometry::setOverlayInsets(const UIEdgeInsets& insets) {
    if (![UIViewController instancesRespondToSelector:@selector(_overlayInsetsAdjustment)]) return;
    auto window = _impl->window;
    auto root = window.rootViewController;
    if (!root) return;
    if (!_impl->overlayObserver && insets != UIEdgeInsets{}) {
        auto observer = [[NXOverlayInsetsObserver alloc] init];
        [root addChildViewController:observer];
        const BOOL rootIsVisible = root.view.window == window && !window.hidden;
        if (rootIsVisible) [observer beginAppearanceTransition:YES animated:NO];
        [root.view addSubview:observer.view];
        [observer didMoveToParentViewController:root];
        if (rootIsVisible) [observer endAppearanceTransition];
        _impl->overlayObserver = observer;
    }
    [_impl->overlayObserver setNXOverlayInsets:UIEdgeInsetsMake(insets.top, insets.left, insets.bottom, insets.right)];
}

IOSWindowFrame IOSWindowGeometry::sample(double targetTimestamp) {
    const auto model = sampleIOSWindowFrame((__bridge void*)_impl->window);
    auto& resize = *_impl->resize;
    if (!model.foreground) cancelTransition();
    if (!resize.transition) return resize.previous = model;
    if (targetTimestamp <= 0) return resize.previous;

    const auto transition = *resize.transition;
    auto frame = transition.frameAt(model, targetTimestamp);
    if (targetTimestamp - transition.start >= transition.duration) cancelTransition();
    return resize.previous = frame;
}

bool IOSWindowGeometry::hasTransition() const {
    return _impl->resize->transition.has_value();
}

void IOSWindowGeometry::cancelTransition() {
    auto& resize = *_impl->resize;
    ++resize.generation;
    resize.transition.reset();
}

int IOSWindowGeometry::maximumFrameRate() const {
    const auto rate = _impl->window.screen.maximumFramesPerSecond;
    return rate > 0 ? int(rate) : 60;
}

double IOSWindowGeometry::displayInterval() const {
    const auto link = _impl->displayLink;
    const auto interval = link.targetTimestamp - link.timestamp;
    return std::isfinite(interval) && interval > 0 ? interval : 1. / maximumFrameRate();
}

NXSize IOSWindowGeometry::transitionDrawableSize() const {
    const auto& transition = _impl->resize->transition;
    return transition ? transition->drawablePixelSize() : NXSize{};
}

bool IOSWindowGeometry::setDisplayRate(int rate) {
    auto link = _impl->displayLink;
    if (!link) return false;
    if (rate > 0) link.preferredFrameRateRange = CAFrameRateRangeMake(rate, rate, rate);
    link.paused = rate <= 0;
    return true;
}

}

#include "../../../KeyboardOcclusion.hpp"
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_video.h>

namespace NXKit::Internal {
static NSNotificationName const keyboardDrag = @"NXKeyboardDrag";
void reportKeyboardDrag(void* nativeWindow, NXFloat overlap) {
    [NSNotificationCenter.defaultCenter postNotificationName:keyboardDrag
        object:(__bridge ::UIWindow *)nativeWindow userInfo:@{@"overlap": @(overlap)}];
}

std::shared_ptr<void> observeKeyboard(KeyboardChange change, bool interactive) {
    auto window = SDL_GetKeyboardFocus();
    if (!window) return {};
    __weak ::UIWindow *nativeWindow = (__bridge ::UIWindow *)SDL_GetPointerProperty(
        SDL_GetWindowProperties(window), SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER, nullptr);
    if (!nativeWindow) return {};
    struct Subscription {
        __strong id token;
        __strong id drag;
        ~Subscription() {
            [NSNotificationCenter.defaultCenter removeObserver:token];
            if (drag) [NSNotificationCenter.defaultCenter removeObserver:drag];
        }
    };
    auto subscription = std::make_shared<Subscription>();
    if (interactive) {
        subscription->drag = [NSNotificationCenter.defaultCenter
            addObserverForName:keyboardDrag object:nativeWindow queue:nil usingBlock:^(NSNotification *note) {
                change([note.userInfo[@"overlap"] floatValue], 0);
            }];
    }
    subscription->token = [NSNotificationCenter.defaultCenter
        addObserverForName:UIKeyboardWillChangeFrameNotification object:nil
        queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *note) {
            auto owner = nativeWindow;
            if (!owner || !owner.isKeyWindow) return;
            auto info = note.userInfo;
            const auto screenFrame = [info[UIKeyboardFrameEndUserInfoKey] CGRectValue];
            auto frame = [owner convertRect:screenFrame fromCoordinateSpace:owner.screen.coordinateSpace];
            const auto overlap = CGRectIntersection(owner.bounds, frame);
            const bool docked = !CGRectIsEmpty(overlap) && CGRectGetMaxY(overlap) >= CGRectGetMaxY(owner.bounds);
            change(docked ? NXFloat(CGRectGetHeight(overlap)) : 0,
                   [info[UIKeyboardAnimationDurationUserInfoKey] doubleValue]);
        }];
    return subscription;
}
}

#include "../../../SpringLoading.hpp"

// Let the system determine drag dwell, activation and cancellation. The
// portable target owns hit testing and visual feedback in the rendered tree.
@interface NXSpringTarget : NSObject <UISpringLoadedInteractionBehavior, UISpringLoadedInteractionEffect> {
@public
    NXKit::Internal::SpringTarget target;
}
@end
@implementation NXSpringTarget
- (BOOL)shouldAllowInteraction:(UISpringLoadedInteraction *)interaction
                  withContext:(id<UISpringLoadedInteractionContext>)context {
    CGPoint p = [context locationInView:nil];
    return target.contains({NXKit::NXFloat(p.x), NXKit::NXFloat(p.y)});
}
- (void)interaction:(UISpringLoadedInteraction *)interaction
    didChangeWithContext:(id<UISpringLoadedInteractionContext>)context {
    target.highlight(context.state == UISpringLoadedInteractionEffectStatePossible ||
                     context.state == UISpringLoadedInteractionEffectStateActivating);
}
@end

namespace NXKit::Internal {
std::shared_ptr<void> observeSpringLoading(SpringTarget target) {
    auto window = SDL_GetKeyboardFocus();
    if (!window) return {};
    auto nativeWindow = (__bridge ::UIWindow *)SDL_GetPointerProperty(
        SDL_GetWindowProperties(window), SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER, nullptr);
    auto host = nativeWindow.rootViewController.view;
    if (!host) return {};
    struct Subscription {
        __strong UISpringLoadedInteraction *interaction;
        ~Subscription() { [interaction.view removeInteraction:interaction]; }
    };
    auto subscription = std::make_shared<Subscription>();
    NXSpringTarget *adapter = [NXSpringTarget new];
    adapter->target = std::move(target);
    subscription->interaction = [[UISpringLoadedInteraction alloc]
        initWithInteractionBehavior:adapter interactionEffect:adapter
        activationHandler:^(UISpringLoadedInteraction *interaction, id<UISpringLoadedInteractionContext> context) {
            if ([adapter shouldAllowInteraction:interaction withContext:context])
                adapter->target.activate();
        }];
    [host addInteraction:subscription->interaction];
    return subscription;
}
}
