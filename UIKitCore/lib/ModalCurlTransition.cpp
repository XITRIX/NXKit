#include "ModalCurlTransition.hpp"

#include <CADisplayLink.h>
#include <UIView.h>
#include <include/core/SkColorSpace.h>
#include <include/core/SkImage.h>
#include <include/core/SkPaint.h>
#include <include/core/SkPathBuilder.h>
#include <include/core/SkShader.h>
#include <include/core/SkSurface.h>
#include <include/core/SkVertices.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

namespace NXKit::Internal {
namespace {
constexpr float pi = std::numbers::pi_v<float>;

class CurlLayer final : public CALayer {
public:
    explicit CurlLayer(const std::shared_ptr<CALayer>& source) : _source(source) {}

    void setProgress(float value) {
        _progress = value;
        setNeedsDisplay();
    }

    void draw(SkCanvas* canvas) override {
        const auto size = bounds().size;
        if (size.width <= 0 || size.height <= 0) return;
        const float radius = std::min(size.width, size.height) * .052f;
        const float slope = -.17f * std::min(1.f, _progress * 6);
        const float fold = std::lerp(size.height + radius, -size.height * .25f, _progress);
        const auto ridge = [&](float x) { return fold + (x - size.width / 2) * slope; };
        if (!_image) capture(canvas, size);
        if (!_image) return;

        SkAutoCanvasRestore clip(canvas, true);
        canvas->clipRect(SkRect::MakeWH(size.width, size.height));
        drawShadow(canvas, size, ridge(0), ridge(size.width), radius);

        if (fold > -size.width * .1f) {
            SkAutoCanvasRestore flatClip(canvas, true);
            SkPathBuilder face;
            face.moveTo(0, 0).lineTo(size.width, 0)
                .lineTo(size.width, std::max(0.f, ridge(size.width)))
                .lineTo(0, std::max(0.f, ridge(0))).close();
            canvas->clipPath(face.detach(), true);
            canvas->drawImageRect(_image, SkRect::MakeWH(size.width, size.height),
                                  SkSamplingOptions(SkFilterMode::kLinear));
        }

        // Compose a cylindrical front and back before the flat back of the
        // lifted sheet. Small cells keep the texture and shading continuous.
        constexpr int columns = 20;
        constexpr int rows = 32;
        for (const bool back : {false, true}) {
            std::vector<SkPoint> points, texture;
            std::vector<SkColor> colors;
            points.reserve((columns + 1) * (rows + 1));
            if (!back) texture.reserve(points.capacity());
            colors.reserve(points.capacity());
            const float edge = radius * pi / 2;
            for (int row = 0; row <= rows; ++row) {
                for (int col = 0; col <= columns; ++col) {
                    const float x = size.width * col / columns;
                    const float top = ridge(x);
                    const float start = std::clamp(back ? top + edge : top, 0.f, size.height);
                    const float end = back ? size.height : std::clamp(top + edge, start, size.height);
                    const float y = std::lerp(start, end, static_cast<float>(row) / rows);
                    const float offset = std::max(0.f, y - top);
                    const float theta = std::min(pi, offset / radius);
                    const float renderedY = top + radius * std::sin(theta) - std::max(0.f, offset - pi * radius);
                    const float shift = (1 - std::cos(theta)) * slope * radius;
                    points.push_back({x + shift, renderedY});
                    if (!back) texture.push_back({x * _image->width() / size.width, y * _image->height() / size.height});
                    const float shade = back ? .97f - .37f * std::pow(std::sin(theta), 2)
                                             : 1 - .27f * std::pow(std::sin(theta), 2);
                    const auto value = static_cast<unsigned>(std::clamp(shade, 0.f, 1.f) * 255);
                    colors.push_back(SkColorSetRGB(value, value, value));
                }
            }

            std::vector<uint16_t> indices;
            indices.reserve(columns * rows * 6);
            for (int row = 0; row < rows; ++row) {
                for (int col = 0; col < columns; ++col) {
                    const auto a = static_cast<uint16_t>(row * (columns + 1) + col);
                    const auto b = static_cast<uint16_t>(a + columns + 1);
                    indices.insert(indices.end(), {a, static_cast<uint16_t>(a + 1), b,
                        static_cast<uint16_t>(a + 1), static_cast<uint16_t>(b + 1), b});
                }
            }
            const auto vertices = SkVertices::MakeCopy(SkVertices::kTriangles_VertexMode,
                static_cast<int>(points.size()), points.data(), back ? nullptr : texture.data(), colors.data(),
                static_cast<int>(indices.size()), indices.data());
            SkPaint paint;
            paint.setAntiAlias(true);
            if (!back)
                paint.setShader(_image->makeShader(SkTileMode::kClamp, SkTileMode::kClamp,
                                                  SkSamplingOptions(SkFilterMode::kLinear)));
            canvas->drawVertices(vertices, back ? SkBlendMode::kDst : SkBlendMode::kModulate, paint);
        }
    }

private:
    void capture(SkCanvas* canvas, NXSize size) {
        const auto source = _source.lock();
        if (!source) return;
        const auto scale = std::max(1.f, contentsScale());
        const auto info = SkImageInfo::MakeN32Premul(
            static_cast<int>(std::ceil(size.width * scale)), static_cast<int>(std::ceil(size.height * scale)),
            SkColorSpace::MakeSRGB());
        if (const auto surface = canvas->makeSurface(info)) {
            const auto target = surface->getCanvas();
            target->clear(SK_ColorWHITE);
            target->scale(scale, scale);
            source->skiaRender(target);
            _image = surface->makeImageSnapshot();
        }
    }

