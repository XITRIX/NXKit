#include <UIButton.h>
#include <UIViewController.h>
#include <UIImpactFeedbackGenerator.h>
#include <UISelectionFeedbackGenerator.h>
#include "FeedbackGeneratorTestHarness.hpp"
#include <UIBarButtonItem.h>
#include <UIToolbar.h>
#include <UIScrollView.h>
#include <UIPanGestureRecognizer.h>
#include <UITapGestureRecognizer.h>
#include <UIWindow.h>
#include <UITouch.h>
#include <UIEvent.h>
#include <UINib.h>
#include <UIKitRegistration.h>
#include <UIMenu.h>
#include <UIPointerStyle.h>
#include <UIPress.h>
#include <UIPressesEvent.h>
#include <BackdropEffectView.h>
#include <GlassContainerView.h>
#include <UIGlassMorphTransition.h>
#include <DispatchQueue.h>
#include <UIDeferredMenuElement.h>
#include <chrono>
#include <thread>
#include "../lib/CABackdropEffectLayer.hpp"
#include "../lib/MenuPresentation.hpp"
#include "../lib/ForegroundBlurView.hpp"
#include "RasterTestContext.hpp"
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <filesystem>
#include "include/core/SkBitmap.h"
#include "include/core/SkSurface.h"
#include "include/core/SkStream.h"
#include "include/encode/SkPngEncoder.h"
#ifdef __APPLE__
#include "../../UIKitCore/lib/platforms/apple/AppleSystemFont.hpp"
#endif

