#include "platforms/FramePacingInternal.hpp"
#include "../AppleSystemFont.hpp"
#include "../AppleGlassPreference.hpp"
#include "../MetalPipelineCache.hpp"
#include "IOSWindowGeometry.hpp"
#include "IOSFrameDiagnostics.hpp"
#include "../../../RenderPerformance.hpp"
#include <CALayer.h>
#include <platforms/ios/SkiaCtx_ios.h>

#include "include/core/SkColorSpace.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkString.h"
#include <include/core/SkGraphics.h>
#include "include/gpu/graphite/BackendTexture.h"
#include "include/gpu/graphite/Context.h"
#include "include/gpu/graphite/ContextOptions.h"
#include "include/gpu/graphite/Recorder.h"
#include "include/gpu/graphite/Surface.h"
#include "include/gpu/graphite/mtl/MtlBackendContext.h"
#include "include/gpu/graphite/mtl/MtlGraphiteTypes_cpp.h"

#include "include/ports/SkFontMgr_mac_ct.h"

#include <Metal/Metal.h>
#include <QuartzCore/CAMetalLayer.h>
#include <QuartzCore/CAMetalDisplayLink.h>
#include <QuartzCore/CATransaction.h>
#include <QuartzCore/CAMediaTiming.h>
#include <TargetConditionals.h>
#include <SDL3/SDL_metal.h>
#include <UIKit/UIKit.h>
#undef IBOutlet
#include <UIApplication.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <string_view>

using namespace NXKit;

API_AVAILABLE(ios(17.0))
@interface NXKitMetalDisplayLinkDelegate : NSObject<CAMetalDisplayLinkDelegate> {
@public
    std::function<void(CFTypeRef)> callback;
}
@end

@implementation NXKitMetalDisplayLinkDelegate
- (void)metalDisplayLink:(CAMetalDisplayLink*)link needsUpdate:(CAMetalDisplayLinkUpdate*)update {
    callback((__bridge CFTypeRef)update.drawable);
}
@end

namespace NXKit::Internal {
struct IOSRotationPresentations {
    std::atomic_uint pending{0};
    std::atomic<double> latency{0};
};
}

namespace {
constexpr double postRotationScrollWindow = .750;

#if __has_feature(objc_arc)
#define NX_OBJC_BRIDGE(type, value) ((__bridge type)(value))
#define NX_OBJC_BRIDGE_RETAIN(value) CFBridgingRetain(value)
#else
#define NX_OBJC_BRIDGE(type, value) ((type)(value))
#define NX_OBJC_BRIDGE_RETAIN(value) ((CFTypeRef)(value))
#endif

::UIWindow *currentWindow(SDL_Window *window) {
    if (window == nullptr) {
        return nil;
    }

    auto properties = SDL_GetWindowProperties(window);
    return NX_OBJC_BRIDGE(
        ::UIWindow *,
        SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER, nullptr)
    );
}

void configureMetalLayer(CAMetalLayer* layer, id<MTLDevice> device) {
    if (layer == nil || device == nil) {
        return;
    }

    if (layer.device != device) layer.device = device;
    if (layer.pixelFormat != MTLPixelFormatBGRA8Unorm) layer.pixelFormat = MTLPixelFormatBGRA8Unorm;
    if (layer.framebufferOnly) layer.framebufferOnly = NO;
    if (![layer.contentsGravity isEqualToString:kCAGravityResize]) layer.contentsGravity = kCAGravityResize;
}

}

