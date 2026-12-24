#include "FeedbackBackend.hpp"
#include <SDL3/SDL.h>
#include <algorithm>

namespace NXKit::Internal {
namespace {
struct Pulse { float low, high; Uint32 milliseconds; };
Pulse pulse(FeedbackEvent event, int style) {
    switch (event) {
        case FeedbackEvent::selection: return {0.06f, 0.22f, 16};
        case FeedbackEvent::alignment: return {0.1f, 0.25f, 20};
        case FeedbackEvent::path: return {0.3f, 0.4f, 45};
        case FeedbackEvent::success: return {0.25f, 0.55f, 65};
        case FeedbackEvent::warning: return {0.55f, 0.45f, 110};
        case FeedbackEvent::error: return {0.85f, 0.65f, 160};
        case FeedbackEvent::impact: {
            constexpr Pulse styles[] = {{.15f,.35f,25}, {.45f,.5f,40}, {.85f,.7f,60},
                                        {.35f,.08f,50}, {.25f,.9f,22}};
            return styles[style];
        }
        case FeedbackEvent::prepare: return {};
    }
    return {};
}

// SDL owns the open device until subsystem shutdown. Keep a single handle
// across short-lived generators so destruction cannot cut off a playing pulse.
SDL_Haptic* rumbleDevice() {
    static SDL_HapticID active = 0;
    if (!SDL_WasInit(SDL_INIT_HAPTIC) && !SDL_InitSubSystem(SDL_INIT_HAPTIC)) return nullptr;
    if (active) {
        if (auto* device = SDL_GetHapticFromID(active)) return device;
        active = 0;
    }
    int count = 0;
    auto ids = SDL_GetHaptics(&count);
    SDL_Haptic* device = nullptr;
    for (int i = 0; i < count; ++i) {
        auto* candidate = SDL_OpenHaptic(ids[i]);
        if (!candidate) continue;
        if (SDL_HapticRumbleSupported(candidate) && SDL_InitHapticRumble(candidate)) {
            active = ids[i];
            device = candidate;
            break;
        }
        SDL_CloseHaptic(candidate);
    }
    SDL_free(ids);
    return device;
}
class SDLFeedback final : public FeedbackBackend {
    int style;
public:
    explicit SDLFeedback(int style) : style(style) {}
    void send(const FeedbackRequest& request) override {
        if (!SDL_WasInit(0)) return;
        const auto p = pulse(request.event, style);
        const auto intensity = request.intensity.value_or(1.f);
        if (!intensity) return;
        // UIApplication opens connected gamepads. Prefer an existing rumble
        // motor, then try SDL haptics (including Android's device vibrator).
        if (SDL_WasInit(SDL_INIT_GAMEPAD)) {
            int count = 0;
            auto ids = SDL_GetGamepads(&count);
            bool handled = false;
            for (int i = 0; i < count && !handled; ++i) {
                auto* pad = SDL_GetGamepadFromID(ids[i]);
                if (!pad || !SDL_GetBooleanProperty(SDL_GetGamepadProperties(pad), SDL_PROP_GAMEPAD_CAP_RUMBLE_BOOLEAN, false)) continue;
                handled = request.event == FeedbackEvent::prepare ||
                    SDL_RumbleGamepad(pad, Uint16(p.low * intensity * 65535), Uint16(p.high * intensity * 65535), p.milliseconds);
            }
            SDL_free(ids);
            if (handled) return;
        }
        if (auto* device = rumbleDevice(); device && request.event != FeedbackEvent::prepare)
            SDL_PlayHapticRumble(device, std::max(p.low, p.high) * intensity, p.milliseconds);
    }
};
}
std::unique_ptr<FeedbackBackend> makeFeedbackBackend(FeedbackKind, int style, bool) {
    return std::make_unique<SDLFeedback>(style);
}
}
