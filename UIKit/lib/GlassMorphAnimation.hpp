#pragma once

#include <Geometry.h>
#include <functional>
#include <memory>

class SkCanvas;

namespace NXKit {

class BackdropEffectView;
class CADisplayLink;
class CABackdropEffectLayer;
class CAGlassContainerLayer;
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
    NXFloat presenterSizeFraction = 1;

    // Keep the two surfaces connected when the pane travels away from its source.
    void joinPresenterToPane();
};

inline constexpr NXFloat glassPresentationTravelDuration = .36f;
inline constexpr NXFloat glassDismissalTravelDuration = .28f;
inline constexpr NXFloat glassPresentationSettleDuration = .54f;
inline constexpr NXFloat glassDismissalSettleDuration = .07f;
inline constexpr NXFloat glassPresentationMergeSpacing = 8.f;

[[nodiscard]] NXRect glassPresentationSeed(NXRect source, NXRect presenter);
[[nodiscard]] GlassPresentationFrame sampleGlassPresentation(NXRect source, NXRect seed, NXRect destination,
    NXFloat destinationRadius, NXFloat elapsed, bool presenting, NXFloat initialProgress = 1,
    bool fillsViewport = false, NXFloat initialPresenterProgress = 1, bool growsAroundAnchor = false);

[[nodiscard]] std::shared_ptr<BackdropEffectView> glassSurface(const std::shared_ptr<UIView>& view);
void updateGlassPresentationSource(CABackdropEffectLayer& source, NXRect platter,
                                   const GlassPresentationFrame& sample, NXFloat blur);
void drawGlassPresentationPair(SkCanvas* canvas, CAGlassContainerLayer& container, NXPoint origin,
                               NXSize scale = {1, 1});

// Drive shape and content from one clock. Retain the returned link to keep the
// animation alive, and reset it to stop without calling completion.
std::shared_ptr<CADisplayLink> runGlassMorph(double seconds, std::function<void(double)> step,
                                             std::function<void()> completion = {}, std::function<bool()> ready = {});

void installGlassZoomAnimator();

}
}
