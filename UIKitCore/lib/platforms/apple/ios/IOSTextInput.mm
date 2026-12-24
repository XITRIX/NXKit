#import <UIKit/UIKit.h>
#include "TextInputInternal.hpp"
#include "KeyboardOcclusion.hpp"
#include <UIResponder.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_video.h>

namespace {
UIWindow *inputWindow() {
    auto window = SDL_GetKeyboardFocus();
    return window ? (__bridge UIWindow*)SDL_GetPointerProperty(
        SDL_GetWindowProperties(window), SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER, nullptr) : nil;
}
NSString *document(NXKit::UITextInput& input) {
    auto text = input.textInRange({{},input.endOfDocument()});
    return [[NSString alloc] initWithBytes:text.data() length:text.size() encoding:NSUTF8StringEncoding] ?: @"";
}
void configure(id<UITextInputTraits> client, NXKit::UITextInput& input) {
    client.keyboardType = static_cast<UIKeyboardType>(input.keyboardType());
    client.keyboardAppearance = static_cast<UIKeyboardAppearance>(input.keyboardAppearance());
    client.returnKeyType = static_cast<UIReturnKeyType>(input.returnKeyType());
    client.enablesReturnKeyAutomatically = input.enablesReturnKeyAutomatically();
    const bool secure = input.isSecureTextEntry();
    client.secureTextEntry = secure;
    client.autocapitalizationType = secure ? UITextAutocapitalizationTypeNone :
        static_cast<UITextAutocapitalizationType>(input.autocapitalizationType());
    client.autocorrectionType = secure ? UITextAutocorrectionTypeNo :
        static_cast<UITextAutocorrectionType>(input.autocorrectionType());
    client.spellCheckingType = static_cast<UITextSpellCheckingType>(input.spellCheckingType());
    client.smartQuotesType = static_cast<UITextSmartQuotesType>(input.smartQuotesType());
    client.smartDashesType = static_cast<UITextSmartDashesType>(input.smartDashesType());
    client.smartInsertDeleteType = static_cast<UITextSmartInsertDeleteType>(input.smartInsertDeleteType());
    if (@available(iOS 17.0,*)) client.inlinePredictionType = static_cast<UITextInlinePredictionType>(input.inlinePredictionType());
    if (@available(iOS 18.0,*)) {
        client.mathExpressionCompletionType = static_cast<UITextMathExpressionCompletionType>(input.mathExpressionCompletionType());
        client.writingToolsBehavior = static_cast<UIWritingToolsBehavior>(input.writingToolsBehavior());
        client.allowedWritingToolsResultOptions = static_cast<UIWritingToolsResultOptions>(input.allowedWritingToolsResultOptions());
    }
    static NSArray *types = [] {
        NSMutableArray *values = [NSMutableArray arrayWithArray:@[UITextContentTypeUsername,UITextContentTypePassword,UITextContentTypeNewPassword,
        UITextContentTypeOneTimeCode,UITextContentTypeEmailAddress,UITextContentTypeTelephoneNumber,
        UITextContentTypeName,UITextContentTypeGivenName,UITextContentTypeFamilyName,UITextContentTypeNickname,
        UITextContentTypeOrganizationName,UITextContentTypeJobTitle,UITextContentTypeURL,
        UITextContentTypeFullStreetAddress,UITextContentTypeStreetAddressLine1,UITextContentTypeStreetAddressLine2,
        UITextContentTypeAddressCity,UITextContentTypeAddressState,UITextContentTypePostalCode,
        UITextContentTypeCountryName,UITextContentTypeCreditCardNumber,
        UITextContentTypeNamePrefix,UITextContentTypeMiddleName,UITextContentTypeNameSuffix,UITextContentTypeLocation,
        UITextContentTypeAddressCityAndState,UITextContentTypeSublocality]];
        if (@available(iOS 15.0,*)) [values addObjectsFromArray:@[UITextContentTypeShipmentTrackingNumber,
            UITextContentTypeFlightNumber,UITextContentTypeDateTime]];
        if (@available(iOS 17.0,*)) [values addObjectsFromArray:@[UITextContentTypeBirthdate,UITextContentTypeBirthdateDay,
            UITextContentTypeBirthdateMonth,UITextContentTypeBirthdateYear,UITextContentTypeCreditCardSecurityCode,
            UITextContentTypeCreditCardName,UITextContentTypeCreditCardGivenName,UITextContentTypeCreditCardMiddleName,
            UITextContentTypeCreditCardFamilyName,UITextContentTypeCreditCardExpiration,UITextContentTypeCreditCardExpirationMonth,
            UITextContentTypeCreditCardExpirationYear,UITextContentTypeCreditCardType]];
        if (@available(iOS 17.4,*)) [values addObjectsFromArray:@[UITextContentTypeCellularEID,UITextContentTypeCellularIMEI]];
#if __IPHONE_OS_VERSION_MAX_ALLOWED >= 270000
        if (@available(iOS 27.0,*)) [values addObjectsFromArray:@[UITextContentTypeCellularIMEI1,
            UITextContentTypeCellularIMEI2,UITextContentTypeCellularNAL]];
#endif
        return [values copy];
    }();
    auto type = input.textContentType();
    client.textContentType = type && size_t(*type)<types.count ? types[size_t(*type)] : nil;
}
}

