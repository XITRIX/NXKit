//
// Created by Даниил Виноградов on 07.12.2024.
//

#include "CALayer.h"
#include "LayerContentMask.hpp"
#include "LayerDecoration.hpp"
#include "LayerContentPaint.hpp"
#include <UILabel.h>
#include "LayerForegroundPortal.hpp"
#include "LiveBlurGroup.hpp"
#include "LayerUniformPrefix.hpp"
#include "include/core/SkPictureRecorder.h"
#include "include/core/SkPicture.h"
#include "RenderPerformance.hpp"
#include <UIView.h>
#include <CATransaction.h>
#include <tools/Tools.hpp>
#include <utility>
#include <algorithm>
#include <iterator>

#include "include/core/SkRRect.h"
#include "include/core/SkRegion.h"
#include "src/core/SkCanvasPriv.h"
#include "src/core/SkDevice.h"
#include "src/core/SkSpecialImage.h"
#include "LayerCornerGeometry.hpp"
#include <stdexcept>
#include "include/core/SkBlurTypes.h"
#include "include/core/SkColorFilter.h"
#include "include/core/SkMaskFilter.h"
#include "include/effects/SkGradient.h"
#include "include/effects/SkImageFilters.h"

using namespace NXKit;

namespace {
// Traversal state belongs to the render call, never to the retained layer.
// Preserve the virtual renderSublayers hook used by material/animation layers.
struct ContentMaskFrame {
    static thread_local const ContentMaskFrame* current;
    const ContentMaskFrame* previous=current;
    const CALayer* layer;
    SkCanvas* canvas;
    std::vector<std::shared_ptr<Internal::LayerContentMask>> localProviders;
    const std::vector<std::shared_ptr<Internal::LayerContentMask>>* providers=nullptr;
    ContentMaskFrame(const CALayer* value,SkCanvas* target,
                     const std::vector<std::weak_ptr<Internal::LayerContentMask>>& local)
        :layer(value),canvas(target) {
        if(previous&&previous->canvas==canvas)providers=previous->providers;
        for(const auto& weak:local)if(const auto mask=weak.lock();mask&&mask->affectsSubtree()) {
            if(localProviders.empty()&&providers)localProviders=*providers;
            localProviders.push_back(mask);providers=&localProviders;
        }
        current=this;
    }
    ~ContentMaskFrame(){current=previous;}
};
thread_local const ContentMaskFrame* ContentMaskFrame::current=nullptr;
}

bool CALayer::layerTreeIsDirty = true;
void CALayer::setLayerTreeIsDirty() {
    layerTreeIsDirty = true;
}

bool CALayer::isPartOfPresentedHierarchy() const {
    return _isPartOfPresentedHierarchy || (!delegate.expired() && delegate.lock()->isHierarchyRoot());
}

void CALayer::setLayerTreeDirtyIfNeeded() const {
    if (isPartOfPresentedHierarchy())
        CALayer::setLayerTreeIsDirty();
}

void CALayer::updateIsPartOfPresentedHierarchy(bool value) {
    _isPartOfPresentedHierarchy = value;
    if (_mask) {
        _mask->updateIsPartOfPresentedHierarchy(isPartOfPresentedHierarchy());
    }
    for (auto sublayer : _sublayers) {
        sublayer->updateIsPartOfPresentedHierarchy(isPartOfPresentedHierarchy());
    }
}

NXFloat CALayer::defaultAnimationDuration = 0.3f;
int CALayer::maxFramerateRequired = 0;

CALayer::CALayer() = default;

CALayer::CALayer(CALayer* layer) {
    delegate = layer->delegate;
    _bounds = layer->_bounds;
    _transform = layer->_transform;
    _position = layer->_position;
    _presentationOffsetY = layer->_presentationOffsetY;
    _presentationRotationY = layer->_presentationRotationY;
    _presentationVisualTransform = layer->_presentationVisualTransform;
    _snapshotSuppressed = layer->_snapshotSuppressed;
    _presentationSourceUses = layer->_presentationSourceUses;
    _anchorPoint = layer->_anchorPoint;
    _opacity = layer->_opacity;
    _zPosition = layer->_zPosition;
    _focusRenderScale = layer->_focusRenderScale;
    _backgroundColor = layer->_backgroundColor;
    _isHidden = layer->_isHidden;
    _groupsLiveBlur = layer->_groupsLiveBlur;
    _drawsAboveSiblingsForFocus = layer->_drawsAboveSiblingsForFocus;
    _cornerRadius = layer->_cornerRadius;
    _configuredCornerRadii = layer->_configuredCornerRadii;
    _cornerCurve = layer->_cornerCurve;
    _borderWidth = layer->_borderWidth;
    _borderColor = layer->_borderColor;
    _shadowColor = layer->_shadowColor;
//    _shadowPath = layer->_shadowPath;
    _shadowOffset = layer->_shadowOffset;
    _shadowRadius = layer->_shadowRadius;
    _shadowOpacity = layer->_shadowOpacity;
    _mask = layer->_mask;
    _contentMasks = layer->_contentMasks;
    _overflowDecoration = layer->_overflowDecoration;
    _foregroundPortal = layer->_foregroundPortal;
    _masksToBounds = layer->_masksToBounds;
    _contents = layer->_contents; // XXX: we should make a copy here
    _contentsScale = layer->_contentsScale;
    _superlayer = layer->_superlayer;
    _sublayers = layer->_sublayers;
    _lensSourceOwners = layer->_lensSourceOwners;
    _contentsGravity = layer->_contentsGravity;
}

void CALayer::setContentsScale(NXFloat contentsScale) {
    if (_contentsScale == contentsScale) return;
    onWillSet("contentsScale");
    _contentsScale = contentsScale;
    if (_presentation && !animations.contains("contentsScale"))
        _presentation->_contentsScale = contentsScale;
}

void CALayer::setScaleModifier(NXFloat scaleModifier) {
    if (_scaleModifier == scaleModifier) return;
    onWillSet("scaleModifier");
    _scaleModifier = scaleModifier;
}

void CALayer::setAnchorPoint(NXKit::NXPoint anchorPoint) {
    if (_anchorPoint == anchorPoint) return;
    onWillSet("anchorPoint");
    _anchorPoint = anchorPoint;
}

void CALayer::setBackgroundColor(const std::optional<UIColor>& backgroundColor) {
    if (_backgroundColor == backgroundColor) return;
    onWillSet("backgroundColor");
    _backgroundColor = backgroundColor;
}

void CALayer::setBorderColor(const std::optional<UIColor>& borderColor) {
    if (_borderColor == borderColor) return;
    onWillSet("borderColor");
    _borderColor = borderColor;
}

void CALayer::setBorderWidth(NXFloat borderWidth) {
    if (_borderWidth == borderWidth) return;
    onWillSet("borderWidth");
    _borderWidth = borderWidth;
}

void CALayer::setShadowColor(const std::optional<UIColor>& shadowColor) {
    if (_shadowColor == shadowColor) return;
    onWillSet("shadowColor");
    _shadowColor = shadowColor;
}

