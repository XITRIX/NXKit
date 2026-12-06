#import <XCTest/XCTest.h>
#include <unistd.h>

#define SCENE(id, title, style, transition, detents, behavior) @#id,
static NSArray<NSString *> *Cases(void) {
    return @[
#include "PresentationCases.def"
    ];
}
#undef SCENE

@interface PresentationReferenceUITests : XCTestCase
@end
@implementation PresentationReferenceUITests
- (XCUICoordinate *)point:(XCUIApplication *)app x:(CGFloat)x y:(CGFloat)y {
    return [[app coordinateWithNormalizedOffset:CGVectorMake(0, 0)] coordinateWithOffset:CGVectorMake(x, y)];
}

- (XCUIApplication *)launch:(NSString *)scenario portable:(BOOL)portable {
    XCUIApplication *app = [[XCUIApplication alloc] initWithBundleIdentifier:
        portable ? @"ru.xitrix.skiatest" : @"org.nxkit.NativePresentationReference"];
    app.launchEnvironment = @{@"NXKIT_PRESENTATION_COMPARISON": @"1", @"NXKIT_PRESENTATION_CASE": scenario,
                              @"NXKIT_PRESENTATION_MEASURE": @"1",
                              @"NXKIT_PRESENTATION_PALETTE_SWATCH": [self.name containsString:@"DarkCard"] ? @"1" : @"0",
                              @"NXKIT_PRESENTATION_LEVEL_PROBE": [self.name containsString:@"InterfaceLevels"] ? @"1" : @"0",
                              @"NXKIT_PRESENTATION_DARK": [self.name containsString:@"Dark"] ? @"1" : @"0"};
    [app launch];
    return app;
}

- (void)capture:(NSString *)name {
    XCTAttachment *image = [XCTAttachment attachmentWithScreenshot:XCUIScreen.mainScreen.screenshot];
    image.name = name;
    image.lifetime = XCTAttachmentLifetimeKeepAlways;
    [self addAttachment:image];
}

- (XCUIElement *)present:(XCUIApplication *)app scenario:(NSString *)scenario portable:(BOOL)portable bar:(BOOL)bar {
    NSString *origin = bar ? @"bar" : @"button";
    [self capture:[NSString stringWithFormat:@"%@-%@-closed", scenario, origin]];
    if (portable) {
        CGFloat width = app.frame.size.width;
        [[self point:app x:bar ? width - 58 : width / 2 y:bar ? 83 : 225] tap];
    } else {
        XCUIElement *source = app.buttons[bar ? @"presentFromBar" : @"presentFromButton"];
        XCTAssertTrue([source waitForExistenceWithTimeout:3]);
        [source tap];
    }
    usleep([scenario isEqualToString:@"curl"] ? 1000000 : 650000);
    XCUIElement *close = app.buttons[@"closePresentation"];
    if (!portable) {
        XCTAssertTrue([close waitForExistenceWithTimeout:3]);
        NSLog(@"%@: %@ button=%@", scenario, origin, NSStringFromCGRect(close.frame));
    }
    [self capture:[NSString stringWithFormat:@"%@-%@-open", scenario, origin]];
    return close;
}

- (CGPoint)markerCenter {
    UIImage *image = XCUIScreen.mainScreen.screenshot.image;
    CGImageRef capture = image.CGImage;
    const size_t width = CGImageGetWidth(capture), height = CGImageGetHeight(capture);
    if (!width || !height) return CGPointMake(-1, -1);
    unsigned char *pixels = calloc(width * height, 4);
    CGColorSpaceRef colors = CGColorSpaceCreateDeviceRGB();
    CGContextRef context = CGBitmapContextCreate(pixels, width, height, 8, width * 4, colors,
        kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big);
    CGContextDrawImage(context, CGRectMake(0, 0, width, height), capture);
    CGPoint result = CGPointMake(-1, -1);
    for (size_t y = height / 12; y < height; ++y) {
        size_t first = width, last = 0, count = 0;
        for (size_t x = 0; x < width; ++x) {
            unsigned char *p = pixels + (y * width + x) * 4;
            if (p[0] > 208 && p[0] < 242 && p[1] > 49 && p[1] < 88 && p[2] > 100 && p[2] < 150) {
                if (!count) first = x;
                last = x;
                ++count;
            }
        }
        if (count > width / 9) {
            result = CGPointMake((first + last) / (2.0 * width), (CGFloat)y / height);
            break;
        }
    }
    CGContextRelease(context);
    CGColorSpaceRelease(colors);
    free(pixels);
    return result;
}

