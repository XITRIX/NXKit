#include "PreferredZoomTransition.hpp"
#include "BarItemAccess.hpp"
#include "PresentationViewAccess.hpp"

#include <UIView.h>
#include <UIViewController.h>
#include <CADisplayLink.h>
#include <UIControl.h>
#include <UIPanGestureRecognizer.h>
#include <UIPresentationController.h>
#include <SkiaCtx.h>
#include <UIScrollView.h>
#include <UITouch.h>
#include <include/core/SkImage.h>
#include <include/core/SkPaint.h>
#include <include/core/SkRRect.h>
#include <include/core/SkSurface.h>
#include <algorithm>
#include <array>
#include <cmath>

namespace NXKit {
UIViewControllerTransition UIViewControllerTransition::zoom(
    UIZoomTransitionOptions options, SourceViewProvider provider) {
    auto transition = crossDissolve();
    transition._zoomOptions = std::move(options);
    transition._sourceViewProvider = std::move(provider);
    return transition;
}

UIViewControllerTransition UIViewControllerTransition::zoom(
    UIZoomTransitionOptions options, SourceBarButtonItemProvider provider) {
    return zoom(std::move(options), [provider = std::move(provider)](const auto& context) {
        const auto item = provider ? provider(context) : nullptr;
        return item ? Internal::BarItemAccess::presentationSource(*item) : nullptr;
    });
}
}

namespace NXKit::Internal {
namespace {
GlassZoomAnimator glassAnimator = nullptr;
GlassControllerAnimator glassControllerAnimator = nullptr;
}

void setGlassZoomAnimator(GlassZoomAnimator animator) {
    glassAnimator = animator;
}

void setGlassControllerAnimator(GlassControllerAnimator animator) {
    glassControllerAnimator = animator;
}

bool animateAttachedGlassPresentation(const std::shared_ptr<UIViewController>& presented,
                                      const std::shared_ptr<UIView>& source,
                                      const std::shared_ptr<UIView>& destination,
                                      bool presenting, ZoomCompletion completion) {
    if (!glassControllerAnimator || !source || !destination) return false;
    const auto surface = PresentationViewAccess::presentationGlassSurface(*source);
    if (!surface) return false;
    const auto controller = presented->presentationController();
    const bool anchoredPopover = controller && controller->presentationStyle() == UIModalPresentationStyle::popover;
    const auto visibility = std::make_shared<PresentationSourceVisibility>(*surface);
    if (!glassControllerAnimator(source, destination, presenting, anchoredPopover,
        [visibility, completion = std::move(completion)](bool finished) mutable {
            completion(finished);
        })) return false;
    if (presenting) PresentationViewAccess::setModalSourceVisibility(*presented, visibility);
    return true;
}

namespace {
NXRect rectInView(NXRect bounds, const UIView& source, const std::shared_ptr<UIView>& container, bool visible) {
    // Match the backing layer's transform and anchor semantics, including scroll
    // bounds and geometry currently visible during an animation.
    const auto toWindow = [visible](const UIView& view, NXPoint point) {
        const UIView* current = &view;
        std::shared_ptr<UIView> parent;
        while (current) {
            const auto layer = visible ? current->layer()->presentationOrSelf() : current->layer();
            const auto bounds = layer->bounds();
            const auto anchor = layer->anchorPoint();
            const auto origin = bounds.origin + NXPoint{bounds.width() * anchor.x, bounds.height() * anchor.y};
            const auto transform = visible ? PresentationViewAccess::transitionVisualTransform(*layer) * layer->affineTransform()
                                           : layer->affineTransform();
            point = (point - origin).applying(transform) + layer->position() +
                NXPoint{0, visible ? PresentationViewAccess::transitionOffsetY(*layer) : 0};
            parent = current->superview().lock();
            current = parent.get();
        }
        return point;
    };
    const auto containerBounds = visible ? container->layer()->presentationOrSelf()->bounds() : container->bounds();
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
}

NXRect boundsInView(const UIView& source, const std::shared_ptr<UIView>& container) {
    return rectInView(source.layer()->presentationOrSelf()->bounds(), source, container, true);
}

NXRect modelBoundsInView(const UIView& source, const std::shared_ptr<UIView>& container) {
    return rectInView(source.bounds(), source, container, false);
}

NXRect presentationRectInView(NXRect rect, const UIView& source, const std::shared_ptr<UIView>& container) {
    return rectInView(rect, source, container, true);
}

NXAffineTransform morphTransform(NXRect restingFrame, NXRect visualFrame) {
    return NXAffineTransform::translationBy(visualFrame.midX() - restingFrame.midX(),
                                             visualFrame.midY() - restingFrame.midY()) *
           NXAffineTransform::scaleBy(visualFrame.width() / std::max(.01f, restingFrame.width()),
                                      visualFrame.height() / std::max(.01f, restingFrame.height()));
}

namespace {
NXRect interpolateFrame(NXRect from, NXRect to, NXFloat horizontal, NXFloat vertical) {
    return {std::lerp(from.minX(), to.minX(), horizontal), std::lerp(from.minY(), to.minY(), vertical),
            std::lerp(from.width(), to.width(), horizontal), std::lerp(from.height(), to.height(), vertical)};
}

class ModalZoomSnapshotLayer final : public CALayer {
public:
    ModalZoomSnapshotLayer(const std::shared_ptr<UIView>& source, const std::shared_ptr<UIView>& destination,
                           NXRect sourceFrame, NXRect alignmentFrame, NXRect collapsedFrame, NXRect expandedFrame,
                           NXPoint origin, NXFloat scale, NXFloat destinationRadius, bool opening)
        : _source(source), _destination(destination), _sourceFrame(sourceFrame), _alignmentFrame(alignmentFrame),
          _collapsedFrame(collapsedFrame), _expandedFrame(expandedFrame), _origin(origin), _scale(scale),
          _destinationRadius(destinationRadius), _progress(opening ? 0 : 1) {}