void CALayer::setShadowOffset(NXPoint shadowOffset) {
    if (_shadowOffset == shadowOffset) return;
    onWillSet("shadowOffset");
    _shadowOffset = shadowOffset;
}

void CALayer::setShadowRadius(NXFloat shadowRadius) {
    if (_shadowRadius == shadowRadius) return;
    onWillSet("shadowRadius");
    _shadowRadius = shadowRadius;
}

void CALayer::setShadowOpacity(NXFloat shadowOpacity) {
    if (_shadowOpacity == shadowOpacity) return;
    onWillSet("shadowOpacity");
    _shadowOpacity = shadowOpacity;
}

void CALayer::setOpacity(NXFloat opacity) {
    if (_opacity == opacity) return;
    onWillSet("opacity");
    _opacity = opacity;
}

void CALayer::setBounds(NXKit::NXRect bounds) {
    if (_bounds == bounds) return;
    onWillSet("bounds");
    _bounds = bounds;
}

void CALayer::setPosition(NXKit::NXPoint position) {
    if (_position == position) return;
    onWillSet("position");
    _position = position;
}

void CALayer::setPresentationOffsetY(NXFloat offset) {
    if (_presentationOffsetY == offset) return;
    onWillSet("presentationOffsetY");
    _presentationOffsetY = offset;
}

void CALayer::setPresentationRotationY(NXFloat degrees) {
    if (_presentationRotationY == degrees) return;
    onWillSet("presentationRotationY");
    _presentationRotationY = degrees;
}

void CALayer::setPresentationVisualTransform(NXAffineTransform transform) {
    if (_presentationVisualTransform == transform) return;
    _presentationVisualTransform = transform;
    if (_presentation) _presentation->_presentationVisualTransform = transform;
    setLayerTreeDirtyIfNeeded();
}

void CALayer::setSnapshotSuppressed(bool suppressed) {
    if (_snapshotSuppressed == suppressed) return;
    _snapshotSuppressed = suppressed;
    if (_presentation) _presentation->_snapshotSuppressed = suppressed;
    setLayerTreeDirtyIfNeeded();
}

NXTransform3D CALayer::presentationTransform() const {
    const auto combined = _presentationVisualTransform.isIdentity() ? _transform :
        NXTransform3DMakeAffineTransform(_presentationVisualTransform).concat(_transform);
    if (_presentationRotationY == 0) return combined;
    auto perspective = NXTransform3D::identity;
    perspective.m34 = -1 / std::max(1.f, _bounds.width() * 2.5f);
    return perspective.rotationBy(_presentationRotationY, 0, 1, 0).concat(combined);
}

void CALayer::setZPosition(NXKit::NXFloat zPosition) {
    if (_zPosition == zPosition) return;
    onWillSet("zPosition");
    _zPosition = zPosition;
}

void CALayer::setDrawsAboveSiblingsForFocus(bool elevated) {
    if (_drawsAboveSiblingsForFocus == elevated) return;
    _drawsAboveSiblingsForFocus = elevated;
    if (_presentation) _presentation->_drawsAboveSiblingsForFocus = elevated;
    setLayerTreeDirtyIfNeeded();
}

void CALayer::setFocusRenderScale(NXFloat scale) {
    if (_focusRenderScale == scale) return;
    onWillSet("focusRenderScale");
    _focusRenderScale = scale;
}

NXAffineTransform CALayer::localRenderingTransform() const {
    const auto transform = renderingTransform();
    if (_focusRenderScale == 1) return transform;
    const auto scale = _focusRenderScale;
    const auto offset = (1 - scale) * .5f;
    return NXAffineTransform{scale, 0, 0, scale, _bounds.width() * offset, _bounds.height() * offset} * transform;
}

bool CALayer::rendersBefore(const CALayer& sibling) const {
    if (_drawsAboveSiblingsForFocus != sibling._drawsAboveSiblingsForFocus)
        return !_drawsAboveSiblingsForFocus;
    return _zPosition < sibling._zPosition;
}

namespace {
constexpr std::array<const char*,4> configuredCornerKeys = {
    "configuredCornerRadius.topLeft", "configuredCornerRadius.topRight",
    "configuredCornerRadius.bottomLeft", "configuredCornerRadius.bottomRight"
};
}
void CALayer::setConfiguredCornerRadii(const std::array<NXFloat,4>& radii) {
    const auto old = _configuredCornerRadii.value_or(std::array<NXFloat,4>{_cornerRadius,_cornerRadius,_cornerRadius,_cornerRadius});
    for (size_t i=0;i<4;++i) if (old[i] != radii[i]) onWillSet(configuredCornerKeys[i]);
    _configuredCornerRadii = radii;
    if (_presentation) {
        if (!_presentation->_configuredCornerRadii) _presentation->_configuredCornerRadii = old;
        for (size_t i=0;i<4;++i) if (!animations.contains(configuredCornerKeys[i]))
            (*_presentation->_configuredCornerRadii)[i] = radii[i];
    }
    if (old != radii) setNeedsDisplay();
}
void CALayer::setCornerRadius(NXFloat cornerRadius) {
    if (_cornerRadius == cornerRadius) return;
    onWillSet("cornerRadius");
    _cornerRadius = cornerRadius;
}

void CALayer::setCornerCurve(CALayerCornerCurve curve) {
    if (curve != CALayerCornerCurve::circular && curve != CALayerCornerCurve::continuous) {
        throw std::invalid_argument("CALayer cornerCurve must be circular or continuous");
    }
    if (_cornerCurve == curve) return;
    _cornerCurve = curve;
    if (_presentation) _presentation->setCornerCurve(curve);
    setNeedsDisplay();
}

void CALayer::setTransform(NXTransform3D transform) {
    if (_transform == transform) return;
    onWillSet("transform");
    _transform = transform;
}

void CALayer::setAffineTransform(NXAffineTransform transform) {
    this->setTransform(NXTransform3DMakeAffineTransform(transform));
}

NXAffineTransform CALayer::affineTransform() {
    return NXTransform3DGetAffineTransform(_transform);
}

void CALayer::setHidden(bool hidden) {
    _isHidden = hidden;
    setLayerTreeDirtyIfNeeded();
}

void CALayer::setContents(std::shared_ptr<CGImage> contents) {
    _contents = std::move(contents);
    // A view regenerates its bitmap after animation geometry is sampled.
    // Contents are not animated here; show the new bitmap in this frame.
    if (_presentation) _presentation->_contents = _contents;
    setLayerTreeDirtyIfNeeded();
}

