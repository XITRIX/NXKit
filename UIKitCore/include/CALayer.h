#pragma once

#include "include/core/SkCanvas.h"

#include <Geometry.h>
#include <NXTransform3D.h>
#include <NXAffineTransform.h>
#include <ContentsGravityTransformation.h>
#include <CABasicAnimation.h>
#include <CGImage.h>
#include <UIColor.h>
#include <CALayerCornerCurve.h>

#include <tools/SharedBase.hpp>
#include <optional>
#include <array>
#include <vector>
#include <map>

namespace NXKit {
namespace Internal { struct LayerDecoration; }

namespace Internal { class LensLayer; class PresentationViewAccess; }
namespace Internal { class LayerContentMask; class LayerContentMaskAccess; class LayerForegroundPortal; class LiveBlurGroup; }

class CALayerDelegate {
public:
    virtual std::shared_ptr<CABasicAnimation> actionForKey(std::string event) = 0;
    virtual void display(std::shared_ptr<CALayer> layer) = 0;
    virtual void updateCurrentEnvironment() = 0;
    virtual bool isHierarchyRoot() { return false; }
};

class CALayer: public enable_shared_from_this<CALayer> {
public:
    CALayer();
    CALayer(CALayer* layer);
    virtual ~CALayer() {}

    std::weak_ptr<CALayerDelegate> delegate;

    // Getter Setters
    void setContentsGravity(CALayerContentsGravity contentsGravity) { _contentsGravity = contentsGravity; }
    [[nodiscard]] CALayerContentsGravity contentsGravity() const { return _contentsGravity; }

    void setContentsScale(NXFloat contentsScale);
    [[nodiscard]] NXFloat contentsScale() const { return _contentsScale; }

    void setScaleModifier(NXFloat scaleModifier);
    [[nodiscard]] NXFloat scaleModifier() const { return _scaleModifier; }

    void setAnchorPoint(NXPoint anchorPoint);
    [[nodiscard]] NXPoint anchorPoint() const { return _anchorPoint; }

    void setOpacity(NXFloat opacity);
    [[nodiscard]] NXFloat opacity() const { return _opacity; }

    void setBounds(NXRect bounds);
    [[nodiscard]] NXRect bounds() const { return _bounds; }

    void setPosition(NXPoint position);
    [[nodiscard]] NXPoint position() const { return _position; }

    void setZPosition(NXFloat position);
    [[nodiscard]] NXFloat zPosition() { return _zPosition; }

    void setBackgroundColor(const std::optional<UIColor>& backgroundColor);
    [[nodiscard]] std::optional<UIColor> backgroundColor() const { return _backgroundColor; }

    void setBorderColor(const std::optional<UIColor>& borderColor);
    [[nodiscard]] std::optional<UIColor> borderColor() const { return _borderColor; }

    void setBorderWidth(NXFloat borderWidth);
    [[nodiscard]] NXFloat borderWidth() const { return _borderWidth; }

    void setShadowColor(const std::optional<UIColor>& shadowColor);
    [[nodiscard]] std::optional<UIColor> shadowColor() const { return _shadowColor; }

    void setShadowOffset(NXPoint shadowOffset);
    [[nodiscard]] NXPoint shadowOffset() const { return _shadowOffset; }

    void setShadowRadius(NXFloat shadowRadius);
    [[nodiscard]] NXFloat shadowRadius() const { return _shadowRadius; }

    void setShadowOpacity(NXFloat shadowOpacity);
    [[nodiscard]] NXFloat shadowOpacity() const { return _shadowOpacity; }

    void setCornerRadius(NXFloat cornerRadius);
    [[nodiscard]] NXFloat cornerRadius() const { return _cornerRadius; }

    /** NXKit defaults to continuous corners; UIKit defaults to circular.
     The curve is discrete; animated cornerRadius/bounds use the selected curve. */
    void setCornerCurve(CALayerCornerCurve curve);
    [[nodiscard]] CALayerCornerCurve cornerCurve() const { return _cornerCurve; }

    void setTransform(NXTransform3D transform);
    [[nodiscard]] NXTransform3D transform() const { return _transform; }

