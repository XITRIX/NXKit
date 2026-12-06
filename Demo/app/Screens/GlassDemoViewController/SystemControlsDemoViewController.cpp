#include "SystemControlsDemoViewController.hpp"
#include "GlassDemoListView.hpp"
#include "GlassScreenTypography.hpp"
#include "../../../PresentationComparison/PortablePresentationReference.hpp"
#include <DispatchQueue.h>
#include <UIKit.h>
#include <UIMenu.h>
#include <UIPointerStyle.h>
#include <algorithm>
#include <array>
#include <iomanip>
#include <sstream>

using namespace NXKit;
namespace {
using Page=SystemControlsDemoViewController::Page;
enum class MenuPreset { actions, states, groups, deferred, palette, longList };
constexpr std::array menuPresetNames{"Actions", "Action states", "Sections", "Deferred", "Palette", "Long list"};
constexpr std::array menuSizes{UIMenuElementSize::automatic, UIMenuElementSize::small,
                               UIMenuElementSize::medium, UIMenuElementSize::large};
constexpr std::array menuSizeNames{"Automatic", "Small", "Medium", "Large"};
constexpr std::array menuOrders{UIContextMenuConfigurationElementOrder::automatic,
                                UIContextMenuConfigurationElementOrder::priority,
                                UIContextMenuConfigurationElementOrder::fixed};
constexpr std::array menuOrderNames{"Automatic", "Priority", "Fixed"};
std::string number(NXFloat value){std::ostringstream out;out<<std::fixed<<std::setprecision(2)<<value;return out.str();}
auto makeLabel(const std::string& text,GlassScreenTypography::Style style,UIColor color=UIColor::label) {
    auto label=new_shared<UILabel>();label->setText(text);GlassScreenTypography::apply(label,style);
    label->setTextColor(color);label->setUserInteractionEnabled(false);return label;
}
class SettingRow final:public UIControl {
public:
    explicit SettingRow(const std::string& title) {
        _title=makeLabel(title,GlassScreenTypography::body);_value=makeLabel("",GlassScreenTypography::body,UIColor::secondaryLabel);
        _value->setTextAlignment(NSTextAlignment::right);addSubview(_title);addSubview(_value);
    }
    void setValue(const std::string& value){_value->setText(value);}
    void setAccessory(const std::shared_ptr<UIView>& accessory){_accessory=accessory;accessory->sizeToFit();addSubview(accessory);}
    void layoutSubviews()override {
        UIView::layoutSubviews();const auto b=bounds();const auto accessory=_accessory?_accessory->bounds().size:NXSize{};
        const auto right=_accessory?accessory.width:std::min(152.f,b.width()*.46f);
        _title->setFrame({16,0,std::max(0.f,b.width()-right-40),b.height()});
        _value->setHidden(bool(_accessory));_value->setFrame({std::max(16.f,b.width()-right-16),0,right,b.height()});
        if(_accessory)_accessory->setFrame({b.maxX()-accessory.width-16,b.midY()-accessory.height*.5f,accessory.width,accessory.height});
    }
    void willChangeHighlight(bool active)override{setBackgroundColor(active?std::optional<UIColor>{UIColor::systemFill}:std::nullopt);}
private:
    std::shared_ptr<UILabel> _title,_value;
    std::shared_ptr<UIView> _accessory;
};
class Preview final:public UIView {
public:
    explicit Preview(const std::shared_ptr<UIControl>& control):_control(control) {
        setBackgroundColor(UIColor::secondarySystemGroupedBackground);layer()->setCornerRadius(22);
        addSubview(control);_value=makeLabel("",GlassScreenTypography::footnote,UIColor::secondaryLabel);
        _value->setTextAlignment(NSTextAlignment::center);_value->setNumberOfLines(2);_value->setLineBreakMode(NSLineBreakMode::byWordWrapping);addSubview(_value);
    }
    void setValue(const std::string& value){_value->setText(value);}
    void layoutSubviews()override {
        UIView::layoutSubviews();const auto b=bounds();
        if(std::dynamic_pointer_cast<UISlider>(_control))_control->setFrame({20,14,std::max(0.f,b.width()-40),52});
        else if(std::dynamic_pointer_cast<UIButton>(_control)) {
            const auto size=_control->sizeThatFits({std::max(0.f,b.width()-40),64});
            _control->setFrame({b.midX()-std::min(size.width,b.width()-40)*.5f,43-size.height*.5f,std::max(0.f,std::min(size.width,b.width()-40)),size.height});
        }
        else {const auto size=_control->bounds().size;_control->setFrame({b.midX()-size.width*.5f,27,size.width,size.height});}
        _value->setFrame({16,78,std::max(0.f,b.width()-32),32});
    }
private:
    std::shared_ptr<UIControl> _control;
    std::shared_ptr<UILabel> _value;
};
// Deliberately ordinary interactive subviews: UIButton treats the complete
// custom label as its content, including touches landing on its descendants.
class CustomButtonLabel final:public UIView {
public:
    CustomButtonLabel() {
        _icon=new_shared<UIImageView>();_icon->setImage(UIImage::systemImageNamed("shippingbox.fill",22));addSubview(_icon);
        _title=makeLabel("Track package",GlassScreenTypography::body);addSubview(_title);
        _detail=makeLabel("Arriving tomorrow",GlassScreenTypography::footnote,UIColor::secondaryLabel);addSubview(_detail);
    }
    NXKit::NXSize sizeThatFits(NXKit::NXSize)override{return {210,48};}
    void updateForButton(const std::shared_ptr<UIButton>& button) {
        _title->setText(button->isHighlighted()?"Tracking…":button->isSelected()?"Package saved":"Track package");
        _detail->setText(button->isEnabled()?"Arriving tomorrow":"Unavailable");
    }
    void tintColorDidChange()override {
        UIView::tintColorDidChange();
        if(_title)_title->setTextColor(tintColor());
        if(_detail)_detail->setTextColor(tintColor().withAlphaComponent(.7f));
    }
    void layoutSubviews()override {
        UIView::layoutSubviews();const auto b=bounds();_icon->setFrame({0,b.midY()-12,24,24});
        _title->setFrame({36,2,std::max(0.f,b.width()-36),24});_detail->setFrame({36,25,std::max(0.f,b.width()-36),20});
    }
private:std::shared_ptr<UIImageView> _icon;std::shared_ptr<UILabel> _title,_detail;
};
class ControlsView final:public GlassDemoListView {
public:
    ControlsView(Page page,std::function<void(Page)> push):_page(page),_push(std::move(push)) {
        setBackgroundColor(UIColor::systemGroupedBackground);setBounceVertically(true);
        setContentInsetAdjustmentBehavior(UIScrollViewContentInsetAdjustmentBehavior::scrollableAxes);
        _content=new_shared<UIView>();addSubview(_content);
        switch (page) {
            case Page::catalog: buildCatalog(); break;
            case Page::slider: buildSlider(); break;
            case Page::switchControl: buildSwitch(); break;
            case Page::button: buildButton(); break;
            case Page::menu: buildMenu(); break;
            case Page::presentation: break;
        }
        refresh();
    }
    std::shared_ptr<UIControl> action(const std::string& id)const{const auto it=_actions.find(id);return it==_actions.end()?nullptr:it->second;}
    std::shared_ptr<UISlider> slider()const{return _slider;}
    std::shared_ptr<UISwitch> switchControl()const{return _switch;}
    std::shared_ptr<UIButton> button()const{return _button;}
    void layoutSubviews()override {
        const auto safe=safeAreaInsets();
        const auto available=std::max(0.f,bounds().width()-safe.left-safe.right);
        const auto width=std::min(680.f,std::max(0.f,available-32));
        const auto x=safe.left+(available-width)*.5f;NXFloat y=12;
        for(const auto& block:_blocks) {
            const auto inset=block.text?16.f:0.f;
            const auto w=std::max(0.f,width-2*inset);
            const auto height=block.text?std::max(block.height,block.view->sizeThatFits({std::max(1.f,w),1000}).height):block.height;
            block.view->setFrame({x+inset,y,w,height});
            if(block.rows)for(size_t i=0;i<block.rows->size();++i)(*block.rows)[i]->setFrame({0,NXFloat(i)*52,width,52});
            y+=height+block.gap;
        }
        _content->setFrame({0,0,bounds().width(),y+16});setContentSize({bounds().width(),y+16});
        UIScrollView::layoutSubviews();
    }
private:
    struct Block {std::shared_ptr<UIView> view;NXFloat height,gap;bool text=false;std::shared_ptr<std::vector<std::shared_ptr<SettingRow>>> rows;};
    Page _page;
    std::function<void(Page)> _push;
    std::shared_ptr<UIView> _content;
    std::vector<Block> _blocks;
    std::shared_ptr<std::vector<std::shared_ptr<SettingRow>>> _currentRows;
    std::shared_ptr<UIView> _currentCard;
    size_t _currentBlock=0;
    std::map<std::string,std::shared_ptr<UIControl>> _actions;
    std::map<std::string,std::shared_ptr<SettingRow>> _rows;
    std::map<std::string,std::shared_ptr<UISwitch>> _toggles;
    std::shared_ptr<UISlider> _slider;
    std::shared_ptr<UISwitch> _switch;
    std::shared_ptr<UIButton> _button;
    std::shared_ptr<CustomButtonLabel> _customButtonLabel;
    std::shared_ptr<Preview> _preview;
    std::shared_ptr<UILabel> _events;
    bool _animated=true,_endImages=false;
    size_t _range=0,_valueStep=1,_minimumTint=0,_maximumTint=0,_thumbTint=0,_switchTint=0,_ticks=0,_background=0;
    std::array<unsigned,5> _counts{};
    std::string _lastEvent="No input yet";
    size_t _buttonStyle=3,_buttonSize=0,_buttonCorner=5,_buttonRole=0,_buttonImagePlacement=0,_buttonForeground=0,_buttonBackground=0,_buttonPadding=0,_buttonTitle=0,_buttonTitleAlignment=0,_buttonSymbol=0,_buttonPointerStyle=0;
    unsigned _buttonActions=0,_configurationUpdates=0;
    bool _buttonSubtitle=true,_buttonImage=true,_buttonActivity=false,_buttonCustom=false,_buttonHandler=false,_buttonMenu=false;
    MenuPreset _menuPreset = MenuPreset::actions;
    std::size_t _menuSize = 0, _menuOrder = 0;
    bool _menuIcons = true, _menuHeading = false, _menuSingleSelection = false, _menuKeepPresented = false,
         _menuReload = false;
    unsigned _menuOpenCount = 0, _menuActionCount = 0;
    std::string _menuLastAction = "None yet";
    void text(const std::string& value,bool heading=false) {
        auto label=makeLabel(value,heading?GlassScreenTypography::headline:GlassScreenTypography::footnote,UIColor::secondaryLabel);
        if(!heading){label->setNumberOfLines(0);label->setLineBreakMode(NSLineBreakMode::byWordWrapping);}
        _content->addSubview(label);_blocks.push_back({label,heading?24.f:36.f,heading?8.f:20.f,true,{}});
    }
    void section(const std::string& title) {
        text(title,true);_currentCard=new_shared<UIView>();_currentCard->setBackgroundColor(UIColor::secondarySystemGroupedBackground);
        _currentCard->layer()->setCornerRadius(20);_currentCard->setClipsToBounds(true);_content->addSubview(_currentCard);
        _currentRows=std::make_shared<std::vector<std::shared_ptr<SettingRow>>>();_blocks.push_back({_currentCard,0,24,false,_currentRows});_currentBlock=_blocks.size()-1;
    }
    std::shared_ptr<SettingRow> row(const std::string& id,const std::string& title,std::function<void()> callback) {
        auto control=new_shared<SettingRow>(title);control->primaryAction=UIAction(title,std::move(callback));
        registerSelectableRow(control);
        _currentRows->push_back(control);_currentCard->addSubview(control);_blocks[_currentBlock].height=NXFloat(_currentRows->size())*52;
        _actions[id]=control;_rows[id]=control;return control;
    }
    void toggle(const std::string& id,const std::string& title,bool value,std::function<void(bool)> apply) {
        auto setting=new_shared<UISwitch>();setting->setOn(value);_toggles[id]=setting;
        auto control=row(id,title,[weak=std::weak_ptr<UISwitch>(setting),apply]{if(const auto setting=weak.lock()){setting->setOn(!setting->isOn(),true);apply(setting->isOn());}});
        control->setAccessory(setting);
        setting->addAction(UIAction(title,[weak=std::weak_ptr<UISwitch>(setting),apply]{if(const auto setting=weak.lock())apply(setting->isOn());}),UIControlEvent::valueChanged);
    }
    void buildCatalog() {
        text("Open a control to try touch input, change its public settings, and inspect the events it sends.");section("Controls");
        const auto push=_push;
        row("slider","Slider",[push]{push(Page::slider);})->setValue("UISlider ›");
        row("switch","Switch",[push]{push(Page::switchControl);})->setValue("UISwitch ›");
        row("button","Button",[push]{push(Page::button);})->setValue("UIButton ›");
        row("menu", "Menu", [push] { push(Page::menu); })->setValue("UIMenu ›");
        row("presentation", "Presentation", [push] { push(Page::presentation); })->setValue("UIViewController ›");
    }
    void observe(const std::shared_ptr<UIControl>& control) {
        const auto weak=weak_from_base<ControlsView>();
        const std::array events={UIControlEvent::valueChanged,UIControlEvent::touchDown,UIControlEvent::touchUpInside,UIControlEvent::touchUpOutside,UIControlEvent::touchCancel};
        const std::array names={"valueChanged","touchDown","touchUpInside","touchUpOutside","touchCancel"};
        for(size_t i=0;i<events.size();++i)control->addAction(UIAction(names[i],[weak,i,name=names[i]]{if(const auto self=weak.lock()){
            ++self->_counts[i];self->_lastEvent=name;self->refresh();
        }}),events[i]);
    }
    void preview(const std::shared_ptr<UIControl>& control) {
        _actions["control"]=control;_preview=new_shared<Preview>(control);_content->addSubview(_preview);_blocks.push_back({_preview,122,24,false,{}});observe(control);
    }
    void eventSection() {
        text("Events",true);_events=makeLabel("",GlassScreenTypography::footnote,UIColor::secondaryLabel);
        _events->setNumberOfLines(0);_events->setLineBreakMode(NSLineBreakMode::byWordWrapping);
        _content->addSubview(_events);_blocks.push_back({_events,80,20,true,{}});
        section("Session");const auto weak=weak_from_base<ControlsView>();
        row("clear-events","Clear event counts",[weak]{if(const auto self=weak.lock()){self->_counts={};self->_lastEvent="Cleared";self->refresh();}});
    }
    static std::optional<UIColor> tint(size_t index) {
        return index==0?std::nullopt:std::optional<UIColor>{index==1?UIColor::systemBlue:index==2?UIColor::systemPink:UIColor::systemMint};
    }
    static const char* tintName(size_t index){return std::array{"Default","Blue","Pink","Mint"}[index];}
    void buildSlider() {
        text("Drag the knob, then try continuous delivery, discrete ticks, custom tints and the thumbless style. Programmatic changes do not send valueChanged.");
        _slider=new_shared<UISlider>();_slider->setValue(.5);preview(_slider);const auto weak=weak_from_base<ControlsView>();
        section("Value and interaction");
        row("value","Set value",[weak]{if(const auto self=weak.lock()){
            self->_valueStep=(self->_valueStep+1)%3;self->_slider->setValue(self->_slider->minimumValue()+(self->_slider->maximumValue()-self->_slider->minimumValue())*NXFloat(self->_valueStep)*.5f,self->_animated);
            self->_lastEvent="setValue (no event)";self->refresh();
        }});
        row("range","Range",[weak]{if(const auto self=weak.lock()){
            self->_range=(self->_range+1)%3;self->_slider->setMinimumValue(self->_range==1?-1:0);self->_slider->setMaximumValue(self->_range==2?100:1);self->configureTicks();self->refresh();
        }});
        toggle("continuous","Continuous",true,[weak](bool value){if(const auto self=weak.lock()){self->_slider->setContinuous(value);self->refresh();}});
        toggle("enabled","Enabled",true,[weak](bool value){if(const auto self=weak.lock()){self->_slider->setEnabled(value);self->refresh();}});
        toggle("animated","Animate value changes",true,[weak](bool value){if(const auto self=weak.lock())self->_animated=value;});
        section("Appearance");
        row("style","Style",[weak]{if(const auto self=weak.lock()){self->_slider->setSliderStyle(self->_slider->sliderStyle()==UISliderStyle::defaultStyle?UISliderStyle::thumbless:UISliderStyle::defaultStyle);self->refresh();}});
        row("minimum-tint","Filled track tint",[weak]{if(const auto self=weak.lock()){self->_minimumTint=(self->_minimumTint+1)%4;self->_slider->setMinimumTrackTintColor(tint(self->_minimumTint));self->refresh();}});
        row("maximum-tint","Empty track tint",[weak]{if(const auto self=weak.lock()){self->_maximumTint=(self->_maximumTint+1)%4;self->_slider->setMaximumTrackTintColor(tint(self->_maximumTint));self->refresh();}});
        row("thumb-tint","Thumb tint",[weak]{if(const auto self=weak.lock()){self->_thumbTint=(self->_thumbTint+1)%4;self->_slider->setThumbTintColor(tint(self->_thumbTint));self->refresh();}});
        row("ticks","Discrete ticks",[weak]{if(const auto self=weak.lock()){self->_ticks=(self->_ticks+1)%3;self->configureTicks();self->refresh();}});
        toggle("end-images","Endpoint images",false,[weak](bool value){if(const auto self=weak.lock()){
            self->_endImages=value;self->_slider->setMinimumValueImage(value?UIImage::systemImageNamed("speaker.fill",18):nullptr);
            self->_slider->setMaximumValueImage(value?UIImage::systemImageNamed("speaker.wave.3.fill",18):nullptr);self->refresh();
        }});
        backgroundSetting();eventSection();
    }
    void configureTicks() {
        if(!_ticks){_slider->setTrackConfiguration(nullptr);return;}
        const auto count=_ticks==1?5:11;std::vector<std::shared_ptr<UISliderTick>> ticks;
        for(int i=0;i<count;++i)ticks.push_back(UISliderTick::tickWithPosition(_slider->minimumValue()+(_slider->maximumValue()-_slider->minimumValue())*NXFloat(i)/NXFloat(count-1)));
        auto configuration=UISliderTrackConfiguration::configurationWithTicks(std::move(ticks));
        configuration->setMinimumEnabledValue(_slider->minimumValue());configuration->setMaximumEnabledValue(_slider->maximumValue());_slider->setTrackConfiguration(configuration);
    }
    void buildSwitch() {
        text("Tap or drag the switch. Change On below to compare programmatic animation with the lifted knob's touch interaction.");
        _switch=new_shared<UISwitch>();preview(_switch);const auto weak=weak_from_base<ControlsView>();
        section("State and interaction");
        toggle("on","On",false,[weak](bool value){if(const auto self=weak.lock()){self->_switch->setOn(value,self->_animated);self->_lastEvent="setOn (no event)";self->refresh();}});
        toggle("enabled","Enabled",true,[weak](bool value){if(const auto self=weak.lock()){self->_switch->setEnabled(value);self->refresh();}});
        toggle("animated","Animate state changes",true,[weak](bool value){if(const auto self=weak.lock())self->_animated=value;});
        section("Appearance");
        row("on-tint","On tint",[weak]{if(const auto self=weak.lock()){self->_switchTint=(self->_switchTint+1)%4;self->_switch->setOnTintColor(tint(self->_switchTint));self->refresh();}});
        row("thumb-tint","Thumb tint",[weak]{if(const auto self=weak.lock()){self->_thumbTint=(self->_thumbTint+1)%4;self->_switch->setThumbTintColor(tint(self->_thumbTint));self->refresh();}});
        row("style","Preferred style",[weak]{if(const auto self=weak.lock()){
            self->_switch->setPreferredStyle(UISwitchStyle((int(self->_switch->preferredStyle())+1)%3));self->refresh();
        }});
        text("Automatic and checkbox requests resolve to the sliding style on this portable implementation, matching the measured iPhone provider.");
        backgroundSetting();eventSection();
    }
    static const char* buttonStyleName(size_t index) {
        return std::array{"Plain","Tinted","Gray","Filled","Borderless","Bordered","Bordered tinted","Bordered prominent","Glass","Prominent glass","Clear glass","Prominent clear glass"}[index];
    }
    UIButtonConfiguration buttonConfiguration()const {
        const std::array factories={&UIButtonConfiguration::plainButtonConfiguration,&UIButtonConfiguration::tintedButtonConfiguration,
            &UIButtonConfiguration::grayButtonConfiguration,&UIButtonConfiguration::filledButtonConfiguration,
            &UIButtonConfiguration::borderlessButtonConfiguration,&UIButtonConfiguration::borderedButtonConfiguration,
            &UIButtonConfiguration::borderedTintedButtonConfiguration,&UIButtonConfiguration::borderedProminentButtonConfiguration,
            &UIButtonConfiguration::glassButtonConfiguration,&UIButtonConfiguration::prominentGlassButtonConfiguration,
            &UIButtonConfiguration::clearGlassButtonConfiguration,&UIButtonConfiguration::prominentClearGlassButtonConfiguration};
        auto configuration=factories[_buttonStyle]();
        if(_buttonTitle==2) {UITextAttributes attributes;attributes.fontWeight=700;attributes.underline=true;configuration.setAttributedTitle(NSAttributedString("Rich title",attributes));}
        else configuration.setTitle(_buttonTitle==0?"Continue":"A longer button title that can wrap");
        configuration.setSubtitle(_buttonSubtitle?std::optional<std::string>{"A configured button"}:std::nullopt);
        configuration.setImage(_buttonImage?UIImage::systemImageNamed("star.fill",20):nullptr);
        configuration.setButtonSize(std::array{UIButtonConfigurationSize::medium,UIButtonConfigurationSize::mini,UIButtonConfigurationSize::small,UIButtonConfigurationSize::large}[_buttonSize]);
        configuration.setCornerStyle(std::array{UIButtonConfigurationCornerStyle::fixed,UIButtonConfigurationCornerStyle::dynamic,
            UIButtonConfigurationCornerStyle::small,UIButtonConfigurationCornerStyle::medium,UIButtonConfigurationCornerStyle::large,UIButtonConfigurationCornerStyle::capsule}[_buttonCorner]);
        configuration.setImagePlacement(std::array{NSDirectionalRectEdge::leading,NSDirectionalRectEdge::trailing,NSDirectionalRectEdge::top,NSDirectionalRectEdge::bottom}[_buttonImagePlacement]);
        configuration.setImagePadding(_buttonPadding==0?6:_buttonPadding==1?0:16);configuration.setTitlePadding(_buttonPadding==2?8:2);
        configuration.setBaseForegroundColor(tint(_buttonForeground));configuration.setBaseBackgroundColor(tint(_buttonBackground));
        configuration.setShowsActivityIndicator(_buttonActivity);
        configuration.setTitleAlignment(std::array{UIButtonConfigurationTitleAlignment::automatic,UIButtonConfigurationTitleAlignment::leading,
            UIButtonConfigurationTitleAlignment::center,UIButtonConfigurationTitleAlignment::trailing}[_buttonTitleAlignment]);
        if(_buttonSymbol)configuration.setPreferredSymbolConfigurationForImage(UIImageSymbolConfiguration::configurationWithPointSize(_buttonSymbol==1?14:28,
            _buttonSymbol==1?UIImageSymbolWeight::regular:UIImageSymbolWeight::bold));
        return configuration;
    }
    void applyButtonConfiguration() {
        _button->setConfiguration(buttonConfiguration());
        _preview->setNeedsLayout();_button->setNeedsUpdateConfiguration();refresh();
    }
    void configureButtonContent() {
        if(!_buttonCustom){_button->setContentProvider(nullptr);_customButtonLabel.reset();return;}
        _customButtonLabel=new_shared<CustomButtonLabel>();const auto weak=weak_from_base<ControlsView>();
        _button->setContentProvider([weak](const std::shared_ptr<UIButton>& button)->std::shared_ptr<UIView>{
            if(const auto self=weak.lock();self&&self->_customButtonLabel){self->_customButtonLabel->updateForButton(button);return self->_customButtonLabel;}return nullptr;
        });
    }
    void configureButtonMenu() {
        if(!_buttonMenu){_button->setMenu(nullptr);return;}
        const auto weak=weak_from_base<ControlsView>();
        const auto action=[weak](const std::string& title,const std::string& identifier){return std::make_shared<UIAction>(title,identifier,[weak,title](const UIAction&){if(const auto self=weak.lock()){self->_lastEvent="Menu: "+title;self->refresh();}});};
        auto keep=action("Keep available offline","demo.button.menu.keep");keep->setState(UIMenuElementState::on);
        auto share=action("Share","demo.button.menu.share");auto rename=action("Rename","demo.button.menu.rename");
        auto unavailable=action("Unavailable action","demo.button.menu.disabled");unavailable->setAttributes(UIMenuElementAttributes::disabled);
        auto remove=action("Delete","demo.button.menu.delete");remove->setAttributes(UIMenuElementAttributes::destructive);
        auto more=UIMenu::menuWithTitle("More",{rename,unavailable});
        _button->setMenu(UIMenu::menuWithTitle("Button actions",{keep,share,more,remove}));
    }
    void configureButtonPointer() {
        if(!_buttonPointerStyle){_button->setPointerStyleProvider(nullptr);return;}
        const auto weak=weak_from_base<ControlsView>();
        _button->setPointerStyleProvider([weak](const std::shared_ptr<UIButton>&,const UIPointerEffect& effect,const UIPointerShape& shape)->std::optional<UIPointerStyle>{
            const auto self=weak.lock();if(!self)return std::nullopt;
            if(self->_buttonPointerStyle==2)return UIPointerStyle::styleWithShape(UIPointerShape::beamWithPreferredLength(28,UIAxis::vertical));
            if(self->_buttonPointerStyle==3)return UIPointerStyle::hiddenPointerStyle();
            if(self->_buttonPointerStyle==4)return UIPointerStyle::systemPointerStyle();
            auto hover=UIPointerHoverEffect::effectWithPreview(effect.preview());hover.setPrefersShadow(true);return UIPointerStyle::styleWithEffect(hover,shape);
        });
    }
    void buildButton() {
        text("Try every modern configuration, then change size, content and state. The custom label is an ordinary UIView; the button owns its input, highlight and activation.");
        _button=UIButton::buttonWithConfiguration(buttonConfiguration());preview(_button);const auto weak=weak_from_base<ControlsView>();
        _button->addAction(UIAction("Continue","demo.button.activate",[weak](const UIAction&){if(const auto self=weak.lock()){
            ++self->_buttonActions;self->_lastEvent="primaryActionTriggered";self->refresh();
        }}),UIControlEvent::primaryActionTriggered);
        section("Configuration");
        row("button-style","Style",[weak]{if(const auto self=weak.lock()){self->_buttonStyle=(self->_buttonStyle+1)%12;self->applyButtonConfiguration();}});
        row("button-size","Size",[weak]{if(const auto self=weak.lock()){self->_buttonSize=(self->_buttonSize+1)%4;self->applyButtonConfiguration();}});
        row("button-corners","Corners",[weak]{if(const auto self=weak.lock()){self->_buttonCorner=(self->_buttonCorner+1)%6;self->applyButtonConfiguration();}});
        row("button-role","Role",[weak]{if(const auto self=weak.lock()){self->_buttonRole=(self->_buttonRole+1)%4;
            self->_button->setRole(std::array{UIButtonRole::normal,UIButtonRole::primary,UIButtonRole::cancel,UIButtonRole::destructive}[self->_buttonRole]);self->refresh();}});
        toggle("enabled","Enabled",true,[weak](bool value){if(const auto self=weak.lock()){self->_button->setEnabled(value);self->refresh();}});
        toggle("button-selected","Selected",false,[weak](bool value){if(const auto self=weak.lock()){self->_button->setSelected(value);self->refresh();}});
        toggle("button-toggle","Toggle on activation",false,[weak](bool value){if(const auto self=weak.lock()){self->_button->setChangesSelectionAsPrimaryAction(value);self->refresh();}});
        section("Content");
        row("button-title","Title",[weak]{if(const auto self=weak.lock()){self->_buttonTitle=(self->_buttonTitle+1)%3;self->applyButtonConfiguration();}});
        row("button-title-alignment","Title alignment",[weak]{if(const auto self=weak.lock()){self->_buttonTitleAlignment=(self->_buttonTitleAlignment+1)%4;self->applyButtonConfiguration();}});
        toggle("button-subtitle","Subtitle",true,[weak](bool value){if(const auto self=weak.lock()){self->_buttonSubtitle=value;self->applyButtonConfiguration();}});
        toggle("button-image","Image",true,[weak](bool value){if(const auto self=weak.lock()){self->_buttonImage=value;self->applyButtonConfiguration();}});
        row("button-image-placement","Image placement",[weak]{if(const auto self=weak.lock()){self->_buttonImagePlacement=(self->_buttonImagePlacement+1)%4;self->applyButtonConfiguration();}});
        row("button-symbol","Symbol configuration",[weak]{if(const auto self=weak.lock()){self->_buttonSymbol=(self->_buttonSymbol+1)%3;self->applyButtonConfiguration();}});
        row("button-padding","Content spacing",[weak]{if(const auto self=weak.lock()){self->_buttonPadding=(self->_buttonPadding+1)%3;self->applyButtonConfiguration();}});
        toggle("button-activity","Activity indicator",false,[weak](bool value){if(const auto self=weak.lock()){self->_buttonActivity=value;self->applyButtonConfiguration();}});
        toggle("button-custom","Custom UIView label",false,[weak](bool value){if(const auto self=weak.lock()){self->_buttonCustom=value;self->configureButtonContent();self->applyButtonConfiguration();}});
        section("Colors and updates");
        row("button-foreground","Foreground",[weak]{if(const auto self=weak.lock()){self->_buttonForeground=(self->_buttonForeground+1)%4;self->applyButtonConfiguration();}});
        row("button-background","Background",[weak]{if(const auto self=weak.lock()){self->_buttonBackground=(self->_buttonBackground+1)%4;self->applyButtonConfiguration();}});
        toggle("button-update-handler","State update handler",false,[weak](bool value){if(const auto self=weak.lock()){
            self->_buttonHandler=value;
            if(value)self->_button->setConfigurationUpdateHandler([weak](const std::shared_ptr<UIButton>& button){
                if(const auto self=weak.lock()) {++self->_configurationUpdates;auto configuration=self->buttonConfiguration();
                    configuration.setTitle(button->isHighlighted()?"Pressed":button->isSelected()?"Selected":"Continue");
                    button->setConfiguration(configuration);self->refresh();}
            });else self->_button->setConfigurationUpdateHandler(nullptr);self->refresh();
        }});
        toggle("button-auto-updates","Automatic updates",true,[weak](bool value){if(const auto self=weak.lock()){self->_button->setAutomaticallyUpdatesConfiguration(value);self->refresh();}});
        row("button-update","Request configuration update",[weak]{if(const auto self=weak.lock()){self->_button->setNeedsUpdateConfiguration();self->refresh();}});
        text("The optional state handler changes the title to Pressed or Selected. Toggle on activation changes selection before the primary action. Custom content keeps the selected style's background and feedback.");
        section("Pointer");
        toggle("button-pointer","Pointer interaction",false,[weak](bool value){if(const auto self=weak.lock()){self->_button->setPointerInteractionEnabled(value);self->refresh();}});
        row("button-pointer-style","Pointer style",[weak]{if(const auto self=weak.lock()){self->_buttonPointerStyle=(self->_buttonPointerStyle+1)%5;self->configureButtonPointer();self->refresh();}});
        text("Use a mouse or trackpad to try the default highlight, custom hover, beam, hidden or system pointer. Setting a custom provider enables pointer interaction.");
        section("Menu");
        toggle("button-menu","Attach menu",false,[weak](bool value){if(const auto self=weak.lock()){self->_buttonMenu=value;self->configureButtonMenu();self->refresh();}});
        toggle("button-primary-menu","Menu is primary action",false,[weak](bool value){if(const auto self=weak.lock()){self->_button->setShowsMenuAsPrimaryAction(value);self->refresh();}});
        text("Attach a menu and hold the preview button, or enable Menu is primary action to open it with a tap. The menu includes a selected, disabled, destructive and nested action.");
        backgroundSetting();eventSection();
    }