// UIKit is the keyboard client only. NXKit owns hit testing, layout and ink.
// Keeping the real selection in the client lets the keyboard trackpad and
// hardware navigation report selection changes without synthesizing key events.
@interface NXKeyboardClient : UITextView <UITextViewDelegate, UIEditMenuInteractionDelegate> {
@public
    std::weak_ptr<NXKit::UITextInput> owner;
    BOOL updating, multiline, writingTools, dragging, dismissing;
    CGRect menuRect;
}
@property(nonatomic,strong) UIEditMenuInteraction *actions API_AVAILABLE(ios(16.0));
@end

@implementation NXKeyboardClient
- (void)textViewDidEndEditing:(UITextView *)view {
    if (!dismissing) return;
    // UIKit commits an interactive dismissal by resigning its keyboard
    // client. Do not tear down the session from inside that callback.
    __weak NXKeyboardClient *weakClient = self;
    dispatch_async(dispatch_get_main_queue(), ^{
        NXKeyboardClient *client = weakClient;
        if (!client || client.isFirstResponder) return;
        if (auto input = client->owner.lock())
            dynamic_cast<NXKit::UIResponder&>(*input).resignFirstResponder();
    });
}
- (BOOL)textView:(UITextView *)view shouldChangeTextInRange:(NSRange)range replacementText:(NSString *)text {
    if (!multiline && [text isEqualToString:@"\n"] && !self.markedTextRange) {
        if (auto input = owner.lock()) input->insertReturn();
        return NO;
    }
    return YES;
}
- (void)textViewWritingToolsWillBegin:(UITextView *)view API_AVAILABLE(ios(18.0)) {
    writingTools = YES;
    [self.actions dismissMenu];
}
- (void)textViewWritingToolsDidEnd:(UITextView *)view API_AVAILABLE(ios(18.0)) {
    writingTools = NO;
}
- (void)textViewDidChangeSelection:(UITextView *)view {
    if (updating || dragging || self.markedTextRange) return;
    auto input = owner.lock();
    if (!input || ![self.text isEqualToString:document(*input)]) return;
    NSRange r = self.selectedRange;
    if (r.location == NSNotFound || NSMaxRange(r)>input->endOfDocument().offset) return;
    updating = YES;
    input->setSelectedTextRange({{r.location},{NSMaxRange(r)}});
    updating = NO;
}
- (void)textViewDidChange:(UITextView *)view {
    auto input = owner.lock();
    if (updating || !input) return;
    updating = YES;
    if (UITextRange *marked = self.markedTextRange) {
        NSString *text = [self textInRange:marked];
        NSInteger n = [self offsetFromPosition:marked.start toPosition:self.selectedTextRange.end];
        size_t cursor = std::clamp<NSInteger>(n,0,text.length);
        input->setMarkedText(text.UTF8String ?: "",{{cursor},{cursor}});
    } else {
        NSRange selected = self.selectedRange;
        if (selected.location == NSNotFound) selected = NSMakeRange(self.text.length,0);
        NXKit::UITextRange range{{selected.location},{NSMaxRange(selected)}};
        if (![self.text isEqualToString:document(*input)])
            NXKit::Internal::TextSession::commit(*input,self.text.UTF8String ?: "",range);
        else if (!dragging) input->setSelectedTextRange(range);
    }
    updating = NO;
}
- (CGRect)editMenuInteraction:(UIEditMenuInteraction *)interaction
    targetRectForConfiguration:(UIEditMenuConfiguration *)configuration API_AVAILABLE(ios(16.0)) {
    return menuRect;
}
// The keyboard client is the first responder. Let UIKit build its localized
// editing and text-service actions, including interactive menu overflow.
@end

