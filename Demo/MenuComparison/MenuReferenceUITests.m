#import <XCTest/XCTest.h>
#include <unistd.h>

@interface MenuReferenceUITests : XCTestCase
@end
@implementation MenuReferenceUITests
- (XCUIApplication *)launchCase:(NSString *)name portable:(BOOL)portable {
    XCUIApplication *app = portable
        ? [[XCUIApplication alloc] initWithBundleIdentifier:@"ru.xitrix.skiatest"] : [XCUIApplication new];
    NSMutableDictionary *environment = [@{@"NXKIT_MENU_COMPARISON": @"1", @"NXKIT_MENU_CASE": name} mutableCopy];
    if ([self.name containsString:@"Dark"]) environment[@"NXKIT_MENU_DARK"] = @"1";
    app.launchEnvironment = environment;
    [app launch];
    return app;
}

- (XCUICoordinate *)point:(XCUIApplication *)app x:(CGFloat)x y:(CGFloat)y {
    return [[app coordinateWithNormalizedOffset:CGVectorMake(0, 0)] coordinateWithOffset:CGVectorMake(x, y)];
}

- (void)saveMenu:(NSString *)name {
    XCTAttachment *image = [XCTAttachment attachmentWithScreenshot:XCUIScreen.mainScreen.screenshot];
    image.name = name;
    image.lifetime = XCTAttachmentLifetimeKeepAlways;
    [self addAttachment:image];
}

- (NSData *)portableScreenshotRegion:(CGRect)region {
    // NXKit draws into SDL. Capture the region at the device's pixel scale.
    UIImage *screenshot = XCUIScreen.mainScreen.screenshot.image;
    CGImageRef image = screenshot.CGImage;
    const CGFloat width = CGImageGetWidth(image), height = CGImageGetHeight(image);
    CGImageRef cropped = CGImageCreateWithImageInRect(image, CGRectMake(width * region.origin.x,
        height * region.origin.y, width * region.size.width, height * region.size.height));
    if (!cropped) return nil;
    NSData *readout = UIImagePNGRepresentation([UIImage imageWithCGImage:cropped]);
    CGImageRelease(cropped);
    return readout;
}

- (NSData *)portableActionReadout {
    return [self portableScreenshotRegion:CGRectMake(0.27, 0.90, 0.46, 0.045)];
}

- (void)openMenu:(XCUIApplication *)app portable:(BOOL)portable {
    if (portable) [[self point:app x:CGRectGetWidth(app.frame) - 40 y:83] tap];
    else [app.buttons[@"parityMenu"] tap];
}

- (void)recordGallery:(BOOL)portable {
    for (NSString *name in @[@"text", @"icons", @"states", @"nested", @"loading", @"small", @"medium", @"scroll"]) {
        XCUIApplication *app = [self launchCase:name portable:portable];
        [self openMenu:app portable:portable];
        usleep(650000);
        [self saveMenu:[name stringByAppendingString:@"-open"]];
        if (!portable) NSLog(@"menu-reference accessibility %@\n%@", name, app.debugDescription);
        if ([name isEqualToString:@"nested"]) {
            if (portable) [[self point:app x:CGRectGetWidth(app.frame) - 120 y:294] tap];
            else [app.buttons[@"Sort by"] tap];
            usleep(450000);
            [self saveMenu:@"nested-expanded"];
            if (!portable) NSLog(@"menu-reference accessibility expanded\n%@", app.debugDescription);
        } else if ([name isEqualToString:@"loading"]) {
            if (portable) usleep(3200000);
            else XCTAssertTrue([app.buttons[@"Loaded action"] waitForExistenceWithTimeout:5]);
            usleep(400000);
            [self saveMenu:@"loading-resolved"];
        } else if ([name isEqualToString:@"scroll"]) {
            XCUICoordinate *start = [self point:app x:CGRectGetWidth(app.frame) - 120 y:520];
            XCUICoordinate *end = [self point:app x:CGRectGetWidth(app.frame) - 120 y:280];
            [start pressForDuration:0.15 thenDragToCoordinate:end withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:0.15];
            usleep(450000);
            [self saveMenu:@"scroll-panned"];
        }
        [app terminate];
    }
}