using namespace NXKit;
namespace NXKit {
class DispatchQueueTestHarness {
public:
    static void drain() { DispatchQueue::main()->performAll(); }
};

// Match the app backend's system font rather than the font manager's unrelated
// unnamed fallback. This matters for a true-density native gallery comparison.
class ButtonRasterContext final:public SkiaCtx {
public:
    ButtonRasterContext(){
#ifdef __APPLE__
        fontMgr=SkFontMgr_New_CoreText(nullptr);
#endif
    }
    NXSize getSize()override{return {800,600};}
    sk_sp<SkSurface> getBackbufferSurface()override{return nullptr;}
    void swapBuffers()override{}
    bool platformRunLoop(std::function<bool()>)override{return false;}
    sk_sp<SkTypeface> getDefaultTypeface(const SkFontStyle& style=SkFontStyle(),NXFloat size=17)const override {
#ifdef __APPLE__
        return Internal::appleSystemTypeface(style,size);
#else
        return SkiaCtx::getDefaultTypeface(style,size);
#endif
    }
protected:
    skgpu::graphite::Context* graphiteContext()override{return nullptr;}
    skgpu::graphite::Recorder* graphiteRecorder()override{return nullptr;}
};
class GlassMaterialTestHarness {
public:static auto traits(bool dark) {auto traits=std::make_shared<UITraitCollection>();traits->_userInterfaceStyle=dark?UIUserInterfaceStyle::dark:UIUserInterfaceStyle::light;traits->_displayScale=3;return traits;}
};
class GlassInteractionTestHarness {
public:
    static auto tint(const std::shared_ptr<UIView>& surface) {
        const auto layer = std::static_pointer_cast<CABackdropEffectLayer>(surface->layer()->presentationOrSelf());
        const auto material = layer->resolvedEffect({60, 44});
        return material->uniform("nativeAccentEnabled")->front() > 0
            ? *material->uniform("tint") : std::vector<NXFloat>{};
    }
    static Internal::GlassInteraction snapshot(const std::shared_ptr<UIButton>& button){
    return snapshot(button->subviews().front());
}
static Internal::GlassInteraction snapshot(const std::shared_ptr<UIView>& surface){
    const auto layer=std::dynamic_pointer_cast<CABackdropEffectLayer>(surface->layer());
    return layer&&layer->_interaction?*layer->_interaction:Internal::GlassInteraction{};
}
    static void advance(const std::shared_ptr<UIButton>& button,double seconds){if(const auto surface=std::dynamic_pointer_cast<BackdropEffectView>(button->subviews().front()))surface->_advanceInteraction(seconds);}
    static void advance(const std::shared_ptr<BackdropEffectView>& surface, double seconds) {
        surface->_advanceInteraction(seconds);
    }
    static NXRect materialFrame(const std::shared_ptr<UIView>& surface) {
        return std::static_pointer_cast<CABackdropEffectLayer>(surface->layer())->materialFrame();
    }
};
class ButtonTestHarness {
public:
    static void advance(const std::shared_ptr<UIButton>& button,double seconds){while(seconds>1e-12){const auto dt=std::min(seconds,1./120);button->advanceVisuals(dt);GlassInteractionTestHarness::advance(button,dt);seconds-=dt;}}
    static void settle(const std::shared_ptr<UIButton>& button){advance(button,2);}
};
class UIGestureRecognizerTestHarness {
public:
    static auto selectPress(const std::shared_ptr<UIWindow>& window,const std::shared_ptr<UIButton>& button){auto press=new_shared<UIPress>();press->_window=window;press->_responder=button;press->_type=UIPressType::select;return press;}
    static void press(const std::shared_ptr<UIWindow>& window,const std::shared_ptr<UIPress>& press,UIPressPhase phase){press->_phase=phase;window->sendEvent(std::shared_ptr<UIPressesEvent>(new UIPressesEvent(press)));}
    static void send(const std::shared_ptr<UIWindow>& window,const std::shared_ptr<UITouch>& touch,
                     UITouchPhase phase,NXKit::NXPoint point,double seconds=-1) {
        if(seconds>=0){touch->_timestamp.startTime.tv_sec=1000+static_cast<long>(seconds);touch->_timestamp.startTime.tv_usec=static_cast<long>((seconds-static_cast<long>(seconds))*1000000);}
        touch->_window=window;touch->_phase=phase;touch->updateAbsoluteLocation(point);
        auto event=new_shared<UIEvent>();event->_allTouches.insert(touch);window->sendEvent(event);
    }
};
}
namespace {
int failures=0,cases=0;
void expect(bool condition,const std::string& message){if(!condition){++failures;std::cerr<<"FAIL: "<<message<<'\n';}}
using Factory=UIButtonConfiguration(*)();
const std::array<Factory,12> factories={
    &UIButtonConfiguration::plainButtonConfiguration,&UIButtonConfiguration::tintedButtonConfiguration,
    &UIButtonConfiguration::grayButtonConfiguration,&UIButtonConfiguration::filledButtonConfiguration,
    &UIButtonConfiguration::borderlessButtonConfiguration,&UIButtonConfiguration::borderedButtonConfiguration,
    &UIButtonConfiguration::borderedTintedButtonConfiguration,&UIButtonConfiguration::borderedProminentButtonConfiguration,
    &UIButtonConfiguration::glassButtonConfiguration,&UIButtonConfiguration::prominentGlassButtonConfiguration,
    &UIButtonConfiguration::clearGlassButtonConfiguration,&UIButtonConfiguration::prominentClearGlassButtonConfiguration};
struct NativeButtonStateOracle {
    unsigned style,mode,flags,authored;bool flipped,defaultAutoSelection,autoSelection,installedAutoSelection,updatedAutoSelection;
    std::array<int,4> titleColor,subtitleColor,imageTint,fill;
    bool checkUpdated;std::optional<std::array<int,4>> updatedFG,updatedBG;
};
#include "../../docs/button/pressed/test-state-oracle.inc"
class CustomLabel final:public UIView {
public:
    CustomLabel(){nested=new_shared<UIView>();nested->setBackgroundColor(UIColor::systemBlue);addSubview(nested);}
    NXKit::NXSize sizeThatFits(NXKit::NXSize)override{return {120,36};}
    void layoutSubviews()override{UIView::layoutSubviews();nested->setFrame(bounds());}
    std::shared_ptr<UIView> nested;
};
void configurationAndLayout() {
    for(const auto factory:factories)for(const auto size:{UIButtonConfigurationSize::mini,UIButtonConfigurationSize::small,UIButtonConfigurationSize::medium,UIButtonConfigurationSize::large}) {
        ++cases;auto configuration=factory();configuration.setTitle("Download");configuration.setSubtitle("Available offline");configuration.setButtonSize(size);
        configuration.setImagePadding(8);configuration.setTitlePadding(3);configuration.setContentInsets({7,13,9,17});
        auto button=UIButton::buttonWithConfiguration(configuration);auto retained=button->configuration();
        expect(retained && retained->title()==std::optional<std::string>{"Download"} && retained->subtitle()==std::optional<std::string>{"Available offline"},"factory retains title and subtitle configuration");
        configuration.setTitle("Changed source");retained->setSubtitle("Changed returned copy");
        expect(button->configuration()->title()==std::optional<std::string>{"Download"} && button->configuration()->subtitle()==std::optional<std::string>{"Available offline"},"configuration assignment and getter have independent value semantics");
        const auto fitting=button->sizeThatFits({500,500});
        expect(std::isfinite(fitting.width) && std::isfinite(fitting.height) && fitting.width>30 && fitting.height>16,"all modern factories and sizes have usable finite fitting geometry");
        button->setFrame({20,30,fitting.width,fitting.height});button->layoutIfNeeded();
        expect(button->titleLabel() && button->subtitleLabel() && button->titleLabel()->text()=="Download" && button->subtitleLabel()->text()=="Available offline","modern configuration supplies visible title and subtitle labels");
        expect(button->titleLabel()->frame().width()>0 && button->titleLabel()->frame().height()>0,"title receives nonempty layout");
        expect(button->subtitleLabel()->frame().width()>0 && button->subtitleLabel()->frame().height()>0,"subtitle receives nonempty layout");
        button->setBounds({5,7,fitting.width,fitting.height});button->layoutIfNeeded();
        expect(button->bounds().origin==NXKit::NXPoint(5,7),"layout respects nonzero bounds origin");
        button->setEnabled(false);button->layoutIfNeeded();expect(!button->hitTest({fitting.width*.5f,fitting.height*.5f},nullptr),"disabled configured button rejects input");
        button->setEnabled(true);button->setSelected(true);button->setHighlighted(true);button->layoutIfNeeded();
        expect((button->state()&(UIControlState::selected|UIControlState::highlighted))==(UIControlState::selected|UIControlState::highlighted),"button preserves combined option-set state");
        button->setHighlighted(false);button->setConfiguration(std::nullopt);button->layoutIfNeeded();
        expect(!button->configuration(),"configuration can be removed without stale state or geometry crash");
    }
}
void legacySystemTitles() {
    ++cases;const auto previous=UITraitCollection::current();UITraitCollection::setCurrent(GlassMaterialTestHarness::traits(false));
    auto button=UIButton::buttonWithType(UIButtonType::system);button->setTitle("Раскрыть");
    expect(!button->configuration() && button->currentTitle()=="Раскрыть" && button->titleForState(UIControlState::disabled)==std::optional<std::string>{"Раскрыть"},
        "legacy title storage preserves nil configuration and falls back to normal before layout");
    const auto fit=button->sizeThatFits({500,500});button->setFrame({0,0,fit.width,fit.height});button->layoutIfNeeded();
    const auto labelFit=button->titleLabel()->sizeThatFits({500,500});
    expect(button->titleLabel()->fontSize()==15 && std::abs(fit.width-labelFit.width)<.001 && std::abs(fit.height-labelFit.height-12)<.001 && !button->currentAttributedTitle(),
        "legacy system title uses system15, no horizontal padding and six-point vertical padding without inventing attributed content");
#ifdef __APPLE__
    expect(std::abs(fit.width-69)<.334 && std::abs(fit.height-30)<.334,"source legacy Cyrillic title reproduces native69×30 fitting at3x");
#endif
    button->setTitle("Longer legacy button title");const auto longer=button->sizeThatFits({500,500});
    expect(longer.width>fit.width && std::abs(longer.height-fit.height)<.001,"legacy fitting derives width from current text rather than a source-app frame");
    button->setTitle("Normal");button->setTitle("Selected",UIControlState::selected);button->setSelected(true);button->layoutIfNeeded();
    expect(button->currentTitle()=="Selected" && button->titleLabel()->text()=="Selected","legacy selection updates current title and rendered label");
    const auto combined=UIControlState::selected|UIControlState::highlighted;button->setTitle("Pressed selection",combined);button->setHighlighted(true);button->layoutIfNeeded();
    expect(button->currentTitle()=="Pressed selection" && button->titleLabel()->text()=="Pressed selection","legacy combined state resolves its exact title");
    button->setTitle(std::nullopt,combined);button->layoutIfNeeded();
    expect(button->currentTitle()=="Normal" && button->titleLabel()->text()=="Normal","removing combined-state title restores documented normal fallback");
    button->setHighlighted(false);button->setTitle("",UIControlState::selected);button->layoutIfNeeded();
    expect(button->titleForState(UIControlState::selected)==std::optional<std::string>{""} && button->currentTitle().empty() && button->titleLabel()->isHidden(),
        "empty legacy state title is distinct from removing its override");
    button->setTitle(std::nullopt,UIControlState::selected);button->setSelected(false);button->setTitle("Disabled",UIControlState::disabled);button->setEnabled(false);button->layoutIfNeeded();
    expect(button->currentTitle()=="Disabled" && button->titleLabel()->text()=="Disabled" && !button->configuration(),"legacy disabled title updates without installing configuration");
    button->setEnabled(true);unsigned updates=0;button->setAutomaticallyUpdatesConfiguration(false);button->setConfigurationUpdateHandler([&](const auto&){++updates;});button->layoutIfNeeded();
    const auto settled=updates;button->setTitle("Selected again",UIControlState::selected);button->layoutIfNeeded();const auto explicitUpdates=updates;button->setSelected(true);button->layoutIfNeeded();
    expect(explicitUpdates>=settled && updates==explicitUpdates && button->titleLabel()->text()=="Selected again",
        "legacy state content updates independently of disabled modern automatic update callbacks");
    auto configured=UIButtonConfiguration::plainButtonConfiguration();configured.setTitle("Configured");button->setConfiguration(configured);button->layoutIfNeeded();
    expect(button->currentTitle()=="Configured" && button->titleLabel()->text()=="Configured" && button->titleLabel()->fontSize()==17,
        "installed configuration retains ownership of modern title and metrics");
    button->setConfiguration(std::nullopt);button->layoutIfNeeded();expect(button->currentTitle()=="Selected again" && button->titleLabel()->fontSize()==15,
        "removing modern configuration restores stored legacy state title and system metrics");
    button->setSelected(false);button->setTitle(std::nullopt);button->layoutIfNeeded();
    expect(!button->titleForState() && button->currentTitle().empty() && !button->configuration(),"nil normal title removes legacy content without replacing nil configuration");
    bool rejected=false;try{button->setTitle("Invalid",UIControlState(1u<<5));}catch(const std::invalid_argument&){rejected=true;}
    expect(rejected && !button->titleForState(),"legacy title rejects unsupported state bits without mutating storage");
    UITraitCollection::setCurrent(previous);
}
void legacyTitleLabelFont() {
    ++cases;auto custom=UIButton::buttonWithType(UIButtonType::custom);auto system=UIButton::buttonWithType(UIButtonType::system);
    expect(custom->titleLabel()->fontSize()==17 && system->titleLabel()->fontSize()==15 && !custom->configuration() && !system->configuration(),
        "legacy custom/system title labels expose their default17/15-point fonts before first layout");
    const auto semibold=[](const auto& button){return button->titleLabel()->fontSize()==17 && button->titleLabel()->fontWeight()==UIFontWeightSemibold;};
    custom->titleLabel()->setFont(UIFont::systemFontOfSize(17,UIFontWeightSemibold));custom->setTitle("Глава 1");
    auto fit=custom->sizeThatFits({500,500});custom->setFrame({0,0,fit.width,fit.height});custom->layoutIfNeeded();
    expect(semibold(custom) && !custom->configuration() && std::abs(fit.height-custom->titleLabel()->sizeThatFits({500,500}).height)<.001,
        "custom legacy title preserves explicit17-point semibold font and derives unpadded intrinsic height");
    custom->setTitle("Глава 2");custom->setTitle("Selected",UIControlState::selected);custom->setSelected(true);custom->layoutIfNeeded();
    expect(semibold(custom) && custom->titleLabel()->text()=="Selected","legacy title replacement and state updates preserve the assigned titleLabel font");
    auto configuration=UIButtonConfiguration::plainButtonConfiguration();configuration.setTitle("Configured");custom->setConfiguration(configuration);custom->layoutIfNeeded();
    expect(custom->titleLabel()->fontWeight()==UIFontWeightRegular,"installed modern configuration continues to own its title font");
    configuration.setTitle("Updated configuration");custom->setConfiguration(configuration);custom->layoutIfNeeded();custom->setConfiguration(std::nullopt);custom->layoutIfNeeded();
    expect(semibold(custom) && custom->currentTitle()=="Selected" && custom->titleLabel()->text()=="Selected",
        "clearing modern configuration restores explicit legacy font and state title after configured updates");
    custom->setSelected(false);custom->layoutIfNeeded();expect(semibold(custom) && custom->titleLabel()->text()=="Глава 2",
        "restored legacy font survives further state changes");
    system->titleLabel()->setFont(UIFont::systemFontOfSize(22,UIFontWeightBold));system->setTitle("Larger system title");system->sizeThatFits({500,500});system->setHighlighted(true);system->layoutIfNeeded();
    expect(system->titleLabel()->fontSize()==22 && system->titleLabel()->fontWeight()==UIFontWeightBold && !system->configuration(),
        "legacy system title also preserves explicit font overrides through fitting and highlighting");
}
void nativeDefaults() {
    // Real iOS27.0 (24A434), SDK27.1 capture, normal state in light mode.
    // The empty cases isolate configuration geometry from font rasterization.
    for(const auto factory:factories)for(const auto size:{UIButtonConfigurationSize::medium,UIButtonConfigurationSize::small,UIButtonConfigurationSize::mini,UIButtonConfigurationSize::large}) {
        ++cases;auto configuration=factory();configuration.setButtonSize(size);auto button=UIButton::buttonWithConfiguration(configuration);
        const auto small=size==UIButtonConfigurationSize::small || size==UIButtonConfigurationSize::mini;
        const auto large=size==UIButtonConfigurationSize::large;
        const NXKit::NXSize expected=large?NXKit::NXSize(40,30):small?NXKit::NXSize(20,10):NXKit::NXSize(24,14);
        const auto measured=button->sizeThatFits({500,500});
        expect(std::abs(measured.width-expected.width)<.001 && std::abs(measured.height-expected.height)<.001,"empty modern button fits native size-dependent insets");
        configuration.setTitle("Button");configuration.setSubtitle("Subtitle");button->setConfiguration(configuration);button->sizeToFit();button->layoutIfNeeded();
        expect(button->titleLabel()->fontSize()==(small?15:17) && button->subtitleLabel()->fontSize()==(small?12:13),"size-dependent title and subtitle fonts match native UIKit");
    }
}
void inheritedButtonTint() {
    ++cases;
    auto host = new_shared<UIView>();
    auto panel = new_shared<UIView>();
    host->setTintColor(UIColor::systemGreen);
    host->addSubview(panel);
    auto config = UIButtonConfiguration::plainButtonConfiguration();
    config.setImage(UIImage::systemImageNamed("arrow.up"));
    auto button = UIButton::buttonWithConfiguration(config);
    button->setTintColor(UIColor::tint);
    // Controller roots receive traits through controllers, so reattachment
    // must not rely on an incidental trait change refreshing the button.
    auto controller = new_shared<UIViewController>();
    panel->addSubview(controller->view());
    controller->view()->addSubview(button);
    auto check = [&](UIColor expected, const char* message) {
        DispatchQueueTestHarness::drain();
        button->layoutIfNeeded();
        expect(button->tintColor().raw() == expected.raw() &&
               button->imageView()->tintColor().raw() == expected.raw(), message);
    };
    check(UIColor::systemGreen, "semantic button tint resolves through its host");
    panel->removeFromSuperview();
    button->setNeedsUpdateConfiguration();
    check(UIColor::systemBlue, "offscreen configuration resolves the detached default tint");
    host->addSubview(panel);
    check(UIColor::systemGreen, "reattached button restores the host tint");
    host->setTintColor(UIColor::systemOrange);
    check(UIColor::systemOrange, "semantic tint follows changes to the attached host");
    button->setTintColor(UIColor::secondaryLabel);
    host->setTintColor(UIColor::systemGreen);
    check(UIColor::secondaryLabel, "an explicit secondary color does not follow host tint");
    button->setTintColor(UIColor::tint);
    check(UIColor::systemGreen, "switching from an explicit color resumes inheritance");
}
void animatedConfiguration() {
    ++cases;
    auto tinted = UIButtonConfiguration::tintedButtonConfiguration();
    auto filled = UIButtonConfiguration::filledButtonConfiguration();
    for (auto config : {&tinted, &filled}) {
        config->setTitle("Action");
        config->setImage(UIImage::systemImageNamed("arrow.down.circle.fill"));
    }
    auto button = UIButton::buttonWithConfiguration(filled);
    button->setTintColor(UIColor::systemBlue);
    button->sizeToFit();
    button->layoutIfNeeded();
    auto content = button->titleLabel()->superview().lock()->layer();
    auto change = [&](auto config) {
        UIView::animate(.3, 0, UIViewAnimationOptions::beginFromCurrentState, [&] {
            button->setConfiguration(config);
            button->layoutIfNeeded();
        });
    };
    change(tinted);
    content->animateAt(Timer(100));
    auto color = content->presentationOrSelf()->value("buttonForeground");
    auto ink = color ? std::any_cast<UIColor>(&*color) : nullptr;
    expect(ink && ink->r() > button->currentTitleColor().r() && ink->r() < 255,
           "template image and title interpolate from white to the tint");
    change(filled);
    content->animateAt(Timer());
    auto reversed = content->presentationOrSelf()->value("buttonForeground");
    auto start = reversed ? std::any_cast<UIColor>(&*reversed) : nullptr;
    expect(ink && start && std::abs(int(ink->r()) - start->r()) < 12,
           "reversing a configuration starts at its displayed color");
    UIView::completePendingAnimations();
    expect(!content->presentation() && button->currentTitleColor().raw() == UIColor::white.raw(),
           "completed configuration restores the ordinary foreground");
}
void configuredContent() {
    ++cases;auto configuration=UIButtonConfiguration::filledButtonConfiguration();
    UITextAttributes titleAttributes;titleAttributes.fontSize=23;titleAttributes.fontWeight=600;titleAttributes.foregroundColor=UIColor::systemPink;
    configuration.setAttributedTitle(NSAttributedString("Rich title",titleAttributes));configuration.setSubtitle("Detail");
    configuration.setTitleTextAttributesTransformer([](const UITextAttributes& input){auto output=input;output.fontSize=25;return output;});
    configuration.setSubtitleTextAttributesTransformer([](const UITextAttributes& input){auto output=input;output.fontSize=11;return output;});
    configuration.background().setStrokeColor(UIColor::systemPink);configuration.background().setStrokeWidth(2);
    configuration.background().setCornerRadius(9);configuration.background().setBackgroundInsets({2,3,4,5});
    configuration.background().shadowProperties()->setOpacity(.2f);
    auto button=UIButton::buttonWithConfiguration(configuration);button->sizeToFit();button->layoutIfNeeded();
    expect(button->currentTitle()=="Rich title" && button->currentAttributedTitle().has_value(),"attributed modern title supplies current title and attributes");
    expect(button->titleLabel()->fontSize()==25 && button->subtitleLabel()->fontSize()==11,"text attribute transformers affect real label metrics");
    auto returned=button->configuration().value();returned.background().shadowProperties()->setOpacity(.8f);
    expect(std::abs(button->configuration()->background().shadowProperties()->opacity()-.2f)<.0001f,"mutable shadow properties copy deeply with button configuration");
    configuration.setTitle("Plain replacement");expect(configuration.attributedTitle() && configuration.attributedTitle()->string()=="Plain replacement",
        "plain configuration title assignment replaces attributed content while keeping native counterpart getter");
    auto image=UIImage::systemImageNamed("star.fill",18);
    if(image)for(const auto placement:{NSDirectionalRectEdge::leading,NSDirectionalRectEdge::trailing,NSDirectionalRectEdge::top,NSDirectionalRectEdge::bottom}) {
        ++cases;configuration.setTitle("Button");configuration.setSubtitle(std::nullopt);configuration.setImage(image);configuration.setImagePlacement(placement);configuration.setImagePadding(9);
        configuration.setTitleTextAttributesTransformer(nullptr);button->setConfiguration(configuration);button->sizeToFit();button->layoutIfNeeded();
        const auto title=button->titleLabel()->frame(),icon=button->imageView()->frame();
        expect(button->currentImage()!=nullptr && icon.width()>0 && icon.height()>0,"modern image content is installed and laid out");
        const auto insets=button->imageView()->image()->alignmentRectInsets();
        const NXRect aligned={icon.minX()+insets.left,icon.minY()+insets.top,std::max(0.f,icon.width()-insets.left-insets.right),std::max(0.f,icon.height()-insets.top-insets.bottom)};
        const auto correct=placement==NSDirectionalRectEdge::leading?aligned.maxX()<=title.minX()-8:
            placement==NSDirectionalRectEdge::trailing?title.maxX()<=aligned.minX()-8:
            placement==NSDirectionalRectEdge::top?aligned.maxY()<=title.minY()-8:title.maxY()<=aligned.minY()-8;
        expect(correct,"directional image placement uses actual image alignment rectangle and configured padding");
    }
    ++cases;configuration.setShowsActivityIndicator(true);button->setConfiguration(configuration);button->sizeToFit();button->layoutIfNeeded();
    expect(button->configuration()->showsActivityIndicator() && button->sizeThatFits({500,500}).width>0,"activity configuration retains usable fitting content");
    configuration.setPreferredSymbolConfigurationForImage(UIImageSymbolConfiguration::configurationWithPointSize(27,UIImageSymbolWeight::bold,UIImageSymbolScale::large));
    expect(configuration.preferredSymbolConfigurationForImage()->pointSize()==27,"typed symbol configuration retains point-size and weight settings");
    ++cases;NSAttributedString mixed("ABCD");UITextAttributes emphasized;emphasized.fontSize=24;mixed.addAttributes(emphasized,0,2);
    configuration.setAttributedTitle(mixed);configuration.setSubtitle(std::nullopt);configuration.setImage(nullptr);configuration.setShowsActivityIndicator(false);
    unsigned transformations=0;configuration.setTitleTextAttributesTransformer([&](const UITextAttributes& attributes){++transformations;return attributes;});
    button->setConfiguration(configuration);button->layoutIfNeeded();
    const auto rendered=button->titleLabel()->attributedText();
    expect(transformations==2 && rendered && rendered->attributesAtByteIndex(0).fontSize==24 && rendered->attributesAtByteIndex(3).fontSize==17,
        "attributed transformer runs exactly once per resolved run and unstyled ranges inherit factory defaults");
    configuration.setTitle("Kerned text");configuration.setTitleTextAttributesTransformer(nullptr);button->setConfiguration(configuration);const auto plainWidth=button->sizeThatFits({500,500}).width;
    configuration.setTitleTextAttributesTransformer([](const UITextAttributes& input){auto output=input;output.kern=4;output.backgroundColor=UIColor::systemPink;return output;});
    button->setConfiguration(configuration);const auto kernedWidth=button->sizeThatFits({500,500}).width;
    expect(kernedWidth>plainWidth+20 && button->titleLabel()->attributedText()->attributesAtByteIndex(0).backgroundColor==UIColor::systemPink,
        "plain title text transformer applies real kern and background attributes to the label");
}
void invalidConfiguration() {
    auto configuration=UIButtonConfiguration::plainButtonConfiguration();
    const std::array<std::function<void()>,10> invalid={
        [&]{configuration.setButtonSize(UIButtonConfigurationSize(99));},
        [&]{configuration.setCornerStyle(UIButtonConfigurationCornerStyle(99));},
        [&]{configuration.setImagePlacement(NSDirectionalRectEdge::all);},
        [&]{configuration.setImagePadding(std::numeric_limits<NXFloat>::quiet_NaN());},
        [&]{configuration.setTitlePadding(std::numeric_limits<NXFloat>::infinity());},
        [&]{configuration.setContentInsets({0,0,std::numeric_limits<NXFloat>::infinity(),0});},
        [&]{configuration.setTitleAlignment(UIButtonConfigurationTitleAlignment(99));},
        [&]{configuration.background().setCornerRadius(-1);},
        [&]{configuration.background().setStrokeWidth(-1);},
        [&]{configuration.setTitleLineBreakMode(NSLineBreakMode(99));}};
    for(const auto& operation:invalid){++cases;bool rejected=false;try{operation();}catch(const std::invalid_argument&){rejected=true;}expect(rejected,"modern configuration rejects invalid enum or nonfinite geometry");}
    ++cases;auto button=UIButton::buttonWithConfiguration(configuration);auto content=new_shared<CustomLabel>();button->setContentView(content);
    bool rejected=false;try{button->setContentView(button);}catch(const std::invalid_argument&){rejected=true;}
    expect(rejected && button->contentView()==content,"custom content rejects ownership cycles without discarding valid label");
}
class ImageWindow final:public UIWindow {
public:explicit ImageWindow(const std::shared_ptr<UITraitCollection>& traits){_traitCollection=traits;setFrame({0,0,300,160});}
};
void nativeImageGeometry() {
    auto surface=SkSurfaces::Raster(SkImageInfo::MakeN32Premul(40,40));surface->getCanvas()->clear(SK_ColorBLUE);
    auto raster=std::make_shared<UIImage>(std::make_shared<NXKit::CGImage>(surface->makeImageSnapshot()),1);
    auto configuration=UIButtonConfiguration::plainButtonConfiguration();configuration.setImage(raster);auto button=UIButton::buttonWithConfiguration(configuration);
    ++cases;expect(button->sizeThatFits({500,500})==NXKit::NXSize(64,54),"native raster40×40 image-only button fits64×54");
    configuration.setImage(raster->imageWithAlignmentRectInsets({5,3,5,3}));button->setConfiguration(configuration);button->sizeToFit();button->layoutIfNeeded();
    expect(button->bounds().size==NXKit::NXSize(58,44) && button->imageView()->frame()==NXRect(9,2,40,40),"native alignment insets shrink fitting rect while preserving full raster image frame");
    ++cases;auto traits=GlassMaterialTestHarness::traits(false);auto window=new_shared<ImageWindow>(traits);
    const auto symbol=UIImage::systemImageNamed("star.fill",UIImageSymbolConfiguration::unspecifiedConfiguration(),3);
#ifdef __APPLE__
    expect(bool(symbol),"known SF Symbol resolves on supported Apple platforms");
#endif
    if(symbol){configuration.setImage(symbol);window->addSubview(button);button->setConfiguration(configuration);button->sizeToFit();button->layoutIfNeeded();
        auto displayed=button->imageView()->image();const auto raw=displayed->size();const auto insets=displayed->alignmentRectInsets();
#if defined(PLATFORM_IOS)
        expect(std::abs(raw.width-28)<.01 && std::abs(raw.height-26.666667f)<.01 && std::abs(raw.height-insets.top-insets.bottom-20.333333f)<.01,"native medium button applies large symbol scale with title-line alignment metrics (raw="+std::to_string(raw.width)+"×"+std::to_string(raw.height)+", aligned="+std::to_string(raw.height-insets.top-insets.bottom)+")");
#else
        // AppKit's native SF Symbol alignment rect differs from UIKit's. Keep
        // the adapter's real platform metadata and verify its layout semantics.
        const auto fitting=button->sizeThatFits({500,500});
        expect(raw.width>0 && raw.height>0 && raw.height-insets.top-insets.bottom>0
            && std::abs(fitting.width-(raw.width-insets.left-insets.right+24))<.01
            && std::abs(fitting.height-(raw.height-insets.top-insets.bottom+14))<.01,
            "platform symbol alignment metadata determines button fitting size without changing full image bounds");
#endif
        expect(button->currentImage()==symbol,"public currentImage retains configured source while image view renders resolved symbol");
        auto explicitSource=UIImage::systemImageNamed("star.fill",UIImageSymbolConfiguration::configurationWithPointSize(17),3);configuration.setImage(explicitSource);
        configuration.setPreferredSymbolConfigurationForImage(UIImageSymbolConfiguration::configurationWithPointSize(30));button->setConfiguration(configuration);button->sizeToFit();button->layoutIfNeeded();
        expect(button->imageView()->image()->symbolConfiguration()->pointSize()==17,"explicit source symbol point size overrides preferred button symbol point size");
    }
    for(const auto placement:{NSDirectionalRectEdge::leading,NSDirectionalRectEdge::trailing,NSDirectionalRectEdge::top,NSDirectionalRectEdge::bottom}){
        ++cases;configuration.setTitle("Longer title");configuration.setSubtitle("Sub");configuration.setImagePlacement(placement);configuration.setTitleAlignment(UIButtonConfigurationTitleAlignment::automatic);
        button->setConfiguration(configuration);button->sizeToFit();button->layoutIfNeeded();
        const auto expected=placement==NSDirectionalRectEdge::leading?NSTextAlignment::left:placement==NSDirectionalRectEdge::trailing?NSTextAlignment::right:NSTextAlignment::center;
        expect(button->titleLabel()->textAlignment()==expected && button->subtitleLabel()->textAlignment()==expected,"automatic title alignment follows leading, trailing or vertical image placement");
    }
}
void constrainedImageOnlyButton() {
    auto window = new_shared<ImageWindow>(GlassMaterialTestHarness::traits(false));
    auto config = UIButtonConfiguration::filledButtonConfiguration();
    config.setButtonSize(UIButtonConfigurationSize::large);
    config.setCornerStyle(UIButtonConfigurationCornerStyle::capsule);
    auto button = UIButton::buttonWithConfiguration(config);
    window->addSubview(button);
    auto raster = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(20, 22));
    auto icon = std::make_shared<UIImage>(std::make_shared<NXKit::CGImage>(raster->makeImageSnapshot()), 1);
    for (const auto& source : {icon, UIImage::systemImageNamed("play.fill")}) {
        if (!source) continue;
        config.setImage(source);
        button->setConfiguration(config);
        for (const auto side : {50.f, 36.f}) {
            ++cases;
            button->setFrame({0, 0, side, side});
            button->layoutIfNeeded();
            const auto image = button->imageView()->image();
            const auto frame = button->imageView()->frame();
            const auto insets = image->alignmentRectInsets();
            expect(frame.size == image->size(), "fixed button gives up padding before shrinking its image");
            expect(std::abs(frame.midX() + (insets.left - insets.right) / 2 - side / 2) < .01f &&
                   std::abs(frame.midY() + (insets.top - insets.bottom) / 2 - side / 2) < .01f,
                   "the image alignment rect stays centered as padding collapses");
        }
        config.setImage(nullptr);
        button->setConfiguration(config);
        button->layoutIfNeeded();
        expect(button->imageView()->isHidden(), "clearing the image for loading hides the icon");
        config.setImage(source);
        button->setConfiguration(config);
        button->layoutIfNeeded();
        expect(!button->imageView()->isHidden() &&
               button->imageView()->frame().size == button->imageView()->image()->size(),
               "restoring the image after loading preserves its size");
    }
    ++cases;
    config.setImage(icon);
    config.setContentInsets({8, 12, 16, 12});
    button->setConfiguration(config);
    button->layoutIfNeeded();
    expect(button->imageView()->frame() == NXRect(8, 3, 20, 22),
           "collapsing symmetric padding preserves extra space reserved below the image");
}
void nativeGlassStateMaterials() {
    const auto rgbaNear=[](const UIColor& color,std::array<int,4> expected){return std::abs(int(color.r())-expected[0])<=1 && std::abs(int(color.g())-expected[1])<=1 && std::abs(int(color.b())-expected[2])<=1 && std::abs(int(color.a())-expected[3])<=1;};
    for(int variant=0;variant<4;++variant){++cases;for(const bool dark:{false,true}){
        const auto traits=GlassMaterialTestHarness::traits(dark);auto window=new_shared<ImageWindow>(traits);
        auto configuration=variant==0?UIButtonConfiguration::glassButtonConfiguration():variant==1?UIButtonConfiguration::prominentGlassButtonConfiguration():variant==2?UIButtonConfiguration::prominentClearGlassButtonConfiguration():UIButtonConfiguration::clearGlassButtonConfiguration();
        configuration.setTitle("Button");auto button=UIButton::buttonWithConfiguration(configuration);button->setFrame({20,30,84,34.333333f});window->addSubview(button);
        if(variant==0||variant==3)button->setSelected(true);if(variant==1)button->setEnabled(false);button->layoutIfNeeded();
        const auto surface=std::dynamic_pointer_cast<BackdropEffectView>(button->subviews().front());expect(surface&&surface->glassEffect().has_value(),"glass factory installs typed material view");if(!surface||!surface->glassEffect())continue;
        if(variant==0){expect(!surface->glassEffect()->tintColor(),"regular glass selection keeps material untinted alongside its accent fill");
            const auto resolved=configuration.updatedConfigurationForButton(*button);
            expect(resolved.background().resolvedBackgroundColorForTintColor(button->tintColor())==button->tintColor().resolvedColorWithTraitCollection(traits),"selected regular glass exposes the accent through its resolved background configuration");
            // Verify the composed result as well as the exposed properties:
            // placing the fill behind an untinted material washes it out.
            window->setBackgroundColor(dark?UIColor::black:UIColor::white);window->drawAndLayoutTreeIfNeeded();
            auto rendered=SkSurfaces::Raster(SkImageInfo::MakeN32Premul(900,480));auto canvas=rendered->getCanvas();canvas->clear(dark?SK_ColorBLACK:SK_ColorWHITE);canvas->scale(3,3);window->layer()->skiaRender(canvas);
            SkBitmap pixels;pixels.allocN32Pixels(900,480);rendered->readPixels(pixels,0,0);const auto color=pixels.getColor(62*3,59*3);
            expect(SkColorGetR(color)<45 && SkColorGetG(color)>110 && SkColorGetG(color)<190 && SkColorGetB(color)>235,"selected regular glass preserves saturated accent after material compositing");}
        if(variant==1){const auto tint=surface->glassEffect()->tintColor();expect(tint&&rgbaNear(tint->resolvedColorWithTraitCollection(traits),dark?std::array{140,140,140,89}:std::array{134,134,134,115}),"disabled prominent glass uses native neutral tint instead of accent");}
        if(variant==2){auto tint=surface->glassEffect()->tintColor();expect(tint&&rgbaNear(tint->resolvedColorWithTraitCollection(traits),dark?std::array{120,120,128,82}:std::array{120,120,128,41}),"prominent clear glass starts with captured neutral tint");
            button->setHighlighted(true);button->layoutIfNeeded();tint=surface->glassEffect()->tintColor();expect(tint&&rgbaNear(tint->resolvedColorWithTraitCollection(traits),dark?std::array{139,139,146,90}:std::array{120,120,128,31}),"prominent clear highlighted tint follows captured light/dark material rule");
            expect(!GlassInteractionTestHarness::snapshot(button).pressed,"authored highlighted state changes material without synthetic touch deformation");}
        if(variant==3)expect(!surface->glassEffect()->tintColor() && surface->backgroundColor() && surface->backgroundColor()->a()==0,"clear glass selection preserves untinted transparent fill");
        button->setEnabled(true);button->setSelected(false);button->setHighlighted(false);button->layoutIfNeeded();
        auto foreground=button->currentTitleColor().resolvedColorWithTraitCollection(traits);
        if(!dark && variant!=1)foreground=foreground.withAlphaComponent(.75f);
        button->setHighlighted(true);button->layoutIfNeeded();
        expect(button->currentTitleColor().resolvedColorWithTraitCollection(traits)==foreground,"authored glass highlight follows native light alpha and dark foreground-overlay rules");
    }}
}
void primaryActionFactory() {
    for(const bool content:{false,true})for(const bool namedAction:{false,true}) {
        ++cases;auto configuration=UIButtonConfiguration::tintedButtonConfiguration();if(content)configuration.setTitle("Configuration title");
        int first=0,second=0;std::vector<std::string> order;
        auto button=UIButton::buttonWithConfiguration(configuration,UIAction(namedAction?"Action title":"","button.factory",[&](const UIAction& action){
            ++first;order.push_back("initializer");expect(std::dynamic_pointer_cast<UIButton>(action.sender())!=nullptr,"initializer primary action receives button sender");
        }));
        button->layoutIfNeeded();
        expect(button->configuration()->title()==(namedAction?std::optional<std::string>{"Action title"}:content?std::optional<std::string>{"Configuration title"}:std::nullopt),"nonempty initializer action title overrides configuration at layout, empty title does not");
        button->addAction(UIAction("Additional","button.factory.additional",[&](const UIAction&){++second;order.push_back("additional");}),UIControlEvent::primaryActionTriggered);
        button->performPrimaryAction();expect(first==1 && second==1 && order==std::vector<std::string>({"initializer","additional"}),"initializer primary action participates in ordered control registry");
    }
}
void configurationRoundTrips() {
    ++cases;auto configuration=UIButtonConfiguration::tintedButtonConfiguration();configuration.setTitle("Plain");
    expect(configuration.title()==std::optional<std::string>{"Plain"} && configuration.attributedTitle() && configuration.attributedTitle()->string()=="Plain","plain configuration title has native attributed counterpart getter");
    UITextAttributes attributes;attributes.fontSize=25;configuration.setAttributedTitle(NSAttributedString("Rich",attributes));
    expect(configuration.title()==std::optional<std::string>{"Rich"},"attributed title updates plain counterpart getter");
    configuration.setTitle("New");expect(configuration.attributedTitle() && !configuration.attributedTitle()->attributesAtByteIndex(0).fontSize,"plain replacement clears old attributed font metadata");
    configuration.setTitle(std::nullopt);expect(!configuration.title() && !configuration.attributedTitle(),"nil plain title clears both counterpart properties");
    configuration.setAttributedTitle(NSAttributedString("Again"));configuration.setAttributedTitle(std::nullopt);expect(!configuration.title() && !configuration.attributedTitle(),"nil attributed title clears both counterpart properties");
    ++cases;auto unconfigured=new_shared<UIButton>(NXRect(0,0,100,40));unconfigured->layoutIfNeeded();expect(!unconfigured->configuration(),"frame initializer leaves public configuration nil");
    unsigned calls=0;unconfigured->setConfigurationUpdateHandler([&](const std::shared_ptr<UIButton>& button){++calls;expect(!button->configuration(),"state handler does not implicitly install plain public configuration");});
    unconfigured->layoutIfNeeded();expect(calls==1 && !unconfigured->configuration(),"nil-configuration button still supports update callbacks");
    ++cases;configuration.setTitle("Round trip");auto button=UIButton::buttonWithConfiguration(configuration);button->layoutIfNeeded();
    expect(button->buttonType()==UIButtonType::system,"modern configuration factory produces native system button type");
    const auto normal=button->currentTitleColor();button->setEnabled(false);button->layoutIfNeeded();
    auto disabledConfiguration=configuration.updatedConfigurationForButton(*button);
    expect(!disabledConfiguration.baseForegroundColor() && !disabledConfiguration.baseBackgroundColor(),"updatedConfigurationForButton preserves nil public base-color overrides");
    auto replacement=UIButton::buttonWithConfiguration(disabledConfiguration);replacement->setEnabled(false);replacement->layoutIfNeeded();const auto disabled=replacement->currentTitleColor();
    replacement->setEnabled(true);replacement->layoutIfNeeded();
    expect(replacement->currentTitleColor()==normal && disabled!=normal,"updated configuration copy retains default color provenance when re-enabled");
    auto returned=replacement->configuration().value().updatedConfigurationForButton(*replacement);
    expect(!returned.baseForegroundColor() && !returned.baseBackgroundColor(),"repeated configuration resolution does not turn defaults into explicit base overrides");
    for(const bool glass:{false,true}) {
        ++cases;auto sized=glass?UIButtonConfiguration::glassButtonConfiguration():UIButtonConfiguration::plainButtonConfiguration();
        expect(std::abs(sized.background().cornerRadius()-(glass?5.95f:17.f))<.0001f,"native factory default background radius");
        sized.setButtonSize(UIButtonConfigurationSize::small);expect(sized.background().cornerRadius()==14,"small size updates default corner metadata");
        sized.setButtonSize(UIButtonConfigurationSize::large);expect(std::abs(sized.background().cornerRadius()-(glass?8.75f:25.f))<.0001f,"large size updates native material-specific default corner metadata");
        sized.background().setCornerRadius(9);auto copy=sized;copy.setButtonSize(UIButtonConfigurationSize::mini);
        expect(copy.background().cornerRadius()==9 && sized.background().cornerRadius()==9,"custom corner radius survives configuration copy and size changes");
    }
}
void configuredMenuIndicator() {
    using Indicator = UIButtonConfigurationIndicator;
    for (bool checked : {false, true}) {
        ++cases;
        auto config = UIButtonConfiguration::prominentGlassButtonConfiguration();
        config.setImage(UIImage::systemImageNamed(checked ? "bookmark.fill" : "bookmark"));
        auto button = UIButton::buttonWithConfiguration(config);
        button->setFrame({0, 0, 50, 50});
        button->layoutIfNeeded();
        const auto frame = button->imageView()->frame();
        auto width = [&] { return button->sizeThatFits({500, 500}).width; };
        const auto iconWidth = width();
        auto item = std::make_shared<UIAction>("Read");
        if (checked) item->setState(UIMenuElementState::on);
        button->setShowsMenuAsPrimaryAction(true);
        button->setMenu(UIMenu::menuWithChildren({item}));
        button->layoutIfNeeded();
        expect(width() == iconWidth && button->imageView()->frame() == frame,
               "a primary action menu keeps the original image size and position");
        config.setIndicator(Indicator::popup);
        button->setConfiguration(config);
        expect(width() > iconWidth, "explicit popup reserves space for ordinary menus");
    }
    ++cases;
    auto config = UIButtonConfiguration::plainButtonConfiguration();
    config.setTitle("Read");
    auto button = UIButton::buttonWithConfiguration(config);
    auto width = [&] { return button->sizeThatFits({500, 500}).width; };
    const auto titleWidth = width();
    button->setChangesSelectionAsPrimaryAction(true);
    button->setShowsMenuAsPrimaryAction(true);
    expect(width() == titleWidth, "a toggle without a menu has no popup indicator");
    button->setMenu(UIMenu::menuWithChildren({std::make_shared<UIAction>("Read")}));
    expect(width() > titleWidth, "a primary selection menu shows an automatic popup indicator");
    button->setShowsMenuAsPrimaryAction(false);
    expect(width() == titleWidth, "a secondary menu drops the automatic indicator");
    button->setShowsMenuAsPrimaryAction(true);
    config.setIndicator(Indicator::none);
    button->setConfiguration(config);
    expect(width() == titleWidth, "explicit none suppresses the selection indicator");
}
void legacyMenuKeepsTitleWidth() {
    ++cases;auto button=UIButton::buttonWithType(UIButtonType::custom);
    button->titleLabel()->setFont(UIFont::systemFontOfSize(17,UIFontWeightSemibold));
    button->setTitle("Глава 0");const auto before=button->sizeThatFits({1000,1000});
    button->setMenu(UIMenu::menuWithTitle("",{std::make_shared<UIAction>("Chapter",[] {})}));
    button->setShowsMenuAsPrimaryAction(true);
    expect(!button->configuration() && button->sizeThatFits({1000,1000})==before,
           "a legacy title menu does not invent a configured popup indicator");
}
void measuredLargeCorner() {
    ++cases;
    auto config=UIButtonConfiguration::filledButtonConfiguration();
    config.setCornerStyle(UIButtonConfigurationCornerStyle::large);
    auto button=UIButton::buttonWithConfiguration(config);
    button->setFrame({0,0,318,48});button->layoutIfNeeded();
    expect(button->subviews().front()->layer()->cornerRadius()==12,
           "large filled corners use the measured native twelve-point radius");
    config.setCornerStyle(UIButtonConfigurationCornerStyle::capsule);
    button->setConfiguration(config);button->layoutIfNeeded();
    expect(button->subviews().front()->layer()->cornerRadius()==24,
           "explicit capsule remains dependent on the current control height");
}
void pointerValuesAndColorTransformers() {
    ++cases;auto previewView=new_shared<UIView>();previewView->setBounds({0,0,120,40});UITargetedPreview preview(previewView);
    auto hover=UIPointerHoverEffect::effectWithPreview(preview);
    expect(hover.preferredTintMode()==UIPointerEffectTintMode::overlay && !hover.prefersShadow() && hover.prefersScaledContent(),"native pointer hover defaults preserve overlay, no shadow and scaled content");
    hover.setPreferredTintMode(UIPointerEffectTintMode::underlay);hover.setPrefersShadow(true);hover.setPrefersScaledContent(false);
    auto shape=UIPointerShape::shapeWithRoundedRect({2,3,80,20},50);auto style=UIPointerStyle::styleWithEffect(hover,shape);
    expect(shape.cornerRadius()==10 && style.effect()->preferredTintMode()==UIPointerEffectTintMode::underlay && style.effect()->prefersShadow() && !style.effect()->prefersScaledContent(),"pointer style preserves subtype settings and clamps corner to its live shape");
    auto beam=UIPointerShape::beamWithPreferredLength(30,UIAxis::vertical);expect(beam.axis()==UIAxis::vertical && beam.preferredLength()==30,"typed pointer beam stores constrained geometry");
    previewView.reset();expect(!preview.view() && preview.size()==NXKit::NXSize{} && !style.effect()->preview().view(),"pointer previews do not retain application views or create ownership cycles");
    const std::array<std::function<void()>,4> invalid={
        []{UIPointerShape::shapeWithRoundedRect({0,0,10,20},-1);},
        []{UIPointerShape::shapeWithRoundedRect({0,0,std::numeric_limits<NXFloat>::infinity(),20});},
        []{UIPointerShape::beamWithPreferredLength(10,UIAxis::both);},
        []{UIPointerShape::beamWithPreferredLength(std::numeric_limits<NXFloat>::quiet_NaN(),UIAxis::horizontal);}};
    for(const auto& operation:invalid){++cases;bool rejected=false;try{operation();}catch(const std::invalid_argument&){rejected=true;}expect(rejected,"pointer configuration rejects invalid geometry and ambiguous beam axes");}
    ++cases;for(const auto& sample:std::array<std::pair<UIColor,int>,3>{{{UIColor(255,0,0),127},{UIColor(0,255,0),220},{UIColor(0,0,255),76}}}) {
        const auto transformed=UIConfigurationColorTransformerGrayscale(sample.first).resolvedColorWithTraitCollection(UITraitCollection::current());
        expect(std::abs(int(transformed.r())-sample.second)<=1 && transformed.r()==transformed.g() && transformed.g()==transformed.b(),"grayscale transformer uses native encoded weighted components");
    }
    const auto monochrome=UIConfigurationColorTransformerMonochromeTint(UIColor(255,0,0,20)).resolvedColorWithTraitCollection(UITraitCollection::current());
    expect(monochrome==UIColor::secondaryLabel.resolvedColorWithTraitCollection(UITraitCollection::current()),"monochrome tint uses native secondary-label result independently of input alpha");
}
class UpdatingButton final:public UIButton {
public:
    using UIButton::UIButton;
    std::vector<std::string>* order=nullptr;
    void updateConfiguration()override {if(order)order->push_back("override");UIButton::updateConfiguration();}
};
void drawingDoesNotInvalidateConfiguration() {
    ++cases;
    auto window = new_shared<UIWindow>();
    window->setFrame({0, 0, 200, 100});
    auto configuration = UIButtonConfiguration::filledButtonConfiguration();
    configuration.setTitle("Idle button");
    auto button = UIButton::buttonWithConfiguration(configuration);
    button->setFrame({10, 10, 120, 40});
    window->addSubview(button);

    unsigned updates = 0;
    button->setConfigurationUpdateHandler([&updates](const auto&) { ++updates; });
    window->drawAndLayoutTreeIfNeeded();
    expect(updates == 1, "attached button applies its initial configuration");

    auto surface = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(200, 100));
    for (int frame = 0; frame < 3; ++frame) {
        window->layer()->skiaRender(surface->getCanvas());
        window->drawAndLayoutTreeIfNeeded();
    }
    expect(updates == 1, "rendering an unchanged button does not schedule configuration updates");

    button->setTintColor(UIColor::systemRed);
    window->drawAndLayoutTreeIfNeeded();
    expect(updates == 2, "changing button tint still updates its configuration");
    button->setOverrideUserInterfaceStyle(UIUserInterfaceStyle::dark);
    window->drawAndLayoutTreeIfNeeded();
    expect(updates == 3, "changing button traits still updates its configuration");
    button->setEnabled(false);
    window->drawAndLayoutTreeIfNeeded();
    expect(updates == 4, "changing button state still updates its configuration");
}
void updateHandler() {
    ++cases;auto configuration=UIButtonConfiguration::filledButtonConfiguration();configuration.setTitle("Initial");
    auto button=UIButton::buttonWithConfiguration(configuration);button->layoutIfNeeded();
    unsigned updates=0;button->setConfigurationUpdateHandler([&](const std::shared_ptr<UIButton>& sender){
        ++updates;auto next=sender->configuration().value();next.setTitle(sender->isSelected()?"Selected":"Updated");sender->setConfiguration(next);
    });
    button->setNeedsUpdateConfiguration();button->setNeedsUpdateConfiguration();button->layoutIfNeeded();
    expect(updates==1 && button->configuration()->title()==std::optional<std::string>{"Updated"},"multiple configuration invalidations coalesce and handler may assign a new configuration");
    button->layoutIfNeeded();expect(updates==1,"assigning from update handler does not trigger an infinite self-update loop");
    button->setSelected(true);button->layoutIfNeeded();
    expect(updates==2 && button->titleLabel()->text()=="Selected","state change updates configuration before layout");
    button->setAutomaticallyUpdatesConfiguration(false);button->setHighlighted(true);button->layoutIfNeeded();
    expect(updates==2,"automatic updates may be disabled");
    button->setNeedsUpdateConfiguration();button->layoutIfNeeded();expect(updates==3,"explicit configuration invalidation still works with automatic updates disabled");
    button->setConfigurationUpdateHandler(nullptr);button->setSelected(false);button->layoutIfNeeded();expect(updates==3,"removing update handler retires captured callbacks");
    ++cases;bool removed=false;auto window=new_shared<UIWindow>();window->setFrame({0,0,300,300});window->addSubview(button);
    button->setConfigurationUpdateHandler([&](const std::shared_ptr<UIButton>& sender){sender->removeFromSuperview();removed=true;sender->setConfigurationUpdateHandler(nullptr);});
    button->setNeedsUpdateConfiguration();button->layoutIfNeeded();expect(removed && button->superview().expired(),"configuration callback can remove button and replace handler safely");
    ++cases;std::vector<std::string> order;auto subclass=new_shared<UpdatingButton>(configuration);subclass->layoutIfNeeded();subclass->order=&order;
    subclass->setConfigurationUpdateHandler([&](const std::shared_ptr<UIButton>&){order.push_back("handler");});subclass->layoutIfNeeded();
    expect(order==std::vector<std::string>({"override","handler"}),"configuration override precedes handler, matching native order");
    subclass->order=nullptr;
}
class CancellingScroll final:public UIScrollView {
public:bool touchesShouldCancelInContentView(std::shared_ptr<UIView>)override{return true;}
};
struct TouchFixture {
    std::shared_ptr<UIWindow> window=new_shared<UIWindow>();
    std::shared_ptr<UIScrollView> scroll;
    std::shared_ptr<UIButton> button;
    std::shared_ptr<CustomLabel> label;
    std::shared_ptr<UITouch> touch;
    NXKit::NXPoint touchOrigin;
    double clock=0;
    int actions=0,cancels=0;
    explicit TouchFixture(bool inScroll=false,bool custom=true) {
        window->setFrame({0,0,360,600});auto configuration=UIButtonConfiguration::filledButtonConfiguration();configuration.setTitle("Activate");
        button=UIButton::buttonWithConfiguration(configuration);button->setFrame({50,150,240,80});
        if(custom){label=new_shared<CustomLabel>();button->setContentView(label);}
        if(inScroll){scroll=new_shared<CancellingScroll>();scroll->setFrame(window->bounds());scroll->setContentSize({360,1000});window->addSubview(scroll);scroll->addSubview(button);}
        else window->addSubview(button);
        window->drawAndLayoutTreeIfNeeded();button->layoutIfNeeded();
        button->addAction(UIAction("Activate","button.test.activate",[&](const UIAction&){++actions;}),UIControlEvent::primaryActionTriggered);
        button->addAction(UIAction("Cancel",[&]{++cancels;}),UIControlEvent::touchCancel);
    }
    NXKit::NXPoint point()const{return button->convertToView({120,40},window);}
    void send(UITouchPhase phase,NXKit::NXPoint delta={}) {
        if(phase==UITouchPhase::began){touchOrigin=point();touch=new_shared<UITouch>(++next,touchOrigin,Timer());}
        UIGestureRecognizerTestHarness::send(window,touch,phase,touchOrigin+delta,clock);clock+=.04;
    }
    void admitHold(){for(const auto& recognizer:*scroll->gestureRecognizers())if(recognizer->delaysTouchesBegan() && recognizer->state()==UIGestureRecognizerState::possible)recognizer->setState(UIGestureRecognizerState::failed);}
    static unsigned long next;
};
unsigned long TouchFixture::next=20000;
void routedInput() {
    for(const bool custom:{false,true}) {
        ++cases;TouchFixture f(false,custom);
        expect(f.window->hitTest(f.point(),nullptr)==f.button,"button owns hits on all ordinary custom label descendants");
        f.send(UITouchPhase::began);expect(f.button->isTracking() && f.button->isHighlighted(),"standalone button highlights immediately without scroll delay");
        f.send(UITouchPhase::ended);expect(f.actions==1 && !f.button->isTracking() && !f.button->isHighlighted(),"tap activates configured or custom-label button exactly once");
        f.send(UITouchPhase::began);f.send(UITouchPhase::ended,{250,0});expect(f.actions==1,"release outside never activates button");
        f.send(UITouchPhase::began);f.button->setEnabled(false);expect(f.cancels==1 && !f.button->isTracking(),"disable cancels active button input");
        f.send(UITouchPhase::ended);expect(f.actions==1,"disabled terminal touch cannot activate");
        ++cases;TouchFixture held(true,custom);held.send(UITouchPhase::began);expect(!held.button->isTracking(),"enclosing scroll defers configured and custom-label button admission");
        held.admitHold();expect(held.button->isTracking(),"stationary hold eventually admits button");
        held.send(UITouchPhase::moved,{0,-20});held.send(UITouchPhase::moved,{0,-50});
        expect(held.scroll->isDragging() && !held.button->isTracking() && !held.button->isHighlighted() && held.cancels==1,"scroll cancellation policy cancels admitted custom-label button before taking pan ownership");
        held.send(UITouchPhase::ended,{0,-50});expect(held.actions==0,"scrolling custom-label button never invokes action");
        ++cases;TouchFixture fast(true,custom);fast.send(UITouchPhase::began);fast.send(UITouchPhase::moved,{0,-20});fast.send(UITouchPhase::moved,{0,-50});fast.send(UITouchPhase::ended,{0,-50});
        expect(fast.scroll->contentOffset().y>0 && fast.actions==0 && fast.cancels==0,"fast scroll never admits or activates button content (offset="+std::to_string(fast.scroll->contentOffset().y)+", actions="+std::to_string(fast.actions)+", cancels="+std::to_string(fast.cancels)+")");
    }
}
void routedPressedStyleMatrix() {
    // Use real window routing, not authored isHighlighted alone: the latter
    // intentionally does not drive a physical material interaction.
    for(size_t style=0;style<factories.size();++style)for(const bool custom:{false,true})for(int state=0;state<3;++state){
        ++cases;TouchFixture fixture(false,custom);auto configuration=factories[style]();configuration.setTitle("Activate");
        const auto context=" [factory="+std::to_string(style)+", custom="+std::to_string(custom)+", state="+std::to_string(state)+"]";
        if(custom)fixture.button->setContentProvider([label=fixture.label](const std::shared_ptr<UIButton>&){return label;});
        fixture.button->setConfiguration(configuration);fixture.button->setSelected(state==1);fixture.button->setEnabled(state!=2);fixture.button->layoutIfNeeded();
        const NXAffineTransform authored(.93f,.04f,-.03f,1.07f,5,-3);fixture.button->setTransform(authored);
        const auto surface=fixture.button->subviews().front();const auto surfaceTransform=surface->transform();
        std::vector<std::pair<std::shared_ptr<UIView>,NXAffineTransform>> childTransforms;
        for(const auto& child:surface->subviews())childTransforms.emplace_back(child,child->transform());
        const auto labelTransform=fixture.label?fixture.label->transform():fixture.button->titleLabel()->transform();
        const auto stable=[&](const std::string& phase){
            expect(fixture.button->transform()==authored,"press matrix preserves application button transform during "+phase+context);
            expect(surface->transform()==surfaceTransform,"press matrix does not scale styled surface during "+phase+context);
            for(const auto& [child,transform]:childTransforms)expect(child->transform()==transform,"press matrix does not apply a second deformation to fill/content during "+phase+context);
            expect((fixture.label?fixture.label->transform():fixture.button->titleLabel()->transform())==labelTransform,"press matrix preserves configured/custom label transform during "+phase+context);
        };
        fixture.send(UITouchPhase::began);
        if(state==2){ButtonTestHarness::advance(fixture.button,.25);stable("disabled contact");expect(!fixture.button->isTracking()&&!fixture.button->isHighlighted(),"disabled style rejects actual press");fixture.send(UITouchPhase::ended);expect(fixture.actions==0&&fixture.cancels==0,"disabled style sends no input events");continue;}
        expect(fixture.button->isTracking()&&fixture.button->isHighlighted(),"enabled style begins immediate standalone tracking");
        for(const double elapsed:{.016,.08,.3,.8}){ButtonTestHarness::advance(fixture.button,elapsed);stable("press/hold");}
        fixture.send(UITouchPhase::moved,{20,0});ButtonTestHarness::advance(fixture.button,.1);stable("inside movement");
        fixture.send(UITouchPhase::moved,{260,0});ButtonTestHarness::advance(fixture.button,.2);stable("outside movement");
        expect(fixture.button->isTracking()&&!fixture.button->isTouchInside()&&!fixture.button->isHighlighted(),"moving outside retains tracking and removes highlight");
        fixture.send(UITouchPhase::moved);ButtonTestHarness::advance(fixture.button,.1);stable("reentry");
        expect(fixture.button->isTouchInside()&&fixture.button->isHighlighted(),"reentry restores enabled style highlight");
        fixture.send(UITouchPhase::ended);ButtonTestHarness::settle(fixture.button);stable("release");
        expect(fixture.actions==1&&!fixture.button->isTracking()&&!fixture.button->isHighlighted()&&fixture.button->isSelected()==(state==1),"release activates once without changing authored selection");
        fixture.send(UITouchPhase::began);ButtonTestHarness::advance(fixture.button,.1);fixture.send(UITouchPhase::cancelled);ButtonTestHarness::settle(fixture.button);stable("cancellation");
        expect(fixture.actions==1&&fixture.cancels==1&&!fixture.button->isTracking()&&!fixture.button->isHighlighted(),"cancellation retires style feedback without activation");
    }
}
void sharedGlassAdmissionAndLifecycle() {
    for(size_t style=8;style<factories.size();++style)for(const bool custom:{false,true}){
        const auto configure=[&](TouchFixture& fixture){auto c=factories[style]();c.setTitle("Glass");fixture.button->setConfiguration(c);if(custom)fixture.button->setContentProvider([label=fixture.label](const std::shared_ptr<UIButton>&){return label;});fixture.button->layoutIfNeeded();
            const auto surface=std::dynamic_pointer_cast<BackdropEffectView>(fixture.button->subviews().front());expect(surface&&surface->glassEffect()&&surface->glassEffect()->isInteractive(),"glass button uses the default shared interactive material");};
        ++cases;TouchFixture fast(true,custom);configure(fast);fast.send(UITouchPhase::began);ButtonTestHarness::advance(fast.button,.08);
        expect(!fast.button->isTracking()&&!GlassInteractionTestHarness::snapshot(fast.button).pressed,"scroll-delayed touch does not begin shared glass interaction early");
        fast.send(UITouchPhase::moved,{0,-20});fast.send(UITouchPhase::moved,{0,-50});fast.send(UITouchPhase::ended,{0,-50});ButtonTestHarness::settle(fast.button);
        expect(fast.actions==0&&!GlassInteractionTestHarness::snapshot(fast.button).pressed&&GlassInteractionTestHarness::snapshot(fast.button).atRest(),"fast scrolling never leaves shared glass feedback behind");
        ++cases;TouchFixture admitted(true,custom);configure(admitted);admitted.send(UITouchPhase::began);admitted.admitHold();ButtonTestHarness::advance(admitted.button,.2);
        expect(admitted.button->isTracking()&&GlassInteractionTestHarness::snapshot(admitted.button).pressed,"stationary scroll admission starts shared glass interaction");
        admitted.send(UITouchPhase::moved,{0,-20});admitted.send(UITouchPhase::moved,{0,-50});ButtonTestHarness::settle(admitted.button);
        expect(admitted.scroll->isDragging()&&admitted.cancels==1&&admitted.actions==0&&!GlassInteractionTestHarness::snapshot(admitted.button).pressed&&GlassInteractionTestHarness::snapshot(admitted.button).atRest(),"scroll takeover cancels admitted material interaction and fully retires it");
        admitted.send(UITouchPhase::ended,{0,-50});
        ++cases;TouchFixture keyboard(false,custom);configure(keyboard);auto press=UIGestureRecognizerTestHarness::selectPress(keyboard.window,keyboard.button);
        UIGestureRecognizerTestHarness::press(keyboard.window,press,UIPressPhase::began);ButtonTestHarness::advance(keyboard.button,.25);
        expect(keyboard.button->isHighlighted()&&GlassInteractionTestHarness::snapshot(keyboard.button).pressed,"keyboard/controller hold uses the same interactive glass material");
        UIGestureRecognizerTestHarness::press(keyboard.window,press,UIPressPhase::ended);ButtonTestHarness::settle(keyboard.button);
        expect(keyboard.actions==1&&!GlassInteractionTestHarness::snapshot(keyboard.button).pressed&&GlassInteractionTestHarness::snapshot(keyboard.button).atRest(),"keyboard/controller release activates once and retires shared glass");
        press=UIGestureRecognizerTestHarness::selectPress(keyboard.window,keyboard.button);UIGestureRecognizerTestHarness::press(keyboard.window,press,UIPressPhase::began);ButtonTestHarness::advance(keyboard.button,.1);
        UIGestureRecognizerTestHarness::press(keyboard.window,press,UIPressPhase::cancelled);ButtonTestHarness::settle(keyboard.button);
        expect(keyboard.actions==1&&!GlassInteractionTestHarness::snapshot(keyboard.button).pressed&&GlassInteractionTestHarness::snapshot(keyboard.button).atRest(),"cancelled keyboard/controller press retires shared glass without activation");
        for(int lifecycle=0;lifecycle<4;++lifecycle){
            ++cases;TouchFixture fixture(false,custom);configure(fixture);fixture.send(UITouchPhase::began);ButtonTestHarness::advance(fixture.button,.2);
            expect(GlassInteractionTestHarness::snapshot(fixture.button).pressed,"shared glass receives admitted standalone touch");
            if(lifecycle==0)fixture.button->setEnabled(false);
            else if(lifecycle==1)fixture.button->setHidden(true);
            else if(lifecycle==2)fixture.button->removeFromSuperview();
            else {auto parent=new_shared<UIView>();parent->setFrame(fixture.window->bounds());fixture.window->addSubview(parent);parent->addSubview(fixture.button);}
            ButtonTestHarness::settle(fixture.button);const auto retired=GlassInteractionTestHarness::snapshot(fixture.button);
            expect(!retired.pressed&&retired.atRest(),"disable/hide/remove/reparent retires shared material contact");
            fixture.send(UITouchPhase::ended);expect(fixture.actions==0,"retired lifecycle contact cannot activate button");
            fixture.button->setEnabled(true);fixture.button->setHidden(false);if(fixture.button->superview().expired())fixture.window->addSubview(fixture.button);
            fixture.send(UITouchPhase::began);ButtonTestHarness::advance(fixture.button,.1);expect(GlassInteractionTestHarness::snapshot(fixture.button).pressed,"restored material accepts a new contact after lifecycle retirement");
            fixture.send(UITouchPhase::ended);ButtonTestHarness::settle(fixture.button);expect(fixture.actions==1&&!GlassInteractionTestHarness::snapshot(fixture.button).pressed,"restored lifecycle button activates once and settles after release");
        }
    }
}
void nativePressedColorRules() {
    // Independent native state audit found these rules were hidden by white
    // default labels. Exercise real configured buttons with authored colors.
    for(const size_t style:{size_t(2),size_t(5)})for(const bool background:{false,true}){
        ++cases;const auto traits=GlassMaterialTestHarness::traits(true);auto window=new_shared<ImageWindow>(traits);
        auto c=factories[style]();c.setTitle("Button");c.setBaseForegroundColor(UIColor::red);if(background)c.setBaseBackgroundColor(UIColor::green);
        auto button=UIButton::buttonWithConfiguration(c);window->addSubview(button);button->setHighlighted(true);button->layoutIfNeeded();
        const auto actual=button->currentTitleColor().resolvedColorWithTraitCollection(traits);
        expect(actual.r()==255&&std::abs(int(actual.g())-26)<=1&&std::abs(int(actual.b())-26)<=1&&actual.a()==255,"dark gray/bordered highlighted custom foreground uses native ten-percent white overlay");
    }
    for(const bool dark:{false,true})for(const bool background:{false,true}){
        ++cases;const auto traits=GlassMaterialTestHarness::traits(dark);auto window=new_shared<ImageWindow>(traits);
        auto c=UIButtonConfiguration::glassButtonConfiguration();c.setTitle("Button");c.setBaseForegroundColor(UIColor::red);if(background)c.setBaseBackgroundColor(UIColor::green);
        auto button=UIButton::buttonWithConfiguration(c);window->addSubview(button);button->setSelected(true);button->layoutIfNeeded();
        expect(button->currentTitleColor().resolvedColorWithTraitCollection(traits)==UIColor::white.resolvedColorWithTraitCollection(traits),"selected regular glass replaces explicit foreground with native white in both appearances");
    }
}
void routedTrackingAllowance() {
    for(size_t style=0;style<factories.size();++style)for(const bool custom:{false,true}){
        ++cases;TouchFixture fixture(false,custom);auto c=factories[style]();c.setTitle("Track");fixture.button->setConfiguration(c);fixture.button->layoutIfNeeded();
        const auto outsideHit=fixture.button->convertToView({fixture.button->bounds().width()+1,40},fixture.window);
        expect(fixture.window->hitTest(outsideHit,nullptr)!=fixture.button,"tracking allowance does not expand initial button hit testing");
        std::vector<std::string> terminalOrder;
        fixture.button->addAction(UIAction("Inside terminal",[&]{terminalOrder.push_back("inside");expect(!fixture.button->isTracking()&&fixture.button->isTouchInside(),"inside-up callback retains containment after tracking stops");}),UIControlEvent::touchUpInside);
        fixture.button->addAction(UIAction("Primary terminal",[&]{terminalOrder.push_back("primary");expect(!fixture.button->isTracking()&&fixture.button->isTouchInside(),"primary callback retains terminal inside containment");}),UIControlEvent::primaryActionTriggered);
        fixture.button->addAction(UIAction("Outside terminal",[&]{expect(!fixture.button->isTracking()&&!fixture.button->isTouchInside(),"outside-up callback retains terminal outside containment");}),UIControlEvent::touchUpOutside);
        fixture.button->addAction(UIAction("Cancel terminal",[&]{expect(!fixture.button->isTracking()&&fixture.button->isTouchInside(),"inside cancellation/removal callback retains last containment");}),UIControlEvent::touchCancel);
        int exit=0,enter=0,upOutside=0;fixture.button->addAction(UIAction("Exit",[&]{++exit;}),UIControlEvent::touchDragExit);
        fixture.button->addAction(UIAction("Enter",[&]{++enter;}),UIControlEvent::touchDragEnter);fixture.button->addAction(UIAction("Outside",[&]{++upOutside;}),UIControlEvent::touchUpOutside);
        const auto allowanceInside=NXKit::NXPoint(fixture.button->bounds().width()*.5f+69,0),allowanceOutside=NXKit::NXPoint(fixture.button->bounds().width()*.5f+71,0);
        fixture.send(UITouchPhase::began);fixture.send(UITouchPhase::moved,allowanceInside);ButtonTestHarness::advance(fixture.button,.1);
        expect(fixture.button->isTracking()&&fixture.button->isTouchInside()&&fixture.button->isHighlighted()&&exit==0,"admitted contact stays highlighted inside native tracking allowance");
        fixture.send(UITouchPhase::ended,allowanceInside);ButtonTestHarness::settle(fixture.button);expect(fixture.actions==1&&upOutside==0,"release inside tracking allowance sends inside-up activation");
        expect(terminalOrder==std::vector<std::string>({"inside","primary"})&&fixture.button->isTouchInside(),"inside release dispatches up before primary and retains idle containment");
        fixture.send(UITouchPhase::began);fixture.send(UITouchPhase::moved,allowanceOutside);ButtonTestHarness::advance(fixture.button,.1);
        expect(fixture.button->isTracking()&&!fixture.button->isTouchInside()&&!fixture.button->isHighlighted()&&exit==1,"contact beyond allowance sends drag-exit while retaining tracking");
        if(style>=8)expect(GlassInteractionTestHarness::snapshot(fixture.button).pressed,"admitted glass contact remains interactive outside highlighted tracking area until terminal event");
        fixture.send(UITouchPhase::moved,allowanceInside);expect(fixture.button->isTouchInside()&&fixture.button->isHighlighted()&&enter==1,"reentry through tracking allowance sends drag-enter");
        fixture.send(UITouchPhase::ended,allowanceInside);ButtonTestHarness::settle(fixture.button);expect(fixture.actions==2,"reentered tracking contact activates once");
        fixture.send(UITouchPhase::began);fixture.send(UITouchPhase::moved,allowanceOutside);fixture.send(UITouchPhase::ended,allowanceOutside);ButtonTestHarness::settle(fixture.button);
        expect(fixture.actions==2&&upOutside==1&&!fixture.button->isTracking(),"release beyond tracking allowance sends outside-up without activation");
        if(style>=8)expect(!GlassInteractionTestHarness::snapshot(fixture.button).pressed&&GlassInteractionTestHarness::snapshot(fixture.button).atRest(),"terminal outside-up retires shared material interaction");
        const auto half=fixture.button->bounds().size*.5f;
        const std::array<std::pair<NXKit::NXPoint,bool>,6> boundaries={{{{-half.width-70,0},true},{{half.width+70,0},false},{{0,-half.height-70},true},{{0,half.height+70},false},{{-half.width-70,-half.height-70},true},{{half.width+70,half.height+70},false}}};
        for(const auto& [delta,inside]:boundaries){
            fixture.send(UITouchPhase::began);fixture.send(UITouchPhase::moved,delta);
            expect(fixture.button->isTracking()&&fixture.button->isTouchInside()==inside&&fixture.button->isHighlighted()==inside,"exact70-point rectangular tracking boundary is minimum-inclusive and maximum-exclusive");
            const auto actions=fixture.actions;fixture.send(UITouchPhase::ended,delta);ButtonTestHarness::settle(fixture.button);
            expect(fixture.actions==actions+(inside?1:0)&&fixture.button->isTouchInside()==inside,"terminal boundary event retains the native containment result");
        }
        fixture.send(UITouchPhase::began);fixture.send(UITouchPhase::cancelled);ButtonTestHarness::settle(fixture.button);
        expect(!fixture.button->isTracking()&&fixture.button->isTouchInside(),"idle inside cancellation retains containment");
        fixture.send(UITouchPhase::began);fixture.button->removeFromSuperview();ButtonTestHarness::settle(fixture.button);
        expect(!fixture.button->isTracking()&&fixture.button->isTouchInside(),"removed control retains terminal inside containment after cancelling contact");
        fixture.send(UITouchPhase::ended);
    }
}
void nativeCombinedStateOracle() {
    for(const auto& row:nativeButtonStateOracle){
        ++cases;const auto traits=GlassMaterialTestHarness::traits(row.mode==2);auto window=new_shared<ImageWindow>(traits);
        auto c=factories[row.style]();c.setTitle("Button");c.setSubtitle("Subtitle");c.setImage(UIImage::systemImageNamed("star.fill",17));
        if(row.authored)c.setBaseForegroundColor(UIColor::red);if(row.authored==2)c.setBaseBackgroundColor(UIColor::red);
        const auto context=" [factory="+std::to_string(row.style)+", mode="+std::to_string(row.mode)+", flags="+std::to_string(row.flags)+", flipped="+std::to_string(row.flipped)+", authored="+std::to_string(row.authored)+"]";
        expect(c.automaticallyUpdateForSelection()==row.defaultAutoSelection,"factory automatic-selection default matches native oracle"+context);
        if(row.flipped)c.setAutomaticallyUpdateForSelection(row.autoSelection);
        auto button=UIButton::buttonWithConfiguration(c);window->addSubview(button);
        // Preserve the capture's assignment order, including disabled+highlighted.
        button->setHighlighted(row.flags&1);button->setSelected(row.flags&2);button->setEnabled(!(row.flags&4));button->layoutIfNeeded();
        expect(button->isHighlighted()==bool(row.flags&1)&&button->isSelected()==bool(row.flags&2)&&button->isEnabled()==!bool(row.flags&4)&&!button->isTracking()&&!button->isTouchInside(),"combined authored flags remain independent of physical tracking"+context);
        const auto check=[&](const UIColor& value,const std::array<int,4>& expected,const char* channel){
            const auto actual=value.resolvedColorWithTraitCollection(traits);const std::array<int,4> bytes={actual.r(),actual.g(),actual.b(),actual.a()};
            const bool near=std::equal(bytes.begin(),bytes.end(),expected.begin(),[](int a,int b){return std::abs(a-b)<=1;});
            const auto describe=[](const auto& components){return "["+std::to_string(components[0])+","+std::to_string(components[1])+","+std::to_string(components[2])+","+std::to_string(components[3])+"]";};
            expect(near,std::string("native combined-state ")+channel+context+" actual="+describe(bytes)+" expected="+describe(expected));
        };
        check(button->currentTitleColor(),row.titleColor,"title");check(button->subtitleLabel()->textColor(),row.subtitleColor,"subtitle");
        check(button->imageView()->tintColor(),row.imageTint,"image");
        const auto updated=c.updatedConfigurationForButton(*button);check(updated.background().resolvedBackgroundColorForTintColor(button->tintColor()),row.fill,"fill");
        expect(button->configuration()->automaticallyUpdateForSelection()==row.installedAutoSelection&&updated.automaticallyUpdateForSelection()==row.updatedAutoSelection,"installed and updated selection-policy values match native getters"+context);
        if(row.checkUpdated){
            expect(updated.baseForegroundColor().has_value()==row.updatedFG.has_value(),"updated public base foreground nullability matches native getter"+context);
            if(updated.baseForegroundColor()&&row.updatedFG)check(*updated.baseForegroundColor(),*row.updatedFG,"updatedFG");
            expect(updated.background().backgroundColor().has_value()==row.updatedBG.has_value(),"updated background nullability matches native getter"+context);
            if(updated.background().backgroundColor()&&row.updatedBG)check(*updated.background().backgroundColor(),*row.updatedBG,"updatedBG");
        }
    }
}
void selectionAndContentOwnership() {
    ++cases;TouchFixture fixture;fixture.button->setChangesSelectionAsPrimaryAction(true);
    bool selectedDuringAction=false;fixture.button->addAction(UIAction("Observe","button.test.selection",[&](const UIAction&){selectedDuringAction=fixture.button->isSelected();}),UIControlEvent::primaryActionTriggered);
    fixture.send(UITouchPhase::began);fixture.send(UITouchPhase::ended);
    expect(fixture.button->isSelected() && selectedDuringAction,"automatic selection changes before the primary action callback");
    fixture.send(UITouchPhase::began);fixture.send(UITouchPhase::ended);expect(!fixture.button->isSelected() && fixture.actions==2,"second activation toggles selection back");
    fixture.button->sendActions(UIControlEvent::primaryActionTriggered);expect(!fixture.button->isSelected(),"explicit event dispatch sends registered actions without input-driven selection mutation");
    fixture.button->performPrimaryAction();expect(!fixture.button->isSelected(),"performPrimaryAction dispatches without toggling selection");
    fixture.button->sendActions(UIControlEvent::touchUpInside);expect(fixture.button->isSelected(),"explicit touchUpInside follows UIKit button selection and primary dispatch semantics");
    int primary=0,up=0,changed=0;auto programmatic=UIButton::buttonWithConfiguration(UIButtonConfiguration::plainButtonConfiguration());
    programmatic->setChangesSelectionAsPrimaryAction(true);programmatic->setEnabled(false);
    programmatic->addAction(UIAction("Primary",[&]{++primary;}),UIControlEvent::primaryActionTriggered);
    programmatic->addAction(UIAction("Up",[&]{++up;expect(programmatic->isSelected(),"explicit touchUpInside handlers observe already-selected button");}),UIControlEvent::touchUpInside);
    programmatic->addAction(UIAction("Value",[&]{++changed;}),UIControlEvent::valueChanged);
    programmatic->sendActions(UIControlEvent::touchUpInside);expect(primary==1 && up==1 && changed==0,"explicit dispatch works while disabled and does not invent valueChanged");
    programmatic->setSelected(false);programmatic->sendActions(UIControlEvent::touchUpInside|UIControlEvent::primaryActionTriggered);
    expect(programmatic->isSelected() && up==2 && primary==3 && changed==0,"combined inside-up and primary masks preserve native double-primary dispatch with one selection change");
    ++cases;auto first=fixture.label;auto replacement=new_shared<CustomLabel>();fixture.button->setContentView(replacement);fixture.button->layoutIfNeeded();
    expect(first->superview().expired() && replacement->superview().lock()!=nullptr,"replacing arbitrary custom label releases old hierarchy ownership");
    fixture.button->setContentView(nullptr);fixture.button->layoutIfNeeded();expect(replacement->superview().expired() && fixture.button->titleLabel()->text()=="Activate","removing custom label restores configuration content");
    const auto size=fixture.button->sizeThatFits({500,500});expect(size.width>0 && size.height>0,"restoring configured content keeps usable fitting size");
}
void customContentProvider() {
    ++cases;auto configuration=UIButtonConfiguration::filledButtonConfiguration();configuration.setTitle("Configured label");auto button=UIButton::buttonWithConfiguration(configuration);
    auto retained=new_shared<CustomLabel>();unsigned calls=0;bool selectedInProvider=false;
    button->setContentProvider([&](const std::shared_ptr<UIButton>& sender){++calls;selectedInProvider=sender->isSelected();return retained;});
    button->sizeToFit();button->layoutIfNeeded();
    expect(button->contentView()==retained && button->contentProvider() && button->configuration()->factoryStyle()==UIButtonConfiguration::FactoryStyle::filled,"arbitrary content provider preserves existing standard button style");
    const auto before=calls;button->layoutIfNeeded();expect(calls==before,"reusing provider view does not create a self-invalidating layout loop");
    button->setSelected(true);button->layoutIfNeeded();expect(calls==before+1 && selectedInProvider && button->contentView()==retained,"provider runs for new state while retaining its arbitrary label view");
    for(const auto factory:factories){++cases;auto style=factory();style.setTitle("Configured label");button->setConfiguration(style);button->layoutIfNeeded();
        expect(button->contentView()==retained && button->configuration()->factoryStyle()==style.factoryStyle(),"custom content provider composes with every standard style without replacing its configuration");}
    button->setContentProvider(nullptr);button->layoutIfNeeded();expect(!button->contentProvider() && !button->contentView() && retained->superview().expired() && button->titleLabel()->text()=="Configured label","clearing provider restores standard configured label without changing style");
    ++cases;std::weak_ptr<UIView> old;unsigned replacements=0;
    button->setContentProvider([&](const std::shared_ptr<UIButton>&)->std::shared_ptr<UIView>{++replacements;auto label=new_shared<CustomLabel>();old=label;return label;});
    button->layoutIfNeeded();const auto first=old;button->setHighlighted(true);button->layoutIfNeeded();
    expect(replacements==2 && first.expired() && button->contentView()!=nullptr,"provider may replace label view on state update without leaking old hierarchy");
    const auto count=replacements;button->layoutIfNeeded();expect(replacements==count,"new provider view does not recursively trigger another provider pass");
    auto direct=new_shared<CustomLabel>();button->setContentView(direct);button->layoutIfNeeded();expect(!button->contentProvider() && button->contentView()==direct,"direct content view adapter replaces and clears previous provider");
    ++cases;button->setContentProvider([](const std::shared_ptr<UIButton>& sender)->std::shared_ptr<UIView>{sender->setContentProvider(nullptr);return new_shared<CustomLabel>();});button->layoutIfNeeded();
    expect(!button->contentProvider() && !button->contentView(),"provider clearing itself cannot install its stale returned view");
    button->setContentProvider([direct](const std::shared_ptr<UIButton>& sender)->std::shared_ptr<UIView>{sender->setContentView(direct);return new_shared<CustomLabel>();});button->layoutIfNeeded();
    expect(!button->contentProvider() && button->contentView()==direct,"direct view installed from provider callback wins over stale callback result");
}
std::shared_ptr<UIButton> descendantButton(const std::shared_ptr<UIView>& view,const std::string& title) {
    if(const auto button=std::dynamic_pointer_cast<UIButton>(view);button&&button->currentTitle()==title)return button;
    const auto children=view->subviews();for(auto child=children.rbegin();child!=children.rend();++child)if(const auto found=descendantButton(*child,title))return found;
    return nullptr;
}
std::shared_ptr<BackdropEffectView> menuMaterial(const std::shared_ptr<UIView>& overlay) {
    for (const auto& sibling : overlay->subviews()) {
        if (const auto backdrop = std::dynamic_pointer_cast<BackdropEffectView>(sibling)) return backdrop;
        if (const auto group = std::dynamic_pointer_cast<GlassContainerView>(sibling))
            return std::dynamic_pointer_cast<BackdropEffectView>(group->contentView()->subviews().back());
    }
    return nullptr;
}

