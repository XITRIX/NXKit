#include "PreferredZoomTransition.hpp"

#include <UIView.h>
#include <UIViewController.h>
#include <algorithm>
#include <array>
#include <cmath>

namespace NXKit::Internal {
namespace {
GlassZoomAnimator glassAnimator = nullptr;
}

void setGlassZoomAnimator(GlassZoomAnimator animator) {
    glassAnimator = animator;
}

NXRect boundsInView(const UIView& source, const std::shared_ptr<UIView>& container) {
    // Match the backing layer's transform and anchor semantics, including scroll
    // bounds and geometry currently visible during an animation.
    const auto toWindow = [](const UIView& view, NXPoint point) {
        const UIView* current = &view;
        std::shared_ptr<UIView> parent;
        while (current) {
            const auto layer = current->layer()->presentationOrSelf();
            const auto bounds = layer->bounds();
            const auto anchor = layer->anchorPoint();
            const auto origin = bounds.origin + NXPoint{bounds.width() * anchor.x, bounds.height() * anchor.y};
            const auto transform = layer->affineTransform();
            point = (point - origin).applying(transform) + layer->position();
            parent = current->superview().lock();
            current = parent.get();
        }
        return point;
    };
    const auto bounds = source.layer()->presentationOrSelf()->bounds();
    const auto containerBounds = container->bounds();
    const auto origin = toWindow(*container, containerBounds.origin);
    const auto xBasis = toWindow(*container, containerBounds.origin + NXPoint{1, 0}) - origin;
    const auto yBasis = toWindow(*container, containerBounds.origin + NXPoint{0, 1}) - origin;
    const auto determinant = xBasis.x * yBasis.y - xBasis.y * yBasis.x;
    if (std::abs(determinant) < .00001f) return {};
    const auto convert = [&](NXPoint point) {
        const auto relative = toWindow(source, point) - origin;
        return containerBounds.origin + NXPoint{
            (relative.x * yBasis.y - relative.y * yBasis.x) / determinant,
            (xBasis.x * relative.y - xBasis.y * relative.x) / determinant
        };
    };
    const std::array corners{convert(bounds.origin), convert({bounds.maxX(), bounds.minY()}),
                             convert({bounds.minX(), bounds.maxY()}), convert({bounds.maxX(), bounds.maxY()})};
    auto left = corners[0].x, right = left, top = corners[0].y, bottom = top;
    for (const auto& corner : corners) {
        left = std::min(left, corner.x);
        right = std::max(right, corner.x);
        top = std::min(top, corner.y);
        bottom = std::max(bottom, corner.y);
    }
    return {left, top, right - left, bottom - top};
}

NXAffineTransform morphTransform(NXRect restingFrame, NXRect visualFrame) {
    return NXAffineTransform::translationBy(visualFrame.midX() - restingFrame.midX(),
                                             visualFrame.midY() - restingFrame.midY()) *
           NXAffineTransform::scaleBy(visualFrame.width() / std::max(.01f, restingFrame.width()),
                                      visualFrame.height() / std::max(.01f, restingFrame.height()));
}

bool animatePreferredZoom(const std::shared_ptr<UIViewController>& zoomed,
                          const std::shared_ptr<UIViewController>& sourceController,
                          const std::shared_ptr<UIView>& destination,
                          bool presenting, ZoomCompletion completion) {
    const auto transition = zoomed->preferredTransition();
    if (!transition || !transition->sourceViewProvider() || !destination) return false;
    const auto source = transition->sourceViewProvider()({zoomed, sourceController});
    const auto container = destination->superview().lock();
    if (!source || !container || !source->window() || source->window() != destination->window() ||
        source == destination || source->isDescendantOf(destination)) return false;
    if (glassAnimator && glassAnimator(source, destination, presenting, completion)) return true;

    const auto resting = destination->transform();
    const auto opacity = destination->alpha();
    const auto from = boundsInView(*source, container);
    const auto to = boundsInView(*destination, container);
    if (from.width() <= 0 || from.height() <= 0 || to.width() <= 0 || to.height() <= 0) return false;
    const auto collapsed = morphTransform(to, from) * resting;
    const auto apply = [destination, resting, collapsed, opacity](bool visible) {
        destination->setTransform(visible ? resting : collapsed);
        destination->setAlpha(visible ? opacity : 0);
    };
    UIView::performWithoutAnimation([&] { apply(!presenting); });
    UIView::animate(.5, 0, UIViewAnimationOptions(curveEaseOut | preferredFramesPerSecond120 | allowUserInteraction),
                    [apply, presenting] { apply(presenting); },
                    [apply, completion = std::move(completion)](bool finished) {
                        UIView::performWithoutAnimation([&] { apply(true); });
                        completion(finished);
                    });
    return true;
}

}