SkiaCtx_ios::SkiaCtx_ios(): SkiaCtx_sdlBase() {
    SkGraphics::Init();
    _windowGeometry = std::make_unique<Internal::IOSWindowGeometry>(
        (__bridge void*)currentWindow(window),
        [this] {
            _displayFramePending = false;
            _rotationDrawableSize = _windowGeometry->transitionDrawableSize();
            _rotationHandoffTime = 0;
            _rotationScrollDeadline = 0;
            _lastRotationSampleTime = 0;
#if !TARGET_OS_SIMULATOR
            _rotationPresentations = std::make_shared<Internal::IOSRotationPresentations>();
#endif
            setTargetFrameRate(screenFrameRate());
        },
        [this](double targetTimestamp) { displayTick(targetTimestamp); },
        [](const Internal::IOSWindowTransition& transition) {
            if (Internal::iosRotationDiagnosticsEnabled())
                Internal::observeIOSRotationStart(transition.start, transition.duration,
                    transition.source.width, transition.source.height,
                    transition.destination.width, transition.destination.height);
        });
    prepareFrame();
    initContext();
    if (window) _watchesWindowGeometry = SDL_AddEventWatch(watchWindowGeometry, this);

    fontMgr = SkFontMgr_New_CoreText(nullptr);
#if TARGET_OS_SIMULATOR
    // Load the simulator's CJK fallback cascades before the first mixed-script
    // label needs to resolve them in layout. CoreText still chooses each font.
    const auto style = SkFontStyle::Normal();
    SkString family;
    if (const auto face = Internal::appleSystemTypeface(style, 17))
        face->getFamilyName(&family);
    const auto fonts = fontMgr;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
        @autoreleasepool {
            for (SkUnichar character : {U'漢', U'あ', U'한'})
                fonts->matchFamilyStyleCharacter(family.isEmpty() ? nullptr : family.c_str(),
                                                 style, nullptr, 0, character);
        }
    });
#endif
}

SkiaCtx_ios::~SkiaCtx_ios() {
    if (_watchesWindowGeometry) SDL_RemoveEventWatch(watchWindowGeometry, this);
    _windowGeometry.reset();
    destroyContext();
}

void SkiaCtx_ios::initContext() {
    _size = getSize();

    auto metalDevice = MTLCreateSystemDefaultDevice();
    if (metalDevice == nil) {
        NSLog(@"Failed to create Metal device");
        return;
    }

    device.reset(NX_OBJC_BRIDGE_RETAIN(metalDevice));

    auto commandQueue = [metalDevice newCommandQueue];
    if (commandQueue == nil) {
        NSLog(@"Failed to create Metal command queue");
        device.reset();
        return;
    }

    queue.reset(NX_OBJC_BRIDGE_RETAIN(commandQueue));

    configureMetalLayer(NX_OBJC_BRIDGE(CAMetalLayer*, metalLayer()), metalDevice);

    skgpu::graphite::MtlBackendContext backendContext = {};
    backendContext.fDevice.retain(device.get());
    backendContext.fQueue.reset(Internal::makeIOSDiagnosticQueue(queue.get()));

    skgpu::graphite::ContextOptions options;
    options.fRequireOrderedRecordings = true;
    // Device profiling control: compare Graphite's raster path antialiasing
    // with its default hardware MSAA. Normal app behavior is unchanged.
    if(const auto value=std::getenv("NXKIT_RASTER_PATHS");value&&std::string_view(value)=="1")
        options.fInternalMultisampleCount=skgpu::graphite::SampleCount::k1;
    _pipelineCache=std::make_shared<Internal::MetalPipelineCache>(device.get());
    backendContext.fPipelineCache=_pipelineCache;
    _pipelineCache->configure(backendContext,options);
    context = skgpu::graphite::ContextFactory::MakeMetal(backendContext, options);
    if (!context) {
        NSLog(@"Failed to create Graphite Metal context");
        queue.reset();
        device.reset();
        return;
    }

    recorder = createGraphiteRecorder(context.get());
    if (!recorder) {
        NSLog(@"Failed to create Graphite recorder");
        context.reset();
        queue.reset();
        device.reset();
    }
}