    std::shared_ptr<UIAction> menuAction(std::string title, const char* symbol,
                                         UIMenuElementAttributes attributes = UIMenuElementAttributes::none) {
        const auto weak = weak_from_base<ControlsView>();
        auto action = std::make_shared<UIAction>(std::move(title), UIActionIdentifier{}, [weak](const UIAction& item) {
            if (const auto self = weak.lock()) {
                ++self->_menuActionCount;
                self->_menuLastAction = item.title();
                self->refresh();
            }
        });
        if (_menuIcons) action->setImage(UIImage::systemImageNamed(symbol));
        action->setAttributes(attributes);
        return action;
    }

    UIMenu::Children menuActions() {
        return {menuAction("Copy", "doc.on.doc"), menuAction("Share", "square.and.arrow.up"),
                menuAction("Rename", "pencil"), menuAction("Duplicate", "plus.square.on.square"),
                menuAction("Move", "folder")};
    }

    UIMenu::Children menuPresetActions() {
        switch (_menuPreset) {
            case MenuPreset::states: {
                auto selected = menuAction("Favorite", "star");
                selected->setState(UIMenuElementState::on);
                auto mixed = menuAction("Mixed selection", "checklist");
                mixed->setState(UIMenuElementState::mixed);
                return {menuAction("Copy", "doc.on.doc"), selected, mixed,
                        menuAction("Unavailable", "lock", UIMenuElementAttributes::disabled),
                        menuAction("Hidden action", "eye.slash", UIMenuElementAttributes::hidden),
                        menuAction("Delete", "trash", UIMenuElementAttributes::destructive)};
            }
            case MenuPreset::groups: {
                auto share = menuAction("Share", "square.and.arrow.up");
                share->setSubtitle("Send a link");
                auto newest = menuAction("Newest first", "arrow.down");
                newest->setState(UIMenuElementState::on);
                auto sort = UIMenu::menuWithTitle("Sort by",
                    _menuIcons ? UIImage::systemImageNamed("list.bullet") : nullptr, {},
                    UIMenuOptions::singleSelection, {newest, menuAction("Oldest first", "arrow.up")});
                auto tools = UIMenu::menuWithTitle("Tools", nullptr, {}, UIMenuOptions::displayInline,
                    {menuAction("Duplicate", "plus.square.on.square"), sort});
                return {share, tools, menuAction("Move", "folder")};
            }
            case MenuPreset::deferred: {
                auto provider = [weak = weak_from_base<ControlsView>()](UIDeferredMenuElement::Completion completion) {
                    if (const auto self = weak.lock()) {
                        self->_menuLastAction = "Requested deferred actions";
                        self->refresh();
                    }
                    DispatchQueue::main()->asyncAfter(1.5, [weak, completion = std::move(completion)] {
                        const auto self = weak.lock();
                        if (!self) { completion({}); return; }
                        completion({self->menuAction("Recent document", "clock"),
                                    self->menuAction("Browse documents", "folder")});
                    });
                };
                auto deferred = _menuReload ? UIDeferredMenuElement::elementWithUncachedProvider(provider)
                                            : UIDeferredMenuElement::elementWithProvider(provider);
                return {menuAction("New document", "doc.badge.plus"), deferred};
            }
            case MenuPreset::longList: {
                UIMenu::Children actions;
                for (int i = 1; i <= 30; ++i) actions.push_back(menuAction("Document " + std::to_string(i), "doc"));
                return actions;
            }
            default:
                return menuActions();
        }
    }

