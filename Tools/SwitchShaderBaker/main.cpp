#include "SwitchShaderABI.hpp"

#include <SDL3/SDL_main.h>
#include <platforms/switch/SkiaCtx_switch.h>
#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkFont.h"
#include "include/core/SkImage.h"
#include "include/core/SkPaint.h"
#include "include/core/SkPathBuilder.h"
#include "include/core/SkRRect.h"
#include "include/core/SkColorFilter.h"
#include "include/effects/SkGradient.h"

#if defined(NXKIT_BAKE_UIKIT)
#include <BackdropEffectView.h>
#include <CGImage.h>
#include <GlassContainerView.h>
#include <LensView.h>
#include <UIImage.h>
#include <UIWindow.h>
#include <private/UIBlurEffect.h>
#endif

#include <cstdio>
#include <exception>
#include <filesystem>
#include <vector>

using namespace NXKit;

#if defined(NXKIT_CUSTOM_SHADER_BAKE_RECIPES)
namespace NXKit {
void appendSwitchShaderBakeScenes(std::vector<SkiaCtx_switch::ShaderBakeScene>&);
}
#endif

namespace {
void drawPrimitives(SkCanvas& canvas, const std::shared_ptr<UIWindow>&) {
    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setColor(SkColorSetARGB(210, 230, 84, 55));
    canvas.drawRRect(SkRRect::MakeRectXY(SkRect::MakeXYWH(24, 24, 250, 140), 22, 22), paint);
    canvas.save();
    canvas.clipRRect(SkRRect::MakeRectXY(SkRect::MakeXYWH(12, 72, 320, 168), 16, 16), true);
    const SkColor4f colors[] = {{.1f, .4f, .8f, 1}, {.7f, .2f, .3f, .65f}, {.2f, .8f, .4f, .25f}};
    const SkPoint endpoints[] = {{30, 50}, {275, 200}};
    const SkGradient gradient(SkGradient::Colors(colors, {}, SkTileMode::kClamp),
                              SkGradient::Interpolation{});
    paint.setShader(SkShaders::LinearGradient(endpoints, gradient));
    canvas.drawRect(SkRect::MakeXYWH(20, 72, 288, 168), paint);
    paint.setShader(SkShaders::RadialGradient({200, 150}, 150, gradient));
    canvas.drawOval(SkRect::MakeXYWH(130, 110, 150, 100), paint);
    paint.setShader(nullptr);
    paint.setStyle(SkPaint::kStroke_Style);
    paint.setStrokeWidth(3.5f);
    canvas.drawPath(SkPathBuilder().moveTo(30, 80).cubicTo(95, 235, 230, 2, 290, 223).detach(), paint);
    canvas.restore();

    SkBitmap bitmap;
    bitmap.allocN32Pixels(48, 48);
    bitmap.eraseColor(SK_ColorCYAN);
    bitmap.erase(SK_ColorTRANSPARENT, SkIRect::MakeXYWH(9, 9, 12, 27));
    const auto image = SkImages::RasterFromBitmap(bitmap);
    const SkRect picture = SkRect::MakeXYWH(355, 35, 120, 120);
    canvas.drawImageRect(image, picture, SkSamplingOptions(SkFilterMode::kLinear), nullptr);
    paint.setStyle(SkPaint::kFill_Style);
    paint.setColorFilter(SkColorFilters::Blend(SK_ColorBLUE, SkBlendMode::kSrcIn));
    canvas.drawImageRect(image, picture.makeOffset(20, 55), SkSamplingOptions(), &paint);

    paint.setColorFilter(nullptr);
    paint.setColor(SK_ColorWHITE);
    if (const auto typeface = SkiaCtx::main()->getDefaultTypeface())
        canvas.drawString("Aa 123", 60, 275, SkFont(typeface, 24), paint);
}

#if defined(NXKIT_BAKE_UIKIT)
void drawMaterials(SkCanvas& canvas, const std::shared_ptr<UIWindow>& window, UIUserInterfaceStyle style) {
    const auto add = [](const auto& parent, const auto& view, NXRect frame) {
        view->setFrame(frame);
        parent->addSubview(view);
    };
    auto root = new_shared<UIView>();
    add(window, root, window->bounds());
    root->setOverrideUserInterfaceStyle(style);
    for (int i = 0; i < 7; ++i) {
        auto stripe = new_shared<UIView>();
        stripe->setBackgroundColor(i % 2 == 0 ? UIColor::systemTeal : UIColor::systemIndigo);
        add(root, stripe, {NXFloat(i * 92), 0, 92, 384});
    }

    auto regular = new_shared<BackdropEffectView>(UIGlassEffect(UIGlassEffect::Style::regular));
    auto clear = new_shared<BackdropEffectView>(UIGlassEffect(UIGlassEffect::Style::clear));
    for (const auto& view : {regular, clear}) view->layer()->setCornerRadius(34);
    add(root, regular, {38, 42, 166, 68});
    add(root, clear, {229, 42, 166, 68});

    for (const int count : {2, 3}) {
        auto container = new_shared<GlassContainerView>();
        add(root, container, {18, count == 2 ? 110.f : 180.f, 364, 110});
        for (int i = 0; i < count; ++i) {
            auto member = new_shared<BackdropEffectView>();
            member->layer()->setCornerRadius(29);
            add(container->contentView(), member, {NXFloat(26 + i * 87), 27, 109, 58});
        }
    }

    for (const bool lifted : {false, true}) {
        auto lens = new_shared<LensView>();
        lens->setRestingBackgroundColor(UIColor::systemFill);
        lens->setContentVibrancyEnabled(true);
        lens->setLifted(lifted);
        add(root, lens, {434, lifted ? 144.f : 49.f, 142, 59});
    }

    SkBitmap maskBitmap;
    maskBitmap.allocN32Pixels(4, 64);
    for (int row = 0; row < 64; ++row)
        maskBitmap.erase(SkColorSetARGB(row * 4, 255, 255, 255), SkIRect::MakeXYWH(0, row, 4, 1));
    auto mask = std::make_shared<UIImage>(std::make_shared<CGImage>(SkImages::RasterFromBitmap(maskBitmap)), 1);
    auto blur = new_shared<BackdropEffectView>(UIBlurEffect::effectWithVariableBlurRadius(16, mask));
    add(root, blur, {32, 260, 576, 100});
    root->layoutIfNeeded();
    root->layer()->skiaRender(&canvas);
}
#endif
} // namespace