- (CGFloat)markerY { return [self markerCenter].y; }

- (void)verifyCase:(NSString *)scenario portable:(BOOL)portable bar:(BOOL)bar {
    XCUIApplication *app = [self launch:scenario portable:portable];
    XCTAssertLessThan([self markerY], 0);
    XCUIElement *close = [self present:app scenario:scenario portable:portable bar:bar];
    CGPoint marker = [self markerCenter];
    XCTAssertGreaterThan(marker.y, 0);
    if (portable) [[self point:app x:marker.x * app.frame.size.width y:marker.y * app.frame.size.height - 38] tap];
    else [close tap];
    usleep([scenario isEqualToString:@"curl"] ? 1000000 : 650000);
    [self capture:[NSString stringWithFormat:@"%@-%@-dismissed", scenario, bar ? @"bar" : @"button"]];
    XCTAssertLessThan([self markerY], 0);
    [app terminate];
}

- (void)testNativeStyles { for (NSString *scenario in Cases()) [self verifyCase:scenario portable:NO bar:NO]; }
- (void)testNXKitStyles { for (NSString *scenario in Cases()) [self verifyCase:scenario portable:YES bar:NO]; }

- (void)testNativeAnchoredPopoverOrigins {
    [self verifyCase:@"popoverAnchored" portable:NO bar:NO];
    [self verifyCase:@"popoverAnchored" portable:NO bar:YES];
}

- (void)testNXKitAnchoredPopoverOrigins {
    [self verifyCase:@"popoverAnchored" portable:YES bar:NO];
    [self verifyCase:@"popoverAnchored" portable:YES bar:YES];
}

- (void)testNativeZoomOrigins {
    for (NSString *scenario in @[@"zoomFull", @"zoomSheet", @"zoomPopover"])
        for (NSNumber *bar in @[@NO, @YES]) [self verifyCase:scenario portable:NO bar:bar.boolValue];
}
- (void)testNXKitZoomOrigins {
    for (NSString *scenario in @[@"zoomFull", @"zoomSheet", @"zoomPopover"])
        for (NSNumber *bar in @[@NO, @YES]) [self verifyCase:scenario portable:YES bar:bar.boolValue];
}

- (void)testNativeDarkNavigationZoomPopover {
    [self verifyCase:@"zoomPopover" portable:NO bar:YES];
}
- (void)testNXKitDarkNavigationZoomPopover {
    [self verifyCase:@"zoomPopover" portable:YES bar:YES];
}

- (void)verifyDetentPan:(BOOL)portable {
    XCUIApplication *app = [self launch:@"pageMedium" portable:portable];
    [self present:app scenario:@"pageMedium" portable:portable bar:NO];
    const CGFloat start = [self markerY];
    const CGFloat x = app.frame.size.width / 2;
    const CGFloat y = start * app.frame.size.height - 80;
    [[self point:app x:x y:y] pressForDuration:.12 thenDragToCoordinate:[self point:app x:x y:y-340]
                         withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:.1];
    usleep(550000);
    [self capture:@"pageMedium-expanded"];
    const CGFloat expanded = [self markerY];
    XCTAssertGreaterThan(expanded, 0);
    XCTAssertLessThan(expanded, start);
    const CGFloat body = expanded * app.frame.size.height - 35;
    [[self point:app x:50 y:body] pressForDuration:.12 thenDragToCoordinate:[self point:app x:50 y:body+300]
                         withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:.1];
    usleep(550000);
    [self capture:@"pageMedium-collapsed"];
    XCTAssertGreaterThan([self markerY], expanded);
    [app terminate];
}
- (void)testNativeDetentPan { [self verifyDetentPan:NO]; }
- (void)testNXKitDetentPan { [self verifyDetentPan:YES]; }