- (void)testNativeGallery { [self recordGallery:NO]; }
- (void)testPortableGallery { [self recordGallery:YES]; }
- (void)testNativeGalleryDark { [self recordGallery:NO]; }
- (void)testPortableGalleryDark { [self recordGallery:YES]; }

- (void)verifyScrollableMenu:(BOOL)portable {
    XCUIApplication *app = [self launchCase:@"scroll" portable:portable];
    [self openMenu:app portable:portable];
    usleep(650000);
    [self saveMenu:@"scroll-open"];
    XCUIElement *trackedRow = app.buttons[@"Item 10"];
    const CGFloat before = portable ? 0 : CGRectGetMinY(trackedRow.frame);
    const CGRect inPanel = CGRectMake(0.70, 0.19, 0.07, 0.02);
    const CGRect firstRows = CGRectMake(0.37, 0.09, 0.20, 0.20);
    NSData *background = portable ? [self portableScreenshotRegion:inPanel] : nil;
    NSData *startingRows = portable ? [self portableScreenshotRegion:firstRows] : nil;
    NSData *readout = portable ? [self portableActionReadout] : nil;
    if (!portable) NSLog(@"menu-reference accessibility scroll\n%@", app.debugDescription);
    const CGFloat x = CGRectGetWidth(app.frame) - 120;
    [[self point:app x:x y:520] pressForDuration:0.15 thenDragToCoordinate:[self point:app x:x y:280]
                                      withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:0.15];
    usleep(450000);
    [self saveMenu:@"scroll-panned"];
    if (portable) {
        XCTAssertEqualObjects([self portableScreenshotRegion:inPanel], background);
        XCTAssertNotEqualObjects([self portableScreenshotRegion:firstRows], startingRows);
        XCTAssertEqualObjects([self portableActionReadout], readout);
    } else {
        XCTAssertTrue(trackedRow.exists);
        XCTAssertTrue(CGRectGetMinY(trackedRow.frame) < before);
        XCTAssertEqualObjects(app.staticTexts[@"menuResult"].label, @"Action: none");
    }
}

- (void)testNativeScrollableMenu { [self verifyScrollableMenu:NO]; }
- (void)testPortableScrollableMenu { [self verifyScrollableMenu:YES]; }

- (void)captureMenuEdgeBounce:(BOOL)portable {
    XCUIApplication *app = [self launchCase:@"scroll" portable:portable];
    [self openMenu:app portable:portable];
    usleep(650000);
    [self saveMenu:@"top-rest"];
    const CGRect rows = CGRectMake(0.42, 0.13, 0.19, 0.48);
    NSData *top = [self portableScreenshotRegion:rows];

    const CGFloat x = CGRectGetWidth(app.frame) - 120;
    [[self point:app x:x y:300] pressForDuration:0.15 thenDragToCoordinate:[self point:app x:x y:460]
                                   withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:0.5];
    usleep(650000);
    [self saveMenu:@"top-released"];

    for (NSUInteger swipe = 0; swipe < 5; ++swipe) {
        [[self point:app x:x y:500] pressForDuration:0.05 thenDragToCoordinate:[self point:app x:x y:180]
                                        withVelocity:XCUIGestureVelocityFast thenHoldForDuration:0.1];
    }
    usleep(650000);
    [self saveMenu:@"bottom-rest"];
    NSData *bottom = [self portableScreenshotRegion:rows];
    XCTAssertNotEqualObjects(top, bottom);
    [[self point:app x:x y:480] pressForDuration:0.15 thenDragToCoordinate:[self point:app x:x y:320]
                                   withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:0.5];
    usleep(650000);
    [self saveMenu:@"bottom-released"];
    if (!portable) XCTAssertEqualObjects(app.staticTexts[@"menuResult"].label, @"Action: none");
}

- (void)testNativeMenuEdgeBounce { [self captureMenuEdgeBounce:NO]; }
- (void)testPortableMenuEdgeBounce { [self captureMenuEdgeBounce:YES]; }