int main(int, char**) {
    constexpr auto abi = NXKIT_SWITCH_SHADER_ABI;
    try {
        const auto output = std::filesystem::path("sdmc:/switch/NXKit/shader-bake") / abi / "shared";
        std::filesystem::create_directories(output);
        if (!std::freopen((output / "run.log").c_str(), "w", stderr)) return 1;
        std::setvbuf(stderr, nullptr, _IONBF, 0);
        std::fprintf(stderr, "NXKIT_SHARED_SHADER_BAKE %s\n", abi);
        std::vector<SkiaCtx_switch::ShaderBakeScene> scenes{
            drawPrimitives,
#if defined(NXKIT_BAKE_UIKIT)
            [](SkCanvas& canvas, const auto& root) { drawMaterials(canvas, root, UIUserInterfaceStyle::light); },
            [](SkCanvas& canvas, const auto& root) { drawMaterials(canvas, root, UIUserInterfaceStyle::dark); },
#endif
        };
#if defined(NXKIT_CUSTOM_SHADER_BAKE_RECIPES)
        appendSwitchShaderBakeScenes(scenes);
#endif
        if (!SkiaCtx_switch::bakeShaderPipelines(scenes)) {
            std::fputs("NXKIT_SHARED_SHADER_BAKE_FAILED\n", stderr);
            return 1;
        }
        std::fputs("NXKIT_SHADER_BAKE_COMPLETE\n", stderr);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "NXKIT_SHARED_SHADER_BAKE_FAILED %s\n", error.what());
        return 1;
    }
}