void CALayer::setMask(const std::shared_ptr<CALayer>& mask) {
    if (_mask == mask || mask.get() == this) return;

    // A mask cannot be an ancestor of the layer it masks. Apart from creating a
    // render cycle, Core Animation requires a mask not to have a superlayer.
    for (auto ancestor = _superlayer.lock(); ancestor; ancestor = ancestor->_superlayer.lock()) {
        if (ancestor == mask) return;
    }

    if (_mask) {
        _mask->_superlayer.reset();
        _mask->updateIsPartOfPresentedHierarchy(false);
    }

    if (mask && !mask->_superlayer.expired()) {
        mask->removeFromSuperlayer();
    }

    _mask = mask;
    if (_mask) {
        _mask->_superlayer = shared_from_this();
        _mask->updateIsPartOfPresentedHierarchy(isPartOfPresentedHierarchy());
    }
    setLayerTreeDirtyIfNeeded();
}

void CALayer::addSublayer(const std::shared_ptr<CALayer>& layer) {
    layer->removeFromSuperlayer();
    _sublayers.push_back(layer);
    layer->_superlayer = this->shared_from_this();
    layer->updateIsPartOfPresentedHierarchy(isPartOfPresentedHierarchy());
    setLayerTreeDirtyIfNeeded();
}

void CALayer::insertSublayerAt(const std::shared_ptr<CALayer>& layer, int index) {
    layer->removeFromSuperlayer();
    _sublayers.insert(_sublayers.begin() + index, layer);
    layer->_superlayer = this->shared_from_this();
    layer->updateIsPartOfPresentedHierarchy(isPartOfPresentedHierarchy());
    setLayerTreeDirtyIfNeeded();
}

void CALayer::insertSublayerAbove(const std::shared_ptr<CALayer>& layer, const std::shared_ptr<CALayer>& sibling) {
    // TODO: Need to implement
}

void CALayer::insertSublayerBelow(const std::shared_ptr<CALayer>& layer, const std::shared_ptr<CALayer>& sibling) {
    auto itr = std::find(_sublayers.cbegin(), _sublayers.cend(), sibling);
    if (itr == _sublayers.cend()) { return; }

    layer->removeFromSuperlayer();
    _sublayers.insert(itr, layer);
    layer->_superlayer = this->shared_from_this();
    layer->updateIsPartOfPresentedHierarchy(isPartOfPresentedHierarchy());
    setLayerTreeDirtyIfNeeded();
}

void CALayer::removeFromSuperlayer() {
    auto super = _superlayer.lock();
    if (super == nullptr) return;

    if (super->_mask.get() == this) {
        super->setMask(nullptr);
        return;
    }

    // Find and remove this from superlayer
    super->_sublayers.erase(std::remove(super->_sublayers.begin(), super->_sublayers.end(), shared_from_this()), super->_sublayers.end());
    _superlayer.reset();
    updateIsPartOfPresentedHierarchy(false);
    super->setLayerTreeDirtyIfNeeded();
}

NXFloat CALayer::renderingCornerRadius() const {
    if (!_configuredCornerRadii) return _cornerRadius;
    return *std::min_element(_configuredCornerRadii->begin(),_configuredCornerRadii->end());
}
void CALayer::draw(SkCanvas* context) {}

void CALayer::skiaRender(SkCanvas* canvas) {
    skiaRender(canvas, false);
}

