#pragma once

#include <platforms/SkiaCtx_sdlBase.h>
#include <atomic>

namespace NXKit {
class SkiaCtx_android final : public SkiaCtx_sdlBase {
public:
    SkiaCtx_android();
    ~SkiaCtx_android() override;
    sk_sp<SkSurface> getBackbufferSurface() override;
    void flushAndSubmit(sk_sp<SkSurface> surface) override;
    void swapBuffers() override;
    NXSize getSize() override;
    float getScaleFactor() override;
    void setTargetFrameRate(int frameRate) override;
    UIEdgeInsets deviceSafeAreaInsets() override;
    UIUserInterfaceStyle getThemeMode() override;
    bool platformRunLoop(std::function<bool()> loop) override;
protected:
    skgpu::graphite::Context* graphiteContext() override;
    skgpu::graphite::Recorder* graphiteRecorder() override;
private:
    struct GraphiteState;
    std::unique_ptr<GraphiteState> graphite;
    sk_sp<SkSurface> surface;
    std::atomic_bool _background = false, _recreateSurface = false;
    void* _rateWindow = nullptr;
    int _requestedNativeRate = -1;
    FrameClock::time_point _nativeRateHoldUntil{};
    static bool SDLCALL watchLifecycle(void* data, SDL_Event* event);
    bool initContext();
    bool configureSurface();
    void destroySwapchain();
    void destroyContext();
    void prepareFrame() override;
    NXSize pixelSize();
};
}
