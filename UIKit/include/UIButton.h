#pragma once

#include <UIControl.h>
#include <UIButtonConfiguration.h>
#include <UIPointerStyle.h>
#include <UILabel.h>
#include <UIImageView.h>
#include <functional>
#include <memory>
#include <optional>

namespace NXKit {
namespace Internal { class MenuPresentation; }
class GlassContainerView;
class UIMenu;
class UIPointerStyle;
class UIPointerEffect;
class UIPointerShape;

enum class UIButtonType { custom=0, system, detailDisclosure, infoLight, infoDark, contactAdd, plain, close=7 };
enum class UIButtonRole { normal, primary, cancel, destructive };
// Compatibility with the original NXKit initializer/XML. Modern code uses a configuration.
enum class UIButtonStyle { plain, gray, tinted, filled, borderless, bordered, borderedTinted, borderedProminent,
    glass, prominentGlass, clearGlass, prominentClearGlass };
enum class UIContextMenuConfigurationElementOrder { automatic, priority, fixed };

class UIButton: public UIControl {
public:
    using ContentProvider=std::function<std::shared_ptr<UIView>(const std::shared_ptr<UIButton>&)>;
    using PointerStyleProvider=std::function<std::optional<UIPointerStyle>(const std::shared_ptr<UIButton>&,const UIPointerEffect&,const UIPointerShape&)>;
    using ConfigurationUpdateHandler=std::function<void(const std::shared_ptr<UIButton>&)>;
    static std::shared_ptr<UIView> init() { return new_shared<UIButton>(); }
    explicit UIButton(UIButtonStyle style);
    explicit UIButton(NXRect frame={}, std::optional<UIAction> primaryAction=std::nullopt);
    explicit UIButton(const UIButtonConfiguration& configuration, std::optional<UIAction> primaryAction=std::nullopt);
    ~UIButton() override;

    static std::shared_ptr<UIButton> buttonWithConfiguration(const UIButtonConfiguration&, std::optional<UIAction> primaryAction=std::nullopt);
    static std::shared_ptr<UIButton> buttonWithType(UIButtonType, std::optional<UIAction> primaryAction=std::nullopt);
    static std::shared_ptr<UIButton> systemButtonWithPrimaryAction(std::optional<UIAction> primaryAction=std::nullopt);
    static std::shared_ptr<UIButton> systemButtonWithImage(const std::shared_ptr<UIImage>&,const std::shared_ptr<UIResponder>& target,std::string action);
    [[nodiscard]] UIButtonType buttonType() const;

    [[nodiscard]] std::optional<UIButtonConfiguration> configuration() const;
    void setConfiguration(std::optional<UIButtonConfiguration>);
    void setNeedsUpdateConfiguration();
    virtual void updateConfiguration();
    [[nodiscard]] ConfigurationUpdateHandler configurationUpdateHandler() const;
    void setConfigurationUpdateHandler(ConfigurationUpdateHandler);
    [[nodiscard]] bool automaticallyUpdatesConfiguration() const;
    void setAutomaticallyUpdatesConfiguration(bool);
    [[nodiscard]] UIButtonRole role() const;
    void setRole(UIButtonRole);
    [[nodiscard]] bool changesSelectionAsPrimaryAction() const;
    void setChangesSelectionAsPrimaryAction(bool);
    /** Portable value-resolution helper used by updatedConfigurationForButton. */
    UIButtonConfiguration resolvedConfiguration(const UIButtonConfiguration&) const;

    [[nodiscard]] std::shared_ptr<UILabel> titleLabel() const;
    [[nodiscard]] std::shared_ptr<UILabel> subtitleLabel() const;
    [[nodiscard]] std::shared_ptr<UIImageView> imageView() const;
    /** Minimum legacy plain-title path. A missing state title falls back to
        normal; nullopt removes an override. Preserves a nil configuration.
        Formatting follows titleLabel's font while configuration is nil.
        Per-state images/colors/attributed titles and legacy edge-inset APIs
        remain unsupported. An installed configuration owns rendered content. */
    void setTitle(std::optional<std::string>, UIControlState state=UIControlState::normal);
    [[nodiscard]] std::optional<std::string> titleForState(UIControlState state=UIControlState::normal) const;
    [[nodiscard]] std::string currentTitle() const;
    [[nodiscard]] std::shared_ptr<UIImage> currentImage() const;
    [[nodiscard]] UIColor currentTitleColor() const;
    [[nodiscard]] std::optional<NSAttributedString> currentAttributedTitle() const;