void CALayer::skiaRender(SkCanvas* canvas, bool fromForegroundPortal, RenderMode mode) {
    if ((_snapshotSuppressed || _presentationSourceUses) && mode == RenderMode::normal) return;
    if (!fromForegroundPortal) {
        if (const auto portal = _foregroundPortal.lock(); portal && portal->canDefer()) return;
    }
    const ContentMaskFrame maskFrame(this,canvas,_contentMasks);
    if (Internal::RenderPerformance::current) ++Internal::RenderPerformance::current->layers;
    if (_lensSourceOwners) {
        std::erase_if(*_lensSourceOwners, [](const auto& owner) { return owner.expired(); });
        for (const auto& weakOwner : *_lensSourceOwners) if (const auto owner = weakOwner.lock()) {
            const CALayer* sourceRoot = this;
            for (auto parent = _superlayer.lock(); parent; parent = parent->_superlayer.lock()) sourceRoot = parent.get();
            const CALayer* ownerRoot = owner.get();
            bool sourceContainsOwner = owner.get() == this;
            for (auto parent = owner->_superlayer.lock(); parent; parent = parent->_superlayer.lock()) {
                sourceContainsOwner = sourceContainsOwner || parent.get() == this
                    || parent->_lensSourceOwners == _lensSourceOwners;
                ownerRoot = parent.get();
            }
            if (!sourceContainsOwner && sourceRoot == ownerRoot) return;
        }
    }
    // Do not render is hidden
    if (_isHidden || _opacity < 0.001f || std::abs(_presentationRotationY) > 90) return;

    // Initial save 1
    canvas->save();

    auto matrix = CATransform3DMakeTranslation(_position.x, _position.y + _presentationOffsetY, _zPosition)
        .concat(presentationTransform());

    const bool snapshotRoot = mode == RenderMode::snapshotRoot;
    // Set Origin matrix
    if (!snapshotRoot) canvas->concat(matrix.toSkM44());

    // Origin matrix save 2
    canvas->save();

    // Set Anchor matrix
    if (!snapshotRoot)
        canvas->concat(CATransform3DMakeTranslation(-_bounds.width() * _anchorPoint.x, -_bounds.height() * _anchorPoint.y, 0).toSkM44());

    canvas->concat(NXTransform3DMakeAffineTransform(localRenderingTransform()).toSkM44());

    // Isolate masked content before drawing it. Initializing from the previous
    // canvas contents is required for backdrop effects such as CABlurLayer to
    // keep seeing the pixels behind this layer.
    const auto localBounds = SkRect::MakeWH(_bounds.width(), _bounds.height());
    // Only a clipped layer bounds all of its descendants' output. An
    // unclipped parent's children, shadows or backdrop effects can still be
    // visible outside its own bounds, so it must always be traversed.
    if (_masksToBounds && canvas->quickReject(localBounds)) {
        if (Internal::RenderPerformance::current) ++Internal::RenderPerformance::current->rejected;
        canvas->restore();
        canvas->restore();
        return;
    }
    const bool needsCornerShape = _configuredCornerRadii.has_value() || _masksToBounds || _backgroundColor.has_value()
        || (_shadowColor && _shadowColor->a() > 0 && _shadowOpacity > 0)
        || (_borderColor && _borderWidth > 0);
    const auto cornerShape = needsCornerShape
        ? (_configuredCornerRadii ? Internal::layerCornerPath(_bounds.size, *_configuredCornerRadii, _cornerCurve)
                                  : Internal::layerCornerPath(_bounds.size, _cornerRadius, _cornerCurve)) : SkPath();
    if (_mask) {
        SkCanvas::SaveLayerRec maskedContent(
            &localBounds,
            nullptr,
            SkCanvas::kInitWithPrevious_SaveLayerFlag
        );
        canvas->saveLayer(maskedContent);
    }

    // Masks To Bounds
    if (_masksToBounds) {
        canvas->save();
        canvas->clipPath(cornerShape, true);
    }

    SkPaint paint;
    paint.setAntiAlias(true);

    // A flat fill (including a presentation dimmer) is one draw. Its
    // opacity can be applied directly without copying the entire backdrop.
    const bool flatFill = _opacity < 1 && _backgroundColor && !_contents &&
        _sublayers.empty() && !_shadowColor && !_borderColor && !_mask &&
        _contentMasks.empty() && !Internal::LayerContentPaint::current &&
        typeid(*this) == typeid(CALayer);
    const bool isolateOpacity = _opacity < 1 && !flatFill;
    if (isolateOpacity) {
        // Backdrop layers nested in an opacity group must still see the
        // already-rendered pixels behind the group. A transparent offscreen
        // surface makes blur and refraction disappear for every intermediate
        // opacity, then snap on when opacity reaches exactly one.
        SkPaint opacityPaint;
        opacityPaint.setAlphaf(_opacity);
        auto drawingBounds = localBounds;
        if (!_masksToBounds) drawingBounds.outset(renderingOutset(), renderingOutset());
        SkCanvas::SaveLayerRec opacityLayer(
            &drawingBounds,
            &opacityPaint,
            SkCanvas::kInitWithPrevious_SaveLayerFlag
        );
        canvas->saveLayer(opacityLayer);
    }

    // Update current Tint environment
    if (!delegate.expired()) delegate.lock()->updateCurrentEnvironment();

    // Shadow
    if (_shadowColor.has_value() && _shadowColor->a() > 0 && _shadowOpacity > 0) {
        const SkScalar sigma = _shadowRadius;
        SkPaint shadowPaint;
        shadowPaint.setAntiAlias(true);
        // CALayer geometry and shadowRadius are in points. Respect the canvas
        // transform so a 2x/3x target does not shrink the blur to device pixels.
        shadowPaint.setMaskFilter(SkMaskFilter::MakeBlur(kNormal_SkBlurStyle, sigma, true));
        shadowPaint.setColor(_shadowColor.value().withAlphaComponent((NXFloat(_shadowColor.value().a()) / 255.0f) * _shadowOpacity).raw());

        canvas->save();
        canvas->translate(_shadowOffset.x, _shadowOffset.y);
        canvas->drawPath(cornerShape, shadowPaint);
        canvas->restore();
    }

    // Background color
    if (_backgroundColor.has_value()) {
        paint.setColor(_backgroundColor->raw());
        Internal::LayerContentPaint::configure(paint, *_backgroundColor);
        if (flatFill) paint.setAlphaf(paint.getAlphaf() * _opacity);

        // An existing rounded clip already supplies edge coverage.
        if (_masksToBounds) canvas->drawPaint(paint);
        else canvas->drawPath(cornerShape, paint);
        paint.setBlender(nullptr);
    }

    // A corner configuration rounds the layer's own output even when its
    // descendants may overflow. clipsToBounds controls descendants separately.
    const bool clipsOwnOutput = _configuredCornerRadii.has_value() && !_masksToBounds;
    if (clipsOwnOutput) { canvas->save(); canvas->clipPath(cornerShape,true); }

    // Contents
    if (_contents && _bounds.size.valid() && _bounds.size != NXSize()) {
        auto contentsGravity = ContentsGravityTransformation(this);
        auto width = _contents->size().width * contentsGravity.scale.width / _contentsScale;
        auto height = _contents->size().height * contentsGravity.scale.height / _contentsScale;
        auto x = (_bounds.size.width - width) / 2.0f + contentsGravity.offset.x;
        auto y = (_bounds.size.height - height) / 2.0f + contentsGravity.offset.y;

        // Contents maxrix save 4
        canvas->save();
        canvas->translate(x, y);

        SkPaint imgPaint;
        imgPaint.setAntiAlias(true);

        if (_isContentsTemplate) {
            imgPaint.setColorFilter(SkColorFilters::Blend(UIColor::tint.raw(), SkBlendMode::kSrcIn));
        }
        if (Internal::LayerContentPaint::current) {
            // Preserve semantic identity through the cached glyph bitmap.
            // A photograph or multicolor attributed run has no single ink.
            if (auto view = std::dynamic_pointer_cast<UIView>(delegate.lock())) {
                if (_isContentsTemplate) {
                    Internal::LayerContentPaint::configure(imgPaint, view->tintColor());
                } else if (auto label = std::dynamic_pointer_cast<UILabel>(view); label) {
                    auto color = label->textColor();
                    if (const auto& text = label->attributedText()) {
                        // Button configurations append attributes to the base run.
                        // Full-range overrides still describe one foreground color.
                        for (const auto& run : text->runs()) {
                            const auto& attributes = run.attributes;
                            if (attributes.backgroundColor || (attributes.foregroundColor &&
                                (run.location != 0 || run.length != text->length()))) {
                                color = UIColor::clear;
                                break;
                            }
                            if (attributes.foregroundColor) color = *attributes.foregroundColor;
                        }
                    }
                    Internal::LayerContentPaint::configure(imgPaint, color == UIColor::tint ? label->tintColor() : color);
                }
            }
        }

        canvas->drawImageRect(_contents->pointee, {
            float(0),
            float(0),
            float(width),
            float(height)
        }, SkSamplingOptions(SkFilterMode::kLinear), &imgPaint);

        // Contents matrix save 4 // restore
        canvas->restore();
    }

    const bool extendsOwnOutput = clipsOwnOutput && renderingOutset() > 0;
    if (extendsOwnOutput) canvas->restore();
    draw(canvas);
    if (clipsOwnOutput && !extendsOwnOutput) canvas->restore();

    renderSublayers(canvas);

    // Border
    if (_borderColor.has_value() && _borderWidth > 0) {
        paint.setColor(_borderColor->raw());
        paint.setStyle(SkPaint::Style::kStroke_Style);
        // Center the stroke on the boundary and retain its inside half, as
        // UIKit does. The rounded clip owns the outside edge's AA coverage.
        paint.setStrokeWidth(_borderWidth * 2);
        canvas->save();
        if (!_masksToBounds) canvas->clipPath(cornerShape, true);
        canvas->drawPath(cornerShape, paint);
        canvas->restore();
    }

    if (isolateOpacity) {
        canvas->restore();
    }

    if (_masksToBounds) {
        canvas->restore();
    }

    if (auto decoration = _overflowDecoration.lock()) {
        canvas->save();
        canvas->translate(-_bounds.origin.x, -_bounds.origin.y);
        decoration->draw(*canvas, _bounds, _opacity);
        canvas->restore();
    }

    if (_mask) {
        // Render the mask into a transparent layer and use only its alpha to
        // retain the corresponding pixels from the destination content.
        SkPaint maskPaint;
        maskPaint.setBlendMode(SkBlendMode::kDstIn);
        canvas->saveLayer(&localBounds, &maskPaint);
        canvas->save();
        canvas->concat(CATransform3DMakeTranslation(-_bounds.origin.x, -_bounds.origin.y, 0).toSkM44());
        _mask->presentationOrSelf()->skiaRender(canvas);
        canvas->restore();
        canvas->restore();

        // Composite the now-masked content back over the original backdrop.
        canvas->restore();
    }

    // Reset Anchor to Origin matrix
    // Origin matrix save 2 // restore
    canvas->restore();

    // Initial save 1 // restore
    canvas->restore();
//    printf("End!\n");
}

