#include "LiveBlurGroup.hpp"
#include "RenderPerformance.hpp"
#include "LayerContentMask.hpp"
#include "LayerUniformPrefix.hpp"

#include <CABlurLayer.h>
#include <CALayer.h>
#include <CGImage.h>
#include "include/core/SkImage.h"
#include "include/core/SkSurface.h"
#include "include/effects/SkImageFilters.h"
#include "include/gpu/graphite/Image.h"
#include "include/utils/SkNWayCanvas.h"
#include "src/core/SkCanvasPriv.h"
#include "src/core/SkDevice.h"
#include "src/core/SkImageFilter_Base.h"
#include "src/core/SkSpecialImage.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <typeinfo>

using namespace NXKit;
using namespace NXKit::Internal;

thread_local LiveBlurGroup* LiveBlurGroup::_current = nullptr;

LiveBlurGroup::LiveBlurGroup(std::unique_ptr<SkCanvas> canvas, sk_sp<SkSurface> backdrop)
    : _canvas(std::move(canvas)), _backdrop(std::move(backdrop)) {
    _current = this;
}

LiveBlurGroup::~LiveBlurGroup() { _current = nullptr; }

void LiveBlurGroup::enable(CALayer& layer) { layer._groupsLiveBlur = true; }

bool LiveBlurGroup::supportsLayer(CALayer& layer, int& count, float& minRadius, float& maxRadius,
                                 std::span<const std::shared_ptr<LayerContentMask>> masks, bool& hasGPUContents) {
    if (layer._isHidden || layer._opacity < .001f || layer._snapshotSuppressed) return true;
    // Effects that inspect the current device or isolate a subtree keep the
    // ordinary renderer. The fan-out only forwards ordinary canvas draws.
    if (layer._opacity < 1 || layer._mask || !layer._contentMasks.empty()
        || !layer._foregroundPortal.expired() || layer._lensSourceOwners
        || std::any_of(masks.begin(), masks.end(), [&](const auto& mask) { return mask->active(layer); }))
        return false;
    if (typeid(layer) == typeid(CABlurLayer)) {
        const auto radius = static_cast<CABlurLayer&>(layer).blurRadius();
        if (!std::isfinite(radius) || radius < 8) return false;
        ++count;
        minRadius = std::min(minRadius, radius);
        maxRadius = std::max(maxRadius, radius);
    } else if (typeid(layer) != typeid(CALayer) && !isCollectionCellLayer(layer)) {
        return false;
    }
    hasGPUContents |= layer._contents && layer._contents->pointee && layer._contents->pointee->isTextureBacked();
    return std::all_of(layer._sublayers.begin(), layer._sublayers.end(), [&](const auto& child) {
        return supportsLayer(*child->presentationOrSelf(), count, minRadius, maxRadius, masks, hasGPUContents);
    });
}

std::unique_ptr<LiveBlurGroup> LiveBlurGroup::create(CALayer& layer, SkCanvas* target,
                                                   std::span<const std::shared_ptr<LayerContentMask>> masks) {
    const auto reject = [](const char* reason) -> std::unique_ptr<LiveBlurGroup> {
        if (auto* metrics = RenderPerformance::current) metrics->liveBlurRejection = reason;
        return nullptr;
    };
    if (_current) return nullptr;
    auto* device = SkCanvasPriv::TopDevice(target);
    if (!device || !device->isClipRect() || device->isClipAntiAliased()) return reject("clip");
    const auto toDevice = SkMatrix::Concat(device->globalToDevice().asM33(), target->getTotalMatrix());
    if (!toDevice.isScaleTranslate()) return nullptr;
    const auto density = std::min(std::abs(toDevice.getScaleX()), std::abs(toDevice.getScaleY()));
    if (!std::isfinite(density) || density < 1) return nullptr;
    int count = 0;
    bool hasGPUContents = false;
    float minRadius = std::numeric_limits<float>::infinity(), maxRadius = 0;
    if (!std::all_of(layer._sublayers.begin(), layer._sublayers.end(), [&](const auto& child) {
        return supportsLayer(*child->presentationOrSelf(), count, minRadius, maxRadius, masks, hasGPUContents);
    })) return reject("subtree");
    if (count < 2) return reject("count");

    const auto clip = device->devClipBounds();
    const float factor = std::max(.125f, 4.f / (minRadius * density));
    const auto halo = std::ceil(3.f * maxRadius *
        std::max(std::abs(toDevice.getScaleX()), std::abs(toDevice.getScaleY()))) + 2;
    if (!std::isfinite(halo) || halo > 1024) return nullptr;
    auto capture = clip.makeOutset(static_cast<int>(halo), static_cast<int>(halo));
    if (!capture.intersect(device->bounds())) return nullptr;
    const auto width = static_cast<int>(std::ceil(capture.width() * factor));
    const auto height = static_cast<int>(std::ceil(capture.height() * factor));
    if (width > 1024 || height > 1024) return nullptr;
    auto uniform = uniformLayerPrefix(device);
    const auto info = device->imageInfo().makeDimensions({width, height});
    // Keep small, CPU-readable scenes off the GPU's render and filter queue.
    // A proven pending clear is already the complete composited prefix.
    constexpr int maxRasterPixels = 64 * 1024;
    auto backdrop = uniform && !hasGPUContents && width * height <= maxRasterPixels
        ? SkSurfaces::Raster(info, &device->surfaceProps()) : nullptr;
    if (!backdrop) backdrop = device->makeSurface(info, device->surfaceProps());
    if (!backdrop) return reject("surface");

    auto* mirror = backdrop->getCanvas();
    SkPaint replace;
    replace.setBlendMode(SkBlendMode::kSrc);
    if (uniform) {
        replace.setShader(std::move(uniform));
        mirror->drawPaint(replace);
        if (auto* metrics = RenderPerformance::current) {
            ++metrics->uniformBlurPrefixes;
            if (!mirror->recorder()) ++metrics->rasterBlurGroups;
        }
    } else {
        const auto prefix = device->snapSpecial(capture, true);
        const auto image = prefix ? prefix->asImage() : nullptr;
        if (!image) return reject("snapshot");
        mirror->drawImageRect(image, SkRect::Make(prefix->subset()), SkRect::MakeWH(width, height),
            SkSamplingOptions(SkFilterMode::kLinear), &replace, SkCanvas::kStrict_SrcRectConstraint);
    }
    auto captureMatrix = SkMatrix::Scale(float(width) / capture.width(),
                                         float(height) / capture.height());
    captureMatrix.preTranslate(-capture.left(), -capture.top());
    mirror->setMatrix(SkMatrix::Concat(captureMatrix, toDevice));

    SkMatrix fromDevice;
    if (!toDevice.invert(&fromDevice)) return nullptr;
    const auto localClip = fromDevice.mapRect(SkRect::Make(clip));
    mirror->clipRect(localClip);
    auto canvas = std::make_unique<SkNWayCanvas>(target->imageInfo().width(), target->imageInfo().height());
    canvas->setMatrix(target->getLocalToDevice());
    canvas->clipRect(localClip);
    canvas->addCanvas(target);
    canvas->addCanvas(mirror);
    if (auto* metrics = RenderPerformance::current) ++metrics->liveBlurGroups;
    return std::unique_ptr<LiveBlurGroup>(new LiveBlurGroup(std::move(canvas), std::move(backdrop)));
}

