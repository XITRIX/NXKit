#include <UIGlassMorphTransition.h>

#include "GlassMorphAnimation.hpp"
#include "BackdropInteractionAccess.hpp"
#include "CABackdropEffectLayer.hpp"
#include "CAGlassContainerLayer.hpp"
#include "LayerCornerGeometry.hpp"
#include "LayerForegroundPortal.hpp"
#include "PreferredZoomTransition.hpp"
#include "PresentationViewAccess.hpp"
#include <BackdropEffectView.h>
#include <CADisplayLink.h>
#include <GlassContainerView.h>
#include "include/core/SkCanvas.h"
#include "include/core/SkImage.h"
#include "include/core/SkSurface.h"
#include "include/effects/SkImageFilters.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <numbers>

namespace NXKit {
namespace Internal {

namespace {
NXFloat ease(NXFloat fraction) {
    const auto t = std::clamp(fraction, 0.f, 1.f);
    return t * t * (3 - 2 * t);
}

struct ShapeKey {
    NXFloat seconds;
    NXFloat horizontal;
    NXFloat width;
    NXFloat height;
    NXFloat descent;
    NXFloat roundness;
};

// Fit the moving Glass outline in iOS 27.0 (24A434) against the pressed
// segment and resting panel. Width and height have different early rates.
// The samples are normalized by the source and menu sizes, not screen points.
constexpr std::array openingShape{
    ShapeKey{0,      0,    0,    0,     0,   0},
    ShapeKey{.016f, .06f, .045f, .09f, .11f, .86f},
    ShapeKey{.037f, .20f, .22f, .19f, .14f, .77f},
    ShapeKey{.055f, .34f, .29f, .36f, .32f, .88f},
    ShapeKey{.078f, .51f, .475f, .51f, .65f, .95f},
    ShapeKey{.122f, .77f, .735f, .74f, 1.00f, .96f},
    ShapeKey{.150f, .88f, .84f, .87f, .91f, .90f},
    ShapeKey{.185f,   1,  .97f, .99f, .56f, .62f},
    ShapeKey{.214f,1.02f,1.02f,1.01f, .29f, .25f},
    ShapeKey{.264f,1.03f,1.03f,1.02f, .05f, .04f},
    ShapeKey{.345f,1.01f,1.01f,   1, -.02f,   0},
    ShapeKey{.429f,   1,    1,    1,     0,   0},
};

// Dismissal first pushes the pane down, then draws out its upper shoulder
// as it reaches the source. It follows the same endpoints as presentation.
constexpr std::array closingShape{
    ShapeKey{0,      0,    1,    1,    0,    0},
    ShapeKey{.018f, .03f, .98f, .97f, .34f, .20f},
    ShapeKey{.035f, .08f, .91f, .90f, .68f, .45f},
    ShapeKey{.052f, .16f, .76f, .75f,   1,  .76f},
    ShapeKey{.072f, .24f, .67f, .70f, .68f, .88f},
    ShapeKey{.095f, .39f, .49f, .60f, .26f, .97f},
    ShapeKey{.121f, .57f, .42f, .55f, .03f,   1},
    ShapeKey{.150f, .75f, .33f, .42f,   0,    1},
    ShapeKey{.182f, .88f, .21f, .29f,   0,    1},
    ShapeKey{.214f, .95f, .11f, .17f,   0,    1},
    ShapeKey{.245f, .99f, .04f, .08f,   0,    1},
    ShapeKey{glassDismissalTravelDuration, 1, 0, 0, 0, 0},
};

template <std::size_t N>
ShapeKey shapeAt(const std::array<ShapeKey, N>& keys, NXFloat seconds) {
    const auto next = std::lower_bound(keys.begin(), keys.end(), seconds,
        [](const auto& key, NXFloat time) { return key.seconds < time; });
    if (next == keys.begin()) return keys.front();
    if (next == keys.end()) return keys.back();
    const auto right = static_cast<std::size_t>(next - keys.begin());
    const auto left = right - 1;
    const auto interval = keys[right].seconds - keys[left].seconds;
    const auto t = (seconds - keys[left].seconds) / interval;
    const auto t2 = t * t;
    const auto t3 = t2 * t;
    const auto sample = [&](NXFloat ShapeKey::*channel) {
        // A shape-preserving Hermite spline keeps velocity continuous, while
        // the measured overshoots stay the only extrema of each channel.
        const auto tangent = [&](std::size_t i) {
            if (i == 0 || i + 1 == N) return 0.f;
            const auto before = keys[i].seconds - keys[i - 1].seconds;
            const auto after = keys[i + 1].seconds - keys[i].seconds;
            const auto approach = (keys[i].*channel - keys[i - 1].*channel) / before;
            const auto departure = (keys[i + 1].*channel - keys[i].*channel) / after;
            if (approach * departure <= 0) return 0.f;
            const auto a = 2 * after + before;
            const auto b = after + 2 * before;
            return (a + b) / (a / approach + b / departure);
        };
        return (2 * t3 - 3 * t2 + 1) * (keys[left].*channel) +
            (t3 - 2 * t2 + t) * interval * tangent(left) +
            (-2 * t3 + 3 * t2) * (keys[right].*channel) +
            (t3 - t2) * interval * tangent(right);
    };
    return {seconds, sample(&ShapeKey::horizontal), sample(&ShapeKey::width),
            sample(&ShapeKey::height), sample(&ShapeKey::descent), sample(&ShapeKey::roundness)};
}

ShapeKey openingShapeAt(NXFloat time) {
    constexpr NXFloat springStart = .185f;
    if (time <= springStart) return shapeAt(openingShape, time);
    constexpr NXFloat sampleInterval = .001f;
    const auto at = shapeAt(openingShape, springStart);
    const auto before = shapeAt(openingShape, springStart - sampleInterval);
    const auto after = shapeAt(openingShape, springStart + sampleInterval);
    const auto elapsed = time - springStart;
    constexpr NXFloat decay = 15.f;
    constexpr NXFloat frequency = 25.f;
    const auto settle = [&](NXFloat ShapeKey::*channel) {
        const auto displacement = at.*channel - 1;
        const auto velocity = (after.*channel - before.*channel) / (2 * sampleInterval);
        const auto spring = std::exp(-decay * elapsed) * (displacement * std::cos(frequency * elapsed)
            + (velocity + decay * displacement) / frequency * std::sin(frequency * elapsed));
        return 1 + spring * (1 - ease((time - .36f) / .069f));
    };
    auto shape = shapeAt(openingShape, time);
    shape.horizontal = settle(&ShapeKey::horizontal);
    shape.width = settle(&ShapeKey::width);
    shape.height = settle(&ShapeKey::height);
    return shape;
}

}

NXRect glassPresentationSeed(NXRect source, NXRect presenter) {
    const auto diameter = std::max(.01f, std::min(source.width(), source.height()) * .18f);
    return {presenter.midX() - diameter * .5f, presenter.midY() - diameter * .5f, diameter, diameter};
}

GlassPresentationFrame sampleGlassPresentation(NXRect source, NXRect seed, NXRect destination,
    NXFloat destinationRadius, NXFloat elapsed, bool presenting, NXFloat initialProgress, bool fillsViewport,
    NXFloat initialPresenterProgress, bool growsAroundAnchor) {
    const auto earlyDelay = fillsViewport ? 0.f : .033f * ease(elapsed / .105f);
    const auto openProgress = std::clamp((elapsed - .012f * (1 - ease(elapsed / .085f)) - earlyDelay) /
                                        glassPresentationTravelDuration, 0.f, 1.f);
    const auto endTime = closingShape.back().seconds;
    const auto closeTime = std::min(endTime, elapsed / std::max(.001f, initialProgress));
    const auto key = openingShapeAt((presenting ? openProgress : initialProgress) * openingShape.back().seconds);
    const auto closing = shapeAt(closingShape, closeTime);
    auto widthProgress = presenting ? key.width : key.width * closing.width;
    auto heightProgress = presenting ? key.height : key.height * closing.height;
    if (fillsViewport) {
        if (!presenting) widthProgress = std::lerp(widthProgress, std::sqrt(widthProgress), .32f);
        heightProgress = std::lerp(heightProgress, widthProgress * widthProgress, presenting ? .72f : .45f);
    }
    const auto horizontal = presenting ? key.horizontal : key.horizontal * (1 - closing.horizontal);
    const auto roundness = presenting ? key.roundness : std::lerp(key.roundness, 1.f, closing.roundness);
    const auto width = std::lerp(seed.width(), destination.width(), widthProgress);
    const auto height = std::lerp(seed.height(), destination.height(), heightProgress);
    const auto x = std::lerp(seed.midX(), destination.midX(), horizontal);
    const auto direction = destination.midY() < seed.midY() ? -1.f : 1.f;
    const auto shortSide = std::min(source.width(), source.height());
    const auto addedHeight = std::abs(destination.height() - seed.height());
    const auto openExcursion = std::min(shortSide * 1.04f, addedHeight * .19f) * key.descent;
    const auto excursion = presenting ? openExcursion : openExcursion * (1 - closing.horizontal) +
        std::min(shortSide * 1.40f, addedHeight * .23f) * closing.descent * initialProgress;
    // A navigation popover can overlap its source. Its pane grows around the
    // travelling center instead of using the downwards excursion of a menu.
    const auto y = growsAroundAnchor ? std::lerp(seed.midY(), destination.midY(), horizontal) - height / 2
                                     : std::lerp(seed.minY(), destination.minY(), heightProgress) + direction * excursion;
    const auto cap = std::min(width, height) * .5f;
    const auto radius = std::lerp(seed.width() * .5f, destinationRadius, heightProgress);

    const auto gather = ease((presenting ? openProgress : initialProgress * (1 - closeTime / endTime)) / .45f);
    const auto travel = presenting ? ease(openProgress) : ease(initialProgress) * (1 - ease(closeTime / .153f));
    const auto presenterProgress = presenting
        ? std::max(openProgress, std::clamp((elapsed - .012f) / .22f, 0.f, 1.f))
        : initialPresenterProgress;
    const auto initialRemaining = 1 - presenterProgress;
    const auto sourceSize = presenting ? initialRemaining * initialRemaining * initialRemaining
        : std::lerp(initialRemaining * initialRemaining * initialRemaining, 1.f, 1 - ease(closing.width / .64f));
    const auto size = seed.size + (source.size - seed.size) * sourceSize;
    // Narrow the platter toward the activating item while keeping its outer
    // edge inside the resting platter until the whole member starts moving.
    const auto insetX = std::max(0.f, (source.width() - size.width) * .5f);
    const auto gatheredX = std::clamp(std::lerp(source.midX(), seed.midX(), gather),
                                      source.midX() - insetX, source.midX() + insetX);
    const auto sourceX = std::lerp(gatheredX, destination.midX(), travel);
    const auto sourceY = std::lerp(std::lerp(source.midY(), seed.midY(), gather), destination.midY(), travel);
    const auto sourceVisibility = presenting ? openProgress : initialProgress * (1 - closeTime / endTime);
    const auto paneOpacity = presenting ? ease(openProgress / .09f)
        : ease(initialProgress / .09f) * ease(closing.height / (fillsViewport ? .20f : .12f));
    const auto ink = presenting ? ease((elapsed - .079f - earlyDelay) / .129f)
                                : 1 - ease((elapsed - .010f) / .060f);
    const auto sourceInk = presenting ? 1 - ease(openProgress / .32f)
        : std::lerp(1 - ease(initialProgress / .32f), 1.f, ease((closeTime - .092f) / .145f));
    return {{x - width * .5f, y, width, height},
            std::min(cap, std::lerp(radius, cap, roundness)),
            {sourceX - size.width * .5f, sourceY - size.height * .5f, size.width, size.height},
            1 - ease((sourceVisibility - .68f) / .32f), paneOpacity, ink, sourceInk, sourceVisibility,
            presenterProgress};
}

static std::shared_ptr<BackdropEffectView> glassSurfaceMatchingSize(const std::shared_ptr<UIView>& view,
                                                                   NXSize minimumSize) {
    if (!view || view->isHidden()) return nullptr;
    if (const auto glass = std::dynamic_pointer_cast<BackdropEffectView>(view);
        glass && glass->glassEffect() && std::static_pointer_cast<CABackdropEffectLayer>(glass->layer())->backdropOpacity() > 0 &&
        glass->bounds().width() >= minimumSize.width &&
        glass->bounds().height() >= minimumSize.height) {
        return glass;
    }
    for (const auto& child : view->subviews()) {
        if (const auto glass = glassSurfaceMatchingSize(child, minimumSize)) return glass;
    }
    return nullptr;
}

std::shared_ptr<BackdropEffectView> glassSurface(const std::shared_ptr<UIView>& view) {
    return glassSurfaceMatchingSize(view, {});
}

void updateGlassPresentationSource(CABackdropEffectLayer& source, NXRect platter,
                                   const GlassPresentationFrame& sample, NXFloat blur) {
    const auto size = source.bounds().size;
    const auto sx = size.width / platter.width();
    const auto sy = size.height / platter.height();
    const auto frame = sample.presenter;
    source.setSurfaceTransition(CABackdropEffectLayer::SurfaceTransition{
        .materialFrame = NXRect{(frame.minX() - platter.minX()) * sx, (frame.minY() - platter.minY()) * sy,
                                frame.width() * sx, frame.height() * sy},
        .blur = blur,
        .opacity = sample.presenterContentOpacity,
    });
}

void drawGlassPresentationPair(SkCanvas* canvas, CAGlassContainerLayer& container, NXPoint origin, NXSize scale) {
    SkAutoCanvasRestore restore(canvas, true);
    canvas->translate(origin.x, origin.y);
    canvas->scale(scale.width, scale.height);
    std::static_pointer_cast<CAGlassContainerLayer>(container.presentationOrSelf())->drawIsolatedMaterialPair(canvas);
}

namespace {
class GlassControllerOverlay final : public CALayer {
public:
    GlassControllerOverlay(const std::shared_ptr<GlassContainerView>& glass, const std::shared_ptr<UIView>& destination)
        : _glass(glass), _destination(destination) {}

