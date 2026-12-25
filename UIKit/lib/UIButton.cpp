#include <UIButton.h>
#include <BackdropEffectView.h>
#include <UIMenu.h>
#include <UIScrollView.h>
#include <UIWindow.h>
#include <UITouch.h>
#include <UIPress.h>
#include <CADisplayLink.h>
#include <UIHoverGestureRecognizer.h>
#include "PointerAppearance.hpp"
#include <DispatchQueue.h>
#include <CATransaction.h>
#include <tools/IBTools.h>
#include "BackdropInteractionAccess.hpp"
#include "GlassMorphAnimation.hpp"
#include "MenuPresentation.hpp"
#include "PresentationViewAccess.hpp"
#include "TVFocusAppearance.hpp"
#include <include/core/SkCanvas.h>
#include <include/core/SkPaint.h>
#include <include/core/SkColorFilter.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <numbers>
#include <map>
#include <stdexcept>

namespace NXKit {
namespace {
using Factory=UIButtonConfiguration::FactoryStyle;
bool includes(UIControlEvent value,UIControlEvent flag){return std::uint32_t(value&flag)!=0;}
bool includes(UIMenuElementAttributes value,UIMenuElementAttributes flag){return std::uint32_t(value&flag)!=0;}
bool includes(NSDirectionalRectEdge value,NSDirectionalRectEdge flag){return unsigned(value&flag)!=0;}
UIButtonConfiguration unconfiguredConfiguration(){auto c=UIButtonConfiguration::plainButtonConfiguration();c.setIndicator(UIButtonConfigurationIndicator::none);c.setContentInsets({});c.background().setCornerRadius(0);return c;}
Factory canonical(Factory value){switch(value){case Factory::borderless:return Factory::plain;case Factory::bordered:return Factory::gray;case Factory::borderedTinted:return Factory::tinted;case Factory::borderedProminent:return Factory::filled;default:return value;}}
Factory selectionTreatment(Factory kind,bool selected){
    if(selected){
        if(kind==Factory::plain||kind==Factory::gray)return Factory::tinted;
        if(kind==Factory::tinted)return Factory::filled;
    }
    return kind;
}
UIButtonConfiguration configurationForStyle(UIButtonStyle style){
    using C=UIButtonConfiguration;
    static constexpr std::array factories={C::plainButtonConfiguration,C::grayButtonConfiguration,C::tintedButtonConfiguration,C::filledButtonConfiguration,C::borderlessButtonConfiguration,C::borderedButtonConfiguration,C::borderedTintedButtonConfiguration,C::borderedProminentButtonConfiguration,C::glassButtonConfiguration,C::prominentGlassButtonConfiguration,C::clearGlassButtonConfiguration,C::prominentClearGlassButtonConfiguration};
    if(unsigned(style)>=factories.size())throw std::invalid_argument("Invalid button style");return factories[unsigned(style)]();
}
UIColor colorAlpha(UIColor color,NXFloat factor){return color.withAlphaComponent(color.a()/255.f*factor);}
std::shared_ptr<UIAction> selectedMenuAction(const std::shared_ptr<UIMenu>& menu) {
    if (!menu) return nullptr;
    const auto selected = menu->selectedElements();
    return selected.empty() ? nullptr : std::dynamic_pointer_cast<UIAction>(selected.front());
}
std::shared_ptr<UIAction> firstMenuAction(const std::shared_ptr<UIMenu>& menu){
    if(!menu)return nullptr;
    for(const auto& element:menu->children()){
        if(const auto action=std::dynamic_pointer_cast<UIAction>(element);action&&!includes(action->attributes(),UIMenuElementAttributes::hidden))return action;
        if(const auto child=std::dynamic_pointer_cast<UIMenu>(element))if(const auto action=firstMenuAction(child))return action;
    }
    return nullptr;
}
UIColor whiteOverlay(UIColor color,NXFloat amount){
    const auto a=color.a()/255.f, out=amount+a*(1-amount);if(out<=0)return UIColor::clear;
    auto channel=[&](unsigned char c){return static_cast<unsigned char>(std::lround((255*amount+c*a*(1-amount))/out));};
    return UIColor(channel(color.r()),channel(color.g()),channel(color.b()),static_cast<unsigned char>(std::lround(255*out)));
}
NXFloat finiteProposal(NXFloat value){return std::isfinite(value)&&value>0?value:1000000.f;}
// A plain title and a template image share one foreground. Interpolate
// their cached pixels together without reshaping text on every frame.
class ButtonContentLayer final : public CALayer {
public:
    ButtonContentLayer() = default;
    explicit ButtonContentLayer(ButtonContentLayer* model)
        : CALayer(model), foreground(model->foreground) {}
    std::shared_ptr<CALayer> copy() override { return new_shared<ButtonContentLayer>(this); }