Internal::LayerForegroundPortal::LayerForegroundPortal(const std::shared_ptr<CALayer>& source,
                                                        const std::shared_ptr<CALayer>& destination)
    : _source(source), _destination(destination) {}

std::shared_ptr<Internal::LayerForegroundPortal> Internal::LayerForegroundPortal::attach(
        const std::shared_ptr<CALayer>& source, const std::shared_ptr<CALayer>& destination) {
    auto portal = std::shared_ptr<LayerForegroundPortal>(new LayerForegroundPortal(source, destination));
    source->_foregroundPortal = portal;
    if (const auto active = source->presentation()) active->_foregroundPortal = portal;
    source->setNeedsDisplay();
    return portal;
}

SkM44 Internal::LayerForegroundPortal::localTransform(const CALayer& layer) {
    auto matrix = CATransform3DMakeTranslation(layer._position.x, layer._position.y + layer._presentationOffsetY, layer._zPosition)
        .concat(layer.presentationTransform()).toSkM44();
    matrix.preTranslate(-layer._bounds.width() * layer._anchorPoint.x, -layer._bounds.height() * layer._anchorPoint.y);
    matrix.preConcat(NXTransform3DMakeAffineTransform(layer.localRenderingTransform()).toSkM44());
    return matrix;
}

bool Internal::LayerForegroundPortal::resolve(LayerPath& sourcePath, SkM44& fromCommon) const {
    const auto source = _source.lock();
    const auto destination = _destination.lock();
    if (!source || !destination) return false;
    LayerPath destinationPath;
    for (auto layer = source; layer; layer = layer->_superlayer.lock()) sourcePath.push_back(layer);
    for (auto layer = destination; layer; layer = layer->_superlayer.lock()) destinationPath.push_back(layer);

    std::shared_ptr<CALayer> common;
    while (!sourcePath.empty() && !destinationPath.empty() && sourcePath.back() == destinationPath.back()) {
        common = sourcePath.back();
        sourcePath.pop_back();
        destinationPath.pop_back();
    }
    if (!common || sourcePath.empty() || destinationPath.empty()) return false;
    const auto sourceBranch = sourcePath.back()->presentationOrSelf();
    const auto destinationBranch = destinationPath.back()->presentationOrSelf();
    const auto& siblings = common->_sublayers;
    if (destinationBranch->rendersBefore(*sourceBranch) ||
        (!sourceBranch->rendersBefore(*destinationBranch) &&
         std::ranges::find(siblings, sourcePath.back()) >= std::ranges::find(siblings, destinationPath.back()))) return false;

    // An explicit ancestor mask composites the whole subtree as a group.
    // Keep that source in its ordinary render pass.
    for (auto ancestor = std::next(sourcePath.begin()); ancestor != sourcePath.end(); ++ancestor)
        if ((*ancestor)->presentationOrSelf()->_mask) return false;

    SkM44 toCommon;
    for (auto node = destinationPath.rbegin(); node != destinationPath.rend(); ++node) {
        const auto layer = (*node)->presentationOrSelf();
        if (layer->_isHidden || layer->_opacity < .001f || layer->_mask) return false;
        toCommon.preConcat(localTransform(*layer));
        if (*node != destination)
            toCommon.preTranslate(-layer->_bounds.origin.x, -layer->_bounds.origin.y);
    }
    return toCommon.isFinite() && toCommon.invert(&fromCommon);
}

bool Internal::LayerForegroundPortal::canDefer() const {
    LayerPath sourcePath;
    SkM44 fromCommon;
    return resolve(sourcePath, fromCommon);
}

void Internal::LayerForegroundPortal::draw(SkCanvas* canvas) const {
    LayerPath sourcePath;
    SkM44 fromCommon;
    if (!resolve(sourcePath, fromCommon)) return;
    SkAutoCanvasRestore restore(canvas, true);
    canvas->concat(fromCommon);
    NXFloat alpha = 1;
    for (auto ancestor = sourcePath.rbegin(); ancestor != std::prev(sourcePath.rend()); ++ancestor) {
        const auto layer = (*ancestor)->presentationOrSelf();
        alpha *= layer->_opacity;
        if (layer->_isHidden || alpha < .001f) return;
        canvas->concat(localTransform(*layer));
        if (layer->_masksToBounds) {
            const auto path = layer->_configuredCornerRadii
                ? layerCornerPath(layer->_bounds.size, *layer->_configuredCornerRadii, layer->_cornerCurve)
                : layerCornerPath(layer->_bounds.size, layer->_cornerRadius, layer->_cornerCurve);
            canvas->clipPath(path, true);
        }
        canvas->translate(-layer->_bounds.origin.x, -layer->_bounds.origin.y);
    }
    if (alpha < 1) {
        SkPaint opacity;
        opacity.setAlphaf(alpha);
        canvas->saveLayer(SkCanvas::SaveLayerRec(nullptr, &opacity, SkCanvas::kInitWithPrevious_SaveLayerFlag));
    }
    sourcePath.front()->presentationOrSelf()->skiaRender(canvas, true);
}