void waitForMenu(const std::shared_ptr<UIWindow>& window) {
    using namespace std::chrono_literals;
    std::this_thread::sleep_for(560ms);
    DispatchQueueTestHarness::drain();
    window->drawAndLayoutTreeIfNeeded();
}

void selectedMenuPosition() {
    for (int checked : {0, 20, 39, -1}) {
        ++cases;
        TouchFixture f(false, false);
        std::vector<std::shared_ptr<UIMenuElement>> rows;
        for (int i = 0; i < 40; ++i) {
            auto action = std::make_shared<UIAction>("Chapter " + std::to_string(i));
            if (i == checked) action->setState(UIMenuElementState::on);
            rows.push_back(action);
        }
        f.button->setMenu(std::make_shared<UIMenu>("", std::move(rows), UIMenuOptions::singleSelection));
        f.button->setShowsMenuAsPrimaryAction(true);
        f.button->performPrimaryAction();
        waitForMenu(f.window);
        auto row = descendantButton(f.window, "Chapter " + std::to_string(std::max(0, checked)));
        auto list = row ? std::dynamic_pointer_cast<UIScrollView>(row->superview().lock()) : nullptr;
        expect(list && list->isScrollEnabled(), "long menu has a scrollable list");
        if (!list) continue;
        const auto height = list->bounds().height();
        const auto limit = list->contentSize().height - height;
        const auto expected = checked < 0 ? 0.f : std::clamp(row->frame().midY() - height * .5f, 0.f, limit);
        expect(std::abs(list->contentOffset().y - expected) < .5f, "opening centers the checked action within scroll limits");
    }
}