bool LiveBlurGroup::drawBlur(SkCanvas* target, const SkRect& bounds, float radius) {
    return _current && target == _current->canvas() && _current->draw(bounds, radius);
}

bool LiveBlurGroup::draw(const SkRect& bounds, float radius) {
    auto* mirror = _backdrop->getCanvas();
    auto* device = SkCanvasPriv::TopDevice(mirror);
    const auto matrix = mirror->getTotalMatrix();
    SkMatrix inverse;
    if (!matrix.isScaleTranslate() || !matrix.invert(&inverse)) return false;
    auto output = matrix.mapRect(bounds).roundOut();
    if (!output.intersect(device->devClipBounds())) return true;
    const auto sigmaX = radius * std::abs(matrix.getScaleX());
    const auto sigmaY = radius * std::abs(matrix.getScaleY());
    auto sourceRect = output.makeOutset(static_cast<int>(std::ceil(3 * sigmaX)) + 2,
                                        static_cast<int>(std::ceil(3 * sigmaY)) + 2);
    if (!sourceRect.intersect(device->bounds())) return false;
    const auto gaussian = SkImageFilters::Blur(sigmaX, sigmaY, SkTileMode::kClamp, nullptr);
    auto* recorder = device->recorder();
    auto source = device->snapSpecial(sourceRect, recorder != nullptr);
    if (!source || !gaussian) return false;

    SkIRect filteredSubset;
    SkIPoint offset = {0, 0};
    sk_sp<SkImage> image;
    if (recorder) {
        const auto subset = source->subset();
        const auto toImage = subset.topLeft() - sourceRect.topLeft();
        image = SkImages::MakeWithFilter(recorder, source->asImage(), gaussian.get(), subset,
            output.makeOffset(toImage.x(), toImage.y()), &filteredSubset, &offset);
        offset -= toImage;
    } else {
        // The CPU filter finishes before the next draw mutates the mirror.
        // Read a view of its pixels and copy only the resulting patch.
        skif::Stats stats;
        const skif::Context filterContext{
            skif::MakeRasterBackend({}, device->imageInfo().colorType()),
            skif::Mapping(SkM44()), skif::LayerSpace<SkIRect>(output),
            skif::FilterResult(std::move(source), skif::LayerSpace<SkIPoint>(sourceRect.topLeft())),
            device->imageInfo().colorSpace(), &stats};
        const auto result = as_IFB(gaussian)->filterImage(filterContext).imageAndOffset(filterContext, &offset);
        if (result) {
            filteredSubset = result->subset();
            image = result->asImage();
        }
    }
    if (!image) return false;
    const auto rect = SkRect::MakeXYWH(offset.x(), offset.y(),
        filteredSubset.width(), filteredSubset.height());
    _canvas->drawImageRect(image, SkRect::Make(filteredSubset), inverse.mapRect(rect),
        SkSamplingOptions(SkFilterMode::kLinear), nullptr, SkCanvas::kStrict_SrcRectConstraint);
    if (auto* metrics = RenderPerformance::current) ++metrics->groupedLiveBlurs;
    return true;
}