    void setForeground(std::optional<UIColor> color) {
        if (foreground == color) return;
        if (foreground && color && UIView::currentAnimationPrototype)
            onWillSet("buttonForeground");
        foreground = color;
    }
    std::optional<AnimatableProperty> value(std::string key) override {
        if (key == "buttonForeground" && foreground) return *foreground;
        return CALayer::value(key);
    }
    void update(std::shared_ptr<CALayer> presentation,
                std::shared_ptr<CABasicAnimation> animation, float progress) override {
        if (animation->keyPath != "buttonForeground")
            return CALayer::update(presentation, animation, progress);
        if (!foreground || !animation->fromValue) return;
        auto& frame = static_cast<ButtonContentLayer&>(*presentation);
        const auto* start = std::any_cast<UIColor>(&*animation->fromValue);
        if (!start) return;
        frame.foreground = start->interpolationTo(*foreground, std::clamp(progress, 0.f, 1.f));
        frame.recolor = true;
    }
    void renderSublayers(SkCanvas* canvas) override {
        if (!recolor) return CALayer::renderSublayers(canvas);
        // Keep the glyph coverage and button state opacity already present
        // in the content. Only the RGB channels follow the transition.
        SkPaint paint;
        paint.setColorFilter(SkColorFilters::Blend(SkColorSetA(foreground->raw(), 255),
                                                   SkBlendMode::kSrcIn));
        const auto rect = SkRect::MakeWH(bounds().width(), bounds().height());
        canvas->saveLayer(&rect, &paint);
        CALayer::renderSublayers(canvas);
        canvas->restore();
    }
private:
    std::optional<UIColor> foreground;
    bool recolor = false;
};

class ActivityLayer final:public CALayer {
public:
    ActivityLayer()=default;
    explicit ActivityLayer(ActivityLayer* other):CALayer(other),color(other->color),phase(other->phase){}
    UIColor color=UIColor::label;NXFloat phase=0;
    void draw(SkCanvas* canvas)override{
        CALayer::draw(canvas);const auto b=bounds();const auto r=std::min(b.width(),b.height())*.4f;
        SkPaint paint;paint.setAntiAlias(true);paint.setStyle(SkPaint::kStroke_Style);paint.setStrokeWidth(std::max(1.5f,r*.22f));paint.setStrokeCap(SkPaint::kRound_Cap);
        for(int i=0;i<12;++i){const auto angle=(i/12.f+phase)*2*std::numbers::pi_v<float>;paint.setColor(colorAlpha(color,(i+1)/12.f).raw());
            canvas->drawLine(b.midX()+std::cos(angle)*r*.6f,b.midY()+std::sin(angle)*r*.6f,b.midX()+std::cos(angle)*r,b.midY()+std::sin(angle)*r,paint);}
    }
    std::shared_ptr<CALayer> copy()override{return new_shared<ActivityLayer>(this);}
};

}
struct UIButton::State {
    std::optional<UIButtonConfiguration> configuration;
    UIButtonConfiguration unconfigured=unconfiguredConfiguration();
    UIButtonConfiguration resolved=unconfiguredConfiguration();
    std::map<UIControlState,std::string> legacyTitles;
    std::shared_ptr<UIFont> legacyTitleFont;
    ConfigurationUpdateHandler handler;
    ContentProvider contentProvider;
    std::optional<UIAction> initialAction;
    UIButtonType type=UIButtonType::custom;
    UIButtonRole role=UIButtonRole::normal;
    bool automatic=true,needsUpdate=true,queued=false,updating=false,initialized=false,changesSelection=false;
    bool activatingHighlight=false,primaryMenu=false,held=false,needsMenuSelection=false;
    bool pointerEnabled=false,hovered=false,pointerScaled=false,keyboardDown=false;
    NXPoint pointerLocation;
    PointerStyleProvider pointerProvider;
    std::shared_ptr<UIHoverGestureRecognizer> hover;
    std::shared_ptr<UIView> pointerPreview;
    UIContextMenuConfigurationElementOrder menuOrder=UIContextMenuConfigurationElementOrder::automatic;
    std::shared_ptr<UIView> surface,fill,content,custom,backgroundCustom,focusRing,stroke,activity;
    std::shared_ptr<UILabel> title,subtitle;
    std::shared_ptr<UIImageView> image,indicator,backgroundImage,previousImage;
    std::shared_ptr<UIImage> sourceImage,displayImage;
    std::optional<UIImageSymbolConfiguration> symbolConfiguration;
    NXSize customSize;
    int effectKind=-1;
    std::shared_ptr<UIMenu> menu;
    std::optional<int> menuTitleLineLimit;
    std::optional<NXFloat> menuImageColumnWidth;
    std::weak_ptr<Internal::MenuPresentation> overlay;
    std::weak_ptr<UIView> menuAnchor, menuSourceVisual, sharedMenuGlass;
    std::weak_ptr<GlassContainerView> menuGlassContainer;
    bool menuUsesTrailingAnchor = false;
    std::shared_ptr<CADisplayLink> link;
    std::chrono::steady_clock::time_point lastFrame;
    std::weak_ptr<UITouch> trackingTouch;
    std::uint64_t contactGeneration=0,contentGeneration=0,pointerGeneration=0;
    NXPoint contactOrigin;
    NXFloat activityPhase=0;
};
UIButton::UIButton(UIButtonStyle style):UIControl(),_button(std::make_unique<State>()) {_button->configuration=configurationForStyle(style);initialize({});}
UIButton::UIButton(NXRect frame,std::optional<UIAction> action):UIControl(frame),_button(std::make_unique<State>()){initialize(std::move(action));}
UIButton::UIButton(const UIButtonConfiguration& configuration,std::optional<UIAction> action):UIControl(),_button(std::make_unique<State>()){_button->configuration=configuration;_button->type=UIButtonType::system;initialize(std::move(action));}
UIButton::~UIButton(){Internal::setPointerHidden(this,false);if(_button->link)_button->link->invalidate();if(const auto overlay=_button->overlay.lock())overlay->close(false);}
void UIButton::initialize(std::optional<UIAction> action){
    auto& s=*_button;s.content=new_shared<UIView>(NXRect{},new_shared<ButtonContentLayer>());s.content->setUserInteractionEnabled(false);
    s.title=new_shared<UILabel>();s.subtitle=new_shared<UILabel>();s.image=new_shared<UIImageView>();s.indicator=new_shared<UIImageView>();
    s.title->setFont(UIFont::systemFontOfSize(s.type==UIButtonType::system?15:17));s.legacyTitleFont=s.title->font();
    s.activity=new_shared<UIView>(NXRect{},new_shared<ActivityLayer>());s.activity->setUserInteractionEnabled(false);
    s.title->setUserInteractionEnabled(false);s.subtitle->setUserInteractionEnabled(false);s.image->setUserInteractionEnabled(false);s.indicator->setUserInteractionEnabled(false);
    s.image->setContentMode(UIViewContentMode::scaleAspectFit);s.indicator->setContentMode(UIViewContentMode::scaleAspectFit);
    for(const auto& view:{std::static_pointer_cast<UIView>(s.title),std::static_pointer_cast<UIView>(s.subtitle),std::static_pointer_cast<UIView>(s.image),s.activity,std::static_pointer_cast<UIView>(s.indicator)})s.content->addSubview(view);
    s.fill=new_shared<UIView>();s.fill->setUserInteractionEnabled(false);
    s.stroke=new_shared<UIView>();s.stroke->setUserInteractionEnabled(false);s.focusRing=new_shared<UIView>();s.focusRing->setUserInteractionEnabled(false);
    if(action){addAction(*action,UIControlEvent::primaryActionTriggered);s.initialAction=std::move(action);}
    s.pointerPreview=new_shared<UIView>();s.pointerPreview->setUserInteractionEnabled(false);s.pointerPreview->setHidden(true);
    const auto weak=weak_from_base<UIButton>();s.hover=new_shared<UIHoverGestureRecognizer>([weak](const auto& gesture){if(const auto self=weak.lock()){
        const bool previous=self->_button->hovered;self->_button->hovered=gesture->state()==UIGestureRecognizerState::began||gesture->state()==UIGestureRecognizerState::changed;
        self->_button->pointerLocation=self->_button->hover->locationInView(self);
        self->updatePointerAppearance();if(self->_button->automatic&&previous!=self->_button->hovered)self->setNeedsUpdateConfiguration();
    }});s.hover->setEnabled(false);addGestureRecognizer(s.hover);
    setNeedsUpdateConfiguration();
}
std::shared_ptr<UIButton> UIButton::buttonWithConfiguration(const UIButtonConfiguration& c,std::optional<UIAction> a){return new_shared<UIButton>(c,std::move(a));}
std::shared_ptr<UIButton> UIButton::buttonWithType(UIButtonType type,std::optional<UIAction> action){
    if(int(type)<0||int(type)>7)throw std::invalid_argument("Invalid button type");auto button=new_shared<UIButton>(NXRect{},std::move(action));button->_button->type=type;
    button->_button->title->setFont(UIFont::systemFontOfSize(type==UIButtonType::system?15:17));button->_button->legacyTitleFont=button->_button->title->font();
    const char* symbol=type==UIButtonType::close?"xmark":type==UIButtonType::contactAdd?"plus.circle.fill":type==UIButtonType::detailDisclosure?"info.circle":(type==UIButtonType::infoLight||type==UIButtonType::infoDark)?"info.circle.fill":nullptr;
    if(symbol)button->setImage(UIImage::systemImageNamed(symbol,17));return button;
}
std::shared_ptr<UIButton> UIButton::systemButtonWithPrimaryAction(std::optional<UIAction> action){return buttonWithType(UIButtonType::system,std::move(action));}
std::shared_ptr<UIButton> UIButton::systemButtonWithImage(const std::shared_ptr<UIImage>& image,const std::shared_ptr<UIResponder>& target,std::string action){auto button=buttonWithType(UIButtonType::system);button->setImage(image);button->addTarget(target,std::move(action),UIControlEvent::primaryActionTriggered);return button;}
UIButtonType UIButton::buttonType()const{return _button->type;}
std::optional<UIButtonConfiguration> UIButton::configuration()const{return _button->configuration;}
void UIButton::setConfiguration(std::optional<UIButtonConfiguration> configuration){
    if(configuration){const auto custom=configuration->background().customView();if(custom&&(custom.get()==this||isDescendantOf(custom)))throw std::invalid_argument("Button background creates hierarchy cycle");}
    if(!_button->configuration&&configuration)_button->legacyTitleFont=_button->title->font();
    else if(_button->configuration&&!configuration&&_button->legacyTitleFont)_button->title->setFont(_button->legacyTitleFont);
    _button->configuration=std::move(configuration);
    if(!_button->updating)setNeedsUpdateConfiguration();
}
UIButton::ConfigurationUpdateHandler UIButton::configurationUpdateHandler()const{return _button->handler;}
void UIButton::setConfigurationUpdateHandler(ConfigurationUpdateHandler handler){_button->handler=std::move(handler);setNeedsUpdateConfiguration();}
bool UIButton::automaticallyUpdatesConfiguration()const{return _button->automatic;}
void UIButton::setAutomaticallyUpdatesConfiguration(bool value){if(_button->automatic==value)return;_button->automatic=value;if(value)setNeedsUpdateConfiguration();}
UIButtonRole UIButton::role()const{return _button->role;}
void UIButton::setRole(UIButtonRole value){if(int(value)<0||int(value)>3)throw std::invalid_argument("Invalid button role");if(_button->role==value)return;_button->role=value;setNeedsUpdateConfiguration();}
bool UIButton::changesSelectionAsPrimaryAction()const{return _button->changesSelection;}
void UIButton::setChangesSelectionAsPrimaryAction(bool value){_button->changesSelection=value;prepareMenuSelection();setNeedsUpdateConfiguration();}
void UIButton::setNeedsUpdateConfiguration(){
    if(!_button)return;_button->needsUpdate=true;invalidateIntrinsicContentSize();
    if(_button->queued)return;_button->queued=true;const auto weak=weak_from_base<UIButton>();
    DispatchQueue::main()->async([weak]{if(const auto self=weak.lock()){self->_button->queued=false;self->flushConfiguration();}});
}
void UIButton::updateConfiguration(){
    _button->resolved=resolvedConfiguration(contentConfiguration());
    if(!_button->updating)applyConfiguration();
}
UIButtonConfiguration UIButton::contentConfiguration()const{
    const auto& s=*_button;if(s.configuration)return *s.configuration;
    auto content=s.unconfigured;content.setTitle(titleForState(state()));
    if(s.type==UIButtonType::system){
        // Native unconfigured system title: system15, plus6 points vertically
        // on either side. Derive fitting size from the actual label, not a
        // fixed button frame (e.g. the measured ReManga title fits69×30).
        content.setButtonSize(UIButtonConfigurationSize::mini);
        content.setContentInsets({6,0,6,0});
        content.background().setBackgroundColor(UIColor::clear);
    }
    return content;
}
void UIButton::flushConfiguration(){
    auto& s=*_button;if(!s.needsUpdate||s.updating)return;const auto retained=shared_from_this();s.needsUpdate=false;s.updating=true;
    try {
        if(s.initialAction){auto c=s.configuration.value_or(s.unconfigured);if(!s.initialAction->title().empty())c.setTitle(s.initialAction->title());if(s.initialAction->image())c.setImage(s.initialAction->image());if(s.configuration)s.configuration=std::move(c);else s.unconfigured=std::move(c);s.initialAction.reset();}
        if(s.needsMenuSelection){
            s.needsMenuSelection=false;
            if(s.changesSelection){
                auto action=selectedMenuAction(s.menu);if(!action&&s.primaryMenu)action=firstMenuAction(s.menu);
                if(action){auto c=s.configuration.value_or(s.unconfigured);c.setTitle(action->title());c.setImage(action->image());if(s.configuration)s.configuration=std::move(c);else s.unconfigured=std::move(c);}
            }
        }
        updateConfiguration();const auto handler=s.handler;if(handler)handler(shared_from_base<UIButton>());
        const auto provider=s.contentProvider;const auto generation=s.contentGeneration;
        if(provider){const auto content=provider(shared_from_base<UIButton>());if(generation==s.contentGeneration)installContentView(content);}
        applyConfiguration();s.updating=false;
    }catch(...){s.updating=false;s.needsUpdate=true;throw;}
}
UIButtonConfiguration UIButton::resolvedConfiguration(const UIButtonConfiguration& original)const{
    auto c=original;auto kind=canonical(c.factoryStyle());
#if defined(PLATFORM_DESKTOP) && defined(__APPLE__) && !defined(PLATFORM_IOS)
    // The portable Mac host uses the supported macOS backend as its Mac idiom.
    switch(c.macIdiomStyle()){case UIButtonConfigurationMacIdiomStyle::bordered:kind=Factory::gray;break;case UIButtonConfigurationMacIdiomStyle::borderless:kind=Factory::plain;break;case UIButtonConfigurationMacIdiomStyle::borderlessTinted:kind=Factory::tinted;break;default:break;}
#endif
    const auto traits=traitCollection();const bool dark=traits&&traits->userInterfaceStyle()==UIUserInterfaceStyle::dark;
    const auto tint=tintColor().resolvedColorWithTraitCollection(traits);auto background=c.baseBackgroundColor().value_or(tint).resolvedColorWithTraitCollection(traits);
    // Selection promotes the standard treatments: plain/gray -> tinted and
    // tinted -> filled. Combined highlight/disabled states then use that
    // treatment's complete color rules, rather than just replacing its fill.
    // UIKit 27 preserves automaticallyUpdateForSelection on the public value,
    // but both installed and updated configurations resolve the selected
    // treatment regardless of that flag (native combined-state oracle).
    const bool selected=isSelected();
    const auto treatment=selectionTreatment(kind,selected);
    auto fg=c.baseForegroundColor().value_or(treatment==Factory::gray||c.isGlass()?UIColor::label:treatment==Factory::filled?UIColor::white:tint).resolvedColorWithTraitCollection(traits);
    if((kind==Factory::prominentGlass&&!c.baseForegroundColor())||(kind==Factory::glass&&isSelected()&&!isHighlighted()))fg=UIColor::white;
    UIColor fill=UIColor::clear;
    if(treatment==Factory::gray)fill=c.baseBackgroundColor().value_or(UIColor::secondarySystemFill).resolvedColorWithTraitCollection(traits);
    if(treatment==Factory::tinted)fill=colorAlpha(background,dark?.25f:.18f);
    if(treatment==Factory::filled)fill=background;
    if(kind==Factory::glass&&isSelected())fill=tint;
    if(!isEnabled()){
        fg=UIColor::tertiaryLabel.resolvedColorWithTraitCollection(traits);
        if(treatment==Factory::gray&&c.baseBackgroundColor())fill=colorAlpha(background,.75f);
        else if(treatment==Factory::gray||treatment==Factory::tinted||treatment==Factory::filled)fill=UIColor::tertiarySystemFill.resolvedColorWithTraitCollection(traits);
    }else if(isHighlighted()){
        if(dark){
            if(treatment==Factory::plain||treatment==Factory::gray)fg=whiteOverlay(fg,treatment==Factory::gray&&c.baseForegroundColor()?.1f:.2f);
            else if(treatment==Factory::tinted||(c.isGlass()&&kind!=Factory::prominentGlass))fg=whiteOverlay(fg,.1f);
            else if(kind!=Factory::prominentGlass)fg=colorAlpha(fg,.75f);
            if(treatment==Factory::gray)fill=whiteOverlay(fill,.05f);
            else if(treatment==Factory::tinted)fill=colorAlpha(fill,.7f);
            else if(treatment==Factory::filled)fill=whiteOverlay(fill,.2f);
        }else {
            if(kind!=Factory::prominentGlass)fg=colorAlpha(fg,.75f);
            if(treatment==Factory::gray||treatment==Factory::filled)fill=colorAlpha(fill,.75f);
            else if(treatment==Factory::tinted)fill=colorAlpha(fill,.65f);
        }
    }
    if (isEnabled() && (state() & UIControlState::focused) == UIControlState::focused
        && Internal::usesTVFocusAppearance(*this)) {
        if (usesDefaultTVFocusAppearance()) {
            if (!c.background().hasCustomBackgroundColor()) {
                fill = isHighlighted() ? UIColor(214, 214, 214) : Internal::tvFocusFill;
                fg = Internal::tvFocusInk;
            }
        } else if (c.baseForegroundColor() != UIColor::systemRed) {
            fg = Internal::tvFocusInk;
        }
    }
    c._resolvedForegroundColor=fg;if(!c.background().hasCustomBackgroundColor())c.background().setResolvedBackgroundColor(fill);return c;
}
void UIButton::applyConfiguration(){
    auto& s=*_button;s.resolved=resolvedConfiguration(contentConfiguration());const auto& c=s.resolved;const auto& bg=c.background();
    const int effect=std::holds_alternative<UIGlassEffect>(bg.visualEffect())?1:std::holds_alternative<BackdropEffect>(bg.visualEffect())?2:c.isGlass()?1:0;
    if(effect!=s.effectKind){
        if(const auto old=std::dynamic_pointer_cast<BackdropEffectView>(s.surface))Internal::BackdropInteractionAccess::reset(*old);
        if(s.surface)s.surface->removeFromSuperview();s.surface=effect?std::static_pointer_cast<UIView>(new_shared<BackdropEffectView>()):new_shared<UIView>();s.surface->setUserInteractionEnabled(false);insertSubviewAt(s.surface,0);s.surface->addSubview(s.content);s.effectKind=effect;
        s.backgroundImage=new_shared<UIImageView>();s.backgroundImage->setUserInteractionEnabled(false);s.surface->insertSubviewAt(s.backgroundImage,0);
        s.surface->insertSubviewAt(s.fill,0);
    }
    if(effect==1){
        auto glass=std::get_if<UIGlassEffect>(&bg.visualEffect())?*std::get_if<UIGlassEffect>(&bg.visualEffect()):UIGlassEffect(c.factoryStyle()==Factory::clearGlass||c.factoryStyle()==Factory::prominentClearGlass?UIGlassEffect::Style::clear:UIGlassEffect::Style::regular);
        if(!std::holds_alternative<UIGlassEffect>(bg.visualEffect())){
            const auto traits=traitCollection();const bool dark=traits&&traits->userInterfaceStyle()==UIUserInterfaceStyle::dark;
            if(c.factoryStyle()==Factory::prominentGlass){
                if(isEnabled())glass.setTintColor(c.baseBackgroundColor().value_or(tintColor()));
                else glass.setTintColor(dark?UIColor(140,140,140,89):UIColor(134,134,134,115));
            }else if(c.factoryStyle()==Factory::prominentClearGlass){
                auto neutral=c.baseBackgroundColor().value_or(UIColor::secondarySystemFill).resolvedColorWithTraitCollection(traits);
                if(!isEnabled())neutral=colorAlpha(neutral,.75f);
                else if(isHighlighted())neutral=dark?whiteOverlay(neutral,.05f):colorAlpha(neutral,.75f);
                glass.setTintColor(neutral);
            }
        }
        if(!std::holds_alternative<UIGlassEffect>(bg.visualEffect()))glass.setInteractive(true);
        const auto material=std::static_pointer_cast<BackdropEffectView>(s.surface);
        material->setEffect(glass);Internal::BackdropInteractionAccess::setControlManaged(*material,true);
    }else if(effect==2)std::static_pointer_cast<BackdropEffectView>(s.surface)->setEffect(std::get<BackdropEffect>(bg.visualEffect()));
    const auto fill=bg.resolvedBackgroundColorForTintColor(tintColor());
    // Background configuration fill sits above the material. Putting it on the
    // backdrop layer feeds that color through its own blur/neutral face pass.
    s.surface->setBackgroundColor(effect?UIColor::clear:fill);
    s.fill->setBackgroundColor(fill);s.fill->setHidden(!effect||fill.a()==0);
    s.surface->layer()->setCornerCurve(CALayerCornerCurve::continuous);
    s.backgroundImage->setImage(bg.image());s.backgroundImage->setContentMode(bg.imageContentMode());
    if(s.backgroundCustom!=bg.customView()||(s.backgroundCustom&&s.backgroundCustom->superview().lock()!=s.surface)){
        if(s.backgroundCustom&&s.backgroundCustom->superview().lock()==s.surface)s.backgroundCustom->removeFromSuperview();s.backgroundCustom=bg.customView();
        if(s.backgroundCustom)s.surface->insertSubviewAt(s.backgroundCustom,2);
    }
    bg.shadowProperties()->applyToView(s.surface);
    if (isFocused() && usesDefaultTVFocusAppearance() && Internal::usesTVFocusAppearance(*this)
        && s.surface->layer()->shadowOpacity() == 0) {
        s.surface->layer()->setShadowColor(UIColor::black);
        s.surface->layer()->setShadowOpacity(.27f);
        s.surface->layer()->setShadowRadius(9);
        s.surface->layer()->setShadowOffset({0, 5});
    }
    if(s.stroke->superview().lock()!=s.surface)s.surface->addSubview(s.stroke);
    s.stroke->layer()->setBorderWidth(bg.strokeWidth());s.stroke->layer()->setBorderColor(bg.resolvedStrokeColorForTintColor(tintColor()));
    if(s.focusRing->superview().lock()!=s.surface)s.surface->addSubview(s.focusRing);
    auto color=c.resolvedForegroundColor().value_or(tintColor());
    // Retain the semantic ink when state resolution did not modify it.
    const auto authored=c.baseForegroundColor().value_or(tintColor());
    if (isEnabled() && !isHighlighted() &&
        authored.resolvedColorWithTraitCollection(traitCollection()) == color)
        color=authored;
    auto text=[&](const std::shared_ptr<UILabel>& label,const std::optional<std::string>& string,const std::optional<NSAttributedString>& attributed,const UIConfigurationTextAttributesTransformer& transformer,NXFloat fontSize,NXFloat weight,NSLineBreakMode mode){
        UITextAttributes defaults;defaults.fontSize=fontSize;defaults.fontWeight=weight;defaults.foregroundColor=color;
        UITextAttributes first=defaults;
        std::optional<NSAttributedString> rendered;
        const bool rich=attributed&&std::any_of(attributed->runs().begin(),attributed->runs().end(),[](const auto& run){return run.attributes!=UITextAttributes{};});
        if(attributed&&(rich||transformer)){
            rendered=NSAttributedString(attributed->string());bool initial=true;
            for(const auto& run:attributed->resolvedRuns()){
                auto attributes=defaults.merging(run.attributes);if(transformer)attributes=transformer(attributes);attributes.validate();
                if(initial){first=attributes;initial=false;}rendered->addAttributes(attributes,run.location,run.length);
            }
        }else if(transformer){first=transformer(defaults);first.validate();rendered=NSAttributedString(string.value_or(""),first);}
        label->setFontSize(first.fontSize.value_or(fontSize));label->setFontWeight(first.fontWeight.value_or(weight));label->setTextColor(first.foregroundColor.value_or(color));
        const auto defaultLines = mode == NSLineBreakMode::byWordWrapping || mode == NSLineBreakMode::byCharWrapping ? 0 : 1;
        label->setNumberOfLines(s.menuTitleLineLimit.value_or(defaultLines));
        label->setLineBreakMode(mode);
        if(rendered)label->setAttributedText(rendered);else label->setText(string.value_or(""));
        label->setHidden(s.custom||string.value_or("").empty());
    };
    // Plain legacy titles derive formatting from titleLabel. Preserve direct
    // font assignments through text/state updates; configured content still
    // owns its fonts, with the legacy font restored when configuration clears.
    const auto legacyFont=s.configuration?nullptr:s.title->font();
    text(s.title,c.title(),c.attributedTitle(),c.titleTextAttributesTransformer(),c.titleFontSize(),s.role==UIButtonRole::primary?600:c.titleFontWeight(),c.titleLineBreakMode());
    if(legacyFont){s.legacyTitleFont=legacyFont;s.title->setFont(legacyFont);}
    text(s.subtitle,c.subtitle(),c.attributedSubtitle(),c.subtitleTextAttributesTransformer(),c.subtitleFontSize(),400,c.subtitleLineBreakMode());
    auto symbolMetrics=c.preferredSymbolConfigurationForImage();
    if(c.image()&&c.image()->isSymbolImage()){
        // UIImageView's preferred symbol configuration supplies defaults;
        // metrics explicitly carried by the source image take precedence.
        auto metrics=UIImageSymbolConfiguration::configurationWithPointSize(c.titleFontSize(),UIImageSymbolWeight::regular,UIImageSymbolScale::large);
        if(symbolMetrics)metrics=metrics.configurationByApplyingConfiguration(*symbolMetrics);
        if(const auto source=c.image()->symbolConfiguration())metrics=metrics.configurationByApplyingConfiguration(*source);
        symbolMetrics=metrics;
    }
    if(s.sourceImage!=c.image()||s.symbolConfiguration!=symbolMetrics||(s.sourceImage&&s.sourceImage->isSymbolImage()&&s.displayImage&&traitCollection()&&s.displayImage->scale()!=traitCollection()->displayScale())){
        const auto old=s.displayImage;s.sourceImage=c.image();s.symbolConfiguration=symbolMetrics;s.displayImage=s.sourceImage;
        if(s.sourceImage&&s.sourceImage->isSymbolImage())if(const auto configured=s.sourceImage->imageByApplyingSymbolConfiguration(*s.symbolConfiguration,traitCollection()?traitCollection()->displayScale():s.sourceImage->scale()))s.displayImage=configured;
        if(old&&s.displayImage&&c.symbolContentTransition()&&s.initialized&&!s.custom){
            if(s.previousImage)s.previousImage->removeFromSuperview();s.previousImage=new_shared<UIImageView>(old);s.previousImage->setUserInteractionEnabled(false);s.previousImage->setFrame(s.image->frame());s.previousImage->setTintColor(s.image->tintColor());s.content->addSubview(s.previousImage);
            const auto previous=s.previousImage;s.image->setAlpha(0);s.image->setTransform(c.symbolContentTransition()->contentTransition()==UISymbolContentTransition::ContentTransition::replace?NXAffineTransform::scale(.8f):NXAffineTransform::identity);
            const auto weak=weak_from_base<UIButton>();UIView::animate(.25/c.symbolContentTransition()->options().speed,[weak,previous]{if(const auto self=weak.lock()){self->_button->image->setAlpha(1);self->_button->image->setTransform(NXAffineTransform::identity);previous->setAlpha(0);}},[weak,previous](bool){previous->removeFromSuperview();if(const auto self=weak.lock();self&&self->_button->previousImage==previous)self->_button->previousImage.reset();});
        }
    }
    s.image->setImage(s.displayImage);s.image->setTintColor(c.imageColorTransformer()?c.imageColorTransformer()(color):color);s.image->setHidden(s.custom||!s.displayImage||c.showsActivityIndicator());
    auto activity=std::static_pointer_cast<ActivityLayer>(s.activity->layer());activity->color=c.activityIndicatorColorTransformer()?c.activityIndicatorColorTransformer()(color):color;activity->setNeedsDisplay();s.activity->setHidden(s.custom||!c.showsActivityIndicator());
    // A primary menu can present ordinary actions, including checked ones.
    // Only a selection button gets the automatic pop-up indicator.
    const bool indicator = c.indicator() == UIButtonConfigurationIndicator::popup ||
        (c.indicator() == UIButtonConfigurationIndicator::automatic &&
         s.menu && s.primaryMenu && s.changesSelection);
    s.indicator->setImage(indicator?UIImage::systemImageNamed("chevron.up.chevron.down",12,600,traitCollection()?traitCollection()->displayScale():1):nullptr);s.indicator->setTintColor(c.indicatorColorTransformer()?c.indicatorColorTransformer()(color):color);s.indicator->setHidden(!indicator);
    const bool uniform = s.configuration && !s.custom && !s.previousImage &&
        !s.title->attributedText() && !s.subtitle->attributedText() &&
        !c.imageColorTransformer() && !c.indicatorColorTransformer() &&
        !c.activityIndicatorColorTransformer() &&
        (s.image->isHidden() || s.image->layer()->isContentsTemplateMode());
    std::static_pointer_cast<ButtonContentLayer>(s.content->layer())->setForeground(
        uniform ? c.resolvedForegroundColor() : std::nullopt);
    s.content->setTintColor(color);if(!s.custom)s.content->setAlpha(1.f);
    if(s.pointerPreview->superview().lock()!=s.surface)s.surface->addSubview(s.pointerPreview);updatePointerAppearance();
    s.initialized=true;invalidateIntrinsicContentSize();updateFeedback();
}
std::shared_ptr<UILabel> UIButton::titleLabel()const{return _button->title;}
std::shared_ptr<UILabel> UIButton::subtitleLabel()const{return _button->subtitle;}
std::shared_ptr<UIImageView> UIButton::imageView()const{return _button->image;}
void UIButton::setTitle(std::optional<std::string> title,UIControlState state){
    constexpr auto supported=UIControlState::highlighted|UIControlState::disabled|UIControlState::selected|UIControlState::focused|UIControlState::application|UIControlState::reserved;
    if(std::uint32_t(state)&~std::uint32_t(supported))throw std::invalid_argument("Invalid button title state");
    if(state==UIControlState::normal)_button->unconfigured.setTitle(std::move(title));
    else if(title)_button->legacyTitles[state]=std::move(*title);
    else _button->legacyTitles.erase(state);
    setNeedsUpdateConfiguration();
}
std::optional<std::string> UIButton::titleForState(UIControlState state)const{
    if(const auto found=_button->legacyTitles.find(state);found!=_button->legacyTitles.end())return found->second;
    return _button->unconfigured.title();
}
std::string UIButton::currentTitle()const{
    if(_button->needsMenuSelection&&_button->changesSelection)if(const auto action=selectedMenuAction(_button->menu))return action->title();
    return _button->configuration?_button->configuration->title().value_or(""):titleForState(state()).value_or("");
}
std::shared_ptr<UIImage> UIButton::currentImage()const{
    if(_button->needsMenuSelection&&_button->changesSelection)if(const auto action=selectedMenuAction(_button->menu))return action->image();
    return _button->configuration?_button->configuration->image():_button->unconfigured.image();
}
UIColor UIButton::currentTitleColor()const{return _button->title->textColor();}
std::optional<NSAttributedString> UIButton::currentAttributedTitle()const{return _button->configuration?_button->configuration->attributedTitle():std::nullopt;}
std::shared_ptr<UIView> UIButton::contentView()const{return _button->custom;}
UIButton::ContentProvider UIButton::contentProvider()const{return _button->contentProvider;}
void UIButton::setContentProvider(ContentProvider provider){++_button->contentGeneration;_button->contentProvider=std::move(provider);if(!_button->contentProvider)installContentView(nullptr);setNeedsUpdateConfiguration();}
void UIButton::setContentView(const std::shared_ptr<UIView>& view){++_button->contentGeneration;_button->contentProvider={};installContentView(view);setNeedsUpdateConfiguration();}
void UIButton::installContentView(const std::shared_ptr<UIView>& view){
    if(view&&(view.get()==this||isDescendantOf(view)))throw std::invalid_argument("Button label creates hierarchy cycle");if(_button->custom==view)return;
    if(_button->custom&&_button->custom->superview().lock()==_button->content)_button->custom->removeFromSuperview();_button->custom=view;
    if(view){_button->customSize=view->bounds().size;_button->content->addSubview(view);}invalidateIntrinsicContentSize();
}
void UIButton::setText(const std::string& text){auto c=configuration().value_or(UIButtonConfiguration::plainButtonConfiguration());c.setTitle(text);setConfiguration(c);}
void UIButton::setImage(const std::shared_ptr<UIImage>& image){auto c=configuration().value_or(UIButtonConfiguration::plainButtonConfiguration());c.setImage(image);setConfiguration(c);}
void UIButton::applyStyle(UIButtonStyle style){auto next=configurationForStyle(style);if(const auto old=configuration()){next.setTitle(old->title());next.setSubtitle(old->subtitle());next.setImage(old->image());}setConfiguration(next);}
NXSize UIButton::layoutContent(NXSize proposed,bool apply){
    auto& s = *_button;
    const auto& c = s.resolved;
    auto inset = c.contentInsets();
    const bool hasImage = !s.image->isHidden() && s.displayImage;
    const bool hasText = !s.title->isHidden() || !s.subtitle->isHidden();
    // Insets contribute to fitting size. In a fixed frame a centered icon
    // can use the symmetric padding, preserving any directional offset.
    if (apply && s.configuration && hasImage && !hasText && s.indicator->isHidden() &&
        !s.menuImageColumnWidth) {
        const auto relax = [](NXFloat& start, NXFloat& end) {
            const auto padding = std::max(0.f, std::min(start, end));
            start -= padding;
            end -= padding;
        };
        if (effectiveContentHorizontalAlignment() == UIControlContentHorizontalAlignment::center)
            relax(inset.leading, inset.trailing);
        if (contentVerticalAlignment() == UIControlContentVerticalAlignment::center)
            relax(inset.top, inset.bottom);
    }
    const auto width = std::max(0.f, finiteProposal(proposed.width) - inset.leading - inset.trailing);
    const auto height = std::max(0.f, finiteProposal(proposed.height) - inset.top - inset.bottom);
    const auto placement=c.imagePlacement();const bool horizontal=placement==NSDirectionalRectEdge::leading||placement==NSDirectionalRectEdge::trailing;
    const auto indicator=s.indicator->isHidden()?NXSize{}:s.indicator->sizeThatFits({width,height});
    const auto indicatorPadding=indicator.width>0?8.f:0.f;const auto available=std::max(0.f,width-indicator.width-indicatorPadding);
    const auto rawImage=hasImage?s.displayImage->size():NXSize{};
    const auto imageInsets=hasImage?s.displayImage->alignmentRectInsets():UIEdgeInsets{};
    auto image=NXSize{std::max(0.f,rawImage.width-imageInsets.left-imageInsets.right),std::max(0.f,rawImage.height-imageInsets.top-imageInsets.bottom)};
    const auto imageLimit = std::min(available, s.menuImageColumnWidth.value_or(available));
    const auto imageHeightLimit = std::min(height, s.menuImageColumnWidth.value_or(height));
    NXFloat imageScale=1;
    if(!s.activity->isHidden())image={20,20};
    else if(hasImage){if(image.width>imageLimit)imageScale=std::min(imageScale,imageLimit/image.width);if(image.height>imageHeightLimit)imageScale=std::min(imageScale,imageHeightLimit/image.height);image=image*imageScale;}
    const auto imageColumn = hasImage && s.menuImageColumnWidth ? imageLimit : image.width;
    const auto imagePadding=hasText&&image.width>0?c.imagePadding():0.f;
    const auto textWidth=std::max(0.f,available-(horizontal?imageColumn+imagePadding:0));
    const auto title=s.title->isHidden()?NXSize{}:s.title->sizeThatFits({textWidth,height}),subtitle=s.subtitle->isHidden()?NXSize{}:s.subtitle->sizeThatFits({textWidth,height});
    const auto titlePadding=title.height>0&&subtitle.height>0?c.titlePadding():0.f;
    NXSize text{std::max(title.width,subtitle.width),title.height+subtitle.height+titlePadding};
    NXSize group=horizontal?NXSize(imageColumn+imagePadding+text.width,std::max(image.height,text.height)):NXSize(std::max(image.width,text.width),image.height+imagePadding+text.height);
    if(s.custom){auto fit=s.custom->sizeThatFits({available,height});if(fit.width<=0)fit.width=s.customSize.width;if(fit.height<=0)fit.height=s.customSize.height;group={std::min(std::max(0.f,fit.width),available),std::min(std::max(0.f,fit.height),height)};}
    group.width+=indicator.width+indicatorPadding;
    NXSize result{group.width+inset.leading+inset.trailing,group.height+inset.top+inset.bottom};
    if(!apply)return result;
    auto contentBounds=s.content->bounds();NXFloat x=inset.leading,y=inset.top;
    const auto h=effectiveContentHorizontalAlignment();if(h==UIControlContentHorizontalAlignment::center)x+=(width-group.width)*.5f;else if(h==UIControlContentHorizontalAlignment::right)x+=width-group.width;
    if(contentVerticalAlignment()==UIControlContentVerticalAlignment::center)y+=(height-group.height)*.5f;else if(contentVerticalAlignment()==UIControlContentVerticalAlignment::bottom)y+=height-group.height;
    x+=contentBounds.minX();y+=contentBounds.minY();const auto mainWidth=group.width-indicator.width-indicatorPadding;
    if(s.custom){const auto customWidth=h==UIControlContentHorizontalAlignment::fill?available:mainWidth;const auto customHeight=contentVerticalAlignment()==UIControlContentVerticalAlignment::fill?height:group.height;s.custom->setFrame({x,y,customWidth,customHeight});}
    else {
        NXPoint imageOrigin,textOrigin;
        if(horizontal){const bool imageFirst=placement==NSDirectionalRectEdge::leading;imageOrigin={x+(imageFirst?0:text.width+imagePadding)+(imageColumn-image.width)*.5f,y+(group.height-image.height)*.5f};textOrigin={x+(imageFirst?imageColumn+imagePadding:0),y+(group.height-text.height)*.5f};}
        else {const bool imageFirst=placement==NSDirectionalRectEdge::top;imageOrigin={x+(mainWidth-image.width)*.5f,y+(imageFirst?0:text.height+imagePadding)};textOrigin={x+(mainWidth-text.width)*.5f,y+(imageFirst?image.height+imagePadding:0)};}
        s.image->setFrame({{imageOrigin.x-imageInsets.left*imageScale,imageOrigin.y-imageInsets.top*imageScale},rawImage*imageScale});s.activity->setFrame({imageOrigin,image});
        auto titleAlign=c.titleAlignment();if(titleAlign==UIButtonConfigurationTitleAlignment::automatic)titleAlign=placement==NSDirectionalRectEdge::trailing?UIButtonConfigurationTitleAlignment::trailing:horizontal?UIButtonConfigurationTitleAlignment::leading:UIButtonConfigurationTitleAlignment::center;
        const auto alignment=titleAlign==UIButtonConfigurationTitleAlignment::center?NSTextAlignment::center:titleAlign==UIButtonConfigurationTitleAlignment::trailing?NSTextAlignment::right:NSTextAlignment::left;
        s.title->setTextAlignment(alignment);s.subtitle->setTextAlignment(alignment);
        const auto labelWidth=h==UIControlContentHorizontalAlignment::fill?std::max(text.width,textWidth):text.width;
        s.title->setFrame({textOrigin.x,textOrigin.y,labelWidth,title.height});s.subtitle->setFrame({textOrigin.x,textOrigin.y+title.height+titlePadding,labelWidth,subtitle.height});
    }
    s.indicator->setFrame({x+group.width-indicator.width,y+(group.height-indicator.height)*.5f,indicator.width,indicator.height});
    return result;
}
NXSize UIButton::sizeThatFits(NXSize proposal){flushConfiguration();return layoutContent(proposal,false);}
void UIButton::layoutSubviews(){
    UIControl::layoutSubviews();flushConfiguration();auto& s=*_button;if(!s.surface)return;
    auto inset=s.resolved.background().backgroundInsets();const auto margin=layoutMargins();const auto edges=s.resolved.background().edgesAddingLayoutMarginsToBackgroundInsets();
    if(includes(edges,NSDirectionalRectEdge::top))inset.top+=margin.top;if(includes(edges,NSDirectionalRectEdge::bottom))inset.bottom+=margin.bottom;if(includes(edges,NSDirectionalRectEdge::leading))inset.leading+=margin.left;if(includes(edges,NSDirectionalRectEdge::trailing))inset.trailing+=margin.right;
    const auto b=bounds();s.surface->setFrame({b.minX()+inset.leading,b.minY()+inset.top,std::max(0.f,b.width()-inset.leading-inset.trailing),std::max(0.f,b.height()-inset.top-inset.bottom)});
    s.content->setFrame({-inset.leading,-inset.top,b.width(),b.height()});s.content->setBounds({0,0,b.width(),b.height()});
    auto radius=s.resolved.background().cornerRadius();switch(s.resolved.cornerStyle()){
        case UIButtonConfigurationCornerStyle::small:radius=6;break;case UIButtonConfigurationCornerStyle::medium:radius=12;break;case UIButtonConfigurationCornerStyle::large:radius=12;break;
        case UIButtonConfigurationCornerStyle::capsule:radius=std::min(s.surface->bounds().width(),s.surface->bounds().height())*.5f;break;default:break;}
    radius=std::clamp(radius,0.f,std::max(0.f,std::min(s.surface->bounds().width(),s.surface->bounds().height())*.5f));s.surface->layer()->setCornerRadius(radius);
    const auto sb=s.surface->bounds();s.backgroundImage->setFrame(sb);s.backgroundImage->layer()->setCornerRadius(radius);s.backgroundImage->setClipsToBounds(true);
    s.fill->setTransform(NXAffineTransform::identity);s.fill->setFrame(sb);s.fill->layer()->setCornerRadius(radius);s.fill->layer()->setCornerCurve(CALayerCornerCurve::continuous);
    if(s.backgroundCustom&&s.backgroundCustom->superview().lock()==s.surface){s.backgroundCustom->setFrame(sb);s.backgroundCustom->layer()->setCornerRadius(radius);s.backgroundCustom->setClipsToBounds(true);}
    const auto outset=s.resolved.background().strokeOutset();s.stroke->setFrame({sb.minX()-outset,sb.minY()-outset,std::max(0.f,sb.width()+2*outset),std::max(0.f,sb.height()+2*outset)});s.stroke->layer()->setCornerRadius(std::max(0.f,radius+outset));s.stroke->layer()->setCornerCurve(CALayerCornerCurve::continuous);
    s.focusRing->setFrame({sb.minX()-3,sb.minY()-3,sb.width()+6,sb.height()+6});s.focusRing->layer()->setCornerRadius(radius+3);s.focusRing->layer()->setBorderWidth(isFocused()&&!Internal::usesTVFocusAppearance(*this)?2:0);s.focusRing->layer()->setBorderColor(tintColor());
    layoutContent(b.size,true);
    if(isTracking())if(const auto touch=s.trackingTouch.lock())if(const auto material=std::dynamic_pointer_cast<BackdropEffectView>(s.surface))Internal::BackdropInteractionAccess::handleTouch(*material,UITouchPhase::began,touch);
    if(!s.activity->isHidden())wakeVisuals();
}
std::shared_ptr<UIView> UIButton::hitTest(NXPoint p,UIEvent* event){if(!isEnabled()||isHidden()||alpha()<.01f||!isUserInteractionEnabled()||!point(p,event))return nullptr;return shared_from_this();}
bool UIButton::trackingContainsPoint(NXPoint location,UIEvent*){
    // Native UIButton retains an admitted touch beyond its initial hit bounds.
    // This is contact tolerance, independent of glass inflation or layout.
    constexpr NXFloat trackingTolerance=70;
    const auto b=bounds();
    return NXRect{b.minX()-trackingTolerance,b.minY()-trackingTolerance,
                  b.width()+2*trackingTolerance,b.height()+2*trackingTolerance}.contains(location);
}
void UIButton::controlStateDidChange(){if(!_button)return;if(!isEnabled()){_button->hovered=false;updatePointerAppearance();}if(_button->automatic)setNeedsUpdateConfiguration();else if(!_button->configuration){applyConfiguration();setNeedsLayout();}updateFeedback();}
void UIButton::tintColorDidChange(){UIView::tintColorDidChange();if(_button)setNeedsUpdateConfiguration();}
void UIButton::traitCollectionDidChange(std::shared_ptr<UITraitCollection> old){UIControl::traitCollectionDidChange(std::move(old));if(_button)setNeedsUpdateConfiguration();}
void UIButton::layoutMarginsDidChange(){setNeedsLayout();}
void UIButton::baseScaleMultiplierDidChange(){if(_button){_button->title->setScaleModifier(baseScaleMultiplier());_button->subtitle->setScaleModifier(baseScaleMultiplier());invalidateIntrinsicContentSize();}}
NXFloat UIButton::focusedRenderScaleForTV() const { return usesDefaultTVFocusAppearance() ? 1.04f : 1.f; }
void UIButton::willGainFocus(){if(Internal::usesTVFocusAppearance(*this))applyConfiguration();setNeedsLayout();}
void UIButton::willLoseFocus(){if(Internal::usesTVFocusAppearance(*this))applyConfiguration();setNeedsLayout();}
void UIButton::willChangeFocusHighlight(bool){updateFeedback();}
void UIButton::willChangeHighlight(bool){updateFeedback();}
void UIButton::updateFeedback(){
    if(!_button)return;
    auto& s=*_button;
    if(s.custom){
        const auto kind=selectionTreatment(canonical(s.resolved.factoryStyle()),isSelected());
        const auto traits=traitCollection();const bool dark=traits&&traits->userInterfaceStyle()==UIUserInterfaceStyle::dark;
        const bool dims=kind!=Factory::prominentGlass&&(!dark||kind==Factory::filled);
        s.content->setAlpha(!isEnabled()?.3f:isHighlighted()&&dims?.75f:1.f);
    }
    if(const auto material=std::dynamic_pointer_cast<BackdropEffectView>(s.surface))
        Internal::BackdropInteractionAccess::setPressed(*material,s.keyboardDown&&isHighlighted()&&isEnabled());
    wakeVisuals();
}
void UIButton::wakeVisuals(){
    auto& s=*_button;if(s.link||s.activity->isHidden()||!window())return;
    s.lastFrame=std::chrono::steady_clock::now();const auto weak=weak_from_base<UIButton>();
    s.link=std::make_shared<CADisplayLink>([weak]{if(const auto self=weak.lock()){
        const auto now=std::chrono::steady_clock::now();const auto dt=std::chrono::duration<double>(now-self->_button->lastFrame).count();
        self->_button->lastFrame=now;self->advanceVisuals(dt);
    }});CALayer::requestFramerate(120);
}
void UIButton::advanceVisuals(double dt){
    auto& s=*_button;bool visible=bool(window());
    for(auto v=shared_from_this();v;v=v->superview().lock())visible=visible&&!v->isHidden()&&v->alpha()>=.01f;
    if(!visible||s.activity->isHidden()){if(s.link)s.link->invalidate();s.link.reset();return;}
    s.activityPhase=std::fmod(s.activityPhase+NXFloat(dt),1.f);
    auto layer=std::static_pointer_cast<ActivityLayer>(s.activity->layer());layer->phase=s.activityPhase;layer->setNeedsDisplay();
    if(const auto presentation=std::dynamic_pointer_cast<ActivityLayer>(layer->presentation())){
        presentation->phase=s.activityPhase;presentation->color=layer->color;presentation->setNeedsDisplay();
    }
    CALayer::requestFramerate(120);
}
bool UIButton::beginTracking(const std::shared_ptr<UITouch>& touch,const std::shared_ptr<UIEvent>& event){
    auto& s=*_button;s.contactOrigin=touch->locationIn(shared_from_this());const auto generation=++s.contactGeneration;
    const auto weak=weak_from_base<UIButton>();
    const auto contact = std::weak_ptr(touch);
    const auto material = std::dynamic_pointer_cast<BackdropEffectView>(s.surface);
    if (s.menu && s.primaryMenu && (!material || !material->glassEffect())) {
        DispatchQueue::main()->async([weak, generation, contact] {
            if (const auto self = weak.lock(); self && self->_button->contactGeneration == generation)
                self->presentMenu(contact.lock());
        });
        return false;
    }
    s.trackingTouch=touch;
    if (material) Internal::BackdropInteractionAccess::handleTouch(*material, UITouchPhase::began, touch);
    // Glass menu buttons inflate with their group until release or a hold.
    // A tap goes through performPrimaryAction. A hold hands the live touch
    // to the menu so the user can drag directly onto an action.
    if (s.menu) {
        const auto delay = s.primaryMenu ? .4 : .5;
        DispatchQueue::main()->asyncAfter(delay, [weak, generation, contact] {
            const auto self = weak.lock();
            if (!self || self->_button->contactGeneration != generation ||
                !self->isTracking() || !self->isTouchInside() || !self->menu()) return;
            self->cancelTracking();
            self->presentMenu(contact.lock());
        });
    }
    return UIControl::beginTracking(touch,event);
}

bool UIButton::continueTracking(const std::shared_ptr<UITouch>& touch,const std::shared_ptr<UIEvent>& event){
    if(const auto material=std::dynamic_pointer_cast<BackdropEffectView>(_button->surface))Internal::BackdropInteractionAccess::handleTouch(*material,UITouchPhase::moved,touch);
    if((touch->locationIn(shared_from_this())-_button->contactOrigin).magnitude()>10)++_button->contactGeneration;
    return UIControl::continueTracking(touch,event);
}
void UIButton::endTracking(const std::shared_ptr<UITouch>& touch,const std::shared_ptr<UIEvent>& event){
    ++_button->contactGeneration;_button->activatingHighlight=isHighlighted();
    if(const auto material=std::dynamic_pointer_cast<BackdropEffectView>(_button->surface))Internal::BackdropInteractionAccess::handleTouch(*material,UITouchPhase::ended,touch);
    _button->trackingTouch.reset();UIControl::endTracking(touch,event);
}
void UIButton::cancelTracking(const std::shared_ptr<UIEvent>& event){
    ++_button->contactGeneration;_button->activatingHighlight=false;_button->keyboardDown=false;
    if(const auto material=std::dynamic_pointer_cast<BackdropEffectView>(_button->surface)){
        Internal::BackdropInteractionAccess::handleTouch(*material,UITouchPhase::cancelled,_button->trackingTouch.lock());
        Internal::BackdropInteractionAccess::setPressed(*material,false);
    }
    _button->trackingTouch.reset();UIControl::cancelTracking(event);
}
void UIButton::willDispatchControlEvents(UIControlEvent events,const std::shared_ptr<UIEvent>& event){
    if(includes(events,UIControlEvent::touchUpInside)){
        if(_button->changesSelection&&!(_button->menu&&_button->primaryMenu))setSelected(!isSelected());
        if(event&&_button->activatingHighlight&&isEnabled())setHighlighted(true);
    }
}
void UIButton::pressesBegan(std::set<std::shared_ptr<UIPress>> presses,std::shared_ptr<UIPressesEvent> event){
    if(isEnabled()&&isActionDispatchAllowed()&&std::any_of(presses.begin(),presses.end(),[](const auto& p){return p&&p->type()==UIPressType::select&&!p->isRepeat();}))_button->keyboardDown=true;UIControl::pressesBegan(std::move(presses),std::move(event));
}
void UIButton::pressesEnded(std::set<std::shared_ptr<UIPress>> presses,std::shared_ptr<UIPressesEvent> event){
    const auto retained=shared_from_this();UIControl::pressesEnded(presses,std::move(event));if(std::any_of(presses.begin(),presses.end(),[](const auto& p){return p&&p->type()==UIPressType::select&&!p->isRepeat();}))_button->keyboardDown=false;updateFeedback();
}
void UIButton::pressesCancelled(std::set<std::shared_ptr<UIPress>> presses,std::shared_ptr<UIPressesEvent> event){_button->keyboardDown=false;UIControl::pressesCancelled(std::move(presses),std::move(event));updateFeedback();}
void UIButton::sendActions(UIControlEvent events){const auto retained=shared_from_this();UIControl::sendActions(events);if(includes(events,UIControlEvent::touchUpInside))performPrimaryAction();}
void UIButton::performPrimaryActionFromPress(){
    const auto retained=shared_from_this();if(_button->changesSelection&&!(_button->menu&&_button->primaryMenu))setSelected(!isSelected());performPrimaryAction();
}
void UIButton::performPrimaryAction(){
    const auto retained=shared_from_this();
    if (_button->menu && _button->primaryMenu) {
        _button->activatingHighlight = false;
        presentMenu();
        return;
    }
    UIControl::performPrimaryAction();if(_button->activatingHighlight){_button->activatingHighlight=false;setHighlighted(false);}
}
void UIButton::interactionDidBecomeUnavailable(){
    UIControl::interactionDidBecomeUnavailable();if(!_button)return;
    _button->keyboardDown=false;_button->hovered=false;_button->trackingTouch.reset();Internal::setPointerHidden(this,false);
    ++_button->contactGeneration;dismissMenu();if(_button->link)_button->link->invalidate();_button->link.reset();
    if(const auto material=std::dynamic_pointer_cast<BackdropEffectView>(_button->surface))Internal::BackdropInteractionAccess::reset(*material);
    updatePointerAppearance();
}
std::shared_ptr<UIMenu> UIButton::menu()const{return _button->menu;}
void UIButton::prepareMenuSelection(){
    if(_button->changesSelection&&_button->primaryMenu&&!selectedMenuAction(_button->menu))
        if(const auto first=firstMenuAction(_button->menu))first->setState(UIMenuElementState::on);
    _button->needsMenuSelection=true;
}
void UIButton::setMenu(std::shared_ptr<UIMenu> menu){dismissMenu();_button->menu=menu?menu->copy():nullptr;prepareMenuSelection();setNeedsUpdateConfiguration();}
bool UIButton::showsMenuAsPrimaryAction()const{return _button->primaryMenu;}
void UIButton::setShowsMenuAsPrimaryAction(bool value){_button->primaryMenu=value;prepareMenuSelection();setNeedsUpdateConfiguration();}
UIContextMenuConfigurationElementOrder UIButton::preferredMenuElementOrder()const{return _button->menuOrder;}
void UIButton::setPreferredMenuElementOrder(UIContextMenuConfigurationElementOrder value){if(int(value)<0||int(value)>2)throw std::invalid_argument("Invalid menu ordering");_button->menuOrder=value;}
bool UIButton::isHeld()const{return _button->held;}
bool UIButton::isHovered()const{return _button->pointerEnabled&&_button->hovered&&isEnabled();}
bool UIButton::isPointerInteractionEnabled()const{return _button->pointerEnabled;}
void UIButton::setPointerInteractionEnabled(bool value){++_button->pointerGeneration;_button->pointerEnabled=value;_button->hover->setEnabled(value);if(!value)_button->hovered=false;updatePointerAppearance();}
UIButton::PointerStyleProvider UIButton::pointerStyleProvider()const{return _button->pointerProvider;}
void UIButton::setPointerStyleProvider(PointerStyleProvider value){++_button->pointerGeneration;_button->pointerProvider=std::move(value);if(_button->pointerProvider)setPointerInteractionEnabled(true);else updatePointerAppearance();}
void UIButton::updatePointerAppearance(){
    auto& s=*_button;if(!s.surface||!s.pointerPreview)return;const auto retained=shared_from_this();s.pointerScaled=false;
    s.resolved.background().shadowProperties()->applyToView(s.surface);s.surface->setTransform(NXAffineTransform::identity);
    if(!isHovered()||s.held){s.pointerPreview->setHidden(true);Internal::setPointerHidden(this,false);return;}
    const auto shape=UIPointerShape::shapeWithRoundedRect(s.surface->bounds(),s.surface->layer()->cornerRadius());
    const auto effect=UIPointerHighlightEffect::effectWithPreview(UITargetedPreview(s.surface));
    std::optional<UIPointerStyle> style=UIPointerStyle::styleWithEffect(effect,shape);
    const auto provider=s.pointerProvider;const auto generation=s.pointerGeneration;if(provider)style=provider(shared_from_base<UIButton>(),effect,shape);
    if(generation!=s.pointerGeneration||!isHovered()||s.held)return;
    if(!style||style->kind()==UIPointerStyle::Kind::system||style->kind()==UIPointerStyle::Kind::hidden){s.pointerPreview->setHidden(true);Internal::setPointerHidden(this,style&&style->kind()==UIPointerStyle::Kind::hidden);return;}
    const auto supplied=style->shape().value_or(shape);NXRect rect=supplied.rect();
    if(supplied.kind()==UIPointerShape::Kind::beam){const auto length=std::min(supplied.preferredLength(),supplied.axis()==UIAxis::horizontal?bounds().width():bounds().height());rect={s.pointerLocation.x-(supplied.axis()==UIAxis::horizontal?length:2)*.5f,s.pointerLocation.y-(supplied.axis()==UIAxis::vertical?length:2)*.5f,supplied.axis()==UIAxis::horizontal?length:2,supplied.axis()==UIAxis::vertical?length:2};}
    else if(style->kind()==UIPointerStyle::Kind::shape)rect.origin+=s.pointerLocation-NXPoint(rect.width()*.5f,rect.height()*.5f);
    s.pointerPreview->setFrame(rect);s.pointerPreview->layer()->setCornerRadius(supplied.cornerRadius());s.pointerPreview->setHidden(false);Internal::setPointerHidden(this,style->kind()==UIPointerStyle::Kind::shape||(style->effect()&&style->effect()->kind()==UIPointerEffect::Kind::lift));
    auto tint=UIColor::label.withAlphaComponent(.08f);
    if(const auto& e=style->effect()){
        if(const auto target=e->preview().view()){if(target!=s.surface){const auto origin=target->convertToView(target->bounds().origin,s.surface);s.pointerPreview->setFrame({origin,target->bounds().size});}}else{s.pointerPreview->setHidden(true);Internal::setPointerHidden(this,false);return;}
        if(e->preferredTintMode()==UIPointerEffectTintMode::none)tint=UIColor::clear;
        s.pointerScaled=e->kind()==UIPointerEffect::Kind::lift||(e->kind()==UIPointerEffect::Kind::hover&&e->prefersScaledContent());
        if(e->kind()==UIPointerEffect::Kind::lift||e->prefersShadow()){s.surface->layer()->setShadowOpacity(.18);s.surface->layer()->setShadowRadius(10);s.surface->layer()->setShadowOffset({0,3});}
        if(e->preferredTintMode()==UIPointerEffectTintMode::underlay)s.surface->insertSubviewBelow(s.pointerPreview,s.content);else s.surface->addSubview(s.pointerPreview);
    }
    s.pointerPreview->setBackgroundColor(tint);s.surface->setTransform(NXAffineTransform::scale(s.pointerScaled?1.025f:1.f));
}
void UIButton::setMenuTitleLineLimit(std::optional<int> lines) {
    if (_button->menuTitleLineLimit == lines) return;
    _button->menuTitleLineLimit = lines;
    setNeedsUpdateConfiguration();
}

void UIButton::setMenuImageColumnWidth(std::optional<NXFloat> width) {
    if (_button->menuImageColumnWidth == width) return;
    _button->menuImageColumnWidth = width;
    invalidateIntrinsicContentSize();
}

void UIButton::setMenuPresentationAnchor(const std::shared_ptr<UIView>& anchor,
                                         const std::shared_ptr<UIView>& sourceVisual,
                                         const std::shared_ptr<UIView>& sharedGlass,
                                         const std::shared_ptr<GlassContainerView>& glassContainer,
                                         bool trailing) {
    _button->menuAnchor = anchor;
    _button->menuSourceVisual = sourceVisual;
    _button->sharedMenuGlass = sharedGlass;
    _button->menuGlassContainer = glassContainer;
    _button->menuUsesTrailingAnchor = trailing;
}

void UIButton::dismissMenu(bool animated) {
    const auto presentation = _button->overlay.lock();
    const auto wasHeld = _button->held;
    _button->overlay.reset();
    _button->held = false;
    if (presentation) presentation->close(animated);
    if (wasHeld) setHighlighted(false);
    if (_button->automatic) setNeedsUpdateConfiguration();
}

void UIButton::presentMenu(const std::shared_ptr<UITouch>& source) {
    if (!_button->menu || !window() || _button->held || !isEnabled()) return;
    layoutIfNeeded();
    const auto weak = weak_from_base<UIButton>();
    auto anchor = _button->menuAnchor.lock();
    auto visual = _button->menuSourceVisual.lock();
    const auto surface = Internal::glassSurface(_button->surface);
    auto buttonInk = !anchor && surface ? _button->content : nullptr;
    auto order = _button->menuOrder;
    // A plain toolbar button borrows its item's glass, including when a
    // custom view wraps the button. Only consume a live enclosing capsule.
    if (!anchor && !surface) {
        for (auto view = shared_from_this(); view; view = view->superview().lock()) {
            const auto glass = Internal::PresentationViewAccess::presentationGlassSurface(*view);
            if (!glass || view->superview().lock() != glass) continue;
            anchor = visual = glass;
            buttonInk = _button->content;
            if (order == UIContextMenuConfigurationElementOrder::automatic)
                order = UIContextMenuConfigurationElementOrder::priority;
            break;
        }
    }
    const bool trailing = _button->menuUsesTrailingAnchor;
    if (!anchor) anchor = surface ? std::static_pointer_cast<UIView>(surface) : shared_from_this();
    if (!visual && surface) visual = shared_from_this();

    const auto presentation = new_shared<Internal::MenuPresentation>(
        _button->menu, anchor, visual, _button->sharedMenuGlass.lock(), _button->menuGlassContainer.lock(), buttonInk,
        trailing, bool(visual),
        _button->changesSelection, order,
        [weak](const auto& action) {
            const auto self = weak.lock();
            if (!self) return;
            const auto active = self->_button->overlay.lock();
            self->sendAction(*action);
            if (!active || self->_button->overlay.lock() != active || !self->_button->changesSelection) return;
            auto configuration = self->configuration().value_or(UIButtonConfiguration::plainButtonConfiguration());
            configuration.setTitle(action->title());
            configuration.setImage(action->image());
            self->setConfiguration(configuration);
        },
        [weak](auto& menu, bool animated) {
            if (const auto self = weak.lock(); self && self->_button->overlay.lock().get() == &menu) {
                self->dismissMenu(animated);
            }
        });
    _button->overlay = presentation;
    _button->held = true;
    if (!presentation->open()) {
        _button->overlay.reset();
        _button->held = false;
        return;
    }
    if (source) presentation->adoptSourceContact(source);
    setHighlighted(true);
    UIControl::sendActions(UIControlEvent::menuActionTriggered);
    if (_button->automatic) setNeedsUpdateConfiguration();
}
bool UIButton::applyXMLAttribute(const std::string& name,const std::string& value){
    if(name=="text"||name=="title"){setText(value);return true;}if(name=="subtitle"){auto c=configuration().value_or(UIButtonConfiguration::plainButtonConfiguration());c.setSubtitle(value);setConfiguration(c);return true;}
    if(name=="style"){static constexpr std::array names={"plain","gray","tinted","filled","borderless","bordered","borderedTinted","borderedProminent","glass","prominentGlass","clearGlass","prominentClearGlass"};for(size_t i=0;i<names.size();++i)if(value==names[i]){applyStyle(UIButtonStyle(i));return true;}return false;}
    if(name=="changesSelectionAsPrimaryAction"){if(const auto parsed=valueToBool(value)){setChangesSelectionAsPrimaryAction(*parsed);return true;}return false;}
    if(name=="showsActivityIndicator"){if(const auto parsed=valueToBool(value)){auto c=configuration().value_or(UIButtonConfiguration::plainButtonConfiguration());c.setShowsActivityIndicator(*parsed);setConfiguration(c);return true;}return false;}
    if(name=="imagePath"){if(const auto image=valuePathToImage(value)){setImage(*image);return true;}return false;}
    if(name=="image"){if(const auto image=valueResToImage(value)){setImage(*image);return true;}return false;}
    if(name=="role"){static constexpr std::array names={"normal","primary","cancel","destructive"};for(size_t i=0;i<names.size();++i)if(value==names[i]){setRole(UIButtonRole(i));return true;}return false;}
    if(name=="buttonSize"){static constexpr std::array names={"medium","small","mini","large"};for(size_t i=0;i<names.size();++i)if(value==names[i]){auto c=configuration().value_or(UIButtonConfiguration::plainButtonConfiguration());c.setButtonSize(UIButtonConfigurationSize(i));setConfiguration(c);return true;}return false;}
    if(name=="imagePadding"||name=="titlePadding"){if(const auto number=valueToFloat(value)){auto c=configuration().value_or(UIButtonConfiguration::plainButtonConfiguration());if(name=="imagePadding")c.setImagePadding(*number);else c.setTitlePadding(*number);setConfiguration(c);return true;}return false;}
    if(name=="imagePlacement"){static constexpr std::array names={"top","leading","bottom","trailing"};static constexpr std::array edges={NSDirectionalRectEdge::top,NSDirectionalRectEdge::leading,NSDirectionalRectEdge::bottom,NSDirectionalRectEdge::trailing};for(size_t i=0;i<names.size();++i)if(value==names[i]){auto c=configuration().value_or(UIButtonConfiguration::plainButtonConfiguration());c.setImagePlacement(edges[i]);setConfiguration(c);return true;}return false;}
    if(name=="titleAlignment"){static constexpr std::array names={"automatic","leading","center","trailing"};for(size_t i=0;i<names.size();++i)if(value==names[i]){auto c=configuration().value_or(UIButtonConfiguration::plainButtonConfiguration());c.setTitleAlignment(UIButtonConfigurationTitleAlignment(i));setConfiguration(c);return true;}return false;}
    if(name=="automaticallyUpdatesConfiguration"||name=="pointerInteractionEnabled"||name=="showsMenuAsPrimaryAction"){if(const auto valueBool=valueToBool(value)){if(name=="automaticallyUpdatesConfiguration")setAutomaticallyUpdatesConfiguration(*valueBool);else if(name=="pointerInteractionEnabled")setPointerInteractionEnabled(*valueBool);else setShowsMenuAsPrimaryAction(*valueBool);return true;}return false;}
    return UIControl::applyXMLAttribute(name,value);
}
}