void menuFeedback() {
    ++cases;
    TouchFixture fixture(false, false);
    int selected = 0;
    auto first = std::make_shared<UIAction>("First", [&] { selected = 1; });
    auto disabled = std::make_shared<UIAction>("Unavailable");
    disabled->setAttributes(UIMenuElementAttributes::disabled);
    auto last = std::make_shared<UIAction>("Last", [&] { selected = 2; });
    fixture.button->setMenu(UIMenu::menuWithChildren({first, disabled, last}));
    fixture.button->setShowsMenuAsPrimaryAction(true);
    fixture.send(UITouchPhase::began);
    DispatchQueueTestHarness::drain();
    waitForMenu(fixture.window);
    auto menu = std::dynamic_pointer_cast<Internal::MenuPresentation>(fixture.window->subviews().back());
    auto a = descendantButton(fixture.window, "First");
    auto b = descendantButton(fixture.window, "Last");
    auto blocked = descendantButton(fixture.window, "Unavailable");
    if (!menu || !a || !b || !blocked) { expect(false, "touch opens the menu"); return; }
    std::shared_ptr<UISelectionFeedbackGenerator> selection;
    int impacts = 0;
    for (const auto& interaction : menu->interactions()) {
        if (auto generator = std::dynamic_pointer_cast<UISelectionFeedbackGenerator>(interaction)) selection = generator;
        if (std::dynamic_pointer_cast<UIImpactFeedbackGenerator>(interaction)) ++impacts;
    }
    expect(impacts == 0 && selection, "menu opens silently and prepares selection feedback");
    if (!selection) return;
    auto log = FeedbackGeneratorTestHarness::record(*selection);
    auto delta = [&](const auto& button) {
        return button->convertToView({button->bounds().midX(),button->bounds().midY()},fixture.window) - fixture.touchOrigin;
    };
    fixture.send(UITouchPhase::moved, delta(a));
    fixture.send(UITouchPhase::moved, delta(a));
    expect(a->isHighlighted() && log->size()==1, "source drag enters one row and ticks once");
    fixture.send(UITouchPhase::moved, delta(blocked));
    expect(!a->isHighlighted() && !blocked->isHighlighted() && log->size()==1, "disabled menu row stays silent");
    fixture.send(UITouchPhase::moved, delta(a));
    fixture.send(UITouchPhase::moved, delta(b));
    expect(!a->isHighlighted() && b->isHighlighted() && log->size()==3, "row reentry and transfer each tick");
    fixture.send(UITouchPhase::ended, delta(b));
    expect(selected==2 && !fixture.button->isHeld() && log->size()==3, "release selects without another tick");
}

