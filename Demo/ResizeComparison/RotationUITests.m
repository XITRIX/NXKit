#import <XCTest/XCTest.h>
@interface RotationUITests : XCTestCase @end
@implementation RotationUITests
- (void)testNativeRotationGeometry {
    XCUIDevice.sharedDevice.orientation=UIDeviceOrientationPortrait;
    XCUIApplication* app=[[XCUIApplication alloc] initWithBundleIdentifier:@"org.nxkit.RotationProbe"];
    [app launch];
    XCUIElement* status=app.staticTexts[@"rotation-status"];
    XCTAssertTrue([status waitForExistenceWithTimeout:10]);
    int completed=0;
    for(NSNumber* orientation in @[@(UIDeviceOrientationLandscapeLeft),@(UIDeviceOrientationPortrait),
                                   @(UIDeviceOrientationLandscapeRight)]) {
        XCUIDevice.sharedDevice.orientation=orientation.integerValue;
        const int expected=++completed;
        const BOOL landscape = UIDeviceOrientationIsLandscape(orientation.integerValue);
        NSPredicate* predicate=[NSPredicate predicateWithBlock:^BOOL(id object,NSDictionary* bindings) {
            NSDictionary* state=[NSJSONSerialization JSONObjectWithData:[status.label dataUsingEncoding:NSUTF8StringEncoding] options:0 error:nil];
            return [state[@"completed"] intValue] >= expected &&
                [state[@"landscape"] boolValue] == landscape;
        }];
        XCTNSPredicateExpectation* transition=[[XCTNSPredicateExpectation alloc] initWithPredicate:predicate object:status];
        XCTAssertEqual([XCTWaiter waitForExpectations:@[transition] timeout:8],XCTWaiterResultCompleted);
        if (completed == 1) {
            [app.textFields[@"rotation-input"] tap];
            XCTAssertTrue([app.keyboards.firstMatch waitForExistenceWithTimeout:5]);
        }
    }
    [XCUIDevice.sharedDevice pressButton:XCUIDeviceButtonHome];
    XCUIDevice.sharedDevice.orientation=UIDeviceOrientationPortrait;
    [app activate];
    NSPredicate* portrait = [NSPredicate predicateWithBlock:^BOOL(id object, NSDictionary* bindings) {
        NSDictionary* state = [NSJSONSerialization JSONObjectWithData:[status.label dataUsingEncoding:NSUTF8StringEncoding] options:0 error:nil];
        return state[@"landscape"] && ![state[@"landscape"] boolValue];
    }];
    XCTNSPredicateExpectation* resumed = [[XCTNSPredicateExpectation alloc] initWithPredicate:portrait object:status];
    XCTAssertEqual([XCTWaiter waitForExpectations:@[resumed] timeout:8],XCTWaiterResultCompleted);
    NSDictionary* summary=[NSJSONSerialization JSONObjectWithData:[status.label dataUsingEncoding:NSUTF8StringEncoding] options:0 error:nil];
    XCTAssertEqual([summary[@"geometryErrors"] intValue],0);
    XCTAssertEqual([summary[@"rootFrameErrors"] intValue],0);
    XCTAssertEqual([summary[@"scaleErrors"] intValue],0);
    XCTAssertEqual([summary[@"drawableErrors"] intValue],0);
    XCTAssertEqual([summary[@"timestampErrors"] intValue],0);
    XCTAssertGreaterThan([summary[@"intermediateDrawables"] intValue],3);
    NSLog(@"NXKIT_ROTATION_RESULT %@",summary);
    [app terminate];
}
@end