    bool isCaptured() const { return _sourceImage && _destinationImage; }
    bool didAttemptCapture() const { return _didCapture; }

    void setProgress(NXFloat progress) {
        _progress = progress;
        setNeedsDisplay();
    }

    void draw(SkCanvas* canvas) override {
        if (!_didCapture) {
            _didCapture = true;
            _sourceImage = capture(canvas, _source.lock());
            _destinationImage = capture(canvas, _destination.lock());
        }
        // Keep the available original snapshot visible even when the renderer
        // cannot allocate both surfaces.
        const NXFloat blend = std::clamp((_progress - .13f) / .48f, 0.f, 1.f);
        // A wide button has much more distance to grow along its short axis.
        // Hold that axis back during the opening so the snapshot retains its
        // shape while the card first lifts away from the source.
        const auto widthGrowth = _expandedFrame.width() / _collapsedFrame.width();
        const auto heightGrowth = _expandedFrame.height() / _collapsedFrame.height();
        const auto axisDifference = std::log(widthGrowth / heightGrowth) / 3;
        const auto horizontal = std::pow(_progress, 1 + std::clamp(axisDifference, 0.f, .8f));
        const auto vertical = std::pow(_progress, 1 + std::clamp(-axisDifference, 0.f, .8f));
        const auto sourceRect = interpolateFrame(_sourceFrame, _alignmentFrame, horizontal, vertical);
        const auto destinationRect = interpolateFrame(_collapsedFrame, _expandedFrame, horizontal, vertical);
        const auto scale = std::sqrt((sourceRect.width() / _sourceFrame.width()) *
                                     (sourceRect.height() / _sourceFrame.height()));
        const auto artworkSize = _sourceFrame.size * scale;
        const NXRect artwork{sourceRect.midX() - artworkSize.width / 2, sourceRect.midY() - artworkSize.height / 2,
                             artworkSize.width, artworkSize.height};
        const auto radius = std::min({destinationRect.width() / 2, destinationRect.height() / 2,
            std::lerp(std::min(_sourceFrame.width(), _sourceFrame.height()) / 2, _destinationRadius, _progress) *
                std::min(1.f, _progress * 12)});
        const auto carrier = SkRect::MakeXYWH(destinationRect.minX() - _origin.x, destinationRect.minY() - _origin.y,
                                             destinationRect.width(), destinationRect.height());
        SkAutoCanvasRestore clip(canvas, true);
        canvas->clipRRect(SkRRect::MakeRectXY(carrier, radius, radius), true);
        drawImage(canvas, _sourceImage, artwork, _destinationImage ? 1 - blend : 1);
        drawImage(canvas, _destinationImage, destinationRect, _sourceImage ? blend : 1);
    }

private:
    sk_sp<SkImage> capture(SkCanvas* canvas, const std::shared_ptr<UIView>& view) const {
        if (!view) return nullptr;
        const auto size = view->layer()->presentationOrSelf()->bounds().size;
        if (size.width <= 0 || size.height <= 0) return nullptr;
        const auto surface = canvas->makeSurface(SkImageInfo::MakeN32Premul(
            static_cast<int>(std::ceil(size.width * _scale)), static_cast<int>(std::ceil(size.height * _scale))));
        if (!surface) return nullptr;
        const auto captureCanvas = surface->getCanvas();
        captureCanvas->clear(SK_ColorTRANSPARENT);
        captureCanvas->scale(_scale, _scale);
        PresentationViewAccess::drawSnapshot(*view, captureCanvas);
        return surface->makeImageSnapshot();
    }

