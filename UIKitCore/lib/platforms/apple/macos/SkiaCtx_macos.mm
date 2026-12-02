#include "../AppleSystemFont.hpp"
#include "../AppleGlassPreference.hpp"
#include "../MetalPipelineCache.hpp"
#include <platforms/macos/SkiaCtx_macos.h>

#include "include/core/SkColorSpace.h"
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
#include <QuartzCore/CATransaction.h>
#include <Cocoa/Cocoa.h>
#include <SDL3/SDL_metal.h>

using namespace NXKit;

namespace {

#if __has_feature(objc_arc)
#define NX_OBJC_BRIDGE(type, value) ((__bridge type)(value))
#define NX_OBJC_BRIDGE_RETAIN(value) CFBridgingRetain(value)
#else
#define NX_OBJC_BRIDGE(type, value) ((type)(value))
#define NX_OBJC_BRIDGE_RETAIN(value) ((CFTypeRef)(value))
#endif

void configureMetalLayer(CAMetalLayer* layer, id<MTLDevice> device) {
    if (layer == nil || device == nil) {
        return;
    }

    layer.device = device;
    layer.pixelFormat = MTLPixelFormatBGRA8Unorm;
    layer.framebufferOnly = NO;
    layer.contentsGravity = kCAGravityTopLeft;
}

}
SkiaCtx_macos::SkiaCtx_macos(): SkiaCtx_sdlBase() {
    SkGraphics::Init();
    fontMgr = SkFontMgr_New_CoreText(nullptr);
}

SkiaCtx_macos::~SkiaCtx_macos() {
    destroyContext();
}

bool SkiaCtx_macos::ensureRenderThread() {
    auto currentThread = std::this_thread::get_id();
    if (renderThread == std::thread::id()) {
        renderThread = currentThread;
        return true;
    }

    return renderThread == currentThread;
}

void SkiaCtx_macos::initContext() {
    if (context || !ensureRenderThread()) {
        return;
    }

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
    backendContext.fQueue.retain(queue.get());

    skgpu::graphite::ContextOptions options;
    options.fRequireOrderedRecordings = true;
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

void SkiaCtx_macos::destroyContext() {
    std::lock_guard<std::recursive_mutex> guard(contextMutex);

    surface = nullptr;
    drawable.reset();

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
    renderThread = std::thread::id();
}

//float SkiaCtx_macos::getScaleFactor() {
//    return NSApplication.sharedApplication.keyWindow.backingScaleFactor;
//}

NXFloat SkiaCtx_macos::getGlassTintAmount() {
    return Internal::appleGlassTintAmount().value_or(UITraitCollection::defaultGlassTintAmount);
}

UIUserInterfaceStyle SkiaCtx_macos::getThemeMode() {
    auto isDark= [[NSUserDefaults.standardUserDefaults stringForKey: @"AppleInterfaceStyle"]  isEqual: @"Dark"];
    if (isDark) {
        return NXKit::UIUserInterfaceStyle::dark;
    } else {
        return NXKit::UIUserInterfaceStyle::light;
    }
}

UIAccessibilityContrast SkiaCtx_macos::getAccessibilityContrast() {
    return NSWorkspace.sharedWorkspace.accessibilityDisplayShouldIncreaseContrast
        ? UIAccessibilityContrast::high : UIAccessibilityContrast::normal;
}

sk_sp<SkSurface> SkiaCtx_macos::getBackbufferSurface() {
    std::lock_guard<std::recursive_mutex> guard(contextMutex);
    if (!ensureRenderThread()) {
        return nullptr;
    }

    initContext();
    if (!context) {
        return nullptr;
    }

    auto layer = NX_OBJC_BRIDGE(CAMetalLayer*, metalLayer());
    if (layer == nil) {
        return nullptr;
    }

    configureMetalLayer(layer, NX_OBJC_BRIDGE(id<MTLDevice>, device.get()));

    int drawableWidth = 0;
    int drawableHeight = 0;
    SDL_GetWindowSizeInPixels(window, &drawableWidth, &drawableHeight);
    if (drawableWidth <= 0 || drawableHeight <= 0) {
        return nullptr;
    }

    int windowWidth = 0;
    int windowHeight = 0;
    SDL_GetWindowSize(window, &windowWidth, &windowHeight);
    auto logicalWidth = static_cast<CGFloat>(windowWidth > 0 ? windowWidth : drawableWidth);
    auto logicalHeight = static_cast<CGFloat>(windowHeight > 0 ? windowHeight : drawableHeight);

    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    layer.frame = CGRectMake(0.0, 0.0, logicalWidth, logicalHeight);
    layer.contentsScale = logicalWidth > 0.0 ? drawableWidth / logicalWidth : 1.0;
    layer.drawableSize = CGSizeMake(drawableWidth, drawableHeight);
    [CATransaction commit];

    _size = getSize();

    auto currentDrawable = [layer nextDrawable];
    if (currentDrawable == nil || currentDrawable.texture == nil) {
        return nullptr;
    }

    drawable.reset(CFRetain((__bridge CFTypeRef)currentDrawable));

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
                                             "NXKit macOS backbuffer");

    if (!surface) {
        drawable.reset();
    }

    return surface;
}

void SkiaCtx_macos::swapBuffers() {
    std::lock_guard<std::recursive_mutex> guard(contextMutex);
    if (!ensureRenderThread()) {
        return;
    }

    if (!queue || !drawable) {
        return;
    }

    auto commandQueue = NX_OBJC_BRIDGE(id<MTLCommandQueue>, queue.get());
    auto currentDrawable = NX_OBJC_BRIDGE(id<CAMetalDrawable>, drawable.get());
    id<MTLCommandBuffer> commandBuffer = [commandQueue commandBuffer];
    commandBuffer.label = @"Present";
    [commandBuffer presentDrawable:currentDrawable];
    [commandBuffer commit];

    surface = nullptr;
    drawable.reset();
}

bool SkiaCtx_macos::platformRunLoop(std::function<bool()> loop) {
    @autoreleasepool {
        std::lock_guard<std::recursive_mutex> guard(contextMutex);
        if (renderThread == std::thread::id()) {
            renderThread = std::this_thread::get_id();
        }
        currentRunLoopStartTimer = Timer();
        return loop();
    }
}

std::unique_ptr<SkiaCtx> NXKit::MakeSkiaCtx() {
    return std::make_unique<SkiaCtx_macos>();
}

#undef NX_OBJC_BRIDGE
#undef NX_OBJC_BRIDGE_RETAIN

sk_sp<SkTypeface> SkiaCtx_macos::getDefaultTypeface(const SkFontStyle& style, NXFloat pointSize) const {
    return Internal::appleSystemTypeface(style, pointSize);
}
