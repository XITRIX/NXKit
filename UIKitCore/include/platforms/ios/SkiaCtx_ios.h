#pragma once

#include <SkiaCtx.h>
#include <platforms/SkiaCtx_sdlBase.h>
#include <include/ports/SkCFObject.h>
#include <CoreFoundation/CoreFoundation.h>
#include <array>
#include <cstdint>

#include "include/core/SkFont.h"

namespace NXKit {
namespace Internal { class IOSWindowGeometry; struct IOSWindowFrame; class MetalPipelineCache; }

class SkiaCtx_ios : public SkiaCtx_sdlBase {
public:
    SkiaCtx_ios();
    ~SkiaCtx_ios() override;

    sk_sp<SkSurface> getBackbufferSurface() override;
    sk_sp<SkTypeface> getDefaultTypeface(const SkFontStyle& style = SkFontStyle(),
                                        NXFloat pointSize = 17) const override;

    float getScaleFactor() override;
    NXSize getSize() override;
    void swapBuffers() override;

    UIEdgeInsets deviceSafeAreaInsets() override;
    std::array<NXFloat,4> windowCornerRadii() override;

    NXKit::UIUserInterfaceStyle getThemeMode() override;
    NXFloat getGlassTintAmount() override;
    std::pair<NXKit::UIUserInterfaceSizeClass, NXKit::UIUserInterfaceSizeClass> getSizeClasses() override;
    void setTargetFrameRate(int frameRate) override;

    bool platformRunLoop(std::function<bool ()> loop) override;
    void sleepForNextFrame() override;

private:
    int _nativeAnimationInterval = -1;
    bool _displayFramePending = false;
    bool _waitingForDisplayTick = false;
    bool beginScheduledFrame(FrameClock::time_point now) override;
    void prepareFrame() override;
    std::unique_ptr<Internal::IOSWindowGeometry> _windowGeometry;
    std::unique_ptr<Internal::IOSWindowFrame> _frameGeometry;
    std::shared_ptr<Internal::MetalPipelineCache> _pipelineCache;
    std::unique_ptr<skgpu::graphite::Context> context;
    std::unique_ptr<skgpu::graphite::Recorder> recorder;
    sk_sp<SkSurface> surface;
    sk_cfp<CFTypeRef> device;
    sk_cfp<CFTypeRef> queue;
    sk_cfp<CFTypeRef> drawable;
    std::array<std::uint64_t,3> _diagnosticMemory {};
    double _diagnosticMemoryTime = 0;

    skgpu::graphite::Context* graphiteContext() override { return context.get(); }
    skgpu::graphite::Recorder* graphiteRecorder() override { return recorder.get(); }
    
    void initContext();
    void destroyContext();
};

}