void SkiaCtx_ios::destroyContext() {
    stopMetalDisplayLink();
    surface = nullptr;
    drawable.reset();
    _lastPresentation.reset();
    _previousPresentation.reset();

    finishGraphiteWork(context.get(), recorder.get());
    if (recorder) {
        recorder->freeGpuResources();
    }
    // Recorder owns the client image provider. Let Recorder's destructor first
    // abandon its tracked devices and then release the promoted-image cache
    // while its resource provider and the Graphite context are still alive.
    recorder.reset();
    if (context) {
        context->freeGpuResources();
    }
    context.reset();

    _pipelineCache.reset();

    if (auto layer = NX_OBJC_BRIDGE(CAMetalLayer*, metalLayer())) {
        layer.device = nil;
    }

    queue.reset();
    device.reset();
}

void SkiaCtx_ios::makeMetalDisplayLink() {
    if (@available(iOS 17.0, *)) {
        auto layer = NX_OBJC_BRIDGE(CAMetalLayer*, metalLayer());
        if (!context || !layer) return;
        auto link = [[CAMetalDisplayLink alloc] initWithMetalLayer:layer];
        auto delegate = [NXKitMetalDisplayLinkDelegate new];
        delegate->callback = [this](CFTypeRef frameDrawable) {
            metalDisplayTick(frameDrawable);
        };
        link.delegate = delegate;
        link.paused = YES;
        link.preferredFrameLatency = 2;
        [link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
        _metalDisplayLink.reset(NX_OBJC_BRIDGE_RETAIN(link));
        _metalDisplayLinkDelegate.reset(NX_OBJC_BRIDGE_RETAIN(delegate));
    }
}

void SkiaCtx_ios::stopMetalDisplayLink() {
    if (@available(iOS 17.0, *)) {
        auto link = NX_OBJC_BRIDGE(CAMetalDisplayLink*, _metalDisplayLink.get());
        [link invalidate];
    }
    _scheduledDrawable.reset();
    _metalDisplayLink.reset();
    _metalDisplayLinkDelegate.reset();
}

void SkiaCtx_ios::metalDisplayTick(CFTypeRef frameDrawable) {
    if (_metalFrameRate <= 0 || !frameDrawable) return;
    _scheduledDrawable.reset(CFRetain(frameDrawable));
    _displayFramePending = true;
    if (_waitingForDisplayTick) CFRunLoopStop(CFRunLoopGetCurrent());
}

void SkiaCtx_ios::prepareFrame() {
    if (!_frameGeometry) _frameGeometry = std::make_unique<Internal::IOSWindowFrame>();
    auto frame = _windowGeometry->sample(_rotationSampleTime);
    if (frame.resize) frame.resize->destination = frame.resize->destination * _extraScaleFactor;
    if (*_frameGeometry == frame) return;
    *_frameGeometry = frame;
    invalidateGeometryFrame();
}

const Internal::WindowResize* SkiaCtx_ios::windowResize() const {
    return _frameGeometry && _frameGeometry->resize ? &*_frameGeometry->resize : nullptr;
}

void SkiaCtx_ios::invalidateGeometryFrame() {
    if (_rotationSampleTime == 0) _geometryUpdatePending = true;
    if (const auto app = NXKit::UIApplication::shared)
        if (const auto keyWindow = app->keyWindow.lock()) keyWindow->layer()->setNeedsDisplay();
}

bool SDLCALL SkiaCtx_ios::watchWindowGeometry(void* userdata, SDL_Event* event) {
    if (event->type != SDL_EVENT_DID_ENTER_BACKGROUND &&
        event->type != SDL_EVENT_DID_ENTER_FOREGROUND) return true;
    if (![NSThread isMainThread]) return true;
    auto& renderer = *static_cast<SkiaCtx_ios*>(userdata);
    renderer._windowGeometry->cancelTransition();
    renderer._rotationDrawableSize = {};
    renderer._rotationHandoffTime = 0;
    renderer._rotationScrollDeadline = 0;
    renderer._rotationPresentations.reset();
    renderer._previousPresentation.reset();
    if (renderer._metalDisplayLink) {
        renderer.stopMetalDisplayLink();
        renderer._metalFrameRate = 0;
        renderer._nativeFrameRate = 0;
    }
    if (event->type == SDL_EVENT_DID_ENTER_BACKGROUND) {
        renderer._frameGeometry->foreground = false;
        renderer.setTargetFrameRate(0);
    } else {
        // The run loop can be suspended before it samples the background state.
        renderer.invalidateGeometryFrame();
    }
    return true;
}

NXSize SkiaCtx_ios::getSize() {
    if (_frameGeometry && _frameGeometry->width > 0 && _frameGeometry->height > 0)
        return {_frameGeometry->width * _extraScaleFactor, _frameGeometry->height * _extraScaleFactor};
    return SkiaCtx_sdlBase::getSize() * _extraScaleFactor;
}

float SkiaCtx_ios::getScaleFactor() {
    // SDL's window and drawable size events can arrive independently.
    if (_frameGeometry) return _frameGeometry->scale / _extraScaleFactor;
    return SkiaCtx_sdlBase::getScaleFactor() / _extraScaleFactor;
}

int SkiaCtx_ios::screenFrameRate() {
    return _windowGeometry ? _windowGeometry->maximumFrameRate() : SkiaCtx_sdlBase::screenFrameRate();
}

NXFloat SkiaCtx_ios::getGlassTintAmount() {
    return Internal::appleGlassTintAmount().value_or(UITraitCollection::defaultGlassTintAmount);
}

NXKit::UIUserInterfaceStyle SkiaCtx_ios::getThemeMode() {
    auto uiWindow = currentWindow(window);
    if (uiWindow.traitCollection.userInterfaceStyle == UIUserInterfaceStyleDark) {
        return NXKit::UIUserInterfaceStyle::dark;
    } else {
        return NXKit::UIUserInterfaceStyle::light;
    }
}

NXKit::UIAccessibilityContrast SkiaCtx_ios::getAccessibilityContrast() {
    auto uiWindow = currentWindow(window);
    auto traits = uiWindow.rootViewController.traitCollection ?: uiWindow.traitCollection;
    const bool high = traits ? traits.accessibilityContrast == UIAccessibilityContrastHigh
                             : UIAccessibilityDarkerSystemColorsEnabled();
    return high ? NXKit::UIAccessibilityContrast::high : NXKit::UIAccessibilityContrast::normal;
}

std::pair<NXKit::UIUserInterfaceSizeClass, NXKit::UIUserInterfaceSizeClass> SkiaCtx_ios::getSizeClasses() {
    auto uiWindow = currentWindow(window);
    if (uiWindow == nil) return SkiaCtx::getSizeClasses();
    // UIKit owns device-, orientation-, and multitasking-specific rules. Read
    // them from the SDL window's root environment, without rescaling points.
    auto traits = uiWindow.rootViewController.traitCollection ?: uiWindow.traitCollection;
    const auto convert = [](::UIUserInterfaceSizeClass value) {
        switch (value) {
            case UIUserInterfaceSizeClassCompact: return NXKit::UIUserInterfaceSizeClass::compact;
            case UIUserInterfaceSizeClassRegular: return NXKit::UIUserInterfaceSizeClass::regular;
            default: return NXKit::UIUserInterfaceSizeClass::unspecified;
        }
    };
    return {convert(traits.horizontalSizeClass), convert(traits.verticalSizeClass)};
}

NXKit::UIEdgeInsets SkiaCtx_ios::deviceSafeAreaInsets() {
    return _frameGeometry ? NXKit::UIEdgeInsets{_frameGeometry->top, _frameGeometry->left, _frameGeometry->bottom, _frameGeometry->right} : NXKit::UIEdgeInsets{};
}

void SkiaCtx_ios::setOverlayInsets(const NXKit::UIEdgeInsets& insets) {
    if (!_windowGeometry) return;
    const auto scale = std::isfinite(_extraScaleFactor) && _extraScaleFactor > 0 ? _extraScaleFactor : 1;
    _windowGeometry->setOverlayInsets({insets.top / scale, insets.left / scale,
        insets.bottom / scale, insets.right / scale});
}

sk_sp<SkSurface> SkiaCtx_ios::getBackbufferSurface() {
    if (!context) {
        return nullptr;
    }

    auto layer = NX_OBJC_BRIDGE(CAMetalLayer*, metalLayer());
    if (layer == nil) {
        return nullptr;
    }

    configureMetalLayer(layer, NX_OBJC_BRIDGE(id<MTLDevice>, device.get()));

    const auto size = getSize() / _extraScaleFactor;
    const auto scale = getScaleFactor() * _extraScaleFactor;
    const bool liveResize = _rotationSampleTime > 0 && _rotationDrawableSize.width > 0;
    const auto pixelSize = liveResize ? _rotationDrawableSize : size * scale;
    const int drawableWidth = int(std::lround(pixelSize.width));
    const int drawableHeight = int(std::lround(pixelSize.height));
    if (drawableWidth <= 0 || drawableHeight <= 0) return nullptr;

    const bool measureDrawable = _rotationSampleTime > 0 && Internal::iosRotationDiagnosticsEnabled();
    // Let layout overlap presentation. Check the pool after layout so a slot
    // that became free during the CPU work can be used without a blocked acquire.
    if (liveResize && _rotationPresentations && _rotationPresentations->pending.load() >= 2) {
        if (measureDrawable)
            Internal::observeIOSRotationDrawable(0, "pool-busy", drawableWidth, drawableHeight, 0, 0,
                                                size.width, size.height, _rotationSampleTime);
        return nullptr;
    }

    // Keep the drawable pool at one size while the native view animates its
    // bounds. Reconfiguring the pool can drop drawables already queued for display.
    const auto drawableSize = CGSizeMake(drawableWidth, drawableHeight);
    if (layer.contentsScale != scale || !CGSizeEqualToSize(layer.drawableSize, drawableSize)) {
        [CATransaction begin];
        [CATransaction setDisableActions:YES];
        if (layer.contentsScale != scale) layer.contentsScale = scale;
        if (!CGSizeEqualToSize(layer.drawableSize, drawableSize)) layer.drawableSize = drawableSize;
        [CATransaction commit];
    }
    _size = size;

    const auto acquisitionStart = measureDrawable ? CACurrentMediaTime() : 0.;
    // A layer with an attached Metal display link acquires through its delegate.
    auto scheduledDrawable = std::move(_scheduledDrawable);
    auto currentDrawable = _metalDisplayLink
        ? NX_OBJC_BRIDGE(id<CAMetalDrawable>, scheduledDrawable.get()) : [layer nextDrawable];
    const auto acquisitionMs = measureDrawable ? 1000 * (CACurrentMediaTime() - acquisitionStart) : 0.;
    const auto width = int(currentDrawable.texture.width);
    const auto height = int(currentDrawable.texture.height);
    const bool matches = currentDrawable && width == drawableWidth && height == drawableHeight;
    if (measureDrawable)
        Internal::observeIOSRotationDrawable(acquisitionMs,
            matches ? "acquired" : (currentDrawable ? "size-mismatch" : "nil"),
            drawableWidth, drawableHeight, width, height, size.width, size.height, _rotationSampleTime);
    if (!matches) return nullptr;

    drawable.reset(CFRetain((__bridge CFTypeRef)currentDrawable));
    Internal::observeIOSDrawable(drawable.get());

    auto backendTexture = skgpu::graphite::BackendTextures::MakeMetal(
            SkISize::Make(int(currentDrawable.texture.width), int(currentDrawable.texture.height)),
            (__bridge CFTypeRef)currentDrawable.texture);
    SkSurfaceProps props(0, kUnknown_SkPixelGeometry, 0, 1);
    surface = SkSurfaces::WrapBackendTexture(recorder.get(),
                                             backendTexture,
                                             nullptr,
                                             &props,
                                             nullptr,
                                             nullptr,
                                             "NXKit iOS backbuffer");

    if (surface && liveResize) {
        // CAMetalLayer maps this full texture to the live native view bounds.
        // Lay out in NXKit points and map that frame onto the texture so the
        // compositor's inverse stretch preserves the intermediate geometry.
        surface->getCanvas()->scale(drawableWidth / (size.width * scale),
                                    drawableHeight / (size.height * scale));
    } else if (!surface) {
        drawable.reset();
    }
    
    return surface;
}

void SkiaCtx_ios::swapBuffers() {
    if (!queue || !drawable) {
        return;
    }

    auto commandQueue = NX_OBJC_BRIDGE(id<MTLCommandQueue>, queue.get());
    auto currentDrawable = NX_OBJC_BRIDGE(id<CAMetalDrawable>, drawable.get());
    id<MTLCommandBuffer> commandBuffer = [commandQueue commandBuffer];
    commandBuffer.label = @"Present";
    if (_rotationSampleTime > 0) {
#if !TARGET_OS_SIMULATOR
        if (const auto presentations = _rotationPresentations) {
            ++presentations->pending;
            const auto retired = std::make_shared<std::atomic_flag>();
            const auto retire = [presentations, retired, callbackTime = _rotationCallbackTime](double presentedTime) {
                if (retired->test_and_set()) return;
                if (presentedTime > callbackTime) {
                    // Track the observed CPU + GPU + compositor delay for the
                    // next layout sample without holding any ready drawable.
                    const auto previous = presentations->latency.load();
                    const auto elapsed = presentedTime - callbackTime;
                    presentations->latency = previous > 0 ? std::lerp(previous, elapsed, .25) : elapsed;
                }
                --presentations->pending;
            };
            [currentDrawable addPresentedHandler:^(id<MTLDrawable> drawable) { retire(drawable.presentedTime); }];
            [commandBuffer addCompletedHandler:^(id<MTLCommandBuffer> completed) {
                if (completed.status == MTLCommandBufferStatusError) retire(0);
            }];
        }
#endif
        _rotationHandoffTime = CACurrentMediaTime() + _windowGeometry->displayInterval();
        _previousPresentation = std::move(_lastPresentation);
    } else {
        _previousPresentation.reset();
    }
    [commandBuffer presentDrawable:currentDrawable];
    [commandBuffer commit];
    // commandBuffer is autoreleased in manual reference-counting builds.
    _lastPresentation.retain(NX_OBJC_BRIDGE(CFTypeRef, commandBuffer));
    if(const auto metrics=Internal::RenderPerformance::current;metrics&&_pipelineCache) {
        const auto now=CACurrentMediaTime();
        if(now-_diagnosticMemoryTime>=5) {
            _diagnosticMemoryTime=now;
            _diagnosticMemory={NX_OBJC_BRIDGE(id<MTLDevice>,device.get()).currentAllocatedSize,
                context->currentBudgetedBytes()+recorder->currentBudgetedBytes(),
                context->currentPurgeableBytes()+recorder->currentPurgeableBytes()};
        }
        metrics->metalAllocatedBytes=_diagnosticMemory[0];
        metrics->graphiteBudgetedBytes=_diagnosticMemory[1];
        metrics->graphitePurgeableBytes=_diagnosticMemory[2];
        metrics->memorySampleTime=_diagnosticMemoryTime;
        const auto stats=_pipelineCache->statistics();
        metrics->metalLibraryCompiles=stats.libraryCompiles;
        metrics->metalPipelineCompiles=stats.pipelineCompiles;
        metrics->metalArchiveHits=stats.archiveHits;
        Internal::observeIOSPipelineFailures(stats.failures);
    }

    surface = nullptr;
    drawable.reset();
}

bool SkiaCtx_ios::platformRunLoop(std::function<bool()> loop) {
    @autoreleasepool {
        currentRunLoopStartTimer = Timer();
        return loop();
    }
}

void SkiaCtx_ios::setTargetFrameRate(int frameRate) {
    const auto displayRate = screenFrameRate();
    const bool rotating = _windowGeometry->hasTransition();
    const auto rate = rotating ? displayRate : std::min(frameRate, displayRate);
    SkiaCtx::setTargetFrameRate(rate);
    // Pause the native link for idle frames so it releases its refresh request.
    const auto nativeRate = _frameGeometry->foreground && (rotating || rate > 30) ? rate : 0;
    int metalRate = 0;
    // A new native-size pool can block the main thread during the first
    // scroll. Keep a single pacing source throughout that interaction.
    if (!rotating && displayRate > 60 && nativeRate > 30 && !Internal::framePacingIsUncapped()) {
        if (@available(iOS 17.0, *)) {
            const auto deadline = std::exchange(_rotationScrollDeadline, 0.);
            if (_metalFrameRate > 0 || (deadline > 0 && CACurrentMediaTime() < deadline))
                metalRate = nativeRate;
        }
    }
    if (nativeRate == _nativeFrameRate && metalRate == _metalFrameRate) return;
    if (metalRate > 0) {
        if (!_metalDisplayLink) makeMetalDisplayLink();
        if (@available(iOS 17.0, *)) {
            auto link = NX_OBJC_BRIDGE(CAMetalDisplayLink*, _metalDisplayLink.get());
            if (link) {
                link.preferredFrameRateRange = CAFrameRateRangeMake(metalRate, metalRate, metalRate);
                link.paused = NO;
            } else metalRate = 0;
        }
    } else if (_metalDisplayLink) {
        stopMetalDisplayLink();
    }
    _metalFrameRate = metalRate;
    _scheduledDrawable.reset();
    const bool nativeLinkAvailable = _windowGeometry->setDisplayRate(metalRate > 0 ? 0 : nativeRate);
    _nativeFrameRate = (metalRate > 0 || nativeLinkAvailable) ? nativeRate : 0;
    _displayFramePending = false;
}

void SkiaCtx_ios::displayTick(double targetTimestamp) {
    if (_windowGeometry->hasTransition()) {
        // A three-drawable pool can keep the visible image and two submissions.
        // Let main-thread layout overlap the previous frame's GPU work.
        const auto previous = NX_OBJC_BRIDGE(id<MTLCommandBuffer>, _previousPresentation.get());
        const auto callbackTime = CACurrentMediaTime();
        const bool measureTick = Internal::iosRotationDiagnosticsEnabled();
        const auto previousFrame = Internal::RenderPerformance::sequence;
        const bool busy = previous && previous.status < MTLCommandBufferStatusCompleted;
        // Some display links consistently deliver a just-expired target.
        // Advance one interval instead of losing every intermediate frame.
        const double interval = _windowGeometry->displayInterval();
        if (targetTimestamp <= callbackTime && callbackTime - targetTimestamp < interval)
            targetTimestamp += interval;
        if (!busy && targetTimestamp > callbackTime) {
            const auto latest = targetTimestamp + Internal::iosRotationPresentationLead(interval);
            const auto latency = _rotationPresentations ? _rotationPresentations->latency.load() : 0.;
            const auto predicted = latency > 0 ? std::clamp(callbackTime + latency, targetTimestamp, latest) : latest;
            _rotationSampleTime = _lastRotationSampleTime = std::max(_lastRotationSampleTime, predicted);
            _rotationCallbackTime = callbackTime;
            _geometryUpdatePending = false;
            const auto priorPhase = Internal::RenderPerformance::phase;
            if (measureTick) Internal::RenderPerformance::phase = "ios-rotation";
            renderImmediatelyForResize();
            Internal::RenderPerformance::phase = priorPhase;
            _rotationSampleTime = 0;
            if (measureTick) {
                const auto frame = Internal::RenderPerformance::sequence;
                Internal::observeIOSRotationTick(callbackTime, targetTimestamp,
                                                frame == previousFrame ? "no-frame" : "render",
                                                frame == previousFrame ? 0 : frame);
            }
        } else if (measureTick) {
            Internal::observeIOSRotationTick(callbackTime, targetTimestamp,
                busy ? "previous-buffer-in-flight" : "target-elapsed", 0);
        }
    } else {
        _displayFramePending = true;
    }
    if (_waitingForDisplayTick) CFRunLoopStop(CFRunLoopGetCurrent());
}

bool SkiaCtx_ios::beginScheduledFrame(FrameClock::time_point now) {
    if (_windowGeometry->hasTransition()) return false;
    if (_rotationDrawableSize.width > 0) {
        // Let the last timed presents drain before restoring native density.
        // A size change here would otherwise cancel the end of the animation.
        const auto previous = NX_OBJC_BRIDGE(id<MTLCommandBuffer>, _lastPresentation.get());
        const auto now = CACurrentMediaTime();
        const bool pending = _rotationPresentations && _rotationPresentations->pending.load() != 0;
        if (now < _rotationHandoffTime ||
            (pending && now < _rotationHandoffTime + _windowGeometry->displayInterval()) ||
            (previous && previous.status < MTLCommandBufferStatusCompleted)) return false;
        _rotationDrawableSize = {};
        _rotationHandoffTime = 0;
        _rotationPresentations.reset();
        _rotationScrollDeadline = now + postRotationScrollWindow;
        invalidateGeometryFrame();
    }
    prepareFrame();
    if (!_frameGeometry->foreground) {
        SkiaCtx::beginScheduledFrame(now);
        return false;
    }
    // Adopt a resize or resumed scene at the next run-loop wake, even if the
    // idle deadline or display-link tick has not arrived yet.
    if (std::exchange(_geometryUpdatePending, false)) {
        _displayFramePending = false;
        return true;
    }
    if (_nativeFrameRate <= 0 || Internal::framePacingIsUncapped())
        return SkiaCtx::beginScheduledFrame(now);
    // Multiple notifications during a long frame coalesce into one draw.
    return std::exchange(_displayFramePending, false);
}

void SkiaCtx_ios::sleepForNextFrame() {
    if (!_displayFramePending) _scheduledDrawable.reset();
    if (_windowGeometry->hasTransition() ||
        (_nativeFrameRate > 0 && !Internal::framePacingIsUncapped())) {
        if (_displayFramePending || SDL_HasEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST)) return;
        _waitingForDisplayTick = true;
        // Bound the wait so the main queue is still serviced if ticks pause.
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 1.0 / 30, true);
        _waitingForDisplayTick = false;
        return;
    }
    const auto milliseconds = remainingFrameMilliseconds();
    if (milliseconds <= 0 || SDL_HasEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST)) return;
    // SDL's UIKit backend has no native WaitEventTimeout: its fallback pumps
    // UIKit and sleeps for 1 ms repeatedly. Let the native run loop sleep until
    // a source (including touch/lifecycle/main-queue work) wakes it or the
    // existing frame deadline expires. An early wake never resets that deadline.
    CFRunLoopRunInMode(kCFRunLoopDefaultMode, milliseconds / 1000.0, true);
}

std::unique_ptr<SkiaCtx> NXKit::MakeSkiaCtx() {
    return std::make_unique<SkiaCtx_ios>();
}

#undef NX_OBJC_BRIDGE
#undef NX_OBJC_BRIDGE_RETAIN

sk_sp<SkTypeface> SkiaCtx_ios::getDefaultTypeface(const SkFontStyle& style, NXFloat pointSize) const {
    return Internal::appleSystemTypeface(style, pointSize);
}

std::array<NXFloat,4> SkiaCtx_ios::windowCornerRadii() {
    auto radii = _frameGeometry ? _frameGeometry->cornerRadii : std::array<NXFloat,4>{};
    for (auto& radius : radii) radius *= _extraScaleFactor;
    return radii;
}