    bool preparedSnapshot() const { return _didCapture; }

    void setPanel(const GlassPresentationFrame& sample, NXPoint origin) {
        _panel = {sample.frame.origin - origin, sample.frame.size};
        _radius = sample.cornerRadius;
        _inkOpacity = sample.contentOpacity;
        setNeedsDisplay();
    }

    void draw(SkCanvas* canvas) override {
        const auto glass = _glass.lock();
        const auto overlay = std::dynamic_pointer_cast<UIView>(delegate.lock());
        if (!overlay) return;
        if (glass && glass->window() && glass->window() == overlay->window()) {
            const auto local = glass->layer()->presentationOrSelf()->bounds();
            const auto projected = boundsInView(*glass, overlay);
            if (local.width() > 0 && local.height() > 0 && projected.width() > 0 && projected.height() > 0) {
                drawGlassPresentationPair(canvas, *std::static_pointer_cast<CAGlassContainerLayer>(glass->layer()),
                    projected.origin - overlay->bounds().origin,
                    {projected.width() / local.width(), projected.height() / local.height()});
            }
        }

        const auto destination = _destination.lock();
        if (!destination) return;
        const auto size = destination->bounds().size;
        if (size.width <= 0 || size.height <= 0) return;
        if (!_didCapture) {
            _didCapture = true;
            const auto traits = destination->traitCollection();
            const auto scale = traits ? std::max(1.f, traits->displayScale()) : 1.f;
            if (const auto surface = canvas->makeSurface(SkImageInfo::MakeN32Premul(
                    static_cast<int>(std::ceil(size.width * scale)), static_cast<int>(std::ceil(size.height * scale))))) {
                const auto snapshot = surface->getCanvas();
                snapshot->clear(SK_ColorTRANSPARENT);
                snapshot->scale(scale, scale);
                PresentationViewAccess::drawSnapshot(*destination, snapshot);
                _snapshot = surface->makeImageSnapshot();
            }
        }
        if (_inkOpacity <= 0) return;
        SkAutoCanvasRestore restore(canvas, true);
        canvas->translate(_panel.minX(), _panel.minY());
        canvas->clipPath(layerCornerPath(_panel.size, _radius, CALayerCornerCurve::continuous), true);
        SkPaint paint;
        paint.setAlphaf(_inkOpacity);
        const auto blur = 4 * (1 - _inkOpacity);
        if (blur >= .01f) paint.setImageFilter(SkImageFilters::Blur(blur, blur, nullptr));
        const auto rect = SkRect::MakeWH(_panel.width(), _panel.height());
        if (_snapshot) {
            canvas->drawImageRect(_snapshot, rect, SkSamplingOptions(SkFilterMode::kLinear), &paint);
        } else {
            canvas->saveLayer(&rect, &paint);
            canvas->scale(_panel.width() / size.width, _panel.height() / size.height);
            PresentationViewAccess::drawSnapshot(*destination, canvas);
        }
    }

private:
    std::weak_ptr<GlassContainerView> _glass;
    std::weak_ptr<UIView> _destination;
    NXRect _panel;
    NXFloat _radius = 0;
    NXFloat _inkOpacity = 0;
    bool _didCapture = false;
    sk_sp<SkImage> _snapshot;
};

bool animateGlassController(const std::shared_ptr<UIView>& source, const std::shared_ptr<UIView>& destination,
                            bool presenting, bool anchoredPopover, ZoomCompletion completion) {
    const auto carrier = std::dynamic_pointer_cast<BackdropEffectView>(
        PresentationViewAccess::presentationGlassSurface(*source));
    const auto group = carrier ? carrier->superview().lock() : nullptr;
    const auto glass = group ? std::dynamic_pointer_cast<GlassContainerView>(group->superview().lock()) : nullptr;
    const auto parent = destination->superview().lock();
    if (!glass || !parent || glass->contentView() != group || carrier->isHidden() ||
        !source->window() || source->window() != destination->window()) return false;
    const auto from = boundsInView(*carrier, parent);
    const auto anchor = boundsInView(*source, parent);
    const auto resting = anchoredPopover && presenting ? modelBoundsInView(*destination, parent)
                                                       : boundsInView(*destination, parent);
    if (from.width() <= 0 || from.height() <= 0 || anchor.width() <= 0 || anchor.height() <= 0 ||
        resting.width() <= 0 || resting.height() <= 0) return false;

    const auto destinationGlass = glassSurfaceMatchingSize(destination, destination->bounds().size * .9f);
    const auto pane = new_shared<BackdropEffectView>(destinationGlass ? *destinationGlass->glassEffect() : UIGlassEffect{});
    pane->setUserInteractionEnabled(false);
    pane->layer()->setCornerCurve(CALayerCornerCurve::continuous);
    group->addSubview(pane);
    const auto material = std::static_pointer_cast<CAGlassContainerLayer>(glass->layer());
    const auto sourceLayer = std::static_pointer_cast<CABackdropEffectLayer>(carrier->layer());
    material->isolateMaterialPair(sourceLayer, pane->layer(), glassPresentationMergeSpacing, true);
    const auto overlayLayer = new_shared<GlassControllerOverlay>(glass, destination);
    const auto overlay = new_shared<UIView>(parent->bounds(), overlayLayer);
    overlay->setUserInteractionEnabled(false);
    parent->insertSubviewBelow(overlay, destination);

    const auto destinationLayer = destinationGlass
        ? std::static_pointer_cast<CABackdropEffectLayer>(destinationGlass->layer()) : nullptr;
    const auto materialOpacity = destinationLayer ? destinationLayer->backdropOpacity() : 1.f;
    const auto sourceOpacity = sourceLayer->opacity();
    const auto radius = destination->layer()->cornerRadius();
    const auto fillsViewport = resting.width() >= parent->bounds().width() * .96f &&
                               resting.height() >= parent->bounds().height() * .96f;
    const auto duration = presenting ? glassPresentationSettleDuration
        : glassDismissalTravelDuration + glassDismissalSettleDuration;
    BackdropInteractionAccess::reset(*carrier);
    if (destinationLayer) destinationLayer->setBackdropOpacity(0);
    PresentationViewAccess::suppressSnapshotOriginal(*destination, true);
    const auto clock = std::make_shared<std::shared_ptr<CADisplayLink>>();
    *clock = runGlassMorph(duration,
        [=](double time) {
            const auto attached = carrier->window() && carrier->window() == destination->window();
            const auto live = attached ? boundsInView(*carrier, parent) : from;
            const auto liveAnchor = attached ? boundsInView(*source, parent) : anchor;
            const auto seed = glassPresentationSeed(liveAnchor, liveAnchor);
            const auto target = anchoredPopover && presenting ? modelBoundsInView(*destination, parent) : resting;
            auto sample = sampleGlassPresentation(live, seed, target, radius,
                static_cast<NXFloat>(time) * duration, presenting, 1, fillsViewport, 1, anchoredPopover);
            // A sheet can travel farther than a menu. Keep the shrinking
            // platter inside the pane's curved shoulder as the two merge.
            const NXPoint offset{sample.presenter.midX() - sample.frame.midX(),
                                 sample.presenter.midY() - sample.frame.midY()};
            const auto ellipse = std::hypot(2 * offset.x / sample.frame.width(), 2 * offset.y / sample.frame.height());
            const auto join = std::min(sample.progress / .30f, 1.f);
            sample.presenter.origin -= offset * (join * (1 - 1 / std::max(1.f, ellipse)));
            UIView::performWithoutAnimation([&] {
                const auto paneFrame = presentationRectInView(sample.frame, *parent, group);
                pane->layer()->setFrame(paneFrame);
                pane->layer()->setCornerRadius(sample.cornerRadius *
                    std::min(paneFrame.width() / sample.frame.width(), paneFrame.height() / sample.frame.height()));
                pane->layer()->setOpacity(materialOpacity * sample.materialOpacity);
                sourceLayer->syncMorphTint(*std::static_pointer_cast<CABackdropEffectLayer>(pane->layer()),
                                           ease(sample.progress));
                sourceLayer->setOpacity(sourceOpacity * sample.presenterOpacity);
                updateGlassPresentationSource(*sourceLayer, live, sample, 4.f * (1 - sample.presenterContentOpacity));
                overlayLayer->setPanel(sample, parent->bounds().origin);
            });
        }, [=, completion = std::move(completion)] {
            clock->reset();
            UIView::performWithoutAnimation([&] {
                material->clearIsolatedMaterialPair(pane->layer());
                pane->removeFromSuperview();
                overlay->removeFromSuperview();
                sourceLayer->clearMorphTint();
                sourceLayer->setSurfaceTransition(std::nullopt);
                sourceLayer->setOpacity(sourceOpacity);
                if (destinationLayer) destinationLayer->setBackdropOpacity(materialOpacity);
                PresentationViewAccess::suppressSnapshotOriginal(*destination, false);
            });
            completion(true);
        }, anchoredPopover ? std::function<bool()>([overlayLayer] { return overlayLayer->preparedSnapshot(); }) : nullptr);
    return true;
}
}

std::shared_ptr<CADisplayLink> runGlassMorph(double seconds, std::function<void(double)> step,
                                             std::function<void()> completion, std::function<bool()> ready) {
    const auto requested = std::chrono::steady_clock::now();
    step(0);
    CALayer::requestFramerate(120);
    auto link = std::make_shared<std::weak_ptr<CADisplayLink>>();
    const auto displayLink = std::make_shared<CADisplayLink>(
        [start = requested, requested, seconds, step = std::move(step), completion = std::move(completion),
         ready = std::move(ready), link]() mutable {
            const auto now = std::chrono::steady_clock::now();
            if (ready) {
                if (ready()) start = now;
                else if (now - requested < std::chrono::milliseconds(120)) {
                    CALayer::requestFramerate(120);
                    return;
                }
                ready = {};
            }
            const auto elapsed = std::chrono::duration<double>(now - start).count();
            const auto progress = std::min(1., elapsed / seconds);
            step(progress);
            if (progress < 1) CALayer::requestFramerate(120);
            if (progress >= 1) {
                if (const auto active = link->lock()) active->invalidate();
                if (completion) completion();
            }
        });
    *link = displayLink;
    return displayLink;
}

void installGlassZoomAnimator() {
    static const auto installed = [] {
        setGlassZoomAnimator(&UIGlassMorphTransition::animate);
        setGlassControllerAnimator(&animateGlassController);
        return true;
    }();
    (void)installed;
}

}

namespace {
class GlassSourceForegroundLayer final : public CALayer {
public:
    void setSource(const std::shared_ptr<CALayer>& source) {
        _portal = Internal::LayerForegroundPortal::attach(source, shared_from_this());
    }

