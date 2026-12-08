#pragma once

#include <SDL3/SDL.h>
#include <SkiaCtx.h>

#include <memory>
#include <span>

namespace NXKit {

class UIWindow;

class SkiaCtx_switch: public SkiaCtx {
public:
    SkiaCtx_switch();
    ~SkiaCtx_switch() override;

    sk_sp<SkSurface> getBackbufferSurface() override;

    void flushAndSubmit(sk_sp<SkSurface> surface) override;

    UIUserInterfaceStyle getThemeMode() override;
    UIUserInterfaceIdiom getUserInterfaceIdiom() const override { return UIUserInterfaceIdiom::tv; }

    void swapBuffers() override;

    NXSize getSize() override;

    float getScaleFactor() override;

    // Set the app's preferred faces before creating the view hierarchy.
    void setPreferredFonts(std::vector<sk_sp<SkData>> fonts);

    bool platformRunLoop(std::function<bool ()> loop) override;

    // The standalone baker supplies small, deterministic offscreen draw cases.
    using ShaderBakeScene = std::function<void(SkCanvas&, const std::shared_ptr<UIWindow>&)>;
    static bool bakeShaderPipelines(std::span<const ShaderBakeScene> scenes);

protected:
    skgpu::graphite::Context* graphiteContext() override;
    skgpu::graphite::Recorder* graphiteRecorder() override;

private:
    struct GraphiteState;
    struct DeferredContext {};
    explicit SkiaCtx_switch(DeferredContext);

    SDL_Window *window = nullptr;
    std::unique_ptr<GraphiteState> graphite;
    sk_sp<SkSurface> surface;

    NXFloat shaderBakeScale = 0;
    bool initContext(std::span<const ShaderBakeScene> scenes = {});
    bool drawShaderBakeScenes(std::span<const ShaderBakeScene>);
    void prepareFrame() override;
    NXSize drawableRequest();
    bool configureSurface();
    void destroySwapchain();
};

}