// UIKit owns the keyboard's interactive transition. Give its scroll pan
// the original contact only over an opted-in NXKit scroll view. The host
// has no visual content. SDL still receives the complete touch sequence.
@interface NXKeyboardPanHost : UIScrollView
@property(nonatomic,weak) NXKeyboardClient *client;
@end
@implementation NXKeyboardPanHost
- (BOOL)pointInside:(CGPoint)point withEvent:(UIEvent *)event {
    NXKeyboardClient *client = self.client;
    if (!client.isFirstResponder || client->writingTools || ![super pointInside:point withEvent:event]) return NO;
    auto input = client->owner.lock();
    if (!input) return NO;
    CGPoint p = [self convertPoint:point toView:self.window];
    using Pan = NXKit::Internal::KeyboardPan;
    auto mode = NXKit::Internal::keyboardPanAt(*input,{NXKit::NXFloat(p.x),NXKit::NXFloat(p.y)});
    if (mode == Pan::none) return NO;
    auto dismiss = mode == Pan::interactiveWithAccessory
        ? UIScrollViewKeyboardDismissModeInteractiveWithAccessory : UIScrollViewKeyboardDismissModeInteractive;
    if (self.keyboardDismissMode != dismiss) self.keyboardDismissMode = dismiss;
    return YES;
}
- (BOOL)gestureRecognizerShouldBegin:(UIGestureRecognizer *)gesture {
    if (gesture == self.panGestureRecognizer) {
        NXKeyboardClient *client = self.client;
        if (!client || client->dragging) return NO;
        CGPoint velocity = [self.panGestureRecognizer velocityInView:self];
        if (fabs(velocity.x) > fabs(velocity.y)) return NO;
    }
    return [super gestureRecognizerShouldBegin:gesture];
}
- (void)trackPan:(UIPanGestureRecognizer *)pan {
    NXKeyboardClient *client = self.client;
    if (!client) return;
    if (pan.state == UIGestureRecognizerStateBegan) client->dismissing = YES;
    // UIKit updates the docked guide before our pan target runs. Its top
    // stays fixed until contact and follows reversals. On release the guide
    // already contains the destination, so let the timed notification settle it.
    if (pan.state == UIGestureRecognizerStateChanged) {
        if (@available(iOS 15.0,*)) {
            UIView *host = self.superview;
            UIWindow *window = host.window;
            if (window && client.isFirstResponder) {
                const auto frame = [host convertRect:host.keyboardLayoutGuide.layoutFrame toView:window];
                const auto overlap = CGRectIntersection(window.bounds, frame);
                if (!CGRectIsEmpty(overlap) && CGRectGetMaxY(overlap) >= CGRectGetMaxY(window.bounds))
                    NXKit::Internal::reportKeyboardDrag((__bridge void*)window,
                        NXKit::NXFloat(CGRectGetHeight(overlap)));
            }
        }
    }
    if (pan.state == UIGestureRecognizerStateCancelled || pan.state == UIGestureRecognizerStateFailed)
        client->dismissing = NO;
}
- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    [self.superview touchesBegan:touches withEvent:event];
}
- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    [self.superview touchesMoved:touches withEvent:event];
}
- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    [self.superview touchesEnded:touches withEvent:event];
}
- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    [self.superview touchesCancelled:touches withEvent:event];
}
@end