void menuValueSemantics() {
    ++cases;
    auto first = std::make_shared<UIAction>("First");
    auto second = std::make_shared<UIAction>("Second");
    auto mixed = std::make_shared<UIAction>("Mixed");
    first->setState(UIMenuElementState::on);
    second->setState(UIMenuElementState::on);
    mixed->setState(UIMenuElementState::mixed);
    const auto nested = UIMenu::menuWithTitle("Nested", {second, mixed});
    const auto options = UIMenuOptions::displayInline | UIMenuOptions::displayAsPalette;
    const auto menu = std::make_shared<UIMenu>("Root", "Subtitle", nullptr, UIMenuElement::ImageVisibility::hidden,
                                               UIMenuNewItem, options, UIMenuElementSize::medium,
                                               UIMenu::Children{first, nested});
    UIMenuDisplayPreferences preferences;
    preferences.setMaximumNumberOfTitleLines(2);
    menu->setDisplayPreferences(preferences);
    menu->setAccessibilityIdentifier("root-menu");
    preferences.setMaximumNumberOfTitleLines(4);
    expect(menu->selectedElements() == UIMenu::Children{first, second}, "menu enumerates nested on state in child order");
    const auto replacement = menu->replacingChildren({mixed});
    expect(replacement->identifier() == UIMenuNewItem && UIMenuNewScene == UIMenuNewItem &&
           replacement->subtitle() == "Subtitle" && replacement->accessibilityIdentifier() == "root-menu" &&
           replacement->preferredElementSize() == UIMenuElementSize::medium && replacement->options() == options &&
           replacement->preferredImageVisibility() == UIMenuElement::ImageVisibility::hidden &&
           replacement->displayPreferences()->maximumNumberOfTitleLines() == 2 &&
           replacement->selectedElements().empty(), "replacing menu children preserves all menu metadata by value");
    const auto copied = menu->copy();
    expect(copied->selectedElements().size() == 2 && copied->selectedElements().front() != first &&
           copied->children().back() != nested, "menu copy retains identifiers and snapshots nested action metadata");
    expect(UIMenu::menuWithChildren({})->identifier() != UIMenu::menuWithChildren({})->identifier(),
           "untagged menu factories assign distinct identifiers");
    const auto item = std::make_shared<UIBarButtonItem>("Options", menu);
    expect(item->menu() != menu && item->menu()->identifier() == menu->identifier() &&
           item->menu()->selectedElements().front() != first, "navigation item owns an independent menu copy");
}

void glassTintEndpoints() {
    ++cases;
    UIGlassEffect red, blue;
    red.setTintColor(UIColor(255, 0, 0));
    blue.setTintColor(UIColor(0, 0, 255));
    const auto source = new_shared<BackdropEffectView>(red);
    const auto pane = new_shared<BackdropEffectView>(blue);
    const auto a = std::static_pointer_cast<CABackdropEffectLayer>(source->layer());
    const auto b = std::static_pointer_cast<CABackdropEffectLayer>(pane->layer());
    const auto tint = GlassInteractionTestHarness::tint;
    const auto end = tint(pane);
    a->syncMorphTint(*b, .5f);
    const auto mix = tint(source);
    expect(mix.size() == 4 && mix == tint(pane) && std::abs(mix[0] - .5f) < .01f &&
           std::abs(mix[2] - .5f) < .01f && mix[3] == 1, "two accent hues interpolate at full coverage");
    a->syncMorphTint(*b, 1);
    expect(tint(source) == end && tint(pane) == end && source->glassEffect()->tintColor() == red.tintColor(),
           "both members reach the destination hue without overwriting the source effect");
}

