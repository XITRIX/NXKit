#pragma once
#include <Geometry.h>
#include <memory>
#include <optional>

namespace NXKit::Internal {
enum class FeedbackKind { selection, impact, notification, canvas };
enum class FeedbackEvent { prepare, selection, impact, success, warning, error, alignment, path };
struct FeedbackRequest {
    FeedbackEvent event;
    std::optional<NXFloat> intensity;
    std::optional<NXPoint> location;
};
struct FeedbackBackend {
    virtual ~FeedbackBackend() = default;
    virtual void send(const FeedbackRequest&) = 0;
};
std::unique_ptr<FeedbackBackend> makeFeedbackBackend(FeedbackKind kind, int style, bool attached);
}