// Explicit overlay editing keeps its own draft until Done.
@interface NXTextDraftController : UIViewController {
@public
    NXKit::Internal::TextCompletion completion;
    UITextView *draft;
}
@end
@implementation NXTextDraftController
- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = UIColor.systemBackgroundColor;
    self.navigationItem.leftBarButtonItem = [[UIBarButtonItem alloc] initWithBarButtonSystemItem:UIBarButtonSystemItemCancel target:self action:@selector(cancel)];
    self.navigationItem.rightBarButtonItem = [[UIBarButtonItem alloc] initWithBarButtonSystemItem:UIBarButtonSystemItemDone target:self action:@selector(done)];
    draft.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:draft];
    UILayoutGuide *safe = self.view.safeAreaLayoutGuide;
    NSLayoutYAxisAnchor *bottom = safe.bottomAnchor;
    if (@available(iOS 15.0,*)) bottom = self.view.keyboardLayoutGuide.topAnchor;
    [NSLayoutConstraint activateConstraints:@[
        [draft.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor],
        [draft.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor],
        [draft.topAnchor constraintEqualToAnchor:safe.topAnchor],
        [draft.bottomAnchor constraintEqualToAnchor:bottom]
    ]];
}
- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    [draft becomeFirstResponder];
}
- (void)cancel {
    [self dismissViewControllerAnimated:YES completion:^{ self->completion(std::nullopt); }];
}
- (void)done {
    NSString *value = draft.text;
    [self dismissViewControllerAnimated:YES completion:^{ self->completion(std::string(value.UTF8String ?: "")); }];
}
@end