void menuMorphTint(bool interrupt) {
    using namespace std::chrono_literals;
    ++cases;
    TouchFixture fixture(false, false);
    auto configuration = UIButtonConfiguration::prominentGlassButtonConfiguration();
    configuration.setBaseBackgroundColor(UIColor(230, 60, 35));
    fixture.button->setConfiguration(configuration);
    fixture.button->setShowsMenuAsPrimaryAction(true);
    fixture.button->setMenu(UIMenu::menuWithTitle("", {std::make_shared<UIAction>("Open")}));
    fixture.window->drawAndLayoutTreeIfNeeded();
    const auto source = fixture.button->subviews().front();
    const auto tint = GlassInteractionTestHarness::tint;
    const auto original = tint(source);
    fixture.button->performPrimaryAction();
    const auto overlay = std::dynamic_pointer_cast<Internal::MenuPresentation>(fixture.window->subviews().back());
    if (!overlay) { expect(false, "glass menu opens"); return; }
    const auto pane = menuMaterial(overlay);
    const auto moving = pane ? pane->superview().lock()->subviews().front() : nullptr;
    if (!pane) { expect(false, "glass menu exposes its pane"); return; }
    expect(original.size() == 4 && tint(pane) == original, "the menu starts with the button tint");
    std::this_thread::sleep_for(125ms);
    DispatchQueueTestHarness::drain();
    const auto mid = tint(pane);
    expect(mid.size() == 4 && mid.back() > 0 && mid.back() < 1 && mid == tint(source) && mid == tint(moving),
           "all glass members share one fading accent during expansion");
    if (interrupt) {
        overlay->close(true);
        expect(tint(pane) == mid && tint(moving) == mid, "interrupted opening reverses from the visible tint");
    } else {
        waitForMenu(fixture.window);
        expect(tint(pane).empty() && tint(moving).empty(), "both materials reach neutral menu glass");
        overlay->close(true);
        std::this_thread::sleep_for(125ms);
        DispatchQueueTestHarness::drain();
        const auto returning = tint(pane);
        expect(returning.size() == 4 && returning.back() > 0 && returning.back() < 1 &&
               returning == tint(moving) && returning == tint(source), "dismissal brings both accents back together");
    }
    waitForMenu(fixture.window);
    expect(tint(source) == original, "dismissal restores the original material");
}

void menus() {
    ++cases;TouchFixture fixture(false,false);int primary=0,opened=0,choices=0;bool heldDuringAction=false;std::string titleDuringAction;
    fixture.button->setChangesSelectionAsPrimaryAction(true);fixture.button->setShowsMenuAsPrimaryAction(true);
    auto choice=std::make_shared<UIAction>("Choice A","button.menu.choice",[&](const UIAction& action){++choices;heldDuringAction=fixture.button->isHeld();titleDuringAction=fixture.button->currentTitle();expect(action.sender()==fixture.button,"menu action sender is the owning button");});
    auto disabled=std::make_shared<UIAction>("Disabled");disabled->setAttributes(UIMenuElementAttributes::disabled);
    auto hidden=std::make_shared<UIAction>("Hidden");hidden->setAttributes(UIMenuElementAttributes::hidden);
    choice->setImage(UIImage::systemImageNamed("pencil"));
    disabled->setImage(UIImage::systemImageNamed("doc.on.doc"));
    fixture.button->setMenu(UIMenu::menuWithTitle("Actions",{choice,disabled,hidden}));
    fixture.button->addAction(UIAction("Observe primary",[&]{++primary;}),UIControlEvent::primaryActionTriggered);
    fixture.button->addAction(UIAction("Observe menu",[&]{++opened;}),UIControlEvent::menuActionTriggered);
    fixture.button->performPrimaryAction();fixture.window->drawAndLayoutTreeIfNeeded();
    expect(fixture.button->isHeld() && opened==1 && primary==0 && fixture.actions==0,"primary menu opens in held state and sends menuActionTriggered without primary action");
    const auto visible=descendantButton(fixture.window,"Choice A"),blocked=descendantButton(fixture.window,"Disabled");
    expect(visible && blocked && !blocked->isEnabled() && !descendantButton(fixture.window,"Hidden"),"menu presentation respects disabled and hidden action attributes");
    waitForMenu(fixture.window);
    if (visible && blocked && visible->currentImage() && blocked->currentImage()) {
        expect(std::abs(visible->titleLabel()->frame().minX() - 79) < .1f &&
               std::abs(blocked->titleLabel()->frame().minX() - 79) < .1f &&
               std::abs(visible->titleLabel()->fontSize() - 17) < .1f,
               "full menu rows align differently sized icons to the same title column at the native text size");
    }
    if(visible){const auto point=visible->convertToView({visible->bounds().midX(),visible->bounds().midY()},fixture.window);auto touch=new_shared<UITouch>(30000,point,Timer());
        UIGestureRecognizerTestHarness::send(fixture.window,touch,UITouchPhase::began,point);UIGestureRecognizerTestHarness::send(fixture.window,touch,UITouchPhase::ended,point);}
    fixture.button->layoutIfNeeded();
    expect(choices==1 && heldDuringAction && titleDuringAction=="Choice A","menu handler sees held state and initial first-action display before configuration update");
    expect(!fixture.button->isHeld() && !fixture.button->isSelected() && fixture.button->currentTitle()=="Choice A","menu selection updates configured title and dismisses without toggling selected");
    fixture.button->performPrimaryAction();expect(fixture.button->isHeld(),"menu can reopen after selection");fixture.button->removeFromSuperview();expect(!fixture.button->isHeld(),"removing button dismisses its menu overlay");
    for(const bool selectionFirst:{false,true}) {
        ++cases;TouchFixture selectedMenu(false,false);auto selectedAction=std::make_shared<UIAction>("Already selected");selectedAction->setState(UIMenuElementState::on);selectedAction->setImage(UIImage::systemImageNamed("checkmark"));
        if(selectionFirst)selectedMenu.button->setChangesSelectionAsPrimaryAction(true);
        selectedMenu.button->setMenu(UIMenu::menuWithTitle("Selections",{std::make_shared<UIAction>("Other"),selectedAction}));
        if(!selectionFirst)selectedMenu.button->setChangesSelectionAsPrimaryAction(true);
        selectedMenu.button->layoutIfNeeded();
        expect(selectedMenu.button->currentTitle()=="Already selected" && selectedMenu.button->currentImage()==selectedAction->image() && !selectedMenu.button->isSelected(),"selection menu initializes content from existing on-state action in either setter order");
    }
    for(const bool primaryFirst:{false,true}){
        ++cases;TouchFixture firstDisplay(false,false);firstDisplay.button->setChangesSelectionAsPrimaryAction(true);
        auto first=std::make_shared<UIAction>("First action");first->setImage(UIImage::systemImageNamed("star.fill",17));
        auto second=std::make_shared<UIAction>("Second action");if(primaryFirst)firstDisplay.button->setShowsMenuAsPrimaryAction(true);
        const auto source=UIMenu::menuWithTitle("Initial",{first,second});firstDisplay.button->setMenu(source);if(!primaryFirst)firstDisplay.button->setShowsMenuAsPrimaryAction(true);
        const auto installed=std::dynamic_pointer_cast<UIAction>(firstDisplay.button->menu()->children().front());
        expect(firstDisplay.button->menu()!=source&&installed!=first&&first->state()==UIMenuElementState::off&&installed&&installed->state()==UIMenuElementState::on,"button copies source menu/action metadata and immediately marks its installed default selection");
        expect(firstDisplay.button->currentTitle()=="First action"&&firstDisplay.button->currentImage()==first->image()&&firstDisplay.button->configuration()->title()==std::optional<std::string>{"Activate"},"current selection content is immediately inspectable before public configuration flushes");
        firstDisplay.button->layoutIfNeeded();
        expect(firstDisplay.button->currentTitle()=="First action"&&firstDisplay.button->currentImage()==first->image()&&!firstDisplay.button->isSelected(),"primary selection menu displays first action before choosing in either setter order");
    }
}
void persistentMenuCallbacks() {
    const auto hasSelectionMark = [](const std::shared_ptr<UIButton>& row) {
        return std::ranges::any_of(row->subviews(), [](const auto& view) {
            const auto accessory = std::dynamic_pointer_cast<UIImageView>(view);
            return accessory && accessory->image();
        });
    };
    const auto tap=[](TouchFixture& fixture,const std::shared_ptr<UIButton>& row){
        expect(row!=nullptr,"persistent menu exposes expected action row");if(!row)return;
        fixture.window->drawAndLayoutTreeIfNeeded();const auto point=row->convertToView({row->bounds().midX(),row->bounds().midY()},fixture.window);
        auto touch=new_shared<UITouch>(++TouchFixture::next,point,Timer());UIGestureRecognizerTestHarness::send(fixture.window,touch,UITouchPhase::began,point);UIGestureRecognizerTestHarness::send(fixture.window,touch,UITouchPhase::ended,point);
        fixture.window->drawAndLayoutTreeIfNeeded();
    };
    ++cases;TouchFixture kept(false,false);auto glass=UIButtonConfiguration::glassButtonConfiguration();glass.setTitle("Activate");kept.button->setConfiguration(glass);int keptCalls=0,opened=0;std::shared_ptr<UIAction> keep;
    keep=std::make_shared<UIAction>("Keep","button.menu.keep",[&](const UIAction&){++keptCalls;expect(kept.button->isHeld()&&kept.button->isHighlighted()&&!kept.button->isTracking(),"persistent action callback observes held/highlighted menu without touch tracking");if(const auto installed=std::dynamic_pointer_cast<UIAction>(kept.button->menu()->children().front()))installed->setState(keptCalls%2?UIMenuElementState::on:UIMenuElementState::off);});
    keep->setAttributes(UIMenuElementAttributes::keepsMenuPresented);std::vector<std::shared_ptr<UIMenuElement>> elements={keep};
    for(int index=0;index<18;++index)elements.push_back(std::make_shared<UIAction>("Additional menu item "+std::to_string(index)));
    kept.button->setMenu(UIMenu::menuWithTitle("Persistent",std::move(elements)));kept.button->setShowsMenuAsPrimaryAction(true);
    kept.button->addAction(UIAction("Opened",[&]{++opened;}),UIControlEvent::menuActionTriggered);kept.button->performPrimaryAction();kept.window->drawAndLayoutTreeIfNeeded();
    const auto row=descendantButton(kept.window,"Keep");const auto scroll=row?std::dynamic_pointer_cast<UIScrollView>(row->superview().lock()):nullptr;const auto clip=scroll?scroll->superview().lock():nullptr;const auto overlay=clip?clip->superview().lock():nullptr;
    expect(row&&scroll&&overlay&&opened==1&&!row->currentImage(),"persistent menu begins with retained overlay/list/row and no off-state checkmark");
    expect(kept.button->isHeld()&&kept.button->isHighlighted()&&!GlassInteractionTestHarness::snapshot(kept.button).pressed,"menu highlight does not synthesize physical glass inflation");
    if(row&&scroll&&overlay){
    waitForMenu(kept.window);
    if(scroll)scroll->setContentOffset({0,12},false);const auto offset=scroll?scroll->contentOffset():NXKit::NXPoint{};
    tap(kept,row);expect(keptCalls==1&&kept.button->isHeld()&&kept.button->isHighlighted()&&opened==1&&kept.actions==0,"kept selection remains held/highlighted without another open/primary event");
    expect(descendantButton(kept.window,"Keep")==row&&row&&row->superview().lock()==scroll&&scroll&&scroll->superview().lock()==clip&&clip->superview().lock()==overlay&&overlay->superview().lock()==kept.window,"kept selection refreshes existing overlay/list/action identities");
    const auto installed=std::dynamic_pointer_cast<UIAction>(kept.button->menu()->children().front());
    expect(row&&hasSelectionMark(row)&&installed&&installed!=keep&&installed->state()==UIMenuElementState::on&&keep->state()==UIMenuElementState::off&&scroll&&scroll->contentOffset()==offset,"kept selection refreshes installed checkmark independently of original action while retaining scroll position");
    tap(kept,row);expect(keptCalls==2&&kept.button->isHeld()&&kept.button->isHighlighted()&&opened==1&&descendantButton(kept.window,"Keep")==row&&!hasSelectionMark(row)&&scroll->contentOffset()==offset,"second kept callback clears checkmark without rebuilding presentation");
    kept.button->setMenu(nullptr);expect(!kept.button->isHeld()&&!kept.button->isHighlighted()&&overlay->superview().expired(),"application can dismiss persistent menu and clear its highlight after repeated kept selections");
    }
    ++cases;TouchFixture dismissed(false,false);int dismissedCalls=0,dismissedOpens=0;
    auto dismiss=std::make_shared<UIAction>("Dismiss in callback","button.menu.dismiss",[&](const UIAction&){++dismissedCalls;expect(dismissed.button->isHeld()&&dismissed.button->isHighlighted()&&!dismissed.button->isTracking(),"dismissal callback begins in native held/highlighted state");dismissed.button->setMenu(nullptr);});dismiss->setAttributes(UIMenuElementAttributes::keepsMenuPresented);
    dismissed.button->setMenu(UIMenu::menuWithTitle("Dismiss",{dismiss}));dismissed.button->setShowsMenuAsPrimaryAction(true);dismissed.button->addAction(UIAction("Opened",[&]{++dismissedOpens;}),UIControlEvent::menuActionTriggered);
    dismissed.button->performPrimaryAction();waitForMenu(dismissed.window);tap(dismissed,descendantButton(dismissed.window,"Dismiss in callback"));
    expect(dismissedCalls==1&&dismissedOpens==1&&!dismissed.button->menu()&&!dismissed.button->isHeld()&&!dismissed.button->isHighlighted()&&!descendantButton(dismissed.window,"Dismiss in callback"),"kept action respects callback dismissal and cannot restore stale menu");
    ++cases;TouchFixture replaced(false,false);int replacedCalls=0,replacedOpens=0;std::shared_ptr<UIView> callbackOverlay;
    const auto replacement=UIMenu::menuWithTitle("Replacement",{std::make_shared<UIAction>("New item")});
    auto replace=std::make_shared<UIAction>("Replace in callback","button.menu.replace",[&](const UIAction&){++replacedCalls;expect(replaced.button->isHeld()&&replaced.button->isHighlighted()&&!replaced.button->isTracking(),"replacement callback begins in native held/highlighted state");replaced.button->setMenu(replacement);replaced.button->performPrimaryAction();replaced.window->drawAndLayoutTreeIfNeeded();const auto next=descendantButton(replaced.window,"New item");if(next)callbackOverlay=next->superview().lock()->superview().lock()->superview().lock();});replace->setAttributes(UIMenuElementAttributes::keepsMenuPresented);
    replaced.button->setMenu(UIMenu::menuWithTitle("Original",{replace}));replaced.button->setShowsMenuAsPrimaryAction(true);replaced.button->addAction(UIAction("Opened",[&]{++replacedOpens;}),UIControlEvent::menuActionTriggered);
    replaced.button->performPrimaryAction();waitForMenu(replaced.window);tap(replaced,descendantButton(replaced.window,"Replace in callback"));const auto next=descendantButton(replaced.window,"New item");
    expect(replacedCalls==1&&replacedOpens==2&&replaced.button->isHeld()&&replaced.button->isHighlighted()&&next&&callbackOverlay&&next->superview().lock()->superview().lock()->superview().lock()==callbackOverlay&&callbackOverlay->superview().lock()==replaced.window,"kept action respects callback replacement/opening without another dismiss/reopen cycle");
    replaced.button->setMenu(nullptr);
}

