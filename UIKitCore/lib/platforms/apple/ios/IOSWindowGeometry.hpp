#pragma once

#include <Geometry.h>
#include "../../../WindowResize.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <memory>

namespace NXKit::Internal {

// A system scroll request carries no location. Keep a contact that began
// in app content excluded through lift, including delayed system delivery.
class IOSStatusBarTapGate {
    bool contentContact = false;
    double suppressUntil = 0;
public:
    void began(bool insideStatusBar) {
        contentContact = !insideStatusBar;
        suppressUntil = 0;
    }
    void ended(double now) {
        if (contentContact) suppressUntil = now + .08;
        contentContact = false;
    }
    bool allows(double now) const { return !contentContact && now >= suppressUntil; }
};

struct IOSWindowFrame {
    NXFloat width = 0, height = 0;
    NXFloat top = 0, left = 0, bottom = 0, right = 0;
    NXFloat scale = 1;
    std::array<NXFloat, 4> cornerRadii{};
    bool foreground = true;
    std::optional<WindowResize> resize;

    bool operator==(const IOSWindowFrame&) const = default;
};

// Native UIKit is confined to the platform implementation.
IOSWindowFrame sampleIOSWindowFrame(void* nativeWindow);

// Include CPU layout and GPU work in the scheduled sample's lead. Limit
// prediction to two 60 Hz intervals when the display is running slower.
inline double iosRotationPresentationLead(double interval) {
    return std::min(3 * interval, 1. / 30.);
}

struct IOSWindowTransition {
    IOSWindowFrame source;
    NXSize destination;
    double start = 0;
    double duration = 0;
    std::array<float, 4> timing{.42f, 0, .58f, 1};

    NXSize drawablePixelSize() const {
        // The geometric mean minimizes the scale change along each axis
        // between the two orientations. Limit the transient pixel workload.
        constexpr NXFloat transientScale = 1.75f;
        const auto scale = std::min(source.scale, transientScale);
        return {std::sqrt(source.width * destination.width) * scale,
                std::sqrt(source.height * destination.height) * scale};
    }

    IOSWindowFrame frameAt(const IOSWindowFrame& model, double targetTimestamp) const {
        const auto elapsed = targetTimestamp - start;
        if (!model.foreground || duration <= 0 || elapsed >= duration) return model;

        // Core Animation's timing function maps elapsed time (x) to
        // progress (y). Evaluate at the time Metal will display this frame.
        const auto bezier = [](double t, double a, double b) {
            const auto oneMinusT = 1 - t;
            return 3 * oneMinusT * oneMinusT * t * a +
                3 * oneMinusT * t * t * b + t * t * t;
        };
        double progress = 0;
        if (elapsed > 0) {
            const auto fraction = elapsed / duration;
            double lower = 0, upper = 1;
            for (int step = 0; step < 24; ++step) {
                const auto t = (lower + upper) * .5;
                if (bezier(t, timing[0], timing[2]) < fraction) lower = t;
                else upper = t;
            }
            progress = std::clamp(bezier((lower + upper) * .5, timing[1], timing[3]), 0., 1.);
        }

        auto result = model;
        result.resize = WindowResize{destination, model.left + model.right, NXFloat(progress), start};
        result.width = std::lerp(source.width, destination.width, progress);
        result.height = std::lerp(source.height, destination.height, progress);
        result.top = std::lerp(source.top, model.top, progress);
        result.left = std::lerp(source.left, model.left, progress);
        result.bottom = std::lerp(source.bottom, model.bottom, progress);
        result.right = std::lerp(source.right, model.right, progress);
        for (size_t corner = 0; corner < result.cornerRadii.size(); ++corner)
            result.cornerRadii[corner] = std::lerp(source.cornerRadii[corner], model.cornerRadii[corner], progress);
        return result;
    }
};

class IOSWindowGeometry {
public:
    IOSWindowGeometry(void* nativeWindow, std::function<void()> transitionStarted,
                      std::function<void(double)> displayTick,
                      std::function<void(const IOSWindowTransition&)> transitionTimed = {});
    ~IOSWindowGeometry();

    void setOverlayInsets(const UIEdgeInsets& insets);

    IOSWindowFrame sample(double targetTimestamp = 0);
    bool hasTransition() const;
    void cancelTransition();
    int maximumFrameRate() const;
    double displayInterval() const;
    NXSize transitionDrawableSize() const;
    bool setDisplayRate(int rate);

private:
    struct Impl;
    std::unique_ptr<Impl> _impl;
};

}