    /** NXKit label extension. A single arbitrary view replaces the standard
        image/title/subtitle layout, with identical style, state and activation.
        Its subtree is decorative: the button owns hit testing and gestures.
        Pass nullptr to restore configured content. View ownership follows UIView. */
    [[nodiscard]] std::shared_ptr<UIView> contentView() const;
    void setContentView(const std::shared_ptr<UIView>&);
    /** NXKit content-provider extension. Invoked on configuration updates with
        the current button state. It replaces content only; the installed
        configuration continues to own all background, glass and feedback.
        nullptr restores the standard configured label. */
    [[nodiscard]] ContentProvider contentProvider() const;
    void setContentProvider(ContentProvider);

    [[nodiscard]] std::shared_ptr<UIMenu> menu() const;
    void setMenu(std::shared_ptr<UIMenu>);
    [[nodiscard]] bool showsMenuAsPrimaryAction() const;
    void setShowsMenuAsPrimaryAction(bool);
    [[nodiscard]] UIContextMenuConfigurationElementOrder preferredMenuElementOrder() const;
    void setPreferredMenuElementOrder(UIContextMenuConfigurationElementOrder);
    [[nodiscard]] bool isHeld() const;
    [[nodiscard]] bool isHovered() const;
    [[nodiscard]] bool isPointerInteractionEnabled() const;
    void setPointerInteractionEnabled(bool);
    [[nodiscard]] PointerStyleProvider pointerStyleProvider() const;
    void setPointerStyleProvider(PointerStyleProvider);

    void pressesBegan(std::set<std::shared_ptr<UIPress>>,std::shared_ptr<UIPressesEvent>) override;
    void pressesEnded(std::set<std::shared_ptr<UIPress>>,std::shared_ptr<UIPressesEvent>) override;
    void pressesCancelled(std::set<std::shared_ptr<UIPress>>,std::shared_ptr<UIPressesEvent>) override;
    void sendActions(UIControlEvent) override;
    void performPrimaryAction() override;
    std::shared_ptr<UIView> hitTest(NXPoint,UIEvent*) override;
    NXSize sizeThatFits(NXSize) override;
    void layoutSubviews() override;
    void tintColorDidChange() override;
    void traitCollectionDidChange(std::shared_ptr<UITraitCollection>) override;
    void layoutMarginsDidChange() override;
    void baseScaleMultiplierDidChange() override;
    void willGainFocus() override;
    void willLoseFocus() override;
    void willChangeFocusHighlight(bool) override;
    void willChangeHighlight(bool) override;
    bool beginTracking(const std::shared_ptr<UITouch>&,const std::shared_ptr<UIEvent>&) override;
    bool continueTracking(const std::shared_ptr<UITouch>&,const std::shared_ptr<UIEvent>&) override;
    void endTracking(const std::shared_ptr<UITouch>&,const std::shared_ptr<UIEvent>&) override;
    void cancelTracking(const std::shared_ptr<UIEvent>& event=nullptr) override;
    bool applyXMLAttribute(const std::string&,const std::string&) override;

    // Original NXKit conveniences: adapters into the modern configuration.
    [[nodiscard]] std::string text() const { return currentTitle(); }
    void setText(const std::string&);
    [[nodiscard]] std::shared_ptr<UIImage> image() const { return currentImage(); }
    void setImage(const std::shared_ptr<UIImage>&);
    void applyStyle(UIButtonStyle);
protected:
    virtual bool usesDefaultTVFocusAppearance() const { return true; }
    NXFloat focusedRenderScaleForTV() const override;
    bool hasPrimaryActionForPress() const override {return true;}
    void performPrimaryActionFromPress() override;
    void controlStateDidChange() override;
    bool trackingContainsPoint(NXPoint location, UIEvent* event) override;
    void interactionDidBecomeUnavailable() override;
    void willDispatchControlEvents(UIControlEvent,const std::shared_ptr<UIEvent>&) override;
private:
    friend class ButtonTestHarness;
    friend class UINavigationBar;
    friend class Internal::MenuPresentation;
    struct State;
    std::unique_ptr<State> _button;
    void initialize(std::optional<UIAction>);
    void installContentView(const std::shared_ptr<UIView>&);
    void flushConfiguration();
    UIButtonConfiguration contentConfiguration() const;
    void applyConfiguration();
    void updateFeedback();
    void updatePointerAppearance();
    void advanceVisuals(double);
    void wakeVisuals();
    void presentMenu(const std::shared_ptr<UITouch>& source = nullptr);
    void dismissMenu(bool animated = false);
    void setMenuTitleLineLimit(std::optional<int> lines);
    void setMenuImageColumnWidth(std::optional<NXFloat> width);
    void setMenuPresentationAnchor(const std::shared_ptr<UIView>& anchor,
                                   const std::shared_ptr<UIView>& sourceVisual,
                                   const std::shared_ptr<UIView>& sharedGlass,
                                   const std::shared_ptr<GlassContainerView>& glassContainer,
                                   bool trailing);
    void prepareMenuSelection();
    NXSize layoutContent(NXSize,bool);
};
}