    void setAffineTransform(NXAffineTransform transform);
    [[nodiscard]] NXAffineTransform affineTransform();

    void setMask(const std::shared_ptr<CALayer>& mask);
    [[nodiscard]] std::shared_ptr<CALayer> mask() const { return _mask; }

    void setContentsTemplateMode(bool newValue) { _isContentsTemplate = newValue; }
    [[nodiscard]] bool isContentsTemplateMode() { return _isContentsTemplate; }

    void setMasksToBounds(bool newValue) { _masksToBounds = newValue; }
    [[nodiscard]] bool masksToBounds() { return _masksToBounds; }

    void setContents(std::shared_ptr<CGImage> contents);
    [[nodiscard]] std::shared_ptr<CGImage> contents() { return _contents; }

    void setHidden(bool hidden);
    [[nodiscard]] bool isHidden() const { return _isHidden; }

    NXRect getFrame();
    void setFrame(NXRect frame);

    virtual void draw(SkCanvas* context);

    // Layers
    [[nodiscard]] std::vector<std::shared_ptr<CALayer>> sublayers() { return _sublayers; }

    void addSublayer(const std::shared_ptr<CALayer>& layer);
    void insertSublayerAt(const std::shared_ptr<CALayer>& layer, int index);
    void insertSublayerAbove(const std::shared_ptr<CALayer>& layer, const std::shared_ptr<CALayer>& sibling);
    void insertSublayerBelow(const std::shared_ptr<CALayer>& layer, const std::shared_ptr<CALayer>& sibling);

    void removeFromSuperlayer();

    virtual std::shared_ptr<CALayer> copy();

    std::shared_ptr<CAAction> actionForKey(std::string event) const;
    static std::shared_ptr<CABasicAnimation> defaultActionForKey(const std::string& event);
    static NXFloat defaultAnimationDuration;

    std::shared_ptr<CALayer> createPresentation();
    std::shared_ptr<CALayer> presentation() { return _presentation; }
    std::shared_ptr<CALayer> presentationOrSelf();

    bool needsDisplay() { return _needsDisplay; }
    void setNeedsDisplay() {
        _needsDisplay = true;
        setLayerTreeDirtyIfNeeded();
    }
    void display();

    // Animations
    void add(const std::shared_ptr<CABasicAnimation>& animation, const std::string& keyPath);
    void removeAnimation(const std::string& forKey);
    void removeAllAnimations();
    void onWillSet(const std::string& keyPath);
    void onDidSetAnimations(bool wasEmpty);

    static void requestFramerate(int framerate);

    // Override to add new animatable
    virtual std::optional<AnimatableProperty> value(std::string forKeyPath);

    void animateAt(Timer currentTime);

    void skiaRender(SkCanvas* canvas);
protected:
    virtual void renderSublayers(SkCanvas* canvas);
    // Uniform material shaders use the configured radius; uneven material
    // outlines are clipped by the owning layer's exact per-corner path.
    NXFloat renderingCornerRadius() const;
    bool hasCornerConfiguration() const { return _configuredCornerRadii.has_value(); }

    // Additional visual-only motion, composed with the application's transform.
    virtual NXAffineTransform renderingTransform() const { return NXAffineTransform::identity; }
    // Renderer-owned output such as an SDF material's shadow can extend its
    // own drawing beyond configured corners. Explicit masks still clip it.
    virtual NXFloat renderingOutset() const { return 0; }

    // Override to add new animatable
    virtual void update(std::shared_ptr<CALayer> presentation, std::shared_ptr<CABasicAnimation> animation, float progress);

private:
    friend class UIView;
    friend class UITextInput;
    friend class UIFocusSystem;
    friend class Internal::LayerAnimationTimeline;
    friend class Internal::LayerContentMaskAccess;
    friend class Internal::LayerForegroundPortal;
    friend class Internal::LiveBlurGroup;
    friend class Internal::PresentationViewAccess;
    friend class CAGlassContainerLayer;
    friend class Internal::LensLayer;
    friend class LensView;
    friend bool applicationRunLoop();
    friend void renderApplicationFrame();

