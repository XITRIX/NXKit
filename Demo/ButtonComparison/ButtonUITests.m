#import <XCTest/XCTest.h>
@interface ButtonUITests:XCTestCase @end
@implementation ButtonUITests
- (void)testButtons{self.continueAfterFailure=NO;XCUIApplication *app=[[XCUIApplication alloc]initWithBundleIdentifier:@"org.nxkit.ButtonTouchReference"];[app launch];for(NSInteger action=0;action<2;action++)for(NSInteger toggle=0;toggle<2;toggle++){NSString *identifier=[NSString stringWithFormat:@"action%ld-toggle%ld",(long)action,(long)toggle];XCUIElement *b=app.buttons[identifier];XCTAssertTrue([b waitForExistenceWithTimeout:10]);[b tap];[b tap];}XCUIElement *menu=app.buttons[@"menu"];[menu tap];XCUIElement *two=app.buttons[@"Two"];XCTAssertTrue([two waitForExistenceWithTimeout:5]);[two tap];[menu tap];XCUIElement *one=app.buttons[@"One"];XCTAssertTrue([one waitForExistenceWithTimeout:5]);[one tap];[app terminate];}
@end