- (void)testNativeTapAndPan {
    XCUIApplication *app = [self launchCase:@"states" portable:NO];
    [self openMenu:app portable:NO];
    [app.buttons[@"Disabled"] tap];
    XCTAssertTrue(app.buttons[@"Copy"].exists);
    XCTAssertEqualObjects(app.staticTexts[@"menuResult"].label, @"Action: none");
    [self saveMenu:@"tap-disabled"];
    [app.buttons[@"Selected"] tap];
    XCTAssertTrue(app.buttons[@"Copy"].exists);
    XCTAssertEqualObjects(app.staticTexts[@"menuResult"].label, @"Action: Selected");
    [self saveMenu:@"tap-kept"];
    XCUICoordinate *copy = [self point:app x:CGRectGetMidX(app.buttons[@"Copy"].frame) y:CGRectGetMidY(app.buttons[@"Copy"].frame)];
    XCUICoordinate *mixed = [self point:app x:CGRectGetMidX(app.buttons[@"Mixed"].frame) y:CGRectGetMidY(app.buttons[@"Mixed"].frame)];
    XCUICoordinate *outside = [self point:app x:40 y:440];
    [copy pressForDuration:0.15 thenDragToCoordinate:outside withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:0.15];
    [self saveMenu:@"pan-release-outside"];
    XCTAssertEqualObjects(app.staticTexts[@"menuResult"].label, @"Action: Selected");
    XCTAssertTrue(app.buttons[@"Copy"].exists);
    [copy pressForDuration:0.15 thenDragToCoordinate:mixed withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:0.2];
    [self saveMenu:@"pan-release-on-row"];
    XCTAssertEqualObjects(app.staticTexts[@"menuResult"].label, @"Action: Mixed");
    XCTAssertFalse(app.buttons[@"Copy"].exists);
    // Reset the action readout so the source drag must select anew.
    [app terminate];
    app = [self launchCase:@"states" portable:NO];
    mixed = [self point:app x:250 y:177];
    [[app.buttons[@"parityMenu"] coordinateWithNormalizedOffset:CGVectorMake(0.5, 0.5)] pressForDuration:0.8
        thenDragToCoordinate:mixed withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:0.2];
    [self saveMenu:@"pan-from-source"];
    XCTAssertEqualObjects(app.staticTexts[@"menuResult"].label, @"Action: Mixed");
    XCTAssertFalse(app.buttons[@"Copy"].exists);
}

- (void)testPortableTapAndPan {
    XCUIApplication *app = [self launchCase:@"states" portable:YES];
    [self openMenu:app portable:YES];
    usleep(650000);
    NSData *initial = [self portableActionReadout];
    XCTAssertNotNil(initial);
    [[self point:app x:250 y:219] tap];
    [self saveMenu:@"tap-disabled"];
    XCTAssertEqualObjects([self portableActionReadout], initial);
    [[self point:app x:250 y:135] tap];
    [self saveMenu:@"tap-kept"];
    NSData *kept = [self portableActionReadout];
    XCTAssertNotEqualObjects(kept, initial);
    XCUICoordinate *copy = [self point:app x:250 y:93];
    XCUICoordinate *outside = [self point:app x:40 y:440];
    XCUICoordinate *mixed = [self point:app x:250 y:177];
    [copy pressForDuration:0.15 thenDragToCoordinate:outside withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:0.15];
    [self saveMenu:@"pan-release-outside"];
    XCTAssertEqualObjects([self portableActionReadout], kept);
    [copy pressForDuration:0.15 thenDragToCoordinate:mixed withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:0.2];
    usleep(650000);
    [self saveMenu:@"pan-release-on-row"];
    NSData *panned = [self portableActionReadout];
    XCTAssertNotEqualObjects(panned, kept);
    [app terminate];
    app = [self launchCase:@"states" portable:YES];
    [[self point:app x:362 y:83] pressForDuration:0.8 thenDragToCoordinate:[self point:app x:250 y:177]
                                     withVelocity:XCUIGestureVelocitySlow thenHoldForDuration:0.2];
    usleep(650000);
    [self saveMenu:@"pan-from-source"];
    XCTAssertEqualObjects([self portableActionReadout], panned);
    [self openMenu:app portable:YES];
    usleep(650000);
    [[self point:app x:250 y:177] tap];
    usleep(650000);
    XCTAssertEqualObjects([self portableActionReadout], panned);
}