void CALayer::renderSublayers(SkCanvas* canvas) {
    std::vector<std::shared_ptr<Internal::LayerContentMask>> masks;
    const auto frame=ContentMaskFrame::current;
    if(frame&&frame->layer==this&&frame->canvas==canvas&&frame->providers)
        for(const auto& mask:*frame->providers)if(mask->active(*this))masks.push_back(mask);
    for(const auto& weak:_contentMasks)
        if(const auto mask=weak.lock();mask&&!mask->affectsSubtree()&&mask->active(*this))masks.push_back(mask);
    const auto viewport=SkRect::MakeWH(_bounds.width(),_bounds.height());
    const auto sortsBefore=[](const auto& a,const auto& b){return a->rendersBefore(*b);};
    auto* metrics=Internal::RenderPerformance::current;
    const auto sortedSublayers=[&] {
        Internal::RenderPerformanceScope timer(metrics?&metrics->sortMs:nullptr);
        // Retain the snapshot across custom drawing callbacks.
        auto children=_sublayers;
        if(!std::is_sorted(children.begin(),children.end(),sortsBefore)) {
            if(metrics)++metrics->sorts;
            std::stable_sort(children.begin(),children.end(),sortsBefore);
        }
        return children;
    }();
    const auto renderChildren=[&](SkCanvas* target) {
        target->save();
        target->concat(CATransform3DMakeTranslation(-_bounds.origin.x,-_bounds.origin.y,0).toSkM44());
        const auto providers = frame && frame->providers
            ? std::span<const std::shared_ptr<Internal::LayerContentMask>>(*frame->providers)
            : std::span<const std::shared_ptr<Internal::LayerContentMask>>{};
        auto blurGroup = _groupsLiveBlur && masks.empty()
            ? Internal::LiveBlurGroup::create(*this, target, providers) : nullptr;
        auto* childCanvas = blurGroup ? blurGroup->canvas() : target;
        for(const auto& sublayer:sortedSublayers)sublayer->presentationOrSelf()->skiaRender(childCanvas);
        target->restore();
    };
    if(!masks.empty()) {
        canvas->save();canvas->clipRect(viewport);
        for(const auto& mask:masks)mask->drawBackdrop(canvas,*this);
        canvas->restore();
        // A bounded analytic fade can be applied after drawing the children:
        // restore the frozen prefix through the inverse mask with Src. Shader
        // clip coverage interpolates old and new RGBA, including transparent
        // backdrops. Children still draw exactly once and see the real prefix,
        // so nested backdrop filters retain their original input.
        auto* device=SkCanvasPriv::TopDevice(canvas);
        // A fractional/curved outer clip must be applied once to the complete
        // result, rather than once per child and again to the restored prefix.
        bool bounded=_masksToBounds&&device&&device->isClipRect()&&!device->isClipAntiAliased()
            &&device->devClipBounds()==device->bounds()
            &&device->imageInfo().alphaType()!=kOpaque_SkAlphaType
            &&device->surfaceProps().pixelGeometry()==kUnknown_SkPixelGeometry;
        SkRegion affected;
        sk_sp<SkShader> combined;
        const auto toDevice=device?SkMatrix::Concat(device->globalToDevice().asM33(),canvas->getTotalMatrix()):SkMatrix::I();
        // Isolation also defines the sampling boundary for descendant filters.
        // Reuse the current device only when it has that exact boundary;
        // embedded/clipped viewports keep their own isolated device.
        bounded=bounded&&toDevice.rectStaysRect()&&toDevice.mapRect(viewport)==SkRect::Make(device->bounds());
        if(bounded)for(const auto& mask:masks) {
            const auto regions=mask->affectedRegions(*this);
            auto shader=mask->contentShader(*this);
            if(!regions||!shader){bounded=false;break;}
            combined=combined?SkShaders::Blend(SkBlendMode::kDstIn,std::move(combined),std::move(shader)):std::move(shader);
            for(auto rect:*regions) {
                if(!rect.isFinite()){bounded=false;break;}
                if(!rect.intersect(viewport))continue;
                auto mapped=toDevice.mapRect(rect);
                if(!mapped.isFinite()){bounded=false;break;}
                SkIRect pixels;mapped.roundOut(&pixels);
                if(pixels.intersect(device->bounds())&&pixels.intersect(device->devClipBounds()))
                    affected.op(pixels,SkRegion::kUnion_Op);
            }
            if(!bounded)break;
        }
        struct Prefix {SkIRect pixels,subset;sk_sp<SkImage> image;};
        std::vector<Prefix> prefixes;
        const auto uniformPrefix=bounded?Internal::uniformLayerPrefix(device):nullptr;
        if(bounded)for(SkRegion::Iterator it(affected);!it.done();it.next()) {
            if(uniformPrefix){prefixes.push_back({it.rect(),{},nullptr});continue;}
            const auto snapshot=device->snapSpecial(it.rect(),true);
            auto image=snapshot?snapshot->asImage():nullptr;
            if(!image){bounded=false;break;}
            prefixes.push_back({it.rect(),snapshot->subset(),std::move(image)});
        }
        if(bounded) {
            if(metrics) {
                ++metrics->boundedMasks;
                if(uniformPrefix)metrics->uniformMaskPrefixes+=prefixes.size();
                for(const auto& prefix:prefixes)metrics->preservedMaskPixels+=uint64_t(prefix.pixels.width())*prefix.pixels.height();
            }
            renderChildren(canvas);
            if(!prefixes.empty()) {
                canvas->save();canvas->clipRect(viewport);
                canvas->clipShader(SkShaders::Blend(SkBlendMode::kDstOut,SkShaders::Color(SK_ColorWHITE),std::move(combined)));
                canvas->setMatrix(device->deviceToGlobal());
                SkPaint restore;restore.setBlendMode(SkBlendMode::kSrc);
                for(const auto& prefix:prefixes) {
                    if(uniformPrefix){restore.setShader(uniformPrefix);canvas->drawRect(SkRect::Make(prefix.pixels),restore);}
                    else canvas->drawImageRect(prefix.image,SkRect::Make(prefix.subset),SkRect::Make(prefix.pixels),
                        SkSamplingOptions(),&restore,SkCanvas::kStrict_SrcRectConstraint);
                }
                canvas->restore();
            }
            return;
        }
        if(metrics)++metrics->isolatedMasks;
        canvas->save();
        for(const auto& mask:masks) {
            auto shader=mask->contentShader(*this);
            if(!shader) {
                SkPictureRecorder recorder;mask->draw(recorder.beginRecording(viewport),*this);
                const auto picture=recorder.finishRecordingAsPicture();
                shader=picture->makeShader(SkTileMode::kClamp,SkTileMode::kClamp,SkFilterMode::kLinear,nullptr,&viewport);
            }
            canvas->clipShader(std::move(shader));
        }
        // Src interpolates the complete child result with its backdrop without
        // adding translucent pixels twice. Initialization preserves nested blur.
        SkPaint restore;restore.setBlendMode(SkBlendMode::kSrc);
        canvas->saveLayer(SkCanvas::SaveLayerRec(&viewport,&restore,SkCanvas::kInitWithPrevious_SaveLayerFlag));
    }
    renderChildren(canvas);
    if(!masks.empty()){canvas->restore();canvas->restore();}
}

NXRect CALayer::getFrame() {
    // Create a rectangle based on `bounds.size` * `transform` at `position` offset by `anchorPoint`
    auto transformedBounds = _bounds.applying(_transform);

    auto anchorPointOffset = NXPoint(
            transformedBounds.width() * _anchorPoint.x,
            transformedBounds.height() * _anchorPoint.y
    );

    return {
            _position.x - anchorPointOffset.x,
            _position.y - anchorPointOffset.y,
            transformedBounds.width(),
            transformedBounds.height()
    };
}

void CALayer::setFrame(NXRect frame) {
    setPosition(NXPoint(frame.origin.x + (frame.width() * _anchorPoint.x),
                     frame.origin.y + (frame.height() * _anchorPoint.y)));

    auto inverseTransformOpt = affineTransform().inverted();
    if (!inverseTransformOpt.has_value()) {
//        assertionFailure("You tried to set the frame of a CALayer whose transform cannot be inverted. This is undefined behaviour.");
        return;
    }
    auto inverseTransform = inverseTransformOpt.value();


    // If we are shrinking the view with a transform and then setting a
    // new frame, the layer's actual `bounds` is bigger (and vice-versa):
    auto nonTransformedBoundSize = frame.applying(inverseTransform).size;

    auto bounds = _bounds;
    bounds.size = nonTransformedBoundSize;
    setBounds(bounds);
}

