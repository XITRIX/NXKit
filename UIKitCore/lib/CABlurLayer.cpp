#include <CABlurLayer.h>
#include <tools/Tools.hpp>
#include "LayerCornerGeometry.hpp"
#include "LiveBlurGroup.hpp"

#include "include/effects/SkImageFilters.h"
#include "src/core/SkCanvasPriv.h"

#include <algorithm>
#include <cmath>

using namespace NXKit;

CABlurLayer::CABlurLayer(): CALayer() {
}

CABlurLayer::CABlurLayer(CABlurLayer* layer): CALayer(layer) {
    _blurRadius = layer->_blurRadius;
}

std::shared_ptr<CALayer> CABlurLayer::copy() {
    return new_shared<CABlurLayer>(this);
}

void CABlurLayer::draw(SkCanvas* context) {
    const auto size = bounds().size;
    const auto rect = SkRect::MakeWH(size.width, size.height);
    if (context->quickReject(rect)) return;
    SkAutoCanvasRestore restore(context, true);
    if (!masksToBounds() && !hasCornerConfiguration())
        context->clipPath(Internal::layerCornerPath(size, cornerRadius(), cornerCurve()), true);
    if (!Internal::LiveBlurGroup::drawBlur(context, rect, _blurRadius)) {
        const auto blur = SkImageFilters::Blur(_blurRadius, _blurRadius, SkTileMode::kClamp, nullptr);
        const auto matrix = context->getTotalMatrix();
        const auto sigma = _blurRadius * std::min(std::abs(matrix.getScaleX()), std::abs(matrix.getScaleY()));
        // Keep at least four source samples per sigma. Filtering the
        // backdrop downsampled saves work without rasterizing the view or
        // its clip at that lower resolution.
        const auto scale = matrix.isScaleTranslate() && std::isfinite(sigma) && sigma > 4
            ? std::max(.125f, 4.f / sigma) : 1.f;
        if (blur) {
            context->saveLayer(SkCanvasPriv::ScaledBackdropLayer(&rect, nullptr, blur.get(), scale, 0));
            context->restore();
        }
    }
    context->drawColor(_backgroundTintColor.raw());
}

void CABlurLayer::setBlurRadius(NXFloat blurRadius) {
    if (_blurRadius == blurRadius) return;
    onWillSet("blurRadius");
    _blurRadius = blurRadius;
}

std::optional<AnimatableProperty> CABlurLayer::value(std::string forKeyPath) {
    if (forKeyPath == "blurRadius") return _blurRadius;
    return CALayer::value(forKeyPath);
}

void CABlurLayer::update(std::shared_ptr<CALayer> presentation, std::shared_ptr<CABasicAnimation> animation, float progress) {
    if (!animation->keyPath.has_value() || !animation->fromValue.has_value()) return;

    auto keyPath = animation->keyPath.value();
    auto fromValue = animation->fromValue.value();

    if (keyPath == "blurRadius") {
        auto start = any_optional_cast<NXFloat>(fromValue);
        if (!start.has_value()) { return; }

        auto end = any_optional_cast<NXFloat>(animation->toValue);
        if (!end.has_value()) end = this->_blurRadius;

        std::static_pointer_cast<CABlurLayer>(presentation)->setBlurRadius(start.value() + (end.value() - start.value()) * progress);
    }

    CALayer::update(presentation, animation, progress);
}