void menuTouchTracking() {
    {
        ++cases;
        TouchFixture tap(false, false);
        tap.button->setConfiguration(UIButtonConfiguration::prominentGlassButtonConfiguration());
        tap.button->setShowsMenuAsPrimaryAction(true);
        tap.button->setMenu(UIMenu::menuWithChildren({std::make_shared<UIAction>("Read")}));
        int opens = 0;
        tap.button->addAction(UIAction("Observe", [&] { ++opens; }), UIControlEvent::menuActionTriggered);
        tap.window->drawAndLayoutTreeIfNeeded();
        tap.send(UITouchPhase::began);
        DispatchQueueTestHarness::drain();
        expect(GlassInteractionTestHarness::snapshot(tap.button).pressed && opens == 0,
               "a primary glass menu admits the press before presenting");
        tap.send(UITouchPhase::cancelled);
        GlassInteractionTestHarness::advance(tap.button, .016);
        expect(!GlassInteractionTestHarness::snapshot(tap.button).pressed && opens == 0,
               "cancelling the press releases the glass without opening the menu");
        tap.send(UITouchPhase::began);
        GlassInteractionTestHarness::advance(tap.button, .1);
        const auto scale = GlassInteractionTestHarness::snapshot(tap.button).inflation.value;
        tap.send(UITouchPhase::ended);
        const auto pane = menuMaterial(tap.window->subviews().back());
        const auto moving = pane ? pane->superview().lock()->subviews().front() : nullptr;
        expect(scale > 0 && moving && GlassInteractionTestHarness::snapshot(moving).inflation.value == scale,
               "the menu starts with the button's visible inflation");
        GlassInteractionTestHarness::advance(tap.button, .016);
        expect(tap.button->isHeld() && opens == 1 && tap.actions == 0 &&
               !GlassInteractionTestHarness::snapshot(tap.button).pressed,
               "a quick release opens the menu immediately and ends physical feedback");
        tap.button->setMenu(nullptr);
        tap.send(UITouchPhase::began);
        GlassInteractionTestHarness::advance(tap.button, .016);
        expect(GlassInteractionTestHarness::snapshot(tap.button).pressed,
               "dismissing the menu restores glass input");
        tap.send(UITouchPhase::cancelled);
    }
    ++cases;
    TouchFixture fixture(false, false);
    auto glass = UIButtonConfiguration::glassButtonConfiguration();
    glass.setTitle("Source");
    fixture.button->setConfiguration(glass);
    auto first = std::make_shared<UIAction>("First");
    auto disabled = std::make_shared<UIAction>("Disabled");
    disabled->setAttributes(UIMenuElementAttributes::disabled);
    std::vector<std::string> events;
    auto last = std::make_shared<UIAction>("Last", [&] { events.push_back("action: Last"); });
    for (const auto& item : {first, disabled, last}) {
        item->setHighlightStateUpdateHandler([&](UIMenuElement& element, bool on) {
            events.push_back(element.title() + (on ? " on" : " off"));
        });
    }
    fixture.button->setShowsMenuAsPrimaryAction(true);
    fixture.button->setMenu(UIMenu::menuWithChildren({first, disabled, last}));
    auto center = [&](const std::shared_ptr<UIView>& view) {
        return view->convertToView({view->bounds().midX(), view->bounds().midY()}, fixture.window);
    };
    auto send = [&](const auto& touch, UITouchPhase phase, NXKit::NXPoint location) {
        UIGestureRecognizerTestHarness::send(fixture.window, touch, phase, location);
        DispatchQueueTestHarness::drain();
    };
    auto drag = [&](NXKit::NXPoint start, NXKit::NXPoint finish) {
        auto touch = new_shared<UITouch>(++TouchFixture::next, start, Timer());
        send(touch, UITouchPhase::began, start);
        send(touch, UITouchPhase::moved, finish);
        send(touch, UITouchPhase::ended, finish);
    };
    fixture.button->performPrimaryAction();
    waitForMenu(fixture.window);
    auto firstRow = descendantButton(fixture.window, "First");
    auto disabledRow = descendantButton(fixture.window, "Disabled");
    auto lastRow = descendantButton(fixture.window, "Last");
    if (!firstRow || !disabledRow || !lastRow) {
        expect(false, "menu touch fixture exposes all three visible rows");
        return;
    }
    drag(center(disabledRow), center(disabledRow));
    expect(events.empty() && fixture.button->isHeld(), "disabled row ignores a tap and retains the menu");
    const auto scroll = firstRow->superview().lock();
    const auto foreground = scroll->superview().lock();
    const auto overlay = foreground->superview().lock();
    const auto material = menuMaterial(overlay);
    expect(material && material->glassEffect()->isInteractive(), "menu has an interactive glass surface");
    const auto start = center(firstRow);
    const auto release = NXKit::NXPoint{10, 10};
    const auto pan = new_shared<UITouch>(++TouchFixture::next, start, Timer());
    send(pan, UITouchPhase::began, start);
    if (material) {
        GlassInteractionTestHarness::advance(material, .18);
        expect(material->interactionTransform().isIdentity(),
               "a stationary touch leaves the menu panel in place");
    }
    const auto pressed = material ? material->interactionTransform() : NXAffineTransform::identity;
    send(pan, UITouchPhase::moved, release);
    if (material) {
        GlassInteractionTestHarness::advance(material, .18);
        expect(material->interactionTransform() != pressed, "a menu pan pulls the glass toward the contact");
        const auto foregroundLayer = std::static_pointer_cast<Internal::ForegroundBlurLayer>(foreground->layer());
        expect(foregroundLayer->renderingTransform() == material->interactionTransform(),
               "menu foreground and glass use the same interaction transform");
    }
    send(pan, UITouchPhase::ended, release);
    if (material) {
        GlassInteractionTestHarness::advance(material, 2);
        expect(material->interactionTransform().isIdentity(), "releasing returns the menu glass to rest");
    }
    expect(events == std::vector<std::string>{"First on", "First off"} && fixture.button->isHeld(),
           "releasing a row drag outside clears highlight and retains the menu");
    events.clear();
    const auto rowPan = new_shared<UITouch>(++TouchFixture::next, center(firstRow), Timer());
    send(rowPan, UITouchPhase::began, center(firstRow));
    const auto highlight = scroll->subviews().front()->layer();
    const auto firstHighlight = highlight->position();
    send(rowPan, UITouchPhase::moved, center(lastRow));
    expect(highlight->position() != firstHighlight &&
           highlight->presentationOrSelf()->position() != highlight->position(),
           "moving to another row animates the existing highlight to its new frame");
    const auto travel = highlight->position().y - firstHighlight.y;
    highlight->animateAt(Timer(27));
    const auto progress = (highlight->presentationOrSelf()->position().y - firstHighlight.y) / travel;
    expect(progress > .35f && progress < .85f, "the menu highlight starts its row change with an ease-out curve");
    send(rowPan, UITouchPhase::ended, center(lastRow));
    expect(events == std::vector<std::string>{"First on", "First off", "Last on", "action: Last", "Last off"} &&
           !fixture.button->isHeld(), "row drag moves highlight and dispatches the release row once");
    waitForMenu(fixture.window);

    events.clear();
    const auto source = center(fixture.button);
    auto contact = new_shared<UITouch>(++TouchFixture::next, source, Timer());
    send(contact, UITouchPhase::began, source);
    expect(fixture.button->isTracking() && !fixture.button->isHeld(),
           "the glass button tracks the initial contact");
    waitForMenu(fixture.window);
    expect(fixture.button->isHeld() && !fixture.button->isTracking(),
           "a sustained press transfers the contact to the opening menu");
    waitForMenu(fixture.window);
    lastRow = descendantButton(fixture.window, "Last");
    expect(lastRow && fixture.button->isHeld(), "the held source opens a menu with a live contact");
    if (lastRow) {
        const auto target = center(lastRow);
        send(contact, UITouchPhase::moved, target);
        send(contact, UITouchPhase::ended, target);
        expect(std::ranges::count(events, "action: Last") == 1 && !fixture.button->isHeld(),
               "the source touch can activate a menu row on release");
    }
}

void menuGlassWhileScrolling() {
    ++cases;
    TouchFixture fixture(false, false);
    fixture.button->setShowsMenuAsPrimaryAction(true);
    int actions = 0;
    UIMenu::Children rows;
    for (int i = 1; i <= 25; ++i)
        rows.push_back(std::make_shared<UIAction>("Item " + std::to_string(i), [&] { ++actions; }));
    fixture.button->setMenu(UIMenu::menuWithChildren(std::move(rows)));
    fixture.button->performPrimaryAction();
    waitForMenu(fixture.window);

    const auto row = descendantButton(fixture.window, "Item 7");
    const auto scroll = row ? std::dynamic_pointer_cast<UIScrollView>(row->superview().lock()) : nullptr;
    const auto material = menuMaterial(fixture.window->subviews().back());
    expect(row && scroll && material && scroll->isScrollEnabled(), "the long-menu fixture has scrollable glass");
    if (!row || !scroll || !material) return;
    scroll->setDragSmoothingEnabled(false);
    const auto initialOffset = scroll->contentOffset().y;
    const auto start = row->convertToView({row->bounds().midX(), row->bounds().midY()}, fixture.window);
    const auto touch = new_shared<UITouch>(++TouchFixture::next, start, Timer());
    const auto send = [&](UITouchPhase phase, NXFloat dy, double time) {
        UIGestureRecognizerTestHarness::send(fixture.window, touch, phase, start + NXKit::NXPoint{0, dy}, time);
        DispatchQueueTestHarness::drain();
        GlassInteractionTestHarness::advance(material, .18);
        return GlassInteractionTestHarness::snapshot(material);
    };

    const auto pressed = send(UITouchPhase::began, 0, 0);
    expect(pressed.pressed && pressed.glow() > 0 && row->isHighlighted(), "the glass and row respond to touch-down");
    send(UITouchPhase::moved, -4, .02);
    send(UITouchPhase::moved, -30, .04);
    const auto scrolling = send(UITouchPhase::moved, -95, .08);
    const auto tracked = send(UITouchPhase::moved, -170, .12);
    const auto travel = scroll->contentOffset().y - initialOffset;
    expect(scroll->isDragging() && travel > 20 && touch->hasBeenCancelledByAGestureRecognizer() &&
           !row->isHighlighted(), "the list owns the pan and cancels row selection (offset " + std::to_string(travel) + ")");
    expect(scrolling.pressed && tracked.pressed && tracked.glow() > 0 &&
           tracked.location.y < scrolling.location.y - 30 && tracked.location.y < pressed.location.y - 100,
           "the glass keeps following the scrolling contact after row tracking cancels");

    send(UITouchPhase::ended, -170, .26);
    GlassInteractionTestHarness::advance(material, 2);
    const auto released = GlassInteractionTestHarness::snapshot(material);
    expect(!released.pressed && released.atRest() && !scroll->isDragging() &&
           actions == 0 && fixture.button->isHeld(),
           "lifting settles the glass while the menu stays open and no row is activated");

    scroll->setContentOffset({0, initialOffset}, false);
    const auto edgeTouch = new_shared<UITouch>(++TouchFixture::next, start, Timer());
    UIGestureRecognizerTestHarness::send(fixture.window, edgeTouch, UITouchPhase::began, start, .40);
    UIGestureRecognizerTestHarness::send(fixture.window, edgeTouch, UITouchPhase::moved,
                                         start + NXKit::NXPoint{0, 25}, .42);
    UIGestureRecognizerTestHarness::send(fixture.window, edgeTouch, UITouchPhase::moved,
                                         start + NXKit::NXPoint{0, 38}, .44);
    const auto pulled = start + NXKit::NXPoint{0, 90};
    UIGestureRecognizerTestHarness::send(fixture.window, edgeTouch, UITouchPhase::moved, pulled, .46);
    expect(scroll->isDragging() && scroll->contentOffset().y < initialOffset - 10,
           "the long menu rubber-bands past the top through the shared scroll-view default");
    UIGestureRecognizerTestHarness::send(fixture.window, edgeTouch, UITouchPhase::ended, pulled, .60);
    expect(scroll->isDecelerating() && actions == 0 && fixture.button->isHeld(),
           "releasing the long menu starts the edge return without selecting an action");
}

void menuOutsidePan() {
    for (const bool cancelsResponder : {true, false}) {
        ++cases;
        TouchFixture fixture(true, false);
        fixture.scroll->panGestureRecognizer()->setCancelsTouchesInView(cancelsResponder);
        fixture.scroll->setDragSmoothingEnabled(false);
        fixture.button->setShowsMenuAsPrimaryAction(true);
        fixture.button->setMenu(UIMenu::menuWithChildren({std::make_shared<UIAction>("Menu row")}));

        int activations = 0;
        int taps = 0;
        auto underneath = new_shared<UIButton>();
        underneath->setFrame({25, 460, 110, 75});
        underneath->addAction(UIAction("Activate", [&] { ++activations; }), UIControlEvent::primaryActionTriggered);
        const auto tapRecognizer = new_shared<UITapGestureRecognizer>();
        tapRecognizer->onStateChanged = [&](const auto& gesture) {
            if (gesture->state() == UIGestureRecognizerState::ended) ++taps;
        };
        underneath->addGestureRecognizer(tapRecognizer);
        fixture.scroll->addSubview(underneath);
        const auto open = [&] {
            fixture.button->performPrimaryAction();
            waitForMenu(fixture.window);
            expect(fixture.button->isHeld(), "the test menu is open");
        };
        const auto outside = underneath->convertToView({55, 37}, fixture.window);
        expect(fixture.window->hitTest(outside, nullptr) == underneath,
               "the test contact hits the underlying control with the menu closed");
        const auto send = [&](const auto& touch, UITouchPhase phase, float dy, double time) {
            UIGestureRecognizerTestHarness::send(fixture.window, touch, phase, outside + NXKit::NXPoint{0, dy}, time);
            DispatchQueueTestHarness::drain();
        };

        open();
        const auto tap = new_shared<UITouch>(++TouchFixture::next, outside, Timer());
        send(tap, UITouchPhase::began, 0, 0);
        expect(fixture.button->isHeld(), "touch-down outside leaves the menu open");
        send(tap, UITouchPhase::ended, 0, .04);
        expect(!fixture.button->isHeld() && activations == 0 && taps == 0 && fixture.scroll->contentOffset().y == 0,
               "an outside tap dismisses the menu and is consumed before reaching the control or tap recognizer");
        waitForMenu(fixture.window);

        open();
        const auto overlay = fixture.window->subviews().back();
        const auto pan = new_shared<UITouch>(++TouchFixture::next, outside, Timer());
        send(pan, UITouchPhase::began, 0, 1);
        send(pan, UITouchPhase::moved, -4, 1.025);
        expect(fixture.button->isHeld() && !fixture.scroll->isDragging(),
               "movement below the scroll pan threshold keeps the menu open");
        send(pan, UITouchPhase::moved, -28, 1.05);
        expect(!fixture.button->isHeld() && fixture.scroll->isDragging() && overlay->window() == fixture.window,
               "the underlying pan dismisses the menu on recognition and starts dragging during dismissal");
        send(pan, UITouchPhase::moved, -45, 1.075);
        send(pan, UITouchPhase::moved, -93, 1.10);
        expect(fixture.scroll->contentOffset().y > 30 && activations == 0 && taps == 0,
               "the same contact scrolls the view without activating the underlying control");
        send(pan, UITouchPhase::ended, -93, 1.15);
        expect(!fixture.scroll->isDragging() && activations == 0 && taps == 0,
               "the forwarded pan ends normally and the outside control remains untouched");
    }
}

void toolbarMenuMorph() {
    using namespace std::chrono_literals;
    ++cases;
    TouchFixture f(false, false);
    auto config = UIButtonConfiguration::plainButtonConfiguration();
    config.setTitle("Save");
    config.setIndicator(UIButtonConfigurationIndicator::none);
    f.button->setConfiguration(config);
    f.button->setShowsMenuAsPrimaryAction(true);
    f.button->setMenu(UIMenu::menuWithChildren({std::make_shared<UIAction>("First"),
                                               std::make_shared<UIAction>("Last")}));
    auto bar = new_shared<UIToolbar>(NXRect{0, 552, 360, 48});
    auto item = std::make_shared<UIBarButtonItem>(f.button);
    bar->setItems({std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::flexibleSpace), item});
    f.window->addSubview(bar);
    f.window->drawAndLayoutTreeIfNeeded();
    auto capsule = f.button->superview().lock();
    f.button->performPrimaryAction();
    auto overlay = std::dynamic_pointer_cast<Internal::MenuPresentation>(f.window->subviews().back());
    auto pane = overlay ? menuMaterial(overlay) : nullptr;
    const auto group = pane ? pane->superview().lock() : nullptr;
    const auto moving = group && group->subviews().size() == 2
        ? std::dynamic_pointer_cast<BackdropEffectView>(group->subviews().front()) : nullptr;
    expect(moving && moving != pane && group != overlay,
           "the menu and moving toolbar glass share a two-surface container");
    if (!moving || !pane) return;
    const auto radius = capsule->bounds().height() / 2;
    const auto seed = pane->frame();
    expect(moving->frame().size == capsule->bounds().size && moving->layer()->cornerRadius() == radius &&
           seed.width() == seed.height() && seed.width() < radius && pane->layer()->opacity() == 0,
           "the source starts as a rounded capsule alongside a hidden circular menu seed");
    std::this_thread::sleep_for(70ms);
    DispatchQueueTestHarness::drain();
    expect(moving->frame().width() < capsule->bounds().width() && moving->layer()->opacity() > 0 &&
           pane->frame().width() > seed.width() && pane->layer()->opacity() > 0,
           "both members are visible as the source shrinks and the menu grows");
    waitForMenu(f.window);
    auto first = descendantButton(overlay, "First");
    auto last = descendantButton(overlay, "Last");
    expect(capsule->layer()->opacity() == 0 && pane->frame().maxY() == bar->frame().maxY() &&
           pane->frame().maxX() == capsule->frame().maxX(),
           "a bottom menu replaces the toolbar capsule at the safe edge");
    expect(first && last && first->frame().midY() > last->frame().midY(),
           "automatic toolbar ordering keeps the first action closest to the source");
    if (first) first->performPrimaryAction();
    item->setTintColor(UIColor::systemGreen);
    expect(!f.button->isHeld() && overlay->window() == f.window && f.button->superview().lock() == capsule,
           "selection can retint the item during its return without replacing the capsule");
    std::this_thread::sleep_for(150ms);
    DispatchQueueTestHarness::drain();
    expect(moving->layer()->cornerRadius() == radius && moving->layer()->opacity() > 0 &&
           moving->frame().width() > seed.width() && pane->layer()->opacity() > 0,
           "the returning bubble keeps the resolved capsule radius during the merge");
    waitForMenu(f.window);
    expect(!overlay->window() && capsule->layer()->opacity() == 1 && f.button->tintColor() == UIColor::systemGreen,
           "closing restores the same live toolbar button");
}

void standaloneMenuForegroundAndMovingTarget() {
    using namespace std::chrono_literals;
    ++cases;
    TouchFixture fixture(true, false);
    auto configuration = UIButtonConfiguration::glassButtonConfiguration();
    configuration.setIndicator(UIButtonConfigurationIndicator::none);
    fixture.button->setConfiguration(configuration);
    const auto ink = new_shared<UIView>(NXRect{0, 0, 8, 8});
    ink->setBackgroundColor(UIColor(255, 0, 0));
    fixture.button->setContentView(ink);
    fixture.button->setContentHorizontalAlignment(UIControlContentHorizontalAlignment::center);
    fixture.button->setContentVerticalAlignment(UIControlContentVerticalAlignment::center);
    fixture.button->setShowsMenuAsPrimaryAction(true);
    UIMenu::Children actions;
    for (int i = 0; i < 7; ++i) actions.push_back(std::make_shared<UIAction>("Menu row " + std::to_string(i + 1)));
    fixture.button->setMenu(UIMenu::menuWithChildren(std::move(actions)));
    fixture.window->drawAndLayoutTreeIfNeeded();
    fixture.button->layoutIfNeeded();
    const auto surface = fixture.button->subviews().front();
    const auto center = [&] { return surface->convertToView({surface->bounds().midX(), surface->bounds().midY()}, fixture.window); };
    const auto marker = ink->convertToView({ink->bounds().midX(), ink->bounds().midY()}, fixture.window);
    const auto start = center();
    fixture.button->performPrimaryAction();
    const auto overlay = fixture.window->subviews().back();
    const auto material = menuMaterial(overlay);
    expect(bool(material), "standalone button presents a glass menu");
    if (!material) return;
    const auto isSmallCircle = [&](NXRect frame, NXKit::NXPoint location) {
        return frame.width() > 0 && frame.width() < surface->bounds().height() * .3f &&
               std::abs(frame.width() - frame.height()) < .1f &&
               std::abs(material->layer()->cornerRadius() - frame.width() * .5f) < .1f &&
               std::abs(frame.midX() - location.x) < 1.f && std::abs(frame.midY() - location.y) < 1.f;
    };
    expect(isSmallCircle(material->frame(), start), "the opening pane starts as a small circle at the presenter center");
    const auto seed = material->frame();
    const auto initialMenuAlpha = material->layer()->opacity();

    // Expose the hidden seed for this raster check and make its backdrop
    // opaque so ink rendered in the old source pass cannot remain visible.
    material->layer()->setOpacity(1);
    auto glass = *material->glassEffect();
    glass.setTintColor(UIColor::white);
    glass.setTintOpacity(1);
    material->setEffect(glass);
    const auto buffer = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(1080, 1800));
    auto* canvas = buffer->getCanvas();
    canvas->clear(SK_ColorWHITE);
    canvas->scale(3, 3);
    fixture.window->layer()->presentationOrSelf()->skiaRender(canvas);
    SkBitmap pixel;
    pixel.allocN32Pixels(1, 1);
    const auto inkVisible = buffer->readPixels(pixel, int(marker.x * 3), int(marker.y * 3));
    const auto color = inkVisible ? pixel.getColor(0, 0) : SK_ColorTRANSPARENT;
    expect(material->frame().contains(marker) && SkColorGetR(color) > 200 && SkColorGetG(color) < 70,
           "the standalone button artwork draws over the transitioning menu material (" +
           std::to_string(marker.x) + ", " + std::to_string(marker.y) + " pixel " + std::to_string(color) + ")");
    const auto sampleX = int((start.x + material->frame().width() * .38f) * 3);
    const auto sampleY = int(start.y * 3);
    const auto sampledInk = buffer->readPixels(pixel, sampleX, sampleY);
    const auto withInk = pixel.getColor(0, 0);
    ink->setHidden(true);
    canvas->clear(SK_ColorWHITE);
    fixture.window->layer()->presentationOrSelf()->skiaRender(canvas);
    expect(sampledInk && buffer->readPixels(pixel, sampleX, sampleY) && pixel.getColor(0, 0) == withInk,
           "toggling the button artwork leaves the adjacent menu glass sample unchanged");
    ink->setHidden(false);
    material->layer()->setOpacity(initialMenuAlpha);

    std::this_thread::sleep_for(40ms);
    DispatchQueueTestHarness::drain();
    const auto pulled = GlassInteractionTestHarness::materialFrame(surface);
    expect(pulled.width() < surface->bounds().width() && pulled.height() < surface->bounds().height() &&
           material->frame().width() > seed.width() && material->frame().height() > seed.height() &&
           material->layer()->opacity() > 0 && fixture.button->layer()->opacity() > 0 &&
           (pulled.midY() - surface->bounds().midY()) * (material->frame().midY() - start.y) > 0,
           "both visible glass members move on the opening frame, with the pane growing as the source shrinks");

    waitForMenu(fixture.window);
    const NXKit::NXPoint outside{20, 510};
    const auto tap = new_shared<UITouch>(++TouchFixture::next, outside, Timer());
    UIGestureRecognizerTestHarness::send(fixture.window, tap, UITouchPhase::began, outside, 2);
    UIGestureRecognizerTestHarness::send(fixture.window, tap, UITouchPhase::ended, outside, 2.04);
    DispatchQueueTestHarness::drain();
    expect(!fixture.button->isHeld() && overlay->window() == fixture.window, "the outside tap starts the collapse");
    fixture.scroll->setContentOffset({0, 65}, false);
    std::this_thread::sleep_for(130ms);
    DispatchQueueTestHarness::drain();
    const auto returning = GlassInteractionTestHarness::materialFrame(surface);
    expect(returning.width() > seed.width() && returning.width() < surface->bounds().width() &&
           (returning.midY() - surface->bounds().midY()) * (material->frame().midY() - center().y) > 0,
           "the source glass grows back from the direction of the returning pane");
    std::this_thread::sleep_for(75ms);
    DispatchQueueTestHarness::drain();
    const auto oval = material->frame();
    expect(oval.height() > oval.width() * 1.3f && material->layer()->opacity() > .2f &&
           GlassInteractionTestHarness::materialFrame(surface).width() > returning.width(),
           "the visible end of dismissal is elongated while the presenter continues growing");
    std::this_thread::sleep_for(105ms);
    DispatchQueueTestHarness::drain();
    const auto destination = center();
    const auto closingFrame = material->frame();
    expect(overlay->window() == fixture.window && start.y - destination.y > 30 &&
           isSmallCircle(closingFrame, destination) && material->layer()->opacity() == 0,
           "the pane reaches its hidden endpoint at the scrolled presenter's current center (" +
           std::to_string(closingFrame.midX()) + ", " + std::to_string(closingFrame.midY()) + ", " +
           std::to_string(closingFrame.width()) + "x" + std::to_string(closingFrame.height()) +
           " toward " + std::to_string(destination.x) + ", " + std::to_string(destination.y) +
           " from " + std::to_string(start.y) + ")");
    waitForMenu(fixture.window);
    expect(GlassInteractionTestHarness::materialFrame(surface) == NXRect{{}, surface->bounds().size},
           "dismissal restores the full source glass outline");
}