std::shared_ptr<CALayer> CALayer::copy() {
    return new_shared<CALayer>(this);
}

std::shared_ptr<CAAction> CALayer::actionForKey(std::string event) const {
    if (!delegate.expired()) return delegate.lock()->actionForKey(event);
    return CALayer::defaultActionForKey(event);
}

std::shared_ptr<CABasicAnimation> CALayer::defaultActionForKey(const std::string& event) {
    auto animation = new_shared<CABasicAnimation>(event);
    animation->duration = CATransaction::animationDuration();
    return animation;
}

std::shared_ptr<CALayer> CALayer::createPresentation() {
    auto _copy = copy();
    _copy->isPresentationForAnotherLayer = true;
    return _copy;
}

void CALayer::display() {
    if (!delegate.expired()) delegate.lock()->display(shared_from_this());
}

// MARK: - Animations
void CALayer::add(const std::shared_ptr<CABasicAnimation>& animation, const std::string& keyPath) {
    auto copy = new_shared<CABasicAnimation>(animation.get());
    copy->creationTime = Timer();

    // animation.fromValue is optional, set it to currently visible state if nil
    if (!copy->fromValue.has_value() && copy->keyPath.has_value()) {
        auto presentation = _presentation;
        if (!presentation) presentation = shared_from_this();

        copy->fromValue = presentation->value(keyPath);
    }

    if (copy->animationGroup)
        copy->animationGroup->queuedAnimations += 1;

    const auto previousAnimation = animations.count(keyPath)
        ? animations[keyPath]
        : nullptr;
    const auto isEmpty = animations.empty();
    animations[keyPath] = copy;
    onDidSetAnimations(isEmpty);

    // Notify the previous group only after the replacement is installed. A
    // completion is allowed to mutate this layer, so it must never observe the
    // animations collection halfway through replacement.
    if (previousAnimation && previousAnimation->animationGroup) {
        const bool continuesSameAnimationGroup =
            previousAnimation->animationGroup == copy->animationGroup;
        previousAnimation->animationGroup->animationDidStop(
            continuesSameAnimationGroup
        );
    }
}

void CALayer::removeAllAnimations() {
    auto isEmpty = animations.empty();
    animations.clear();
    onDidSetAnimations(isEmpty);
}

void CALayer::removeAnimation(const std::string& forKey) {
    auto isEmpty = animations.empty();
    animations.erase(forKey);
    onDidSetAnimations(isEmpty);
}

void CALayer::onWillSet(const std::string& keyPath) {
    setLayerTreeDirtyIfNeeded();
    const auto& animationKey = keyPath;

    auto animation = std::static_pointer_cast<CABasicAnimation>(actionForKey(animationKey));
    if (animation &&
        (this->hasBeenRenderedInThisPartOfOverallLayerHierarchy || animation->wasCreatedInUIAnimateBlock()) &&
        !this->isPresentationForAnotherLayer &&
        !CATransaction::disableActions())
    {
        add(animation, animationKey);
    }
}

void CALayer::onDidSetAnimations(bool wasEmpty) {
    if (!animations.empty() && wasEmpty) {
        UIView::layersWithAnimations.insert(shared_from_this());
        _presentation = createPresentation();
    } else if (animations.empty() && !wasEmpty) {
        _presentation = nullptr;
        UIView::layersWithAnimations.erase(shared_from_this());
    }
}

void CALayer::requestFramerate(const int framerate) {
    maxFramerateRequired = std::max(maxFramerateRequired, framerate);
}

std::optional<AnimatableProperty> CALayer::value(std::string forKeyPath) {
    if (forKeyPath == "backgroundColor") return _backgroundColor;
    if (forKeyPath == "borderColor") return _borderColor;
    if (forKeyPath == "borderWidth") return _borderWidth;
    if (forKeyPath == "shadowColor") return _shadowColor;
    if (forKeyPath == "shadowOffset") return _shadowOffset;
    if (forKeyPath == "shadowRadius") return _shadowRadius;
    if (forKeyPath == "shadowOpacity") return _shadowOpacity;
    if (forKeyPath == "opacity") return _opacity;
    if (forKeyPath == "bounds") return _bounds;
    if (forKeyPath == "transform") return _transform;
    if (forKeyPath == "position") return _position;
    if (forKeyPath == "presentationOffsetY") return _presentationOffsetY;
    if (forKeyPath == "presentationRotationY") return _presentationRotationY;
    if (forKeyPath == "anchorPoint") return _anchorPoint;
    if (forKeyPath == "contentsScale") return _contentsScale;
    if (forKeyPath == "scaleModifier") return _scaleModifier;
    if (forKeyPath == "focusRenderScale") return _focusRenderScale;
    if (forKeyPath == "cornerRadius") return _cornerRadius;
    for (size_t i=0;i<4;++i) if (forKeyPath == configuredCornerKeys[i])
        return _configuredCornerRadii ? (*_configuredCornerRadii)[i] : _cornerRadius;
    return std::nullopt;
}

std::shared_ptr<CALayer> CALayer::presentationOrSelf() {
    if (_presentation) return _presentation;
    return shared_from_this();
}

void CALayer::animateAt(Timer currentTime) {
    auto presentation = createPresentation();

    auto animationsCopy = animations;
    for (auto& animation: animationsCopy) {
        auto animationProgress = animation.second->progressFor(currentTime);
        update(presentation, animation.second, animationProgress);

        // Timing functions may overshoot, cross 1 early, or return to their
        // starting value (a pulse). Completion is a time boundary, not a value.
        const auto end = (animation.second->delay + std::max(0.0, animation.second->duration)) * 1000;
        if (!animation.second->_interactiveElapsed && animation.second->isRemovedOnCompletion &&
            animation.second->elapsedMilliseconds(currentTime) >= end) {
            removeAnimation(animation.first);
            if (animation.second->animationGroup)
                animation.second->animationGroup->animationDidStop(true);
        }
    }

    this->_presentation = animations.empty() ? nullptr : presentation;
    setLayerTreeDirtyIfNeeded();
}

