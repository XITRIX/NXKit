#import <XCTest/XCTest.h>
@interface SwipeUITests : XCTestCase
@end
@implementation SwipeUITests
- (void)runApp:(XCUIApplication *)app {
  [app launch];
  [NSThread sleepForTimeInterval:1.5];
  XCUICoordinate *origin =
      [app coordinateWithNormalizedOffset:CGVectorMake(0, 0)];
  for (NSArray *path in @[
         @[ @360, @210, @280 ], @[ @80, @310, @200 ], @[ @360, @382, @280 ],
         @[ @360, @436, @280 ], @[ @360, @548, @280 ], @[ @390, @688, @45 ]
       ]) {
    CGFloat y = [path[1] doubleValue];
    XCUICoordinate *start =
        [origin coordinateWithOffset:CGVectorMake([path[0] doubleValue], y)];
    XCUICoordinate *end =
        [origin coordinateWithOffset:CGVectorMake([path[2] doubleValue], y)];
    [start pressForDuration:0.1
        thenDragToCoordinate:end
                withVelocity:220
         thenHoldForDuration:0.18];
    [NSThread sleepForTimeInterval:0.7];
    [[origin coordinateWithOffset:CGVectorMake(200, 800)] tap];
    [NSThread sleepForTimeInterval:0.5];
  }
}
- (void)testNative {
  [self runApp:[XCUIApplication new]];
}
- (void)testNativeSymbols {
  XCUIApplication *app = [XCUIApplication new];
  app.launchEnvironment = @{@"SWIPE_SYMBOLS" : @"1"};
  [self runApp:app];
}
- (void)testPortableSymbols {
  XCUIApplication *app = [[XCUIApplication alloc]
      initWithBundleIdentifier:@"ru.xitrix.remanga.nxkit"];
  app.launchArguments = @[ @"--capture=swipe-comparison" ];
  app.launchEnvironment = @{@"SWIPE_SYMBOLS" : @"1"};
  [self runApp:app];
}
- (void)runUpdates:(XCUIApplication *)app {
  [app launch];
  [NSThread sleepForTimeInterval:10.5];
  XCUICoordinate *origin = [app coordinateWithNormalizedOffset:CGVectorMake(0, 0)];
  for (NSNumber *x in @[@270, @24]) {
    [[origin coordinateWithOffset:CGVectorMake(375, 290)]
        pressForDuration:0.1
        thenDragToCoordinate:[origin coordinateWithOffset:CGVectorMake(x.doubleValue, 290)]
        withVelocity:320 thenHoldForDuration:0.2];
    if (x.intValue == 270) {
      [NSThread sleepForTimeInterval:0.6];
      [[origin coordinateWithOffset:CGVectorMake(392, 290)] tap];
    }
    [NSThread sleepForTimeInterval:1];
  }
}
- (void)testUpdatesNative {
  [self runUpdates:[XCUIApplication new]];
}
- (void)testUpdatesPortable {
  XCUIApplication *app = [[XCUIApplication alloc]
      initWithBundleIdentifier:@"ru.xitrix.remanga.nxkit"];
  app.launchArguments = @[ @"--capture=update-comparison" ];
  [self runUpdates:app];
}
- (void)testHistory {
  XCUIApplication *app = [[XCUIApplication alloc]
      initWithBundleIdentifier:@"ru.xitrix.remanga.nxkit"];
  app.launchArguments = @[ @"--capture=history-swipe" ];
  [app launch];
  [NSThread sleepForTimeInterval:1.5];
  XCUICoordinate *origin =
      [app coordinateWithNormalizedOffset:CGVectorMake(0, 0)];
  // The first row is short. After deletion the multiline row moves into
  // its place. Keep this gesture inside the row, away from the play button.
  [[origin coordinateWithOffset:CGVectorMake(338, 214)]
          pressForDuration:0.1
      thenDragToCoordinate:[origin coordinateWithOffset:CGVectorMake(240, 214)]
              withVelocity:220
       thenHoldForDuration:0.18];
  [NSThread sleepForTimeInterval:0.7];
  [[origin coordinateWithOffset:CGVectorMake(392, 214)] tap];
  [NSThread sleepForTimeInterval:0.8];
  [[origin coordinateWithOffset:CGVectorMake(355, 222)]
          pressForDuration:0.1
      thenDragToCoordinate:[origin coordinateWithOffset:CGVectorMake(22, 222)]
              withVelocity:220
       thenHoldForDuration:0.18];
  [NSThread sleepForTimeInterval:0.9];
}
- (void)testPortable {
  XCUIApplication *app = [[XCUIApplication alloc]
      initWithBundleIdentifier:@"ru.xitrix.remanga.nxkit"];
  app.launchArguments = @[ @"--capture=swipe-comparison" ];
  [self runApp:app];
}
@end