- (void)verifySheetGlassDrag:(BOOL)portable {
    XCUIApplication *app = [self launch:@"pageMedium" portable:portable];
    [self present:app scenario:@"pageMedium" portable:portable bar:NO];
    CGPoint resting = [self markerCenter];
    const CGFloat width = app.frame.size.width;
    const CGFloat y = resting.y * app.frame.size.height + 40;
    [[self point:app x:width * .22 y:y] pressForDuration:.22
                    thenDragToCoordinate:[self point:app x:width * .80 y:y]
                    withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:.20];
    usleep(650000);
    [self capture:@"pageMedium-glass-released"];
    CGPoint released = [self markerCenter];
    XCTAssertEqualWithAccuracy(released.x, resting.x, .005);
    XCTAssertEqualWithAccuracy(released.y, resting.y, .005);
    [app terminate];
}
- (void)testNativeSheetGlassDrag { [self verifySheetGlassDrag:NO]; }
- (void)testNXKitSheetGlassDrag { [self verifySheetGlassDrag:YES]; }

- (void)verifyPull:(BOOL)portable {
    for (NSString *scenario in @[@"pageMedium", @"formLocked", @"zoomFull"]) {
        XCUIApplication *app = [self launch:scenario portable:portable];
        [self present:app scenario:scenario portable:portable bar:NO];
        const CGFloat width = app.frame.size.width, height = app.frame.size.height;
        const CGFloat start = [self markerY];
        const BOOL zoom = [scenario isEqualToString:@"zoomFull"];
        const CGFloat x = zoom ? width * .7 : width / 2;
        const CGFloat y = zoom ? height * .35 : start * height - 79;
        [[self point:app x:x y:y] pressForDuration:.12 thenDragToCoordinate:[self point:app x:x y:y+28]
                            withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:.1];
        usleep(650000);
        [self capture:[scenario stringByAppendingString:@"-pull-cancelled"]];
        XCTAssertEqualWithAccuracy([self markerY], start, .02);
        [[self point:app x:x y:y] pressForDuration:.12
                           thenDragToCoordinate:[self point:app x:x y:MIN(height-20, y+330)]
                           withVelocity:XCUIGestureVelocityFast thenHoldForDuration:.1];
        usleep(650000);
        [self capture:[scenario stringByAppendingString:@"-pull-released"]];
        if ([scenario isEqualToString:@"formLocked"])
            XCTAssertEqualWithAccuracy([self markerY], start, .02);
        else
            XCTAssertLessThan([self markerY], 0);
        [app terminate];
    }
}
- (void)testNativePullToDismiss { [self verifyPull:NO]; }
- (void)testNXKitPullToDismiss { [self verifyPull:YES]; }
- (void)testNativeDetentValues { [self verifyCase:@"formCustom" portable:NO bar:NO]; }
- (void)testNativeAnimationStyles {
    for (NSString *scenario in @[@"fullScreen", @"pageMedium", @"flip", @"dissolve", @"curl"])
        [self verifyCase:scenario portable:NO bar:NO];
}
- (void)testNXKitAnimationStyles {
    for (NSString *scenario in @[@"fullScreen", @"pageMedium", @"flip", @"dissolve", @"curl"])
        [self verifyCase:scenario portable:YES bar:NO];
}
- (void)verifyScrollHandoff:(BOOL)portable {
    for (NSString *scenario in @[@"formScroll", @"formScrollFixed"]) {
        XCUIApplication *app = [self launch:scenario portable:portable];
        [self present:app scenario:scenario portable:portable bar:NO];
        const CGFloat start = [self markerY];
        const CGFloat x = app.frame.size.width / 2;
        const CGFloat y = MIN(app.frame.size.height - 44, start * app.frame.size.height + 144);
        [[self point:app x:x y:y] pressForDuration:.12
                           thenDragToCoordinate:[self point:app x:x y:y-320]
                           withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:.1];
        usleep(650000);
        [self capture:[scenario stringByAppendingString:@"-after-scroll"]];
        if ([scenario isEqualToString:@"formScrollFixed"])
            XCTAssertEqualWithAccuracy([self markerY], start, .02);
        else {
            XCTAssertGreaterThan([self markerY], 0);
            XCTAssertLessThan([self markerY], start - .1);
        }
        [app terminate];
    }
}
- (void)testNativeScrollHandoff { [self verifyScrollHandoff:NO]; }
- (void)testNXKitScrollHandoff { [self verifyScrollHandoff:YES]; }
- (void)testNativeInterfaceLevels {
    for (NSString *scenario in @[@"pageMedium", @"pageLarge", @"formCustom", @"popoverAnchored",
                                  @"popover", @"fullScreen", @"overFullScreen", @"currentContext", @"overCurrentContext", @"custom"]) {
        XCUIApplication *app = [self launch:scenario portable:NO];
        XCUIElement *source = app.buttons[@"presentFromButton"];
        [source tap];
        XCUIElement *close = app.buttons[@"closePresentation"];
        XCTAssertTrue([close waitForExistenceWithTimeout:3]);
        NSLog(@"NXKit interface level %@ %@", scenario, close.value);
        [app terminate];
    }
}
- (void)verifyBodyPull:(BOOL)portable {
    for (NSString *scenario in @[@"automatic", @"pageLarge", @"pageMedium"]) {
        XCUIApplication *app = [self launch:scenario portable:portable];
        [self present:app scenario:scenario portable:portable bar:NO];
        const CGFloat width = app.frame.size.width, height = app.frame.size.height;
        CGFloat marker = [self markerY];
        const CGFloat y = marker * height + 42;
        const CGFloat travel = [scenario isEqualToString:@"automatic"] ? 460 : 305;
        [[self point:app x:width*.62 y:y] pressForDuration:.12
                                thenDragToCoordinate:[self point:app x:width*.62 y:MIN(height-20, y+travel)]
                                withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:.12];
        usleep(650000);
        [self capture:[scenario stringByAppendingString:@"-body-pull-released"]];
        if ([scenario isEqualToString:@"pageLarge"]) {
            XCTAssertGreaterThan([self markerY], marker + .2);
        } else {
            XCTAssertLessThan([self markerY], 0);
        }
        [app terminate];
    }
}
- (void)testNativeCardBodyPull { [self verifyBodyPull:NO]; }
- (void)testNXKitCardBodyPull { [self verifyBodyPull:YES]; }
- (void)verifyDarkCard:(BOOL)portable {
    XCUIApplication *app = [self launch:@"pageMedium" portable:portable];
    XCUIElement *close = [self present:app scenario:@"pageMedium" portable:portable bar:NO];
    if (!portable) {
        // UIKit applies a sheet material to the color during composition.
        // Compare the resolved semantic value in the presented hierarchy.
        XCTAssertEqualObjects(close.value, @"28/28/30");
        return;
    }
    CGImageRef image = XCUIScreen.mainScreen.screenshot.image.CGImage;
    CGFloat width = CGImageGetWidth(image), height = CGImageGetHeight(image);
    CGImageRef pixel = CGImageCreateWithImageInRect(image, CGRectMake(width*.52, height*.79, 1, 1));
    XCTAssertNotEqual(pixel, NULL);
    if (!pixel) return;
    unsigned char rgba[4] = {0, 0, 0, 0};
    CGColorSpaceRef colors = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef context = CGBitmapContextCreate(rgba, 1, 1, 8, 4, colors,
        kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big);
    CGContextDrawImage(context, CGRectMake(0, 0, 1, 1), pixel);
    CGContextRelease(context);
    CGColorSpaceRelease(colors);
    CGImageRelease(pixel);
    XCTAssertEqualWithAccuracy(rgba[0], 28, 2);
    XCTAssertEqualWithAccuracy(rgba[1], 28, 2);
    XCTAssertEqualWithAccuracy(rgba[2], 30, 2);
}
- (void)testNativeDarkCard { [self verifyDarkCard:NO]; }
- (void)testNXKitDarkCard { [self verifyDarkCard:YES]; }
@end