    void drawShadow(SkCanvas* canvas, NXSize size, float left, float right, float radius) const {
        constexpr int sections = 16;
        std::vector<SkPoint> points;
        std::vector<SkColor> colors;
        for (int i = 0; i <= sections; ++i) {
            const float fraction = static_cast<float>(i) / sections;
            const float offset = radius * (.26f + 2.8f * fraction);
            points.push_back({0, left + offset});
            points.push_back({size.width, right + offset});
            const auto opacity = static_cast<unsigned>(100 * std::pow(1 - fraction, 2));
            colors.push_back(SkColorSetARGB(opacity, 18, 30, 43));
            colors.push_back(colors.back());
        }
        const auto vertices = SkVertices::MakeCopy(SkVertices::kTriangleStrip_VertexMode,
            static_cast<int>(points.size()), points.data(), nullptr, colors.data());
        canvas->drawVertices(vertices, SkBlendMode::kDst, SkPaint());
    }

    std::weak_ptr<CALayer> _source;
    sk_sp<SkImage> _image;
    float _progress = 0;
};
} // namespace

bool animateModalCurl(const std::shared_ptr<UIView>& container, const std::shared_ptr<UIView>& paper,
                      bool opening, std::function<void(bool)> completion) {
    if (!container || !paper || paper->bounds().width() <= 0 || paper->bounds().height() <= 0) return false;
    const auto layer = new_shared<CurlLayer>(paper->layer());
    if (const auto traits = container->traitCollection()) layer->setContentsScale(traits->displayScale());
    const auto overlay = new_shared<UIView>(container->bounds(), layer);
    container->addSubview(overlay);
    layer->setProgress(opening ? 0 : 1);
    auto link = std::make_shared<std::shared_ptr<CADisplayLink>>();
    *link = std::make_shared<CADisplayLink>([link, overlay, layer, previous = Timer(), elapsed = 0.,
                                          opening, completion = std::move(completion)]() mutable {
        const Timer now;
        // A cold GPU pipeline can stall a display callback. Preserve the
        // fold's intermediate geometry when the renderer resumes.
        elapsed += std::clamp((now - previous) / 1000, 0., 1. / 30.);
        previous = now;
        const auto time = std::min(1., elapsed / modalCurlDuration);
        const auto ease = static_cast<float>(time * time * (3 - 2 * time));
        layer->setProgress(opening ? ease : 1 - ease);
        if (time < 1) {
            CALayer::requestFramerate(120);
            return;
        }
        (*link)->invalidate();
        link->reset();
        overlay->removeFromSuperview();
        completion(true);
    });
    CALayer::requestFramerate(120);
    return true;
}
}