- (void)captureGlassPull:(BOOL)portable {
    XCUIApplication *app = [self launchCase:@"glass-pull" portable:portable];
    [self saveMenu:@"glass-pull-rest"];
    for (NSArray<NSNumber *> *gesture in @[@[@162, @380, @241, @380], @[@108, @586, @280, @630]]) {
        XCUICoordinate *start = [self point:app x:gesture[0].doubleValue y:gesture[1].doubleValue];
        XCUICoordinate *end = [self point:app x:gesture[2].doubleValue y:gesture[3].doubleValue];
        [start pressForDuration:0.65 thenDragToCoordinate:end withVelocity:200 thenHoldForDuration:0.65];
        [self saveMenu:@"glass-pull-release"];
        usleep(650000);
    }

    [self openMenu:app portable:portable];
    usleep(750000);
    [self saveMenu:@"menu-pull-rest"];
    XCUICoordinate *start = [self point:app x:240 y:132];
    XCUICoordinate *end = [self point:app x:367 y:235];
    [start pressForDuration:0.65 thenDragToCoordinate:end withVelocity:200 thenHoldForDuration:0.65];
    [self saveMenu:@"menu-pull-release"];
    usleep(650000);
    if (portable) [[self point:app x:201 y:207] tap];
    else [app.buttons[@"glassPullMenu"] tap];
    usleep(750000);
    [self saveMenu:@"standalone-menu-pull-rest"];
    start = [self point:app x:125 y:253];
    end = [self point:app x:270 y:345];
    [start pressForDuration:0.65 thenDragToCoordinate:end withVelocity:200 thenHoldForDuration:0.65];
    [self saveMenu:@"standalone-menu-pull-release"];
}

- (void)testNativeGlassPullDark { [self captureGlassPull:NO]; }
- (void)testPortableGlassPullDark { [self captureGlassPull:YES]; }

- (void)captureLongMenuPull:(BOOL)portable {
    XCUIApplication *app = [self launchCase:@"long-pull" portable:portable];
    [self openMenu:app portable:portable];
    usleep(750000);
    [self saveMenu:@"long-pull-rest"];
    for (NSNumber *endY in @[@235, @360, @515, @746]) {
        XCUICoordinate *start = [self point:app x:280 y:94];
        XCUICoordinate *end = [self point:app x:280 y:endY.doubleValue];
        [start pressForDuration:0.35 thenDragToCoordinate:end withVelocity:420 thenHoldForDuration:0.65];
        usleep(600000);
        [self saveMenu:[@"long-pull-release-" stringByAppendingString:endY.stringValue]];
    }
}

- (void)testNativeLongMenuPullDark { [self captureLongMenuPull:NO]; }
- (void)testPortableLongMenuPullDark { [self captureLongMenuPull:YES]; }

- (void)verifyOutsideMenuPan:(BOOL)portable {
    XCUIApplication *app = [self launchCase:@"outside-pan" portable:portable];
    const CGRect stripes = CGRectMake(.45, .54, .32, .32);
    const CGRect menuArea = CGRectMake(.48, .145, .44, .18);
    const CGRect actionArea = CGRectMake(.27, .918, .46, .025);
    id (^readout)(void) = ^id {
        return portable ? [self portableScreenshotRegion:actionArea] : app.staticTexts[@"menuResult"].label;
    };
    NSData *initialScroll = [self portableScreenshotRegion:stripes];
    NSData *initialMenuArea = [self portableScreenshotRegion:menuArea];
    id initialAction = readout();
    XCTAssertNotNil(initialAction);
    XCUICoordinate *outside = [self point:app x:86 y:552];

    [self openMenu:app portable:portable];
    usleep(650000);
    XCTAssertNotEqualObjects([self portableScreenshotRegion:menuArea], initialMenuArea);
    [outside tap];
    usleep(650000);
    XCTAssertEqualObjects([self portableScreenshotRegion:menuArea], initialMenuArea);
    XCTAssertEqualObjects([self portableScreenshotRegion:stripes], initialScroll);
    XCTAssertEqualObjects(readout(), initialAction);

    [self openMenu:app portable:portable];
    usleep(650000);
    XCTAssertNotEqualObjects([self portableScreenshotRegion:menuArea], initialMenuArea);
    [outside pressForDuration:.05 thenDragToCoordinate:[self point:app x:86 y:450]
                                 withVelocity:220 thenHoldForDuration:.15];
    usleep(650000);
    XCTAssertEqualObjects([self portableScreenshotRegion:menuArea], initialMenuArea);
    XCTAssertNotEqualObjects([self portableScreenshotRegion:stripes], initialScroll);
    XCTAssertEqualObjects(readout(), initialAction);
    [self saveMenu:@"outside-pan-scrolled"];
}

