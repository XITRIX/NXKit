#pragma once

#include <UIViewControllerTransitioning.h>

namespace NXKit { class UIGestureRecognizer; }

namespace NXKit::Internal {

using ZoomCompletion = std::function<void(bool)>;
using GlassZoomAnimator = bool (*)(const std::shared_ptr<UIView>& source,
                                   const std::shared_ptr<UIView>& destination,
                                   bool presenting, ZoomCompletion completion);
using GlassControllerAnimator = bool (*)(const std::shared_ptr<UIView>& source,
                                         const std::shared_ptr<UIView>& destination,
                                         bool presenting, bool anchoredPopover, ZoomCompletion completion);

// Component kits can animate their material without a Core dependency on it.
void setGlassZoomAnimator(GlassZoomAnimator animator);
void setGlassControllerAnimator(GlassControllerAnimator animator);
bool animateAttachedGlassPresentation(const std::shared_ptr<UIViewController>& presented,
                                      const std::shared_ptr<UIView>& source,
                                      const std::shared_ptr<UIView>& destination,
                                      bool presenting, ZoomCompletion completion);
bool animatePreferredZoom(const std::shared_ptr<UIViewController>& zoomed,
                          const std::shared_ptr<UIViewController>& sourceController,
                          const std::shared_ptr<UIView>& destination,
                          bool presenting, ZoomCompletion completion, bool modal = false);
std::shared_ptr<UIGestureRecognizer> makeZoomDismissGesture(
    const std::shared_ptr<UIViewController>& controller,
    std::function<bool(std::function<void()>)> requestDismissal);

NXRect boundsInView(const UIView& source, const std::shared_ptr<UIView>& container);
NXRect modelBoundsInView(const UIView& source, const std::shared_ptr<UIView>& container);
NXRect presentationRectInView(NXRect rect, const UIView& source, const std::shared_ptr<UIView>& container);
NXAffineTransform morphTransform(NXRect restingFrame, NXRect visualFrame);

}