    void configureMenuPreview() {
        auto actions = menuPresetActions();
        if (_menuKeepPresented) {
            const auto leaf = std::ranges::find_if(actions, [](const auto& action) {
                return std::dynamic_pointer_cast<UIAction>(action) != nullptr;
            });
            if (leaf != actions.end()) {
                auto action = std::static_pointer_cast<UIAction>(*leaf);
                action->setAttributes(action->attributes() | UIMenuElementAttributes::keepsMenuPresented);
            }
        }
        auto options = _menuSingleSelection ? UIMenuOptions::singleSelection : UIMenuOptions::none;
        if (_menuPreset == MenuPreset::palette) options |= UIMenuOptions::displayAsPalette;
        auto menu = UIMenu::menuWithTitle(_menuHeading ? "Document actions" : "", nullptr, {}, options, std::move(actions));
        menu->setPreferredElementSize(menuSizes[_menuSize]);
        _button->setPreferredMenuElementOrder(menuOrders[_menuOrder]);
        _button->setMenu(std::move(menu));
        refresh();
    }

    void buildMenu() {
        auto configuration = UIButtonConfiguration::glassButtonConfiguration();
        configuration.setTitle("Open Menu");
        configuration.setImage(UIImage::systemImageNamed("ellipsis"));
        configuration.setIndicator(UIButtonConfigurationIndicator::none);
        _button = UIButton::buttonWithConfiguration(configuration);
        _button->setShowsMenuAsPrimaryAction(true);
        preview(_button);
        const auto weak = weak_from_base<ControlsView>();
        _button->addAction(UIAction("Menu opened", [weak] {
            if (const auto self = weak.lock()) {
                ++self->_menuOpenCount;
                self->refresh();
            }
        }), UIControlEvent::menuActionTriggered);
        section("Menu content");
        row("menu-preset", "Preset", [weak] {
            if (const auto self = weak.lock()) {
                self->_menuPreset = MenuPreset((std::size_t(self->_menuPreset) + 1) % menuPresetNames.size());
                self->configureMenuPreview();
            }
        });
        row("menu-size", "Element size", [weak] {
            if (const auto self = weak.lock()) {
                self->_menuSize = (self->_menuSize + 1) % menuSizes.size();
                self->configureMenuPreview();
            }
        });
        toggle("menu-icons", "Action icons", true, [weak](bool value) {
            if (const auto self = weak.lock()) { self->_menuIcons = value; self->configureMenuPreview(); }
        });
        toggle("menu-heading", "Menu heading", false, [weak](bool value) {
            if (const auto self = weak.lock()) { self->_menuHeading = value; self->configureMenuPreview(); }
        });
        section("Interaction");
        toggle("menu-primary", "Tap to open", true, [weak](bool value) {
            if (const auto self = weak.lock()) {
                self->_button->setShowsMenuAsPrimaryAction(value);
                self->_button->setText(value ? "Open Menu" : "Hold for Menu");
                self->refresh();
            }
        });
        toggle("menu-selection", "Single selection", false, [weak](bool value) {
            if (const auto self = weak.lock()) { self->_menuSingleSelection = value; self->configureMenuPreview(); }
        });
        toggle("menu-keep", "Keep first action open", false, [weak](bool value) {
            if (const auto self = weak.lock()) { self->_menuKeepPresented = value; self->configureMenuPreview(); }
        });
        toggle("menu-reload", "Reload deferred items", false, [weak](bool value) {
            if (const auto self = weak.lock()) { self->_menuReload = value; self->configureMenuPreview(); }
        });
        row("menu-order", "Element order", [weak] {
            if (const auto self = weak.lock()) {
                self->_menuOrder = (self->_menuOrder + 1) % menuOrders.size();
                self->_button->setPreferredMenuElementOrder(menuOrders[self->_menuOrder]);
                self->refresh();
            }
        });
        section("Appearance");
        backgroundSetting();
        section("Session");
        row("menu-reset", "Clear event counts", [weak] {
            if (const auto self = weak.lock()) {
                self->_menuOpenCount = self->_menuActionCount = 0;
                self->_menuLastAction = "None yet";
                self->refresh();
            }
        });
        configureMenuPreview();
    }