    void setLayerTreeDirtyIfNeeded() const;
    enum class RenderMode { normal, snapshotRoot, presentationSource };
    void skiaRender(SkCanvas* canvas, bool fromForegroundPortal, RenderMode mode = RenderMode::normal);
    void setSnapshotSuppressed(bool suppressed);
    void setDrawsAboveSiblingsForFocus(bool elevated);
    void setFocusRenderScale(NXFloat scale);
    NXAffineTransform localRenderingTransform() const;
    bool rendersBefore(const CALayer& sibling) const;

    /// Defaults to 1.0 but if the layer is associated with a view,
    /// the view sets this value to match the screen.
    NXFloat _contentsScale = 1.0f;
    NXFloat _scaleModifier = 1.0f;
    CALayerContentsGravity _contentsGravity = CALayerContentsGravity::resize;

    std::weak_ptr<CALayer> _superlayer;
    std::vector<std::shared_ptr<CALayer>> _sublayers;
    std::shared_ptr<CALayer> _mask;
    std::vector<std::weak_ptr<Internal::LayerContentMask>> _contentMasks;
    std::weak_ptr<Internal::LayerDecoration> _overflowDecoration;
    std::weak_ptr<Internal::LayerForegroundPortal> _foregroundPortal;

    bool _isHidden = false;
    bool _groupsLiveBlur = false;
    bool _drawsAboveSiblingsForFocus = false;
    bool _needsDisplay = true;

    bool _isContentsTemplate = false;
    std::shared_ptr<CGImage> _contents;
    bool _masksToBounds = false;

    // Animatable
    NXPoint _anchorPoint = NXPoint(0.5, 0.5);
    NXPoint _position;
    NXFloat _presentationOffsetY = 0;
    NXFloat _presentationRotationY = 0;
    NXAffineTransform _presentationVisualTransform = NXAffineTransform::identity;
    bool _snapshotSuppressed = false;
    unsigned _presentationSourceUses = 0;
    void setPresentationOffsetY(NXFloat offset);
    void setPresentationRotationY(NXFloat degrees);
    void setPresentationVisualTransform(NXAffineTransform transform);
    NXTransform3D presentationTransform() const;
    NXFloat _opacity = 1;
    NXFloat _zPosition = 0.0;
    NXFloat _focusRenderScale = 1;
    NXRect _bounds;
    NXFloat _cornerRadius = 0;
    std::optional<std::array<NXFloat,4>> _configuredCornerRadii;
    void setConfiguredCornerRadii(const std::array<NXFloat,4>& radii);
    CALayerCornerCurve _cornerCurve = CALayerCornerCurve::continuous;
    std::optional<UIColor> _backgroundColor;
    NXFloat _borderWidth = 0;
    std::optional<UIColor> _borderColor;
    NXTransform3D _transform = NXTransform3D::identity;
    std::optional<UIColor> _shadowColor;
//    _shadowPath ??
    NXPoint _shadowOffset;
    NXFloat _shadowRadius;
    NXFloat _shadowOpacity = 1;

    // Tracks retained-tree mutations for diagnostics. The application now
    // presents every paced frame, even when this flag remains false.
    static bool layerTreeIsDirty;
    static void setLayerTreeIsDirty();

    static int maxFramerateRequired;

    std::shared_ptr<CALayer> _presentation;
    std::map<std::string, std::shared_ptr<CABasicAnimation>> animations;

    bool isPresentationForAnotherLayer = false;

    /// We disable animation on parameters of views / layers that haven't been rendered yet.
    /// This is both a performance optimization (avoids lots of animations at the start)
    /// as well as a correctness fix (matches iOS behaviour). Maybe there's a better way though?
    bool hasBeenRenderedInThisPartOfOverallLayerHierarchy = false;

    /// Prohibit layers from making layout dirty if they are not in visible hierarchy
    void updateIsPartOfPresentedHierarchy(bool value);
    bool isPartOfPresentedHierarchy() const;
    bool _isPartOfPresentedHierarchy = false;
    // Portal sources remain in their caller-owned hierarchy, but live lenses
    // render them through a separate optical input. Share suppression with
    // presentation copies without owning any lens or source hierarchy.
    std::shared_ptr<std::vector<std::weak_ptr<CALayer>>> _lensSourceOwners;
};

}
