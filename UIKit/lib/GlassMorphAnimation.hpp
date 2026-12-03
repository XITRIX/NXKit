#pragma once

#include <Geometry.h>
#include <functional>
#include <memory>

namespace NXKit {

class BackdropEffectView;
class CADisplayLink;
class UIView;

namespace Internal {

struct GlassPresentationFrame {
    NXRect frame;
    NXFloat cornerRadius = 0;
    NXRect presenter;
    NXFloat presenterOpacity = 1;
    NXFloat materialOpacity = 0;
    NXFloat contentOpacity = 0;
    NXFloat presenterContentOpacity = 1;
    NXFloat progress = 0;
    NXFloat presenterProgress = 0;
};

inline constexpr NXFloat glassPresentationTravelDuration = .36f;
inline constexpr NXFloat glassDismissalTravelDuration = .28f;
inline constexpr NXFloat glassPresentationSettleDuration = .54f;
inline constexpr NXFloat glassDismissalSettleDuration = .07f;
inline constexpr NXFloat glassPresentationMergeSpacing = 8.f;

[[nodiscard]] NXRect glassPresentationSeed(NXRect source, NXRect presenter);
[[nodiscard]] GlassPresentationFrame sampleGlassPresentation(NXRect source, NXRect seed, NXRect destination,
    NXFloat destinationRadius, NXFloat elapsed, bool presenting, NXFloat initialProgress = 1,
    bool fillsViewport = false, NXFloat initialPresenterProgress = 1);

[[nodiscard]] std::shared_ptr<BackdropEffectView> glassSurface(const std::shared_ptr<UIView>& view);

// Drive shape and content from one clock. Retain the returned link to keep the
// animation alive, and reset it to stop without calling completion.
std::shared_ptr<CADisplayLink> runGlassMorph(double seconds, std::function<void(double)> step,
                                             std::function<void()> completion = {});

void installGlassZoomAnimator();

}
}