// Writing into `presentation->_...` cause we don't need onWillSet to be triggered
void CALayer::update(std::shared_ptr<CALayer> presentation, std::shared_ptr<CABasicAnimation> animation, float progress) {
    if (!animation->keyPath.has_value() || !animation->fromValue.has_value()) return;

    auto keyPath = animation->keyPath.value();
    auto fromValue = animation->fromValue.value();

    if (keyPath == "focusRenderScale") {
        if (const auto start = std::any_cast<NXFloat>(&fromValue))
            presentation->_focusRenderScale = std::lerp(*start, _focusRenderScale, progress);
        return;
    }

    if (keyPath == "backgroundColor") {
        auto start = any_optional_cast<std::optional<UIColor>>(fromValue);
        if (!start.has_value()) { return; }
        if (!start.value().has_value()) { return; }

        auto end = any_optional_cast<std::optional<UIColor>>(animation->toValue);
        if (!end.has_value()) end = this->_backgroundColor;
        if (!end.has_value()) end = UIColor::clear;
        if (!end.value().has_value()) end = UIColor::clear;

        presentation->setBackgroundColor(start.value()->interpolationTo(end.value().value(), progress));
    }
    if (keyPath == "borderColor") {
        auto start = any_optional_cast<std::optional<UIColor>>(fromValue);
        if (!start.has_value()) { return; }
        if (!start.value().has_value()) { return; }

        auto end = any_optional_cast<std::optional<UIColor>>(animation->toValue);
        if (!end.has_value()) end = this->_borderColor;
        if (!end.has_value()) end = UIColor::clear;
        if (!end.value().has_value()) end = UIColor::clear;

        presentation->setBorderColor(start.value()->interpolationTo(end.value().value(), progress));
    }
    if (keyPath == "borderWidth") {
        auto start = any_optional_cast<float>(fromValue);
        if (!start.has_value()) { return; }

        auto end = any_optional_cast<float>(animation->toValue);
        if (!end.has_value()) end = this->_borderWidth;

        presentation->setBorderWidth(start.value() + (end.value() - start.value()) * progress);
    }
    if (keyPath == "shadowColor") {
        auto start = any_optional_cast<std::optional<UIColor>>(fromValue);
        if (!start.has_value()) { return; }
        if (!start.value().has_value()) { return; }

        auto end = any_optional_cast<std::optional<UIColor>>(animation->toValue);
        if (!end.has_value()) end = this->_shadowColor;
        if (!end.has_value()) end = UIColor::clear;
        if (!end.value().has_value()) end = UIColor::clear;

        presentation->setShadowColor(start.value()->interpolationTo(end.value().value(), progress));
    }
    if (keyPath == "shadowOffset") {
        auto start = any_optional_cast<NXPoint>(fromValue);
        if (!start.has_value()) { return; }

        auto end = any_optional_cast<NXPoint>(animation->toValue);
        if (!end.has_value()) end = this->_shadowOffset;

        presentation->setShadowOffset(start.value() + (end.value() - start.value()) * progress);
    }
    if (keyPath == "shadowRadius") {
        auto start = any_optional_cast<float>(fromValue);
        if (!start.has_value()) { return; }

        auto end = any_optional_cast<float>(animation->toValue);
        if (!end.has_value()) end = this->_shadowRadius;

        presentation->setShadowRadius(start.value() + (end.value() - start.value()) * progress);
    }
    if (keyPath == "shadowOpacity") {
        auto start = any_optional_cast<float>(fromValue);
        if (!start.has_value()) { return; }

        auto end = any_optional_cast<float>(animation->toValue);
        if (!end.has_value()) end = this->_shadowOpacity;

        presentation->setShadowOpacity(start.value() + (end.value() - start.value()) * progress);
    }
    if (keyPath == "position") {
        auto start = any_optional_cast<NXPoint>(fromValue);
        if (!start.has_value()) { return; }

        auto end = any_optional_cast<NXPoint>(animation->toValue);
        if (!end.has_value()) end = this->_position;

        presentation->setPosition(start.value() + (end.value() - start.value()) * progress);
    }
    if (keyPath == "presentationOffsetY") {
        const auto start = any_optional_cast<NXFloat>(fromValue);
        const auto end = any_optional_cast<NXFloat>(animation->toValue).value_or(_presentationOffsetY);
        if (start) presentation->setPresentationOffsetY(*start + (end - *start) * progress);
    }
    if (keyPath == "presentationRotationY") {
        const auto start = any_optional_cast<NXFloat>(fromValue);
        const auto end = any_optional_cast<NXFloat>(animation->toValue).value_or(_presentationRotationY);
        if (start) presentation->setPresentationRotationY(*start + (end - *start) * progress);
    }
    if (keyPath == "contentsScale") {
        auto start = any_optional_cast<float>(fromValue);
        if (!start.has_value()) { return; }

        auto end = any_optional_cast<float>(animation->toValue);
        if (!end.has_value()) end = this->_contentsScale;

        presentation->setContentsScale(start.value() + (end.value() - start.value()) * progress);
    }
    if (keyPath == "scaleModifier") {
        auto start = any_optional_cast<float>(fromValue);
        if (!start.has_value()) { return; }

        auto end = any_optional_cast<float>(animation->toValue);
        if (!end.has_value()) end = this->_scaleModifier;

        presentation->setScaleModifier(start.value() + (end.value() - start.value()) * progress);
    }
    if (keyPath == "anchorPoint") {
        auto start = any_optional_cast<NXPoint>(fromValue);
        if (!start.has_value()) { return; }

        auto end = any_optional_cast<NXPoint>(animation->toValue);
        if (!end.has_value()) end = this->_anchorPoint;

        presentation->setAnchorPoint(start.value() + (end.value() - start.value()) * progress);
    }
    if (keyPath == "bounds") {
        auto start = any_optional_cast<NXRect>(fromValue);
        if (!start.has_value()) { return; }

        auto end = any_optional_cast<NXRect>(animation->toValue);
        if (!end.has_value()) end = this->_bounds;

        presentation->setBounds(start.value() + (end.value() - start.value()) * progress);
    }
    if (keyPath == "opacity") {
        auto start = any_optional_cast<float>(fromValue);
        if (!start.has_value()) { return; }

        auto end = any_optional_cast<float>(animation->toValue);
        if (!end.has_value()) end = this->_opacity;

        presentation->setOpacity(start.value() + (end.value() - start.value()) * progress);
    }
    for (size_t i=0;i<4;++i) if (keyPath == configuredCornerKeys[i]) {
        const auto start = any_optional_cast<float>(fromValue);
        if (!start) return;
        const auto end = any_optional_cast<float>(animation->toValue).value_or(
            _configuredCornerRadii ? (*_configuredCornerRadii)[i] : _cornerRadius);
        if (!presentation->_configuredCornerRadii)
            presentation->_configuredCornerRadii = std::array<NXFloat,4>{_cornerRadius,_cornerRadius,_cornerRadius,_cornerRadius};
        (*presentation->_configuredCornerRadii)[i] = std::max(0.f,*start + (end-*start)*progress);
        return;
    }
    if (keyPath == "cornerRadius") {
        auto start = any_optional_cast<float>(fromValue);
        if (!start.has_value()) { return; }

        auto end = any_optional_cast<float>(animation->toValue);
        if (!end.has_value()) end = this->_cornerRadius;

        presentation->setCornerRadius(start.value() + (end.value() - start.value()) * progress);
    }
    if (keyPath == "transform") {
        auto start = any_optional_cast<NXTransform3D>(fromValue);
        if (!start.has_value()) { return; }

        auto end = any_optional_cast<NXTransform3D>(animation->toValue);
        if (!end.has_value()) end = this->_transform;

//        presentation->_transform = start.value() + (end.value() - start.value()) * progress;
//        presentation->_transform = start.value() + (end.value() - start.value()).interpolate(progress);
        presentation->setTransform(start.value().interpolateTo(end.value(), progress));
    }
}
