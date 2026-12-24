#pragma once

#include <UIDeferredMenuElement.h>
#include <UIControl.h>
#include <UITouch.h>
#include <map>
#include <memory>

namespace NXKit {
class CABackdropEffectLayer;
class BackdropEffectView;
class GlassContainerView;
class UIAction;
class UISelectionFeedbackGenerator;
class UIMenu;
class UIMenuElement;
class CADisplayLink;
enum class UIContextMenuConfigurationElementOrder;

namespace Internal {
struct GlassPresentationFrame;

class MenuPresentation final : public UIControl {
public:
    using Selection = std::function<void(const std::shared_ptr<UIAction>&)>;
    using Dismissal = std::function<void(MenuPresentation&, bool)>;
    MenuPresentation(std::shared_ptr<UIMenu> menu, const std::shared_ptr<UIView>& anchor,
                     const std::shared_ptr<UIView>& sourceVisual,
                     const std::shared_ptr<UIView>& sharedGlass,
                     const std::shared_ptr<GlassContainerView>& glassContainer,
                     const std::shared_ptr<UIView>& buttonInk, bool trailing,
                     bool glassSource, bool buttonSelection, UIContextMenuConfigurationElementOrder order,
                     Selection selection, Dismissal dismiss);
    ~MenuPresentation() override;
    bool open();
    void close(bool animated);
    void adoptSourceContact(const std::shared_ptr<UITouch>& touch);
    void layoutSubviews() override;
    bool shouldUpdateFocusIn(UIFocusUpdateContext context) override;
    bool canBecomeFocused() override;

private:
    struct Row;
    struct SubmenuLevel;
    void makeContent();
    const std::shared_ptr<BackdropEffectView>& activeMaterial() const;
    void rebuild(bool resetScroll = true);
    void updateRows();
    void select(const Row& row);
    void goBack();
    std::shared_ptr<UIMenuElement> restoreParent();
    void deferredDidResolve(const UIDeferredMenuElement& element, UIDeferredMenuElement::Elements elements);
    void trackContact(const std::shared_ptr<UITouch>& touch, UITouchPhase phase, bool fromSource = false);
    void highlightRow(const std::shared_ptr<UIControl>& row);
    void touchesBegan(std::set<std::shared_ptr<UITouch>> touches, std::shared_ptr<UIEvent> event) override;
    void touchesMoved(std::set<std::shared_ptr<UITouch>> touches, std::shared_ptr<UIEvent> event) override;
    void touchesEnded(std::set<std::shared_ptr<UITouch>> touches, std::shared_ptr<UIEvent> event) override;
    void touchesCancelled(std::set<std::shared_ptr<UITouch>> touches, std::shared_ptr<UIEvent> event) override;
    void animate(bool presenting);
    void settleOpening();
    void placeMaterial(NXRect frame, NXFloat radius);
    void detachGroupedMaterial();
    void restoreSource();
    void prepareStandaloneGlass(const std::shared_ptr<UIView>& anchor);
    void updateSourceAppearance(NXRect platter, const GlassPresentationFrame& sample, NXFloat sharedBlur);
    void finishClosing();
    bool hasVisibleElements(const UIMenu& menu) const;

    std::vector<std::shared_ptr<UIMenu>> _path;
    std::vector<Row> _rows;
    std::shared_ptr<UISelectionFeedbackGenerator> _selectionFeedback;
    std::vector<SubmenuLevel> _parents;
    std::map<std::shared_ptr<UIDeferredMenuElement>, std::optional<UIDeferredMenuElement::Elements>,
             std::owner_less<>> _deferred;
    bool _refreshPending = false;
    std::weak_ptr<UITouch> _contact;
    std::weak_ptr<UIControl> _highlightedRow;
    std::optional<NXPoint> _sourceContactOrigin;
    bool _contactBeganOutside = false;
    bool _sourceContactMoved = false;
    std::weak_ptr<UIView> _anchor;
    std::weak_ptr<UIView> _sourceVisual;
    std::weak_ptr<UIView> _buttonInk;
    std::weak_ptr<UIView> _sharedGlass;
    std::weak_ptr<UIView> _sourceCarrier;
    std::weak_ptr<CABackdropEffectLayer> _sourceContent;
    std::weak_ptr<GlassContainerView> _glassContainer;
    std::shared_ptr<GlassContainerView> _standaloneGlass;
    std::shared_ptr<BackdropEffectView> _standaloneSource;
    std::weak_ptr<UIFocusEnvironment> _priorFocus;
    bool _trailing;
    bool _glassSource;
    bool _buttonSelection;
    bool _closing = false;
    bool _sourceFaded = false;
    bool _hasFrame = false;
    bool _opened = false;
    NXFloat _sourceOpacity = 1;
    NXFloat _sourceBackdropOpacity = 1;
    NXFloat _carrierOpacity = 1;
    NXFloat _motionProgress = 0;
    NXFloat _presenterMotionProgress = 0;
    NXFloat _visualOpacity = 0;
    NXFloat _visualBlur = 0;
    NXFloat _visualRefraction = 0;
    NXFloat _visualLensHeight = 0;
    NXRect _restFrame;
    std::optional<NXSize> _lastLayoutSize;
    NXRect _lastAnchorFrame;
    UIEdgeInsets _lastSafeArea;
    Selection _selection;
    Dismissal _dismiss;
    UIContextMenuConfigurationElementOrder _order;
    std::shared_ptr<BackdropEffectView> _material;
    std::shared_ptr<UIView> _glassOverlay;
    std::shared_ptr<class ForegroundBlurView> _foreground;
    std::shared_ptr<class MenuScroll> _scroll;
    std::shared_ptr<CADisplayLink> _clock;
};

}
}