namespace NXKit::Internal {
namespace {
struct IOSSession final : TextSession {
    __strong NXKeyboardClient *client;
    __strong NXKeyboardPanHost *panHost;
    __strong UITextLoupeSession *loupe API_AVAILABLE(ios(17.0));
    IOSSession(::UIWindow *window, bool multiple) {
        auto bounds = window.bounds;
        client = [[NXKeyboardClient alloc] initWithFrame:CGRectOffset(bounds,0,-CGRectGetHeight(bounds))];
        client->owner = std::dynamic_pointer_cast<NXKit::UITextInput>(NXKit::UIResponder::currentFirstResponder());
        client->multiline = multiple;
        client.textContainer.maximumNumberOfLines = multiple ? 0 : 1;
        client.textContainer.lineBreakMode = multiple ? NSLineBreakByWordWrapping : NSLineBreakByClipping;
        if (!multiple) {
            client.textContainer.lineFragmentPadding = 0;
            client.textContainerInset = UIEdgeInsetsZero;
        }

        client.delegate = client;
        client.isAccessibilityElement = NO;
        client.accessibilityElementsHidden = YES;
        client.backgroundColor = [::UIColor clearColor];
        client.tintColor = [::UIColor clearColor];
        client.textColor = [::UIColor clearColor];
        // The text client needs the presenting controller in its responder
        // chain for the expanded menu, lookup and share presentations.
        auto host = window.rootViewController.view;
        [host addSubview:client];
        if (@available(iOS 16.0,*)) {
            client.actions = [[UIEditMenuInteraction alloc] initWithDelegate:client];
            [client addInteraction:client.actions];
        }
    }
    void installKeyboardPan() {
        auto host = client.superview;
        if (!host || panHost) return;
        panHost = [[NXKeyboardPanHost alloc] initWithFrame:host.bounds];
        panHost.client = client;
        panHost.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
        panHost.scrollsToTop = NO;
        panHost.alwaysBounceVertical = YES;
        panHost.delaysContentTouches = NO;
        panHost.contentInsetAdjustmentBehavior = UIScrollViewContentInsetAdjustmentNever;
        panHost.showsVerticalScrollIndicator = NO;
        panHost.accessibilityElementsHidden = YES;
        panHost.panGestureRecognizer.cancelsTouchesInView = NO;
        [panHost.panGestureRecognizer addTarget:panHost action:@selector(trackPan:)];
        [host addSubview:panHost];
    }
    ~IOSSession() override {
        // The pan may still be settling when UIKit finishes dismissal.
        // End its animation before detaching the native gesture host.
        if (@available(iOS 17.4,*)) [panHost stopScrollingAndZooming];
        panHost.scrollEnabled = NO;
        [panHost removeFromSuperview];
        client.delegate = nil;
        client->owner.reset();
        endMagnification();
        if (@available(iOS 16.0,*)) {
            [client.actions dismissMenu];
            [client.actions.view removeInteraction:client.actions];
        }
        [client resignFirstResponder];
        [client removeFromSuperview];
    }
    NXFloat keyboardOverlap() const override {
        if (@available(iOS 15.0,*)) {
            auto host = client.superview;
            auto window = host.window;
            auto frame = [host convertRect:host.keyboardLayoutGuide.layoutFrame toView:window];
            auto overlap = CGRectIntersection(window.bounds,frame);
            if (!CGRectIsEmpty(overlap) && CGRectGetMaxY(overlap) >= CGRectGetMaxY(window.bounds) &&
                CGRectGetHeight(overlap) > window.safeAreaInsets.bottom)
                return NXFloat(CGRectGetHeight(overlap));
        }
        return 0;
    }
    void syncSelection(NXKit::UITextInput& input) override {
        // Writing Tools can echo an earlier range while processing a change.
        // Keep the live drag local and publish its final range once on lift.
        if (client->updating || (client->dragging && client->writingTools)) return;
        const auto range = input.selectedTextRange();
        NSRange selected = NSMakeRange(range.start.offset,range.length());
        if (NSEqualRanges(selected,client.selectedRange) || NSMaxRange(selected)>client.textStorage.length) return;
        client->updating = YES;
        client.selectedRange = selected;
        client->updating = NO;
    }
    void setSelectionDragging(bool dragging) override {
        client->dragging = dragging;
        if (!dragging) {
            if (auto input = client->owner.lock()) syncSelection(*input);
        }
    }
    void sync(NXKit::UITextInput& input, bool traitsChanged) override {
        if (client->updating) return;
        client->updating = YES;
        if (traitsChanged) configure(client,input);
        auto text = document(input);
        if (![client.text isEqualToString:text]) client.text = text;
        client->updating = NO;
        syncSelection(input);
    }
    void layout(NXFloat width,NXFloat fontSize) override {
        if (width <= 0 || fontSize <= 0 || client->updating) return;
        client->updating = YES;
        auto frame = client.frame;
        if (frame.size.width != width) {
            frame.size.width = width;
            client.frame = frame;
        }
        if (client.font.pointSize != fontSize) client.font = [::UIFont systemFontOfSize:fontSize];
        client->updating = NO;
    }
    bool showMenu(NXRect r) override {
        if (client->writingTools) return true;
        if (@available(iOS 16.0,*)) {
            auto host = client.actions.view;
            if (!host.window || !std::isfinite(r.midX()) || !std::isfinite(r.midY())) return false;
            client->menuRect = [host convertRect:CGRectMake(r.minX(),r.minY(),r.width(),r.height()) fromView:client.window];
            auto configuration = [UIEditMenuConfiguration configurationWithIdentifier:nil
                sourcePoint:CGPointMake(CGRectGetMidX(client->menuRect),CGRectGetMidY(client->menuRect))];
            [client.actions presentEditMenuWithConfiguration:configuration];
            return true;
        }
        return false;
    }
    void hideMenu() override {
        if (client->writingTools) return;
        if (@available(iOS 16.0,*)) [client.actions dismissMenu];
    }
    bool magnify(NXPoint point,NXRect r) override {
        if (@available(iOS 17.0,*)) {
            auto host = client.window.rootViewController.view;
            if (!host.window) return false;
            auto location = [host convertPoint:CGPointMake(point.x,point.y) fromView:client.window];
            auto caret = [host convertRect:CGRectMake(r.minX(),r.minY(),r.width(),r.height()) fromView:client.window];
            if (!loupe) loupe = [UITextLoupeSession beginLoupeSessionAtPoint:location fromSelectionWidgetView:nil inView:host];
            [loupe moveToPoint:location withCaretRect:caret trackingCaret:YES];
            return loupe != nil;
        }
        return false;
    }
    void endMagnification() override {
        if (@available(iOS 17.0,*)) { [loupe invalidate]; loupe = nil; }
    }
};
}
std::shared_ptr<TextSession> iosTextSession(NXKit::UITextInput& input, bool multiline) {
    auto window = inputWindow();
    if (!window) return {};
    auto session = std::make_shared<IOSSession>(window,multiline);
    session->sync(input,true);
    // Activating UIKit while SDL is delivering the first tap can swallow
    // the third tap during keyboard presentation. Yield to the main run loop.
    std::weak_ptr<IOSSession> pending = session;
    dispatch_async(dispatch_get_main_queue(), ^{
        auto active = pending.lock();
        if (!active) return;
        if ([active->client becomeFirstResponder]) {
            // Leave the initial tap sequence on SDL's original hit surface.
            dispatch_async(dispatch_get_main_queue(), ^{
                if (auto focused = pending.lock()) focused->installKeyboardPan();
            });
            return;
        }
        // Don't leave a visible caret without a keyboard after failed focus.
        if (auto editor = active->client->owner.lock())
            dynamic_cast<NXKit::UIResponder&>(*editor).resignFirstResponder();
    });
    return session;
}
bool showTextOverlay(NXKit::UITextInput& input,bool multiline,TextCompletion finish) {
    auto presenter = inputWindow().rootViewController;
    while (presenter.presentedViewController) presenter = presenter.presentedViewController;
    if (!presenter || presenter.isBeingDismissed) return false;
    if (multiline) {
        auto controller = [NXTextDraftController new];
        controller->completion = std::move(finish);
        controller->draft = [::UITextView new];
        controller->draft.font = [::UIFont preferredFontForTextStyle:UIFontTextStyleBody];
        configure(controller->draft,input);
        controller->draft.text = document(input);
        auto sheet = [[::UINavigationController alloc] initWithRootViewController:controller];
        sheet.modalInPresentation = YES;
        [presenter presentViewController:sheet animated:YES completion:nil];
        return true;
    }
    auto dialog = [::UIAlertController alertControllerWithTitle:@"Enter text" message:nil preferredStyle:UIAlertControllerStyleAlert];
    [dialog addTextFieldWithConfigurationHandler:nil];
    auto field = dialog.textFields.firstObject;
    configure(field,input);
    field.text = document(input);
    [dialog addAction:[::UIAlertAction actionWithTitle:@"Cancel" style:UIAlertActionStyleCancel handler:^(::UIAlertAction *) {
        finish(std::nullopt);
    }]];
    [dialog addAction:[::UIAlertAction actionWithTitle:@"OK" style:UIAlertActionStyleDefault handler:^(::UIAlertAction *) {
        finish(std::string(field.text.UTF8String ?: ""));
    }]];
    [presenter presentViewController:dialog animated:YES completion:nil];
    return true;
}
}
