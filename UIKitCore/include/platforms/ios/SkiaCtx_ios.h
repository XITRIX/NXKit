#pragma once

#include <SkiaCtx.h>
#include <platforms/SkiaCtx_sdlBase.h>
#include <include/ports/SkCFObject.h>
#include <CoreFoundation/CoreFoundation.h>
#include <array>
#include <cstdint>

#include "include/core/SkFont.h"

namespace NXKit {
namespace Internal { class IOSWindowGeometry; struct IOSWindowFrame; struct IOSRotationPresentations; class MetalPipelineCache; }

class SkiaCtx_ios : public SkiaCtx_sdlBase {
public:
    SkiaCtx_ios();
    ~SkiaCtx_ios() override;

    sk_sp<SkSurface> getBackbufferSurface() override;
    sk_sp<SkTypeface> getDefaultTypeface(const SkFontStyle& style = SkFontStyle(),
                                        NXFloat pointSize = 17) const override;

    float getScaleFactor() override;
    NXSize getSize() override;
    int screenFrameRate() override;
    void swapBuffers() override;

    UIEdgeInsets deviceSafeAreaInsets() override;
    void setOverlayInsets(const UIEdgeInsets& insets) override;
    std::array<NXFloat,4> windowCornerRadii() override;

    NXKit::UIUserInterfaceStyle getThemeMode() override;
    NXKit::UIAccessibilityContrast getAccessibilityContrast() override;
    NXFloat getGlassTintAmount() override;
    std::pair<NXKit::UIUserInterfaceSizeClass, NXKit::UIUserInterfaceSizeClass> getSizeClasses() override;
    void setTargetFrameRate(int frameRate) override;

    bool platformRunLoop(std::function<bool ()> loop) override;
    void sleepForNextFrame() override;

private:
    int _nativeFrameRate = 0;
    int _metalFrameRate = 0;
    sk_cfp<CFTypeRef> _metalDisplayLink;
    sk_cfp<CFTypeRef> _metalDisplayLinkDelegate;
    sk_cfp<CFTypeRef> _scheduledDrawable;
    bool _displayFramePending = false;
    bool _waitingForDisplayTick = false;
    bool _watchesWindowGeometry = false;
    static bool SDLCALL watchWindowGeometry(void* userdata, SDL_Event* event);
    bool beginScheduledFrame(FrameClock::time_point now) override;
    void prepareFrame() override;
    const Internal::WindowResize* windowResize() const override;
    void invalidateGeometryFrame();
    void displayTick(double targetTimestamp);
    void metalDisplayTick(CFTypeRef drawable);
    void makeMetalDisplayLink();
    void stopMetalDisplayLink();
    std::unique_ptr<Internal::IOSWindowGeometry> _windowGeometry;
    std::unique_ptr<Internal::IOSWindowFrame> _frameGeometry;
    bool _geometryUpdatePending = false;
    NXSize _rotationDrawableSize;
    double _rotationSampleTime = 0;
    double _rotationCallbackTime = 0;
    double _lastRotationSampleTime = 0;
    double _rotationHandoffTime = 0;
    double _rotationScrollDeadline = 0;
    std::shared_ptr<Internal::IOSRotationPresentations> _rotationPresentations;
    std::shared_ptr<Internal::MetalPipelineCache> _pipelineCache;
    std::unique_ptr<skgpu::graphite::Context> context;
    std::unique_ptr<skgpu::graphite::Recorder> recorder;
    sk_sp<SkSurface> surface;
    sk_cfp<CFTypeRef> device;
    sk_cfp<CFTypeRef> queue;
    sk_cfp<CFTypeRef> drawable;
    sk_cfp<CFTypeRef> _previousPresentation;
    sk_cfp<CFTypeRef> _lastPresentation;
    std::array<std::uint64_t,3> _diagnosticMemory {};
    double _diagnosticMemoryTime = 0;

    skgpu::graphite::Context* graphiteContext() override { return context.get(); }
    skgpu::graphite::Recorder* graphiteRecorder() override { return recorder.get(); }
    
    void initContext();
    void destroyContext();
};

}