- (void)testNativeOutsideMenuPan { [self verifyOutsideMenuPan:NO]; }
- (void)testPortableOutsideMenuPan { [self verifyOutsideMenuPan:YES]; }

- (void)captureNativeWithSeparateButtons:(BOOL)separate {
    XCUIApplication *app = [XCUIApplication new];
    if (separate) app.launchEnvironment = @{@"NXKIT_MENU_SEPARATE": @"1"};
    [app launch];
    XCUICoordinate *outside = [app coordinateWithNormalizedOffset:CGVectorMake(0.13, 0.79)];
    for (NSString *identifier in @[@"menu0", @"menu1", @"menu2", @"standalone", @"zoom"]) {
        XCUIElement *button = app.buttons[identifier];
        XCTAssertTrue([button waitForExistenceWithTimeout:5], @"%@", identifier);
        usleep(650000);
        [button tap];
        usleep(800000);
        if ([identifier isEqualToString:@"zoom"]) {
            [app.buttons[@"closeZoom"] tap];
        } else {
            XCTAssertTrue(app.buttons[@"Copy"].exists);
            [outside tap];
        }
        usleep(800000);
    }
}
- (void)testNativeSeparateButtons { [self captureNativeWithSeparateButtons:YES]; }
- (void)testNativeSharedBackground { [self captureNativeWithSeparateButtons:NO]; }

- (void)testNativeSharedTwoActionMotion {
    XCUIApplication *app = [XCUIApplication new];
    [app launch];
    XCUIElement *button = app.buttons[@"menu0"];
    XCTAssertTrue([button waitForExistenceWithTimeout:5]);
    XCUICoordinate *outside = [app coordinateWithNormalizedOffset:CGVectorMake(0.13, 0.79)];
    for (NSUInteger capture = 0; capture < 3; ++capture) {
        [button tap];
        XCTAssertTrue([app.buttons[@"Copy"] waitForExistenceWithTimeout:3]);
        usleep(450000);
        [outside tap];
        usleep(500000);
    }
}

- (void)capturePortableWithSeparateButtons:(BOOL)separate {
    XCUIApplication *app = [[XCUIApplication alloc] initWithBundleIdentifier:@"ru.xitrix.skiatest"];
    NSMutableDictionary *environment = [@{@"NXKIT_MENU_COMPARISON": @"1"} mutableCopy];
    if (separate) environment[@"NXKIT_MENU_SEPARATE"] = @"1";
    app.launchEnvironment = environment;
    [app launch];
    // These are normalized points in the iPhone 17 Pro portrait window.
    // NXKit's SDL surface has no native accessibility elements for its controls.
    NSArray<NSValue *> *sources = @[
        [NSValue valueWithCGVector:CGVectorMake(0.905, 0.097)],
        [NSValue valueWithCGVector:CGVectorMake(separate ? 0.766 : 0.776, 0.097)],
        [NSValue valueWithCGVector:CGVectorMake(separate ? 0.627 : 0.646, 0.097)],
        [NSValue valueWithCGVector:CGVectorMake(0.500, 0.470)],
        [NSValue valueWithCGVector:CGVectorMake(0.500, 0.529)]
    ];
    usleep(1200000);
    for (NSUInteger i = 0; i < sources.count; ++i) {
        [[app coordinateWithNormalizedOffset:sources[i].CGVectorValue] tap];
        usleep(900000);
        XCTAttachment *screenshot = [XCTAttachment attachmentWithScreenshot:XCUIScreen.mainScreen.screenshot];
        screenshot.name = [NSString stringWithFormat:@"NXKit presentation %lu", (unsigned long)i];
        screenshot.lifetime = XCTAttachmentLifetimeKeepAlways;
        [self addAttachment:screenshot];
        const CGVector dismiss = i == 4 ? CGVectorMake(0.5, 0.5) : CGVectorMake(0.13, 0.79);
        [[app coordinateWithNormalizedOffset:dismiss] tap];
        usleep(800000);
    }
}
- (void)testPortableSeparateButtons { [self capturePortableWithSeparateButtons:YES]; }
- (void)testPortableSharedBackground { [self capturePortableWithSeparateButtons:NO]; }
@end
