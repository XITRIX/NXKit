#include <UIApplicationMain.h>
#include <UIApplication.h>
#include <Timer.h>
// #include <UIRenderer.h>
#include <tools/SharedBase.hpp>
#include <DispatchQueue.h>
#include <SkiaCtx.h>
#include "RenderPerformance.hpp"
#include <cstdlib>
#include <string_view>

namespace NXKit {

// Shared by the outer loop and native live-resize exposes. This path never
// polls events, runs dispatch callbacks or sleeps, avoiding recursive pumps.
void renderApplicationFrame() {
    static thread_local bool rendering = false;
    if (rendering || !UIApplication::shared || UIApplication::shared->isQuitRequested() || !SkiaCtx::_main) return;
    const auto keyWindow = UIApplication::shared->keyWindow.lock();
    if (!keyWindow) {
#if defined(PLATFORM_IOS)
        SkiaCtx::_main->setOverlayInsets({});
#endif
        return;
    }
    rendering = true;
    struct Restore { bool& value; ~Restore() { value = false; } } restore{rendering};
    Internal::RenderFrameMeasurement measurement;
    SkiaCtx::_main->prepareFrame();
    // Move to UIRenderer
    NXSize size = SkiaCtx::_main->getSize();
    const NXRect windowFrame{NXPoint::zero, size};
    if (keyWindow->frame() != windowFrame) keyWindow->setFrame(windowFrame);

    const auto scale = SkiaCtx::_main->getScaleFactor();
    // Poll even when geometry is unchanged: UIKit can change size classes at
    // the same bounds after rotation, multitasking, or an environment change.
    keyWindow->updateTraitsFromPlatform();

    const Timer frameTime;
    UIView::animateIfNeeded(frameTime);
    static const bool continuous = [] {
        const auto enabled = [](const char* name) {
            const auto value = std::getenv(name);
            return value && std::string_view(value) == "1";
        };
        return enabled("NXKIT_CONTINUOUS_RENDERING") || enabled("NXKIT_UNCAPPED");
    }();
    const bool updateViewTree = continuous || CALayer::layerTreeIsDirty || UIView::_viewTreeNeedsUpdate;
    if (updateViewTree) {
        // Clear before callbacks: a later/sibling invalidation during the walk
        // must remain scheduled for the following frame, including hidden views.
        UIView::_viewTreeNeedsUpdate = false;
        Internal::RenderPerformanceScope timer(Internal::RenderPerformance::current ? &Internal::RenderPerformance::current->layoutMs : nullptr);
        keyWindow->layoutTreeIfNeeded(false);
        // Layout can resize/reposition an animating layer after its first
        // presentation snapshot. Refresh with the same timestamp so properties
        // not animated by that layer do not retain the previous frame's size.
        UIView::animateIfNeeded(frameTime);
        keyWindow->displayTreeIfNeeded();
    }

#if defined(PLATFORM_IOS)
    if (updateViewTree || CALayer::layerTreeIsDirty || keyWindow->_overlayInsetsNeedUpdate) {
        keyWindow->_overlayInsetsNeedUpdate = false;
        keyWindow->_lastOverlayInsets = keyWindow->overlayInsets();
    }
    SkiaCtx::_main->setOverlayInsets(keyWindow->_lastOverlayInsets);
#endif

    // Environment polling and animation delivery still run while idle. Avoid
    // acquiring a drawable or submitting GPU work when the retained tree is
    // unchanged; the platform keeps displaying its last presented frame.
    SkiaCtx::_main->setTargetFrameRate(UIView::maximumAnimationFrameRate());
    if (!continuous && !CALayer::layerTreeIsDirty) {
        SkiaCtx::_main->cleanupGpuCacheIfIdle();
        return;
    }

    sk_sp<SkSurface> surface;
    {
        Internal::RenderPerformanceScope timer(Internal::RenderPerformance::current ? &Internal::RenderPerformance::current->acquireMs : nullptr);
        surface = SkiaCtx::_main->getBackbufferSurface();
    }
    if (!surface) {
        CALayer::layerTreeIsDirty = true;
        return;
    }

    CALayer::layerTreeIsDirty = false;

    const auto canvas = surface->getCanvas();
    canvas->clear(SK_ColorTRANSPARENT);

    canvas->save();
    canvas->scale(scale, scale);

    UITraitCollection::setCurrent(keyWindow->traitCollection());
    {
        Internal::RenderPerformanceScope timer(Internal::RenderPerformance::current ? &Internal::RenderPerformance::current->renderMs : nullptr);
        keyWindow->layer()->presentationOrSelf()->skiaRender(canvas);
    }
    canvas->restore();

    {
        Internal::RenderPerformanceScope timer(Internal::RenderPerformance::current ? &Internal::RenderPerformance::current->submitMs : nullptr);
        SkiaCtx::_main->flushAndSubmit(surface);
        SkiaCtx::_main->swapBuffers();
        if (Internal::RenderPerformance::current) Internal::RenderPerformance::current->presented = true;
    }
}

bool applicationRunLoop() {
    CALayer::maxFramerateRequired = 0;
    if (!SkiaCtx::_main->_immediateResizeFrame) {
        SkiaCtx::_main->_immediateResizeFrame = [] {
            CALayer::layerTreeIsDirty = true;
            renderApplicationFrame();
        };
    }
    UIApplication::shared->handleEventsIfNeeded();
    if (UIApplication::shared->isQuitRequested()) return false;
    SkiaCtx::_main->pollBackdropReads();
    DispatchQueue::main()->performAll();
    // Drain input/dispatch work on an early event wake, but keep the original
    // frame deadline. Touch bursts must not turn a paced loop into uncapped
    // submissions and an ever older queue of scroll positions.
    SkiaCtx::_main->setTargetFrameRate(UIView::maximumAnimationFrameRate());
    if (SkiaCtx::_main->beginScheduledFrame()) renderApplicationFrame();
    SkiaCtx::_main->sleepForNextFrame();
    return true;
}

void setupRenderAndRunLoop() {

}

int UIApplicationMain(const std::shared_ptr<UIApplicationDelegate>& appDelegate) {
    UIApplication::shared = new_shared<UIApplication>();
    SkiaCtx::_main = MakeSkiaCtx();

    UIApplication::shared->delegate = appDelegate;
    UIApplication::shared->startHandlingLifecycleEvents();

    appDelegate->applicationNeedsXIBRegistration(UIApplication::shared.get());
    if (!appDelegate->applicationDidFinishLaunchingWithOptions(UIApplication::shared.get(), {})) {
        return -1;
    }

    while(SkiaCtx::_main->platformRunLoop([]() { return applicationRunLoop(); })) {}

    appDelegate->applicationWillTerminate(UIApplication::shared.get());
    auto animatedLayers = UIView::layersWithAnimations;
    for (const auto& layer : animatedLayers) {
        layer->removeAllAnimations();
    }

    if (auto window = appDelegate->window) {
        window->setRootViewController(nullptr);
    }

    appDelegate->window = nullptr;
    UIApplication::shared->delegate = nullptr;
    UIApplication::shared->keyWindow.reset();
    UIApplication::shared = nullptr;
    SkiaCtx::_main = nullptr;
    
    return 0;
}

}
