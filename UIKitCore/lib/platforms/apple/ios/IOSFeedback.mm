#import <UIKit/UIKit.h>
#include "../../FeedbackBackend.hpp"
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_video.h>

namespace NXKit::Internal {
namespace {
class IOSFeedback final : public FeedbackBackend {
    __strong ::UIFeedbackGenerator* generator = nil;
    __weak ::UIWindow* host = nil;

public:
    IOSFeedback(FeedbackKind kind, int style, ::UIWindow* window) : host(window) {
        const auto impactStyle = static_cast<UIImpactFeedbackStyle>(style);
        if (@available(iOS 17.5, *)) {
            if (window) {
                switch (kind) {
                    case FeedbackKind::selection: generator = [UISelectionFeedbackGenerator feedbackGeneratorForView:window]; break;
                    case FeedbackKind::impact: generator = [UIImpactFeedbackGenerator feedbackGeneratorWithStyle:impactStyle forView:window]; break;
                    case FeedbackKind::notification: generator = [UINotificationFeedbackGenerator feedbackGeneratorForView:window]; break;
                    case FeedbackKind::canvas: generator = [UICanvasFeedbackGenerator feedbackGeneratorForView:window]; break;
                }
                return;
            }
            if (kind == FeedbackKind::canvas) {
                generator = [UICanvasFeedbackGenerator new];
                return;
            }
        }
        // Unattached generators and older systems use the original initializers.
        switch (kind) {
            case FeedbackKind::selection: generator = [UISelectionFeedbackGenerator new]; break;
            case FeedbackKind::impact: generator = [[UIImpactFeedbackGenerator alloc] initWithStyle:impactStyle]; break;
            case FeedbackKind::notification: generator = [UINotificationFeedbackGenerator new]; break;
            case FeedbackKind::canvas: generator = [UISelectionFeedbackGenerator new]; break;
        }
    }
    ~IOSFeedback() override {
        if (@available(iOS 17.5, *)) {
            if (generator) [host removeInteraction:generator];
        }
    }
    void send(const FeedbackRequest& request) override {
        const auto p = request.location.value_or(NXPoint{});
        const CGPoint point = CGPointMake(p.x, p.y);
        switch (request.event) {
            case FeedbackEvent::prepare: [generator prepare]; break;
            case FeedbackEvent::selection: {
                auto selection = (UISelectionFeedbackGenerator*)generator;
                if (@available(iOS 17.5, *)) {
                    if (request.location) { [selection selectionChangedAtLocation:point]; break; }
                }
                [selection selectionChanged];
                break;
            }
            case FeedbackEvent::impact: {
                auto impact = (UIImpactFeedbackGenerator*)generator;
                if (@available(iOS 17.5, *)) {
                    if (request.location) {
                        if (request.intensity) [impact impactOccurredWithIntensity:*request.intensity atLocation:point];
                        else [impact impactOccurredAtLocation:point];
                        break;
                    }
                }
                if (request.intensity) [impact impactOccurredWithIntensity:*request.intensity];
                else [impact impactOccurred];
                break;
            }
            case FeedbackEvent::success:
            case FeedbackEvent::warning:
            case FeedbackEvent::error: {
                auto notification = (UINotificationFeedbackGenerator*)generator;
                auto type = request.event == FeedbackEvent::success ? UINotificationFeedbackTypeSuccess :
                    request.event == FeedbackEvent::warning ? UINotificationFeedbackTypeWarning : UINotificationFeedbackTypeError;
                if (@available(iOS 17.5, *)) {
                    if (request.location) { [notification notificationOccurred:type atLocation:point]; break; }
                }
                [notification notificationOccurred:type];
                break;
            }
            case FeedbackEvent::alignment:
            case FeedbackEvent::path:
                if (@available(iOS 17.5, *)) {
                    auto canvas = (UICanvasFeedbackGenerator*)generator;
                    if (request.event == FeedbackEvent::alignment) [canvas alignmentOccurredAtLocation:point];
                    else [canvas pathCompletedAtLocation:point];
                } else [(UISelectionFeedbackGenerator*)generator selectionChanged];
                break;
        }
    }
};
}
std::unique_ptr<FeedbackBackend> makeFeedbackBackend(FeedbackKind kind, int style, bool attached) {
    ::UIWindow* window = nil;
    if (attached) {
        auto focus = SDL_GetKeyboardFocus();
        if (!focus) return {};
        window = (__bridge ::UIWindow*)SDL_GetPointerProperty(
            SDL_GetWindowProperties(focus), SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER, nullptr);
        if (!window) return {};
    }
    return std::make_unique<IOSFeedback>(kind, style, window);
}
}
