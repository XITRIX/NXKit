#pragma once

#include <UIViewControllerTransitioning.h>

namespace NXKit::Internal {

using ZoomCompletion = std::function<void(bool)>;
using GlassZoomAnimator = bool (*)(const std::shared_ptr<UIView>& source,
                                   const std::shared_ptr<UIView>& destination,
                                   bool presenting, ZoomCompletion completion);

// Component kits can animate their material without a Core dependency on it.
void setGlassZoomAnimator(GlassZoomAnimator animator);
bool animatePreferredZoom(const std::shared_ptr<UIViewController>& zoomed,
                          const std::shared_ptr<UIViewController>& sourceController,
                          const std::shared_ptr<UIView>& destination,
                          bool presenting, ZoomCompletion completion);

NXRect boundsInView(const UIView& source, const std::shared_ptr<UIView>& container);
NXAffineTransform morphTransform(NXRect restingFrame, NXRect visualFrame);

}