void glassBackedControllerTransition() {
    using namespace std::chrono_literals;
    ++cases;
    TouchFixture fixture(false, false);
    fixture.button->setConfiguration(UIButtonConfiguration::prominentGlassButtonConfiguration());
    const auto panel = new_shared<BackdropEffectView>(UIGlassEffect());
    panel->setFrame({105, 235, 230, 265});
    panel->layer()->setCornerRadius(28);
    const auto ink = new_shared<UIView>(NXRect{20, 20, 70, 38});
    ink->layer()->setOpacity(.65f);
    panel->addSubview(ink);
    fixture.window->addSubview(panel);
    fixture.window->drawAndLayoutTreeIfNeeded();
    const auto source = fixture.button->subviews().front();
    const auto sourceLayer = std::static_pointer_cast<CABackdropEffectLayer>(source->layer());
    const auto panelLayer = std::static_pointer_cast<CABackdropEffectLayer>(panel->layer());
    const auto restingFrame = panel->frame();
    const auto run = [&](bool presenting) {
        const auto completed = std::make_shared<bool>(false);
        expect(UIGlassMorphTransition::animate(fixture.button, panel, presenting,
            [completed](bool finished) { *completed = finished; }), "an attached glass button can morph into a compact panel");
        const auto group = std::dynamic_pointer_cast<GlassContainerView>(fixture.window->subviews().at(1));
        expect(group && group->contentView()->subviews().size() == 2 &&
               !sourceLayer->backdropOpacity() && !panelLayer->backdropOpacity(),
               "the transition composites both temporary materials together and suppresses both original backdrops");
        if (group && group->contentView()->subviews().size() == 2) {
            const auto glass = group->contentView()->subviews();
            const auto tint = GlassInteractionTestHarness::tint;
            expect(tint(glass.front()) == tint(glass.back()) && tint(glass.back()).empty() == !presenting,
                   "both zoom materials begin with the visible endpoint tint");
            const auto initialSource = glass.front()->frame();
            const auto initialPanel = glass.back()->frame();
            std::this_thread::sleep_for(125ms);
            DispatchQueueTestHarness::drain();
            const auto blended = tint(glass.front());
            expect(blended.size() == 4 && blended.back() > 0 && blended.back() < 1 && blended == tint(glass.back()),
                   "both zoom materials share the intermediate tint in either direction");
            expect(presenting ? glass.front()->frame().width() < initialSource.width() &&
                                glass.back()->frame().height() > initialPanel.height()
                              : glass.front()->frame().width() > initialSource.width() &&
                                glass.back()->frame().height() < initialPanel.height(),
                   "both glass members change size together during opening and dismissal");
        }
        waitForMenu(fixture.window);
        expect(*completed && fixture.window->subviews().size() == 2 && panel->frame() == restingFrame &&
               sourceLayer->backdropOpacity() == 1 && panelLayer->backdropOpacity() == 1 &&
               ink->layer()->opacity() == .65f && panelLayer->cornerRadius() == 28,
               "completion restores the attached views and removes the temporary material group");
    };
    run(true);
    run(false);
}

void deferredMenus() {
    ++cases;
    for (const bool cached : {true, false}) {
        TouchFixture fixture(false, false);
        UIDeferredMenuElement::Completion completion;
        int requests = 0;
        auto provider = [&](auto callback) { ++requests; completion = std::move(callback); };
        auto deferred = cached ? UIDeferredMenuElement::elementWithProvider(provider)
                               : UIDeferredMenuElement::elementWithUncachedProvider(provider);
        auto menu = UIMenu::menuWithChildren({deferred});
        fixture.button->setShowsMenuAsPrimaryAction(true);
        fixture.button->setMenu(menu);
        fixture.button->performPrimaryAction();
        fixture.window->drawAndLayoutTreeIfNeeded();
        const auto loading = descendantButton(fixture.window, "Loading…");
        expect(requests == 1 && loading && !loading->isEnabled(), "deferred-only menu opens with a disabled loading element");

        fixture.button->setMenu(menu);
        fixture.button->performPrimaryAction();
        expect(requests == (cached ? 1 : 2), "cached in-flight providers coalesce across copies and uncached providers rerun");
        if (!completion) return;
        completion({std::make_shared<UIAction>("Resolved")});
        completion({std::make_shared<UIAction>("Duplicate completion")});
        DispatchQueueTestHarness::drain();
        DispatchQueueTestHarness::drain();
        fixture.window->drawAndLayoutTreeIfNeeded();
        expect(descendantButton(fixture.window, "Resolved") && !descendantButton(fixture.window, "Loading…") &&
               !descendantButton(fixture.window, "Duplicate completion"),
               "asynchronous completion replaces the placeholder once in the current presentation");

        fixture.button->setMenu(menu);
        fixture.button->performPrimaryAction();
        fixture.window->drawAndLayoutTreeIfNeeded();
        expect(requests == (cached ? 1 : 3) && bool(descendantButton(fixture.window, "Resolved")) == cached,
               "only cached deferred menus retain completed elements on reopen");
        fixture.button->setMenu(nullptr);
        if (!cached) completion({});
        DispatchQueueTestHarness::drain();
        expect(!fixture.button->isHeld(), "a late deferred completion cannot reopen a dismissed menu");
    }
}
void routedPointer() {
    ++cases;TouchFixture fixture;const auto point=fixture.point();
    const auto sample=[&](NXKit::NXPoint p,bool present=true,bool buttons=false){fixture.window->sendEvent(std::make_shared<UIHoverEvent>(p,present,buttons));};
    sample(point);expect(!fixture.button->isHovered(),"button pointer interaction is opt-in and disabled by default");
    fixture.button->setPointerInteractionEnabled(true);sample(point);expect(fixture.button->isHovered() && !fixture.button->isHighlighted() && fixture.actions==0,"hover enters independently of touch tracking or activation");
    sample(point,true,true);expect(fixture.button->isHovered(),"mouse button contact pauses existing hover without ending and beginning it");
    sample({330,40});expect(!fixture.button->isHovered(),"pointer leaving button ends hover");
    unsigned calls=0;fixture.button->setPointerStyleProvider([&](const std::shared_ptr<UIButton>& sender,const UIPointerEffect& effect,const UIPointerShape& shape)->std::optional<UIPointerStyle>{
        ++calls;expect(sender==fixture.button && effect.preview().view()!=nullptr && shape.rect().width()>0,"pointer provider receives live button, preview and suggested geometry");
        auto hover=UIPointerHoverEffect::effectWithPreview(effect.preview());hover.setPrefersShadow(true);return UIPointerStyle::styleWithEffect(hover,shape);
    });
    expect(fixture.button->isPointerInteractionEnabled(),"setting custom pointer provider enables interaction");sample(point);
    const auto surface=fixture.button->subviews().front();
    expect(fixture.button->isHovered() && calls>0 && surface->transform().m11>1 && surface->layer()->shadowOpacity()>0,"custom hover effect applies scale and shadow to button surface");
    fixture.button->setPointerStyleProvider([](const std::shared_ptr<UIButton>&,const UIPointerEffect&,const UIPointerShape&)->std::optional<UIPointerStyle>{return std::nullopt;});
    expect(surface->transform().isIdentity() && surface->layer()->shadowOpacity()==0,"provider restoring system pointer clears previous hover scale and shadow immediately");
    fixture.button->setPointerInteractionEnabled(false);expect(!fixture.button->isHovered(),"disabling pointer interaction clears active hover");
    fixture.button->setPointerInteractionEnabled(true);sample(point);fixture.button->setEnabled(false);expect(!fixture.button->isHovered() && surface->transform().isIdentity(),"disabled button retires hover visuals");
    fixture.button->setEnabled(true);sample(point);expect(fixture.button->isHovered(),"re-enabled button accepts fresh pointer sample");
    fixture.button->removeFromSuperview();expect(!fixture.button->isHovered() && surface->transform().isIdentity(),"removal clears pointer state and visuals");
    sample(point,false);expect(fixture.actions==0,"pointer stream never synthesizes button activation");
    ++cases;TouchFixture reentrant;reentrant.button->setPointerStyleProvider([](const std::shared_ptr<UIButton>& button,const UIPointerEffect& effect,const UIPointerShape& shape)->std::optional<UIPointerStyle>{button->setPointerInteractionEnabled(false);return UIPointerStyle::styleWithEffect(UIPointerLiftEffect::effectWithPreview(effect.preview()),shape);});
    reentrant.window->sendEvent(std::make_shared<UIHoverEvent>(reentrant.point()));
    const auto retired=reentrant.button->subviews().front();expect(!reentrant.button->isHovered() && !reentrant.button->isPointerInteractionEnabled() && retired->transform().isIdentity() && retired->layer()->shadowOpacity()==0,"provider disabling itself cannot apply stale pointer lift result");
}
void heldGlassAndKeyboard() {
    ++cases;TouchFixture fixture;auto configuration=UIButtonConfiguration::glassButtonConfiguration();configuration.setTitle("Hold");fixture.button->setConfiguration(configuration);fixture.button->layoutIfNeeded();
    fixture.send(UITouchPhase::began);ButtonTestHarness::settle(fixture.button);
    auto held=GlassInteractionTestHarness::snapshot(fixture.button);
    expect(fixture.button->isTracking() && held.pressed && held.inflation.value==1 && held.atRest(),"real glass contact settles into held feedback without continuous spring movement");
    configuration.setTitle("Updated while held");fixture.button->setConfiguration(configuration);fixture.button->layoutIfNeeded();held=GlassInteractionTestHarness::snapshot(fixture.button);
    expect(held.pressed && held.inflation.value==1,"configuration update after held animation retirement preserves active glass feedback");
    fixture.send(UITouchPhase::moved,{28,0});ButtonTestHarness::advance(fixture.button,.15);held=GlassInteractionTestHarness::snapshot(fixture.button);
    expect(held.pressed && held.dragX.value>0,"dragging after a settled hold resumes glass response");
    fixture.send(UITouchPhase::ended,{28,0});ButtonTestHarness::settle(fixture.button);const auto resting=GlassInteractionTestHarness::snapshot(fixture.button);
    expect(!resting.pressed && resting.inflation.value==0 && resting.dragX.value==0 && resting.atRest(),"glass touch feedback retires completely after release");
    ++cases;TouchFixture keyboard;keyboard.button->setChangesSelectionAsPrimaryAction(true);
    auto press=UIGestureRecognizerTestHarness::selectPress(keyboard.window,keyboard.button);UIGestureRecognizerTestHarness::press(keyboard.window,press,UIPressPhase::began);
    expect(keyboard.button->isHighlighted() && !keyboard.button->isSelected() && keyboard.actions==0,"keyboard/controller select begins highlight without premature selection or activation");
    UIGestureRecognizerTestHarness::press(keyboard.window,press,UIPressPhase::ended);
    expect(keyboard.button->isSelected() && !keyboard.button->isHighlighted() && keyboard.actions==1,"keyboard/controller select release toggles once and dispatches exactly one primary action");
    press=UIGestureRecognizerTestHarness::selectPress(keyboard.window,keyboard.button);UIGestureRecognizerTestHarness::press(keyboard.window,press,UIPressPhase::began);UIGestureRecognizerTestHarness::press(keyboard.window,press,UIPressPhase::cancelled);
    expect(keyboard.button->isSelected() && !keyboard.button->isHighlighted() && keyboard.actions==1,"cancelled select press preserves selection and sends no action");
}
class GalleryRoot final:public UIWindow {
public:explicit GalleryRoot(const std::shared_ptr<UITraitCollection>& traits){_traitCollection=traits;setFrame({0,0,440,956});setBackgroundColor(UIColor::systemBackground);}
};
void renderGallery(const std::filesystem::path& directory) {
    std::filesystem::create_directories(directory);const auto previous=UITraitCollection::current();
    const std::array styles={"plain","tinted","gray","filled","borderless","bordered","borderedTinted","borderedProminent","glass","prominentGlass","clearGlass","prominentClearGlass"};
    for(const bool dark:{false,true}) {
        const auto traits=GlassMaterialTestHarness::traits(dark);UITraitCollection::setCurrent(traits);auto root=new_shared<GalleryRoot>(traits);
        const auto label=[&](std::string text,NXRect frame,UIColor color,bool centered=false){auto view=new_shared<UILabel>();view->setText(text);view->setFontSize(10);view->setTextColor(color);if(centered)view->setTextAlignment(NSTextAlignment::center);view->setFrame(frame);root->addSubview(view);};
        constexpr NXFloat column=(440.f-32)/4,start=94;
        const std::array states={"Normal","Highlighted","Selected","Disabled"};
        for(size_t state=0;state<4;++state)label(states[state],{16+NXFloat(state)*column,start-24,column,20},UIColor::label,true);
        std::vector<std::shared_ptr<UIButton>> buttons;
        for(size_t row=0;row<factories.size();++row) {
            const auto y=start+NXFloat(row)*58;label(styles[row],{16,y,408,14},UIColor::secondaryLabel);
            for(size_t state=0;state<4;++state){auto configuration=factories[row]();configuration.setTitle("Button");auto button=UIButton::buttonWithConfiguration(configuration);
                button->setFrame({16+NXFloat(state)*column+(column-84)*.5f,y+16,84,34.333333f});
                if(state==1)button->setHighlighted(true);if(state==2)button->setSelected(true);if(state==3)button->setEnabled(false);root->addSubview(button);buttons.push_back(button);
            }
        }
        root->drawAndLayoutTreeIfNeeded();for(const auto& button:buttons)ButtonTestHarness::settle(button);root->drawAndLayoutTreeIfNeeded();
        auto surface=SkSurfaces::Raster(SkImageInfo::MakeN32Premul(1320,2868));auto canvas=surface->getCanvas();canvas->clear(dark?SK_ColorBLACK:SK_ColorWHITE);canvas->scale(3,3);root->layer()->skiaRender(canvas);
        SkBitmap pixels;pixels.allocN32Pixels(1320,2868);surface->readPixels(pixels,0,0);SkFILEWStream stream((directory/(dark?"dark.png":"light.png")).c_str());
        expect(SkPngEncoder::Encode(&stream,pixels.pixmap(),{}),"gallery PNG writes at native3x density");
    }
    UITraitCollection::setCurrent(previous);
}
}
int main(int argc,char** argv){SkiaCtx::_main=std::make_shared<ButtonRasterContext>();if(argc==3 && std::string(argv[1])=="--render"){renderGallery(argv[2]);return failures?1:0;}configurationAndLayout();legacySystemTitles();legacyTitleLabelFont();nativeDefaults();inheritedButtonTint();animatedConfiguration();configuredContent();invalidConfiguration();nativeImageGeometry();constrainedImageOnlyButton();nativeGlassStateMaterials();primaryActionFactory();configurationRoundTrips();measuredLargeCorner();configuredMenuIndicator();legacyMenuKeepsTitleWidth();pointerValuesAndColorTransformers();updateHandler();drawingDoesNotInvalidateConfiguration();routedInput();routedPressedStyleMatrix();sharedGlassAdmissionAndLifecycle();nativePressedColorRules();routedTrackingAllowance();nativeCombinedStateOracle();selectionAndContentOwnership();customContentProvider();selectedMenuPosition();menuFeedback();menuValueSemantics();glassTintEndpoints();menuMorphTint(true);menuMorphTint(false);menus();persistentMenuCallbacks();menuTouchTracking();menuGlassWhileScrolling();menuOutsidePan();toolbarMenuMorph();standaloneMenuForegroundAndMovingTarget();glassBackedControllerTransition();deferredMenus();routedPointer();heldGlassAndKeyboard();if(!failures)std::cout<<"UIButton tests passed ("<<cases<<" cases)\n";return failures?1:0;}