    void backgroundSetting() {
        const auto weak=weak_from_base<ControlsView>();
        row("background","Preview background",[weak]{if(const auto self=weak.lock()){
            self->_background=(self->_background+1)%4;
            self->_preview->setBackgroundColor(self->_background==0?UIColor::secondarySystemGroupedBackground:self->_background==1?UIColor::white:self->_background==2?UIColor::black:UIColor(209,71,61));self->refresh();
        }});
    }
    void refresh() {
        if(_page==Page::catalog)return;
        if(_slider) {
            const auto value=number(_slider->value());_preview->setValue("Value "+value+"   ·   "+number(_slider->minimumValue())+" … "+number(_slider->maximumValue()));
            _rows["value"]->setValue(value+" ›");_rows["range"]->setValue(std::array{"0 … 1","−1 … 1","0 … 100"}[_range]);
            _rows["style"]->setValue(_slider->sliderStyle()==UISliderStyle::defaultStyle?"Default":"Thumbless");
            _rows["minimum-tint"]->setValue(tintName(_minimumTint));_rows["maximum-tint"]->setValue(tintName(_maximumTint));
            _rows["ticks"]->setValue(std::array{"Off","5 ticks","11 ticks"}[_ticks]);
        }else if(_switch) {
            _preview->setValue(std::string(_switch->isOn()?"On":"Off")+"   ·   "+(_switch->isEnabled()?"Enabled":"Disabled")+"   ·   Sliding");
            if(_toggles["on"]->isOn()!=_switch->isOn())_toggles["on"]->setOn(_switch->isOn());
            _rows["on-tint"]->setValue(tintName(_switchTint));
            _rows["style"]->setValue(std::array{"Automatic","Checkbox","Sliding"}[int(_switch->preferredStyle())]);
        }else if(_page == Page::menu) {
            _preview->setValue("Last: " + _menuLastAction + "\n" + std::to_string(_menuOpenCount) +
                               " openings · " + std::to_string(_menuActionCount) + " actions");
            _rows["menu-preset"]->setValue(menuPresetNames[std::size_t(_menuPreset)]);
            _rows["menu-size"]->setValue(menuSizeNames[_menuSize]);
            _rows["menu-order"]->setValue(menuOrderNames[_menuOrder]);
        }else if(_button) {
            _preview->setValue(std::string(_button->isSelected()?"Selected":"Unselected")+"   ·   "+std::to_string(_buttonActions)+" activations   ·   "+std::to_string(_configurationUpdates)+" updates");
            _rows["button-style"]->setValue(buttonStyleName(_buttonStyle));_rows["button-size"]->setValue(std::array{"Medium","Mini","Small","Large"}[_buttonSize]);
            _rows["button-corners"]->setValue(std::array{"Fixed","Dynamic","Small","Medium","Large","Capsule"}[_buttonCorner]);
            _rows["button-role"]->setValue(std::array{"Normal","Primary","Cancel","Destructive"}[_buttonRole]);
            _rows["button-image-placement"]->setValue(std::array{"Leading","Trailing","Top","Bottom"}[_buttonImagePlacement]);
            _rows["button-title"]->setValue(std::array{"Continue","Long title","Attributed"}[_buttonTitle]);
            _rows["button-title-alignment"]->setValue(std::array{"Automatic","Leading","Center","Trailing"}[_buttonTitleAlignment]);
            _rows["button-symbol"]->setValue(std::array{"Default","14pt regular","28pt bold"}[_buttonSymbol]);
            _rows["button-pointer-style"]->setValue(std::array{"Default","Hover with shadow","Vertical beam","Hidden","System"}[_buttonPointerStyle]);
            if(_toggles["button-pointer"]->isOn()!=_button->isPointerInteractionEnabled())_toggles["button-pointer"]->setOn(_button->isPointerInteractionEnabled());
            _rows["button-padding"]->setValue(std::array{"Default","Compact","Spacious"}[_buttonPadding]);
            _rows["button-foreground"]->setValue(tintName(_buttonForeground));_rows["button-background"]->setValue(tintName(_buttonBackground));
            if(_toggles["button-selected"]->isOn()!=_button->isSelected())_toggles["button-selected"]->setOn(_button->isSelected());
        }
        if(_rows.contains("thumb-tint"))_rows["thumb-tint"]->setValue(tintName(_thumbTint));_rows["background"]->setValue(std::array{"System","White","Black","Coral"}[_background]);
        if(_events)_events->setText("Last: "+_lastEvent+"\nvalueChanged: "+std::to_string(_counts[0])+"   touchDown: "+std::to_string(_counts[1])+"\nUp inside: "+std::to_string(_counts[2])+"   Up outside: "+std::to_string(_counts[3])+"   Cancel: "+std::to_string(_counts[4]));
    }
};
}
SystemControlsDemoViewController::SystemControlsDemoViewController(Page page):_page(page) {
    switch (page) {
        case Page::catalog: setTitle("System UI elements"); break;
        case Page::slider: setTitle("Slider"); break;
        case Page::switchControl: setTitle("Switch"); break;
        case Page::button: setTitle("Button"); break;
        case Page::menu: setTitle("Menu"); break;
        case Page::presentation: setTitle("Presentation"); break;
    }
    navigationItem()->setLargeTitleDisplayMode(UINavigationItemLargeTitleDisplayMode::always);
}
void SystemControlsDemoViewController::loadView() {
    const auto weak=weak_from_base<SystemControlsDemoViewController>();
    setView(new_shared<ControlsView>(_page, [weak](Page page) {
        if (const auto self = weak.lock())
            if (const auto nav = self->navigationController())
                nav->pushViewController(page == Page::presentation ? makePresentationDemo() :
                    new_shared<SystemControlsDemoViewController>(page), true);
    }));
}
std::shared_ptr<UIControl> SystemControlsDemoViewController::action(const std::string& id){loadViewIfNeeded();return std::static_pointer_cast<ControlsView>(view())->action(id);}
std::shared_ptr<UISlider> SystemControlsDemoViewController::slider(){loadViewIfNeeded();return std::static_pointer_cast<ControlsView>(view())->slider();}
std::shared_ptr<UISwitch> SystemControlsDemoViewController::switchControl(){loadViewIfNeeded();return std::static_pointer_cast<ControlsView>(view())->switchControl();}
std::shared_ptr<UIButton> SystemControlsDemoViewController::button(){loadViewIfNeeded();return std::static_pointer_cast<ControlsView>(view())->button();}