    void setOutline(NXRect frame, NXFloat radius, CALayerCornerCurve curve) {
        _outline = Internal::layerCornerPath(frame.size, radius, curve).makeOffset(frame.minX(), frame.minY());
        setNeedsDisplay();
    }

    void draw(SkCanvas* canvas) override {
        if (!_portal || _outline.isEmpty()) return;
        SkAutoCanvasRestore restore(canvas, true);
        canvas->clipPath(_outline, true);
        _portal->draw(canvas);
    }

private:
    std::shared_ptr<Internal::LayerForegroundPortal> _portal;
    SkPath _outline;
};
}

bool UIGlassMorphTransition::animate(const std::shared_ptr<UIView>& source,
                                    const std::shared_ptr<UIView>& destination,
                                    bool presenting, std::function<void(bool)> completion) {
    const auto sourceGlass = Internal::glassSurface(source);
    const auto destinationGlass = Internal::glassSurfaceMatchingSize(destination, destination->bounds().size * .9f);
    if (!sourceGlass || !destinationGlass || sourceGlass == destinationGlass ||
        source->isDescendantOf(destination) || destination->isDescendantOf(source) ||
        !source->window() || source->window() != destination->window()) return false;
    const auto parent = destination->superview().lock();
    if (!parent) return false;

    const auto from = Internal::boundsInView(*sourceGlass, parent);
    const auto to = Internal::boundsInView(*destinationGlass, parent);
    if (from.width() <= 0 || from.height() <= 0 || to.width() <= 0 || to.height() <= 0) return false;
    const auto destinationFrame = Internal::boundsInView(*destination, parent);
    const auto transform = destination->transform();
    const auto sourceLayer = std::static_pointer_cast<CABackdropEffectLayer>(sourceGlass->layer());
    const auto destinationLayer = std::static_pointer_cast<CABackdropEffectLayer>(destinationGlass->layer());
    const auto sourceRadius = sourceLayer->cornerRadius();
    const auto finalRadius = destinationLayer->cornerRadius();
    const auto clips = destinationGlass->clipsToBounds();
    const auto sourceOpacity = sourceLayer->opacity();
    const auto sourceBackdropOpacity = sourceLayer->backdropOpacity();
    const auto destinationBackdropOpacity = destinationLayer->backdropOpacity();
    const auto sourceCurve = sourceLayer->cornerCurve();
    const auto finalCurve = destinationLayer->cornerCurve();
    const auto overlayBounds = parent->bounds();
    const bool fillsViewport = to.width() >= overlayBounds.width() * .96f &&
                               to.height() >= overlayBounds.height() * .96f;
    const auto scrim = fillsViewport ? new_shared<UIView>(overlayBounds) : nullptr;
    if (scrim) {
        scrim->setUserInteractionEnabled(false);
        scrim->setBackgroundColor(UIColor::black);
        parent->insertSubviewBelow(scrim, destination);
    }

    UIGlassContainerEffect containerEffect;
    containerEffect.setSpacing(Internal::glassPresentationMergeSpacing);
    const auto materials = new_shared<GlassContainerView>(containerEffect);
    materials->setFrame(overlayBounds);
    materials->setUserInteractionEnabled(false);
    parent->insertSubviewBelow(materials, destination);
    const auto presenter = new_shared<BackdropEffectView>(*sourceGlass->glassEffect());
    const auto pane = new_shared<BackdropEffectView>(*destinationGlass->glassEffect());
    materials->contentView()->addSubview(presenter);
    materials->contentView()->addSubview(pane);
    presenter->layer()->setCornerRadius(sourceRadius);
    presenter->layer()->setCornerCurve(sourceCurve);
    pane->layer()->setCornerCurve(finalCurve);

    const auto inkLayer = new_shared<GlassSourceForegroundLayer>();
    const auto artwork = new_shared<UIView>(overlayBounds, inkLayer);
    artwork->setUserInteractionEnabled(false);
    parent->insertSubviewBelow(artwork, destination);
    inkLayer->setSource(sourceLayer);

    const auto foreground = destinationGlass->subviews();
    std::vector<NXFloat> foregroundOpacities;
    foregroundOpacities.reserve(foreground.size());
    for (const auto& child : foreground) foregroundOpacities.push_back(child->layer()->opacity());

    // Retain the clock and the temporary surfaces until both materials have
    // finished the handoff. The real views keep their bounds and responder tree.
    const auto clock = std::make_shared<std::shared_ptr<CADisplayLink>>();
    const auto duration = presenting ? Internal::glassPresentationSettleDuration
        : Internal::glassDismissalTravelDuration + Internal::glassDismissalSettleDuration;
    *clock = Internal::runGlassMorph(
        duration,
        [=](double time) {
            const auto attached = destination->window() && sourceGlass->window() == destination->window();
            const auto live = attached ? Internal::boundsInView(*sourceGlass, parent) : from;
            const auto seed = Internal::glassPresentationSeed(live, attached ? Internal::boundsInView(*source, parent) : from);
            const auto shape = Internal::sampleGlassPresentation(live, seed, to, finalRadius,
                static_cast<NXFloat>(time) * duration, presenting, 1, fillsViewport);
            const auto scaleX = shape.frame.width() / to.width();
            const auto scaleY = shape.frame.height() / to.height();
            // The chosen glass surface may be offset inside a controller root.
            const auto x = shape.frame.minX() + (destinationFrame.minX() - to.minX()) * scaleX;
            const auto y = shape.frame.minY() + (destinationFrame.minY() - to.minY()) * scaleY;
            const NXRect moved{x, y, destinationFrame.width() * scaleX, destinationFrame.height() * scaleY};
            const NXRect presenterFrame{shape.presenter.origin - overlayBounds.origin, shape.presenter.size};
            const NXRect paneFrame{shape.frame.origin - overlayBounds.origin, shape.frame.size};
            UIView::performWithoutAnimation([&] {
                if (scrim) scrim->layer()->setOpacity(.09f * std::max(0.f,
                    std::sin(std::numbers::pi_v<NXFloat> * shape.progress)));
                std::static_pointer_cast<CABackdropEffectLayer>(presenter->layer())->syncMorphTint(
                    *std::static_pointer_cast<CABackdropEffectLayer>(pane->layer()), Internal::ease(shape.progress));
                presenter->layer()->setFrame(presenterFrame);
                presenter->layer()->setOpacity(sourceOpacity * sourceBackdropOpacity * shape.presenterOpacity);
                pane->layer()->setFrame(paneFrame);
                pane->layer()->setCornerRadius(shape.cornerRadius);
                pane->layer()->setOpacity(destinationBackdropOpacity * shape.materialOpacity);
                inkLayer->setOutline(presenterFrame, sourceRadius, sourceCurve);
                sourceLayer->setBackdropOpacity(0);
                sourceLayer->setOpacity(sourceOpacity * shape.presenterContentOpacity);
                destinationLayer->setBackdropOpacity(0);
                destinationGlass->setClipsToBounds(true);
                destination->setTransform(Internal::morphTransform(destinationFrame, moved) * transform);
                destinationLayer->setCornerRadius(shape.cornerRadius / std::max(.01f, std::min(scaleX, scaleY)));
                for (std::size_t i = 0; i < foreground.size(); ++i) {
                    if (foreground[i]->superview().lock() == destinationGlass)
                        foreground[i]->layer()->setOpacity(foregroundOpacities[i] * shape.contentOpacity);
                }
            });
        },
        [=, completion = std::move(completion)] {
            clock->reset();
            UIView::performWithoutAnimation([&] {
                materials->removeFromSuperview();
                artwork->removeFromSuperview();
                if (scrim) scrim->removeFromSuperview();
                destination->setTransform(transform);
                destinationLayer->setCornerRadius(finalRadius);
                destinationLayer->setBackdropOpacity(destinationBackdropOpacity);
                destinationGlass->setClipsToBounds(clips);
                sourceLayer->setOpacity(sourceOpacity);
                sourceLayer->setBackdropOpacity(sourceBackdropOpacity);
                for (std::size_t i = 0; i < foreground.size(); ++i) {
                    if (foreground[i]->superview().lock() == destinationGlass)
                        foreground[i]->layer()->setOpacity(foregroundOpacities[i]);
                }
            });
            if (completion) completion(true);
        });
    return true;
}
}
