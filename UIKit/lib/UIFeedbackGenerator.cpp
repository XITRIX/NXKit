#include <UICanvasFeedbackGenerator.h>
#include <UIImpactFeedbackGenerator.h>
#include <UINotificationFeedbackGenerator.h>
#include <UISelectionFeedbackGenerator.h>
#include <UIView.h>
#include "platforms/FeedbackBackend.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace NXKit {
using Internal::FeedbackEvent;
using Internal::FeedbackKind;
namespace {
template<class T, class... Args>
std::shared_ptr<T> attach(const std::shared_ptr<UIView>& view, Args... args) {
    if (!view) throw std::invalid_argument("Feedback requires a view");
    auto generator = std::make_shared<T>(args...);
    view->addInteraction(generator);
    return generator;
}
FeedbackEvent notification(UINotificationFeedbackType type) {
    switch (type) {
        case UINotificationFeedbackType::success: return FeedbackEvent::success;
        case UINotificationFeedbackType::warning: return FeedbackEvent::warning;
        case UINotificationFeedbackType::error: return FeedbackEvent::error;
    }
    throw std::invalid_argument("Invalid notification feedback type");
}
}

UIFeedbackGenerator::UIFeedbackGenerator(FeedbackKind kind, int style) : _kind(kind), _style(style) {}
UIFeedbackGenerator::~UIFeedbackGenerator() = default;
void UIFeedbackGenerator::willMoveToView(const std::shared_ptr<UIView>&) { _backend.reset(); }
void UIFeedbackGenerator::didMoveToView(const std::shared_ptr<UIView>& view) {
    _view = view;
    _attached = true;
}
void UIFeedbackGenerator::prepare() { emit(FeedbackEvent::prepare); }
void UIFeedbackGenerator::emit(FeedbackEvent event, std::optional<NXPoint> location, std::optional<NXFloat> intensity) {
    if (intensity) {
        if (!std::isfinite(*intensity)) throw std::invalid_argument("Nonfinite feedback intensity");
        intensity = std::clamp(*intensity, 0.f, 1.f);
    }
    if (location && (!std::isfinite(location->x) || !std::isfinite(location->y))) throw std::invalid_argument("Nonfinite feedback location");
    if (_attached) {
        auto owner = _view.lock();
        if (!owner || !owner->window()) return;
        if (location) location = owner->convertToView(*location, nullptr);
    }
    if (!_backend) _backend = Internal::makeFeedbackBackend(_kind, _style, _attached);
    if (_backend) _backend->send({event, intensity, location});
}

UISelectionFeedbackGenerator::UISelectionFeedbackGenerator() : UIFeedbackGenerator(FeedbackKind::selection) {}
std::shared_ptr<UISelectionFeedbackGenerator> UISelectionFeedbackGenerator::feedbackGeneratorForView(const std::shared_ptr<UIView>& view) {
    return attach<UISelectionFeedbackGenerator>(view);
}
void UISelectionFeedbackGenerator::selectionChanged() { emit(FeedbackEvent::selection); }
void UISelectionFeedbackGenerator::selectionChangedAtLocation(NXPoint p) { emit(FeedbackEvent::selection, p); }

UIImpactFeedbackGenerator::UIImpactFeedbackGenerator(FeedbackStyle style)
    : UIFeedbackGenerator(FeedbackKind::impact, static_cast<int>(style)) {
    if (style < FeedbackStyle::light || style > FeedbackStyle::rigid) throw std::invalid_argument("Invalid impact style");
}
std::shared_ptr<UIImpactFeedbackGenerator> UIImpactFeedbackGenerator::initWithStyle(FeedbackStyle style) {
    return std::make_shared<UIImpactFeedbackGenerator>(style);
}
std::shared_ptr<UIImpactFeedbackGenerator> UIImpactFeedbackGenerator::feedbackGeneratorForView(const std::shared_ptr<UIView>& view) {
    return feedbackGeneratorWithStyle(FeedbackStyle::medium, view);
}
std::shared_ptr<UIImpactFeedbackGenerator> UIImpactFeedbackGenerator::feedbackGeneratorWithStyle(FeedbackStyle style, const std::shared_ptr<UIView>& view) {
    return attach<UIImpactFeedbackGenerator>(view, style);
}
void UIImpactFeedbackGenerator::impactOccurred() { emit(FeedbackEvent::impact); }
void UIImpactFeedbackGenerator::impactOccurredAtLocation(NXPoint p) { emit(FeedbackEvent::impact, p); }
void UIImpactFeedbackGenerator::impactOccurredWithIntensity(NXFloat i) { emit(FeedbackEvent::impact, {}, i); }
void UIImpactFeedbackGenerator::impactOccurredWithIntensity(NXFloat i, NXPoint p) { emit(FeedbackEvent::impact, p, i); }

UINotificationFeedbackGenerator::UINotificationFeedbackGenerator() : UIFeedbackGenerator(FeedbackKind::notification) {}
std::shared_ptr<UINotificationFeedbackGenerator> UINotificationFeedbackGenerator::feedbackGeneratorForView(const std::shared_ptr<UIView>& view) {
    return attach<UINotificationFeedbackGenerator>(view);
}
void UINotificationFeedbackGenerator::notificationOccurred(FeedbackType type) { emit(notification(type)); }
void UINotificationFeedbackGenerator::notificationOccurred(FeedbackType type, NXPoint p) { emit(notification(type), p); }

UICanvasFeedbackGenerator::UICanvasFeedbackGenerator() : UIFeedbackGenerator(FeedbackKind::canvas) {}
std::shared_ptr<UICanvasFeedbackGenerator> UICanvasFeedbackGenerator::feedbackGeneratorForView(const std::shared_ptr<UIView>& view) {
    return attach<UICanvasFeedbackGenerator>(view);
}
void UICanvasFeedbackGenerator::alignmentOccurredAtLocation(NXPoint p) { emit(FeedbackEvent::alignment, p); }
void UICanvasFeedbackGenerator::pathCompletedAtLocation(NXPoint p) { emit(FeedbackEvent::path, p); }
}