    void drawImage(SkCanvas* canvas, const sk_sp<SkImage>& image, NXRect frame, NXFloat alpha) const {
        if (!image || alpha <= 0) return;
        SkPaint paint;
        paint.setAlphaf(alpha);
        canvas->drawImageRect(image, SkRect::MakeXYWH(frame.minX() - _origin.x, frame.minY() - _origin.y,
                                                    frame.width(), frame.height()),
                              SkSamplingOptions(SkFilterMode::kLinear), &paint);
    }

    std::weak_ptr<UIView> _source, _destination;
    NXRect _sourceFrame, _alignmentFrame, _collapsedFrame, _expandedFrame;
    NXPoint _origin;
    NXFloat _scale;
    NXFloat _destinationRadius;
    NXFloat _progress;
    bool _didCapture = false;
    sk_sp<SkImage> _sourceImage, _destinationImage;
};

void animateModalSnapshotZoom(const std::shared_ptr<UIView>& source, const std::shared_ptr<UIView>& destination,
                              const std::shared_ptr<UIView>& container, NXRect sourceFrame, NXRect alignmentFrame,
                              NXRect collapsedFrame, NXRect expandedFrame, const std::shared_ptr<UIView>& scrim,
                              bool opening, ZoomCompletion completion) {
    const auto viewport = container->bounds();
    const auto traits = container->traitCollection();
    const auto scale = traits ? std::max(1.f, traits->displayScale()) : 1.f;
    auto corner = destination->layer()->cornerRadius();
    if (expandedFrame == viewport && corner == 0) {
        if (const auto context = SkiaCtx::main()) {
            const auto cornerRadii = context->windowCornerRadii();
            corner = *std::max_element(cornerRadii.begin(), cornerRadii.end());
        }
    }
    const auto layer = new_shared<ModalZoomSnapshotLayer>(source, destination, sourceFrame, alignmentFrame,
        collapsedFrame, expandedFrame, viewport.origin, scale, corner, opening);
    const auto overlay = new_shared<UIView>(viewport, layer);
    container->addSubview(overlay);
    PresentationViewAccess::suppressSnapshotOriginal(*destination, true);
    if (scrim) scrim->setAlpha(opening ? 0 : 1);

    const double duration = opening ? .49 : .38;
    const auto spring = [](double time) { return 1 - (1 + time * 18) * std::exp(-time * 18); };
    const auto link = std::make_shared<std::shared_ptr<CADisplayLink>>();
    const Timer requested;
    *link = std::make_shared<CADisplayLink>([=, start = std::optional<Timer>(), completion = std::move(completion)]() mutable {
        const Timer now;
        if (!start && layer->isCaptured()) start = now;
        if (start) {
            const auto time = std::clamp((now - *start) / 1000, 0., duration);
            const auto progress = static_cast<NXFloat>(spring(time) / spring(duration));
            layer->setProgress(opening ? progress : 1 - progress);
            if (scrim) scrim->setAlpha(opening ? progress : 1 - progress);
            if (time < duration) {
                CALayer::requestFramerate(120);
                return;
            }
        } else if (!layer->didAttemptCapture() && now - requested < 250) {
            CALayer::requestFramerate(120);
            return;
        }
        (*link)->invalidate();
        link->reset();
        overlay->removeFromSuperview();
        if (scrim) scrim->removeFromSuperview();
        PresentationViewAccess::suppressSnapshotOriginal(*destination, false);
        completion(true);
    });
    CALayer::requestFramerate(120);
}
} // namespace

bool animatePreferredZoom(const std::shared_ptr<UIViewController>& zoomed,
                          const std::shared_ptr<UIViewController>& sourceController,
                          const std::shared_ptr<UIView>& destination,
                          bool presenting, ZoomCompletion completion, bool modal) {
    const auto transition = zoomed->preferredTransition();
    if (!transition || !transition->sourceViewProvider() || !destination) return false;
    const auto source = transition->sourceViewProvider()({zoomed, sourceController});
    const auto container = destination->superview().lock();
    if (!source || !container || !source->window() || source->window() != destination->window() ||
        source == destination || source->isDescendantOf(destination) || destination->isDescendantOf(source)) return false;
    const auto& alignmentProvider = transition->zoomOptions().alignmentRectProvider;
    if (modal && !alignmentProvider && !transition->zoomOptions().dimmingColor &&
        animateAttachedGlassPresentation(zoomed, source, destination, presenting, completion)) return true;
    if (!modal && !alignmentProvider && !transition->zoomOptions().dimmingColor && glassAnimator &&
        glassAnimator(source, destination, presenting, completion)) return true;

    const auto resting = destination->transform();
    const auto opacity = destination->alpha();
    const auto from = boundsInView(*source, container);
    auto to = boundsInView(*destination, container);
    if (alignmentProvider) {
        const auto alignment = alignmentProvider({source, zoomed});
        const auto bounds = destination->bounds();
        if (!alignment.isNull() && alignment.origin.valid() && alignment.size.valid() &&
            alignment.width() > 0 && alignment.height() > 0 && bounds.width() > 0 && bounds.height() > 0) {
            const auto xScale = to.width() / bounds.width();
            const auto yScale = to.height() / bounds.height();
            to = {to.minX() + (alignment.minX() - bounds.minX()) * xScale,
                  to.minY() + (alignment.minY() - bounds.minY()) * yScale,
                  alignment.width() * xScale, alignment.height() * yScale};
        }
    }
    if (from.width() <= 0 || from.height() <= 0 || to.width() <= 0 || to.height() <= 0) return false;
    const auto restingFrame = boundsInView(*destination, container);
    const auto xScale = from.width() / to.width();
    const auto yScale = from.height() / to.height();
    const NXPoint translation{
        from.midX() - restingFrame.midX() - (to.midX() - restingFrame.midX()) * xScale,
        from.midY() - restingFrame.midY() - (to.midY() - restingFrame.midY()) * yScale
    };
    const auto dimming = transition->zoomOptions().dimmingColor;
    const auto scrim = dimming ? new_shared<UIView>(container->bounds()) : nullptr;
    if (scrim) {
        scrim->setUserInteractionEnabled(false);
        scrim->setBackgroundColor(dimming);
        container->insertSubviewBelow(scrim, destination);
    }
    if (modal) {
        auto surface = PresentationViewAccess::presentationGlassSurface(*source);
        if (!surface) surface = source;
        const auto visibility = std::make_shared<PresentationSourceVisibility>(*surface);
        if (presenting) PresentationViewAccess::setModalSourceVisibility(*zoomed, visibility);
        const NXRect collapsed{
            restingFrame.midX() + translation.x - restingFrame.width() * xScale / 2,
            restingFrame.midY() + translation.y - restingFrame.height() * yScale / 2,
            restingFrame.width() * xScale, restingFrame.height() * yScale
        };
        animateModalSnapshotZoom(source, destination, container, from, to, collapsed, restingFrame,
            scrim, presenting, [visibility, completion = std::move(completion)](bool finished) mutable {
                completion(finished);
            });
        return true;
    }

    const auto apply = [destination, resting, translation, xScale, yScale, opacity, scrim](NXFloat geometry) {
        const auto displacement = translation * (1 - geometry);
        const auto pose = NXAffineTransform::translationBy(displacement.x, displacement.y) *
            NXAffineTransform::scaleBy(std::lerp(xScale, 1.f, geometry), std::lerp(yScale, 1.f, geometry));
        destination->setTransform(pose * resting);
        destination->setAlpha(opacity * geometry);
        if (scrim) scrim->setAlpha(geometry);
    };
    const auto endpoint = presenting ? 1.f : 0.f;
    UIView::performWithoutAnimation([&] { apply(1 - endpoint); });
    UIView::animate(.5, 0,
        UIViewAnimationOptions(curveEaseOut | preferredFramesPerSecond120 | allowUserInteraction),
        [apply, endpoint] { apply(endpoint); },
        [apply, scrim, completion = std::move(completion)](bool finished) {
            if (scrim) scrim->removeFromSuperview();
            UIView::performWithoutAnimation([&] { apply(1); });
            completion(finished);
        });
    return true;
}

namespace {
class ZoomDismissPan final : public UIPanGestureRecognizer {
public:
    ZoomDismissPan(const std::shared_ptr<UIViewController>& controller,
                   std::function<bool(std::function<void()>)> dismiss)
        : _controller(controller), _dismiss(std::move(dismiss)) {
        setMaximumNumberOfTouches(1);
    }

