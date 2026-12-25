#pragma once

#include "CALayer.h"
#include <UICornerConfiguration.h>
#include <UIRectCorner.h>
#include <YGLayout.h>
#include <UIEdgeInsets.h>
#include <UILayoutGuide.h>
#include <UITraitEnvironment.h>
#include <UIViewContentMode.h>
#include <UIResponder.h>
#include <UIFocus.h>
#include <UIEvent.h>
#include <UIInteraction.h>
#include <UINib.h>
#include <set>
#include <tinyxml2.h>

namespace NXKit {
namespace Internal { class ViewAppearanceAccess; class ViewCornerAccess; class PresentationViewAccess; }

#define REGISTER_XIB_ATTRIBUTE(strname, parcer, setter) \
if (name == #strname) { \
auto strname = parcer(value); \
if (!strname.has_value()) return false; \
setter(strname.value()); \
return true;\
}

#define REGISTER_XIB_EDGE_ATTRIBUTE(strname, parcer, setter) \
REGISTER_XIB_ATTRIBUTE(strname, parcer, setter) \
REGISTER_XIB_ATTRIBUTE(strname##Left, parcer, setter##Left) \
REGISTER_XIB_ATTRIBUTE(strname##Top, parcer, setter##Top) \
REGISTER_XIB_ATTRIBUTE(strname##Right, parcer, setter##Right) \
REGISTER_XIB_ATTRIBUTE(strname##Bottom, parcer, setter##Bottom) \
REGISTER_XIB_ATTRIBUTE(strname##Start, parcer, setter##Start) \
REGISTER_XIB_ATTRIBUTE(strname##End, parcer, setter##End) \
REGISTER_XIB_ATTRIBUTE(strname##Horizontal, parcer, setter##Horizontal) \
REGISTER_XIB_ATTRIBUTE(strname##Vertical, parcer, setter##Vertical)

enum class UIUserInterfaceLayoutDirection { leftToRight, rightToLeft };
enum class UISemanticContentAttribute { unspecified, playback, spatial, forceLeftToRight, forceRightToLeft };

class UIWindow;
class UIViewController;
class UIGestureRecognizer;
class UIScrollView;
class UIScrollViewIndicatorTestHarness;
class UIView: public UIResponder, public UITraitEnvironment, public CALayerDelegate, public UIFocusItem, public enable_shared_from_this<UIView> {
public:
    UISemanticContentAttribute semanticContentAttribute() const { return _semanticContentAttribute; }
    void setSemanticContentAttribute(UISemanticContentAttribute value) {
        _semanticContentAttribute = value;
        setNeedsLayout();
    }
    UIUserInterfaceLayoutDirection effectiveUserInterfaceLayoutDirection() const {
        if (_semanticContentAttribute == UISemanticContentAttribute::unspecified)
            if (auto parent = superview().lock()) return parent->effectiveUserInterfaceLayoutDirection();
        return _semanticContentAttribute == UISemanticContentAttribute::forceRightToLeft
            ? UIUserInterfaceLayoutDirection::rightToLeft : UIUserInterfaceLayoutDirection::leftToRight;
    }

    std::map<std::string, std::shared_ptr<UIView>> idStorage;

    static std::shared_ptr<UIView> init() { return new_shared<UIView>(); }
    explicit UIView(NXRect frame = NXRect(), std::shared_ptr<CALayer> layer = new_shared<CALayer>());

    std::string tag;

    std::shared_ptr<UIResponder> next() override;
    bool endEditing(bool force);

    virtual void setFrame(NXRect frame);
    [[nodiscard]] NXRect frame() const { return _layer->getFrame(); }

    virtual void setBounds(NXRect bounds);
    [[nodiscard]] NXRect bounds() const { return _layer->bounds(); }

    void setCenter(NXPoint position);
    [[nodiscard]] NXPoint center() const;

    void setAlpha(NXFloat alpha);
    [[nodiscard]] NXFloat alpha() const { return _layer->opacity(); }

    void setHidden(bool hidden);
    [[nodiscard]] bool isHidden() const { return _layer->isHidden(); }

    void setClipsToBounds(bool clipsToBounds) { _layer->setMasksToBounds(clipsToBounds); }
    [[nodiscard]] bool clipsToBounds() const { return _layer->masksToBounds(); }

    /// iOS 26 corner configuration. Does not enable clipsToBounds automatically.
    void setCornerConfiguration(const UICornerConfiguration& configuration);
    UICornerConfiguration cornerConfiguration() const;
    NXFloat effectiveRadius(UIRectCorner corner) const;
    NXFloat effectiveRadiusForCorner(UIRectCorner corner) const { return effectiveRadius(corner); }

    void setTransform(NXAffineTransform transform);
    [[nodiscard]] NXAffineTransform transform() const { return _layer->affineTransform(); }

    void setTransform3D(NXTransform3D transform);
    NXTransform3D transform3D() const { return _layer->transform(); }

    void setBackgroundColor(const std::optional<UIColor>& backgroundColor) { _layer->setBackgroundColor(backgroundColor); }
    [[nodiscard]] std::optional<UIColor> backgroundColor() const { return _layer->backgroundColor(); }

    UIUserInterfaceStyle overrideUserInterfaceStyle()const{return _overrideUserInterfaceStyle;}
    void setOverrideUserInterfaceStyle(UIUserInterfaceStyle);
    void setTintColor(std::optional<UIColor> tintColor);
    UIColor tintColor() const;
    virtual void tintColorDidChange();

    void setUserInteractionEnabled(bool isUserInteractionEnabled);
    [[nodiscard]] bool isUserInteractionEnabled() const { return _isUserInteractionEnabled; }

    void setContentMode(UIViewContentMode mode);
    [[nodiscard]] UIViewContentMode contentMode() const { return _contentMode; }

    void setMask(const std::shared_ptr<UIView>& mask);
    [[nodiscard]] std::shared_ptr<UIView> mask() const { return _mask; }

    void addGestureRecognizer(const std::shared_ptr<UIGestureRecognizer>& gestureRecognizer);
    void removeGestureRecognizer(const std::shared_ptr<UIGestureRecognizer>& gestureRecognizer);
    [[nodiscard]] std::vector<std::shared_ptr<UIGestureRecognizer>>* gestureRecognizers()  { return &_gestureRecognizers; }

    /** The view owns its interactions; the returned array is a snapshot. An
        interaction belongs to at most one view. Reentrant callback mutations
        are applied after the current willMove/didMove callback pair finishes. */
    [[nodiscard]] std::vector<std::shared_ptr<UIInteraction>> interactions() const { return _interactions; }
    void setInteractions(std::vector<std::shared_ptr<UIInteraction>> interactions);
    void addInteraction(const std::shared_ptr<UIInteraction>& interaction);
    void removeInteraction(const std::shared_ptr<UIInteraction>& interaction);

    virtual void willRemoveSubview(const std::shared_ptr<UIView>&) {}
    virtual void addSubview(const std::shared_ptr<UIView>& view);
    void insertSubviewAt(const std::shared_ptr<UIView>& view, int index);
    void insertSubviewBelow(const std::shared_ptr<UIView>& view, const std::shared_ptr<UIView>& belowSubview);
    void removeFromSuperview();
    virtual void didMoveToSuperview() {}

    virtual std::shared_ptr<UIWindow> window();

    const std::vector<std::shared_ptr<UIView>>& subviews() const { return _subviews; }
    std::weak_ptr<UIView> superview() const { return _superview; }

    std::shared_ptr<CALayer> layer() const { return _layer; };

    void traitCollectionDidChange(std::shared_ptr<UITraitCollection> previousTraitCollection) override;

    // Layout
    UIEdgeInsets layoutMargins();
    std::shared_ptr<UILayoutGuide> layoutMarginsGuide();
    std::shared_ptr<UILayoutGuide> readableContentGuide();
    std::shared_ptr<UILayoutGuide> safeAreaLayoutGuide();
    /// Read-only docked keyboard geometry, falling back to the bottom safe area.
    std::shared_ptr<UILayoutGuide> keyboardLayoutGuide();
    void setLayoutMargins(UIEdgeInsets layoutMargins);

    UIEdgeInsets safeAreaInsets() { return _safeAreaInsets; }

    virtual void safeAreaInsetsDidChange() {}
    virtual void layoutMarginsDidChange() {}

    bool insetsLayoutMarginsFromSafeArea() const { return _insetsLayoutMarginsFromSafeArea; }
    void setInsetsLayoutMarginsFromSafeArea(bool insetsLayoutMarginsFromSafeArea);

    bool preservesSuperviewLayoutMargins() const { return _preservesSuperviewLayoutMargins; }
    void setPreservesSuperviewLayoutMargins(bool preservesSuperviewLayoutMargins);

    void setNeedsDisplay() { _needsDisplay = true; _viewTreeNeedsUpdate = true; }
    void setNeedsLayout();// { setNeedsDisplay(); _needsLayout = true; }

    bool isDescendantOf(const std::shared_ptr<UIView>& view);

    void layoutIfNeeded();
    virtual void layoutSubviews();

    virtual NXSize sizeThatFits(NXSize size);
    virtual void sizeToFit();
    virtual void invalidateIntrinsicContentSize();

    // FlexLayout
    std::shared_ptr<YGLayout> yoga() const { return _yoga; }
    void configureLayout(const std::function<void(std::shared_ptr<YGLayout>)>& block);
    void setAutolayoutEnabled(bool enabled) { _yoga->setEnabled(enabled); }

    // Render
    void drawAndLayoutTreeIfNeeded();

    // Touch
    NXPoint convertToView(NXPoint point, const std::shared_ptr<UIView>& toView) const;
    NXPoint convertFromView(NXPoint point, const std::shared_ptr<UIView>& fromView);
    virtual std::shared_ptr<UIView> hitTest(NXPoint point, UIEvent* withEvent);
    virtual bool point(NXPoint insidePoint, UIEvent* withEvent);
    bool allowsActionDispatch() const override;

    // Focus
    std::shared_ptr<UIFocusEnvironment> parentFocusEnvironment() override;
    virtual std::shared_ptr<UIFocusItem> getNextFocusItem(std::shared_ptr<UIView> current, UIFocusHeading focusHeading);
    bool isFocused() override;

    // Animations
    static std::set<std::shared_ptr<CALayer>> layersWithAnimations;
    static std::shared_ptr<CABasicAnimationPrototype> currentAnimationPrototype;

    static void animate(double duration,
                        double delay = 0.0,
                        UIViewAnimationOptions options = UIViewAnimationOptions::none,
                        const std::function<void()>& animations = [](){},
                        std::function<void(bool)> completion = [](bool res){});

    static void animate(double duration,
                        const std::function<void()>& animations,
                        std::function<void(bool)> completion = [](bool res){});

    static void animate(double duration,
                        double delay,
                        double usingSpringWithDamping,
                        double initialSpringVelocity,
                        UIViewAnimationOptions options = UIViewAnimationOptions::none,
                        const std::function<void()>& animations = [](){},
                        std::function<void(bool)> completion = [](bool res){});

    static void completePendingAnimations();

    static void performWithoutAnimation(const std::function<void()>& actionsWithoutAnimation);
    
    std::shared_ptr<CABasicAnimation> actionForKey(std::string event) override;
    void updateCurrentEnvironment() override;

    virtual void draw() {}
    void display(std::shared_ptr<CALayer> layer) override;

    virtual bool applyXMLAttribute(const std::string& name, const std::string& value);
protected:
    virtual std::shared_ptr<UIFocusEnvironment> preferredFocusDestination(UIFocusHeading) { return nullptr; }
    virtual NXFloat focusedRenderScaleForTV() const { return 1; }
    // A group can choose a target on entry. Once inside, directional
    // navigation still uses its individual controls.
    virtual std::shared_ptr<UIView> preferredFocusForEntry(const UIView&, UIFocusHeading) { return nullptr; }
    std::shared_ptr<UIResponder> responderSharedOwner() override {return shared_from_this();}
    // Internal lifecycle hook for tracking cancellation, including when an
    // ancestor becomes unavailable. Implementations must call the base.
    virtual void interactionDidBecomeUnavailable();
    // Material hosts may give their content a different color appearance
    // while retaining the host's inherited traits.
    virtual std::shared_ptr<UITraitCollection> traitsForSubviews() const { return traitCollection(); }
private:
    friend class Internal::ViewAppearanceAccess;
    friend class Internal::ViewCornerAccess;
    friend class Internal::PresentationViewAccess;
    friend class UIViewController;
    friend class UIFocusSystem;
    void setFocusOutlineVisible(bool visible);
    void updateFocusOutline();
    std::shared_ptr<CALayer> _focusOutline;
    friend class UICollectionView;
    friend class UIScrollView;
    friend class UIScrollViewIndicatorTestHarness;
    friend class UIWindow;
    friend class YGLayout;
    friend class UINib;
    friend bool applicationRunLoop();
    friend void renderApplicationFrame();

    std::optional<UICornerConfiguration> _cornerConfiguration;
    std::weak_ptr<UIView> _presentationGlassSurface;
    std::array<NXFloat,4> resolvedCornerRadii() const;
    void updateCornerConfigurationTree();
    void clearCornerConfiguration();
    std::shared_ptr<YGLayout> _yoga;
    std::vector<std::shared_ptr<UIGestureRecognizer>> _gestureRecognizers;
    std::vector<std::shared_ptr<UIInteraction>> _interactions;
    void addInteractionNow(const std::shared_ptr<UIInteraction>& interaction);
    void removeInteractionNow(const std::shared_ptr<UIInteraction>& interaction);
    std::vector<std::shared_ptr<UIView>> _subviews;
    std::weak_ptr<UIView> _superview;
    std::shared_ptr<CALayer> _layer;
    std::shared_ptr<UIView> _mask;
    UIViewContentMode _contentMode = UIViewContentMode::scaleToFill;
    UIUserInterfaceStyle _overrideUserInterfaceStyle=UIUserInterfaceStyle::unspecified;
    std::weak_ptr<UIViewController> _parentController;
    UISemanticContentAttribute _semanticContentAttribute = UISemanticContentAttribute::unspecified;
    bool _isUserInteractionEnabled = true;
    static int _performWithoutAnimationTick;

    std::optional<UIColor> _tintColor;

    std::shared_ptr<UILayoutGuide> _marginGuide,_safeGuide,_readableGuide,_keyboardGuide;
    UIEdgeInsets _layoutMargins{8,8,8,8};
    UIEdgeInsets _calculatedLayoutMargins;
    UIEdgeInsets _safeAreaInsets;
    bool _insetsLayoutMarginsFromSafeArea = true;
    bool _preservesSuperviewLayoutMargins = false;

    void setSafeAreaInsets(UIEdgeInsets safeAreaInsets);
    void updateSafeAreaInsetsInChilds();
    void updateAncestorSafeAreaInsetsIfNeeded();
    void updateSafeAreaInsetsIfNeeded();
    void updateSafeAreaInsets();
    void updateLayoutMarginIfNeeded();
    void updateLayoutMargin();
    void setNeedsUpdateSafeAreaInsets() { _needsUpdateSafeAreaInsets = true; _viewTreeNeedsUpdate = true; }
    void setNeedsUpdateLayoutMargins() { _needsUpdateLayoutMargins = true; _viewTreeNeedsUpdate = true; }

    // Main-thread invalidations schedule a tree walk independently of whether
    // an existing layer has changed yet (e.g. setNeedsDisplay/setNeedsLayout).
    static bool _viewTreeNeedsUpdate;

    bool _needsLayout = true;
    bool _isLayingOut = false;
    bool _needsDisplay = true;
    std::optional<UIEdgeInsets> _presentationSafeAreaInsets;
    bool _needsUpdateSafeAreaInsets = true;
    bool _needsUpdateLayoutMargins = true;

    static void animateIfNeeded(Timer currentTime);
    static int maximumAnimationFrameRate();

    void setSuperview(const std::shared_ptr<UIView>& superview);
    bool anyCurrentlyRunningAnimationsAllowUserInteraction() const;

    virtual std::shared_ptr<UIFocusItem> searchForFocus();

    std::shared_ptr<UIView> layoutRoot();
    void layoutTreeIfNeeded(bool includeHidden, bool resolveRoot = true);
    void displayTreeIfNeeded();

    static std::shared_ptr<UIView> instantiateFromXib(tinyxml2::XMLElement* element, std::map<std::string, std::shared_ptr<UIView>>* idStorage = nullptr);
    virtual void applyXMLAttributes(tinyxml2::XMLElement* element, std::map<std::string, std::shared_ptr<UIView>>* parsingIdStorage);
};

}
