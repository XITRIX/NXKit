#import <UIKit/UIKit.h>

// Development-only. Inspect presentation frames without altering the picker.
@interface PickerWindow : UIWindow
@end
@implementation PickerWindow {
    CADisplayLink *_clock;
    __weak UIView *_slider;
    CFTimeInterval _began, _ended;
    CGPoint _point;
    NSFileHandle *_trace;
}
- (void)sendEvent:(UIEvent *)event {
    [super sendEvent:event];
    if (![NSProcessInfo.processInfo.arguments containsObject:@"--trace-sliders"]) return;
    UITouch *touch = event.allTouches.anyObject;
    if (!touch) return;
    _point = [touch locationInView:self];
    if (touch.phase == UITouchPhaseBegan) {
        [_clock invalidate];
        UIView *v = touch.view;
        while (v && ![v isKindOfClass:UISlider.class]) v = v.superview;
        if (!v) return;
        _slider = v;
        if (!_trace) {
            NSString *file = [NSHomeDirectory() stringByAppendingPathComponent:@"Documents/sliders.tsv"];
            [NSFileManager.defaultManager createFileAtPath:file contents:nil attributes:nil];
            _trace = [NSFileHandle fileHandleForWritingAtPath:file];
        }
        _began = CACurrentMediaTime();
        _ended = 0;
        _clock = [CADisplayLink displayLinkWithTarget:self selector:@selector(sample)];
        [_clock addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
        [self sample];
    } else if (touch.phase == UITouchPhaseEnded || touch.phase == UITouchPhaseCancelled) {
        _ended = CACurrentMediaTime();
    }
}
- (void)append:(UIView *)view to:(NSMutableString *)line {
    CALayer *layer = view.layer.presentationLayer ?: view.layer;
    CGRect frame = [layer convertRect:layer.bounds toLayer:nil];
    [line appendFormat:@"\t%@ %.2f %.2f %.2f %.2f %.2f",NSStringFromClass(view.class),
        frame.origin.x,frame.origin.y,frame.size.width,frame.size.height,layer.opacity];
    for (UIView *child in view.subviews) [self append:child to:line];
}
- (void)sample {
    double now = CACurrentMediaTime();
    if (!_slider || (_ended && now-_ended > .75)) {
        [_clock invalidate];
        _clock = nil;
        return;
    }
    NSMutableString *line = [NSMutableString stringWithFormat:@"%.4f %d %.2f %.2f",
        now-_began,_ended!=0,_point.x,_point.y];
    [self append:_slider to:line];
    [line appendString:@"\n"];
    [_trace writeData:[line dataUsingEncoding:NSUTF8StringEncoding]];
}
@end