    void touchesBegan(std::vector<std::shared_ptr<UITouch>> touches, std::shared_ptr<UIEvent> event) override {
        const auto root = view().lock();
        if (!root || touches.empty()) return;
        const auto touch = touches.front();
        _source = touch->locationIn(root);
        _atScrollEdge = true;
        for (auto hit = touch->view().lock(); hit && hit != root; hit = hit->superview().lock()) {
            if (std::dynamic_pointer_cast<UIControl>(hit)) {
                setState(UIGestureRecognizerState::failed);
                return;
            }
            if (const auto scroll = std::dynamic_pointer_cast<UIScrollView>(hit))
                _atScrollEdge = scroll->contentOffset().y <= -scroll->adjustedContentInset().top + 1;
        }
        _start = touch->absoluteLocation();
        UIPanGestureRecognizer::touchesBegan(std::move(touches), std::move(event));
    }

    void touchesMoved(std::vector<std::shared_ptr<UITouch>> touches, std::shared_ptr<UIEvent> event) override {
        const auto target = _controller.lock();
        if (!target || target->isBeingPresented() || target->isBeingDismissed()) {
            setState(UIGestureRecognizerState::failed);
            return;
        }
        if (!touches.empty() && state() == UIGestureRecognizerState::possible) {
            const auto travel = touches.front()->absoluteLocation() - _start;
            if (std::max(std::abs(travel.x), std::abs(travel.y)) >= 8) {
                const bool horizontal = std::abs(travel.x) > std::abs(travel.y);
                _horizontal = horizontal;
                const bool allowed = horizontal ? _source.x < 32 && travel.x > 0 : _atScrollEdge && travel.y > 0;
                const auto& transition = target->preferredTransition();
                const auto handler = transition ? transition->zoomOptions().interactiveDismissShouldBegin : nullptr;
                if (!(handler ? handler({_source, velocityIn(view().lock()), allowed}) : allowed)) {
                    setState(UIGestureRecognizerState::failed);
                    return;
                }
            }
        }
        UIPanGestureRecognizer::touchesMoved(std::move(touches), std::move(event));
    }

protected:
    void didChangeState() override {
        const auto root = view().lock();
        if (!root) return;
        const auto current = state();
        if (current == UIGestureRecognizerState::began) {
            _resting = root->transform();
            _tracking = true;
        }
        if (!_tracking) return;
        const auto offset = translationInView(root->superview().lock());
        const auto distance = std::max(0.f, _horizontal ? offset.x : offset.y);
        const auto dimension = _horizontal ? root->bounds().width() : root->bounds().height();
        const auto progress = distance / std::max(1.f, dimension);
        if (current == UIGestureRecognizerState::began || current == UIGestureRecognizerState::changed) {
            const auto scale = 1 - std::min(progress * .38f, .20f);
            root->setTransform(NXAffineTransform::translationBy(_horizontal ? distance * .7f : offset.x * .25f,
                                                                _horizontal ? offset.y * .25f : distance * .7f) *
                               NXAffineTransform::scaleBy(scale, scale) * _resting);
            return;
        }
        _tracking = false;
        const auto velocity = velocityIn(root->superview().lock());
        const auto speed = _horizontal ? velocity.x : velocity.y;
        auto restore = [root, resting = _resting] { root->setTransform(resting); };
        if (current == UIGestureRecognizerState::ended && (progress > .23f || (distance > 35 && speed > 700)) &&
            _dismiss(restore)) return;
        UIView::animate(.35, 0, .84, 0,
                        UIViewAnimationOptions(beginFromCurrentState | allowUserInteraction | preferredFramesPerSecond120),
                        std::move(restore));
    }

private:
    std::weak_ptr<UIViewController> _controller;
    std::function<bool(std::function<void()>)> _dismiss;
    NXAffineTransform _resting;
    NXPoint _source, _start;
    bool _atScrollEdge = false, _horizontal = false, _tracking = false;
};
} // namespace

std::shared_ptr<UIGestureRecognizer> makeZoomDismissGesture(
    const std::shared_ptr<UIViewController>& controller,
    std::function<bool(std::function<void()>)> requestDismissal) {
    return new_shared<ZoomDismissPan>(controller, std::move(requestDismissal));
}

}
