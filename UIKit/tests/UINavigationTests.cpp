#include <UIKit.h>
#include <UIApplication.h>
#include <UIWindow.h>
#include <UIEvent.h>
#include <UITouch.h>
#include <SkiaCtx.h>
#include "UINavigationBarInternal.hpp"
#include "NavigationBarMotion.hpp"
#include "PresentationViewAccess.hpp"
#include "UIScrollPocket.hpp"
#include "ViewControllerContainerAccess.hpp"
#ifdef __APPLE__
#include "platforms/apple/AppleSystemFont.hpp"
#endif
#include "include/core/SkSurface.h"
#include "include/core/SkBitmap.h"
#ifdef __APPLE__
#include "include/ports/SkFontMgr_mac_ct.h"
#endif
#include <iostream>
#include <fstream>
#include <cmath>
#include <stdexcept>
#include <filesystem>
#include <chrono>
#include <thread>
using namespace NXKit;
namespace NXKit {
void renderApplicationFrame();
bool UIApplicationDelegate::applicationDidFinishLaunchingWithOptions(UIApplication*,std::map<std::string,std::any>){return true;}
class UIGestureRecognizerTestHarness {
public:
static auto begin(const std::shared_ptr<UIWindow>& window,NXPoint point) {
    static unsigned long id=9100;auto touch=new_shared<UITouch>(++id,point,Timer());auto event=new_shared<UIEvent>();event->_allTouches.insert(touch);touch->_window=window;
    touch->_phase=UITouchPhase::began;window->sendEvent(event);return std::pair{touch,event};
}
static void send(const std::shared_ptr<UIWindow>& window,const std::shared_ptr<UITouch>& touch,const std::shared_ptr<UIEvent>& event,UITouchPhase phase,NXPoint point) {
    touch->updateAbsoluteLocation(point);touch->_timestamp=Timer(80);touch->_phase=phase;window->sendEvent(event);
}
static void sendAt(const std::shared_ptr<UIWindow>& window,const std::shared_ptr<UITouch>& touch,const std::shared_ptr<UIEvent>& event,UITouchPhase phase,NXPoint point,Timer origin,int milliseconds) {
    touch->updateAbsoluteLocation(point);const auto us=origin.startTime.tv_usec+milliseconds*1000L;origin.startTime.tv_sec+=us/1000000;origin.startTime.tv_usec=us%1000000;
    touch->_timestamp=origin;touch->_phase=phase;window->sendEvent(event);
}
static void touch(const std::shared_ptr<UIWindow>& window) {
    auto touch=new_shared<UITouch>(9001,NXPoint{200,400},Timer());auto event=new_shared<UIEvent>();event->_allTouches.insert(touch);touch->_window=window;
    touch->_phase=UITouchPhase::began;window->sendEvent(event);touch->_phase=UITouchPhase::ended;window->sendEvent(event);
}
};
class UIScrollViewPhysicsTestHarness {public:static void advance(const std::shared_ptr<UIScrollView>& scroll,double time){if(const auto timer=scroll->_timerAnimation)timer->advanceTo(time);}
static void settle(const std::shared_ptr<UIScrollView>& scroll){if(const auto timer=scroll->_timerAnimation)timer->advanceTo(8);}};
class GlassInteractionTestHarness {public:static void advance(const std::shared_ptr<BackdropEffectView>& view,double seconds){view->_advanceInteraction(seconds);}};
class DispatchQueueTestHarness {public:static void pump(){DispatchQueue::main()->performAll();}};
}
namespace {
int failures=0;std::string operation="launch";std::vector<std::pair<std::string,std::string>> events;
void log(std::string event){events.push_back({operation,std::move(event)});}
void expect(bool value,const char* message){if(!value){++failures;std::cerr<<"FAIL: "<<message<<'\n';}}
template<class F>bool rejects(F action){try{action();return false;}catch(const std::invalid_argument&){return true;}catch(const std::logic_error&){return true;}}
class Context final:public SkiaCtx {
public:
    NXKit::NXSize size{402,874};bool dark=false;float density=3;int requestedFrameRate=0;
    UIEdgeInsets deviceInsets{62,0,34,0};
    std::array<NXFloat,4> deviceCorners{62,54,46,38};
    Context(){
#ifdef __APPLE__
        fontMgr=SkFontMgr_New_CoreText(nullptr);
#endif
    }
#ifdef __APPLE__
    sk_sp<SkTypeface> getDefaultTypeface(const SkFontStyle& style=SkFontStyle(),NXFloat size=17)const override{return Internal::appleSystemTypeface(style,size);}
#endif
    NXKit::NXSize getSize()override{return size;}
    float getScaleFactor()override{return density;}
    std::array<NXFloat,4> windowCornerRadii()override{return deviceCorners;}
    UIEdgeInsets deviceSafeAreaInsets()override{return deviceInsets;}
    UIUserInterfaceStyle getThemeMode()override{return dark?UIUserInterfaceStyle::dark:UIUserInterfaceStyle::light;}
    sk_sp<SkSurface> getBackbufferSurface()override{return nullptr;}
    void swapBuffers()override{}void sleepForNextFrame()override{}
    void setTargetFrameRate(int rate) override {requestedFrameRate=rate;SkiaCtx::setTargetFrameRate(rate);}
    bool platformRunLoop(std::function<bool()>)override{return false;}
protected:
    skgpu::graphite::Context* graphiteContext()override{return nullptr;}
    skgpu::graphite::Recorder* graphiteRecorder()override{return nullptr;}
};
class Screen final:public UIViewController {
public:
    int loads=0,appearances=0,disappearances=0;std::function<void()> onDisappear;
    explicit Screen(std::string name){setTitle(std::move(name));}
    void loadView()override{++loads;log(title()+".load");auto root=new_shared<UIView>();root->setBackgroundColor(UIColor::systemGroupedBackground);setView(root);}
    void viewWillAppear(bool)override{expect(viewIsLoaded(),"incoming view loads before appearance");log(title()+".willAppear");}
    void viewDidAppear(bool)override{++appearances;log(title()+".didAppear");}
    void viewWillDisappear(bool)override{log(title()+".willDisappear");const auto callback=onDisappear;if(callback)callback();}
    void viewDidDisappear(bool)override{++disappearances;log(title()+".didDisappear");}
};
class Delegate final:public UINavigationControllerDelegate {
    void navigationControllerWillShow(const std::shared_ptr<UINavigationController>&,const std::shared_ptr<UIViewController>& screen,bool)override{log("willShow:"+screen->title());}
    void navigationControllerDidShow(const std::shared_ptr<UINavigationController>&,const std::shared_ptr<UIViewController>& screen,bool)override{log("didShow:"+screen->title());}
};
class BarDelegate final:public UINavigationBarDelegate {
public:bool veto=false;
    bool navigationBarShouldPushItem(const std::shared_ptr<UINavigationBar>&,const std::shared_ptr<UINavigationItem>&)override{log("bar.shouldPush");return !veto;}
    void navigationBarDidPushItem(const std::shared_ptr<UINavigationBar>&,const std::shared_ptr<UINavigationItem>&)override{log("bar.didPush");}
    bool navigationBarShouldPopItem(const std::shared_ptr<UINavigationBar>&,const std::shared_ptr<UINavigationItem>&)override{log("bar.shouldPop");return !veto;}
    void navigationBarDidPopItem(const std::shared_ptr<UINavigationBar>&,const std::shared_ptr<UINavigationItem>&)override{log("bar.didPop");}
};
// These are synchronous layout/trait controls, not wall-clock pacing tests.
void frame(){for(int i=0;i<5;++i){DispatchQueueTestHarness::pump();renderApplicationFrame();DispatchQueueTestHarness::pump();}}
void settle(){for(int i=0;i<12;++i){UIView::completePendingAnimations();DispatchQueueTestHarness::pump();}}
void rect(std::ostream& out,NXRect r){out<<'['<<r.minX()<<','<<r.minY()<<','<<r.width()<<','<<r.height()<<']';}
void snapshot(const std::shared_ptr<UIWindow>& window,const std::string& path,int scale) {
    window->drawAndLayoutTreeIfNeeded();auto surface=SkSurfaces::Raster(SkImageInfo::MakeN32Premul(402*scale,874*scale));surface->getCanvas()->scale(scale,scale);surface->getCanvas()->clear(SK_ColorWHITE);window->layer()->skiaRender(surface->getCanvas());
    SkBitmap bitmap;bitmap.allocN32Pixels(402*scale,874*scale);surface->readPixels(bitmap,0,0);
    std::ofstream out(path,std::ios::binary);out<<"P6\n"<<bitmap.width()<<' '<<bitmap.height()<<"\n255\n";
    for(int y=0;y<bitmap.height();++y)for(int x=0;x<bitmap.width();++x){const auto c=bitmap.getColor(x,y);const char bytes[]={char(SkColorGetR(c)),char(SkColorGetG(c)),char(SkColorGetB(c))};out.write(bytes,3);}
}
auto groupingItems(const std::string& name) {
    auto image=[](const char* symbol,const char* id){auto item=std::make_shared<UIBarButtonItem>(UIImage::systemImageNamed(symbol,20,400,3),UIBarButtonItemStyle::plain);item->setIdentifier(id);return item;};
    auto a=image("plus","a"),b=image("ellipsis","b"),c=image("trash","c");
    if(name=="single")return std::vector{a};
    if(name=="tinted")a->setTintColor(UIColor::systemPink);
    if(name=="prominent"||name=="both-prominent")a->setStyle(UIBarButtonItemStyle::prominent);
    if(name=="both-prominent")b->setStyle(UIBarButtonItemStyle::prominent);
    if(name=="text-pair"||name=="text-image"){a=std::make_shared<UIBarButtonItem>("Edit",UIBarButtonItemStyle::plain);a->setIdentifier("a");}
    if(name=="text-pair"){b=std::make_shared<UIBarButtonItem>("Save",UIBarButtonItemStyle::plain);b->setIdentifier("b");}
    if(name.starts_with("fixed-"))return std::vector{a,UIBarButtonItem::fixedSpaceItemOfWidth(std::stof(name.substr(6))),b};
    if(name=="flexible")return std::vector{a,std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::flexibleSpace),b};
    if(name=="unshared")a->setSharesBackground(false);
    if(name=="hidden")a->setHidesSharedBackground(true);
    if(name=="disabled")a->setEnabled(false);
    if(name=="custom"){auto custom=new_shared<UIButton>();custom->setText("Menu");custom->setFrame({0,0,60,32});a=std::make_shared<UIBarButtonItem>(custom);a->setIdentifier("a");}
    if(name=="three")return std::vector{a,b,c};
    if(name=="middle-prominent"){b->setStyle(UIBarButtonItemStyle::prominent);return std::vector{a,b,c};}
    if(name=="middle-hidden"){b->setHidesSharedBackground(true);return std::vector{a,b,c};}
    if(name=="done"){a=std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::done);a->setIdentifier("a");}
    return std::vector{a,b};
}
void grouping(const std::shared_ptr<UIWindow>& window,const std::shared_ptr<Context>& ctx,const char* reportPath,const char* pictures) {
    auto root=new_shared<UIViewController>();root->setTitle("Groups");root->view()->setBackgroundColor(UIColor::systemGroupedBackground);
    auto nav=new_shared<UINavigationController>(root);ctx->size={402,874};ctx->density=3;window->setRootViewController(nav);window->makeKeyAndVisible();frame();
    UIGestureRecognizerTestHarness::touch(window);settle();
    auto bar=nav->navigationBar();auto& state=Internal::NavigationBarAccess::state(*bar);
    std::ofstream out;if(reportPath)out.open(reportPath);if(out)out<<"{\"states\":[";bool comma=false;
    auto capture=[&](const std::string& name){
        if(!out)return;if(comma)out<<',';comma=true;out<<"{\"name\":\""<<name<<"\",\"groups\":[";bool delimiter=false;
        for(const auto* side:{&state.left,&state.right})for(const auto& group:side->groups)if(!group.view->isHidden()) {
            if(delimiter)out<<',';delimiter=true;out<<"{\"frame\":";rect(out,group.view->frame());out<<",\"material\":"<<(!group.hiddenBackground?"true":"false")<<",\"items\":[";bool d=false;
            for(const auto& entry:group.buttons){if(d)out<<',';d=true;out<<'"'<<entry->item->identifier().value_or("back")<<'"';}out<<"]}";
        }
        out<<"],\"title\":";rect(out,state.title->frame());out<<"}";
    };
    const std::vector<std::string> names={"single","pair","tinted","prominent","both-prominent","text-pair","text-image","fixed-0","fixed-12","fixed-30","flexible","unshared","hidden","disabled","custom","three","middle-prominent","middle-hidden","done"};
    for(bool left:{false,true})for(bool dark:{false,true})for(const auto& name:names) {
        ctx->dark=dark;frame();auto items=groupingItems(name);root->navigationItem()->setLeftBarButtonItems(left?items:std::vector<std::shared_ptr<UIBarButtonItem>>{});root->navigationItem()->setRightBarButtonItems(left?std::vector<std::shared_ptr<UIBarButtonItem>>{}:items);frame();
        auto& side=left?state.left:state.right;const auto label=std::string(left?"left-":"right-")+(dark?"dark-":"light-")+name;
        size_t expected=1;
        if(name=="prominent"||name=="both-prominent"||name=="text-pair"||name=="text-image"||name.starts_with("fixed-")||name=="flexible"||name=="unshared"||name=="hidden"||name=="done")expected=2;
        if(name=="middle-prominent"||name=="middle-hidden")expected=3;
        expect(side.groups.size()==expected,"native image/text/prominent/space grouping rules");
        expect(side.backgrounds.size()==expected-(name=="hidden"||name=="middle-hidden"?1:0),"hidesSharedBackground removes only that item's glass material");
        for(const auto& group:side.groups)for(const auto& entry:group.buttons)expect(entry->control->superview().lock()==group.view,"item content is owned by its actual glass capsule");
        settle();frame();capture(label);if(pictures&&!left)snapshot(window,std::string(pictures)+"/"+label+".ppm",3);
        const auto buttons=side.buttons;
        for(const auto& entry:buttons)if(!entry->spacer&&entry->item->isEnabled()) {
            int actions=0;const auto previous=entry->item->primaryAction();entry->item->setPrimaryAction(UIAction(entry->item->title(),[&]{++actions;}));frame();
            if(const auto custom=std::dynamic_pointer_cast<UIControl>(entry->custom))custom->primaryAction=UIAction("Custom",[&]{++actions;});
            const auto point=entry->control->convertToView({entry->width*.5f,22},window);auto [touch,event]=UIGestureRecognizerTestHarness::begin(window,point);
            UIGestureRecognizerTestHarness::send(window,touch,event,UITouchPhase::moved,point+NXKit::NXPoint{-6,4});
            size_t moving=0;for(const auto& glass:side.backgrounds){GlassInteractionTestHarness::advance(glass,.15);moving+=!glass->interactionTransform().isIdentity();}
            expect(moving==(entry->item->hidesSharedBackground()?0:1),"each enabled item moves exactly its own material group");
            UIGestureRecognizerTestHarness::send(window,touch,event,UITouchPhase::ended,point);expect(actions==1,"group interaction delivers exactly one action");
            for(const auto& glass:side.backgrounds)GlassInteractionTestHarness::advance(glass,2);
            entry->item->setPrimaryAction(previous);
            if(const auto custom=std::dynamic_pointer_cast<UIControl>(entry->custom))custom->primaryAction.reset();
        }
    }
    root->navigationItem()->setLeftBarButtonItems({});root->navigationItem()->setRightBarButtonItems(groupingItems("pair"));frame();
    const std::vector<std::string> transitions={"single","pair","prominent","fixed-0","pair","three","middle-prominent","pair","text-pair","pair"};
    if(out)out<<"],\"motions\":[";comma=false;
    for(const auto& name:transitions)for(bool pop:{false,true}) {
        if(!pop){auto child=new_shared<UIViewController>();child->setTitle("Detail");child->navigationItem()->setRightBarButtonItems(groupingItems(name));nav->pushViewController(child,true);}else nav->popViewController(true);
        expect(!state.right.groups.empty(),"push/pop retains live glass carriers");
        for(const auto& group:state.right.groups)for(const auto& entry:group.buttons)expect(entry->control->superview().lock()==group.view,"transitioning icon and glass share a hierarchy");
        if(out){if(comma)out<<',';comma=true;out<<"{\"operation\":\""<<(pop?"pop-":"push-")<<name<<"\",\"frames\":[";}
        const auto origin=Timer();
        for(int sample=0;sample<=120;++sample) {
            auto now=origin;const long us=now.startTime.tv_usec+sample*1000000/120;now.startTime.tv_sec+=us/1000000;now.startTime.tv_usec=us%1000000;
            if(out){if(sample)out<<',';out<<"{\"t\":"<<sample/120.0<<",\"groups\":[";}
            bool d=false;
            for(const auto* side:{&state.left,&state.right})for(const auto& group:side->groups) {
                group.view->layer()->animateAt(now);const auto p=group.view->layer()->presentationOrSelf();const auto size=p->bounds().size;const auto pos=p->position();
                if(out&&p->opacity()>.001f){if(d)out<<',';d=true;auto shown=NXRect{-size.width*.5f,-size.height*.5f,size.width,size.height}.applying(p->transform());shown.origin+=pos;rect(out,shown);}
                for(const auto& entry:group.buttons){entry->control->layer()->animateAt(now);const auto ink=entry->control->layer()->presentationOrSelf();expect(ink->position().x>=-1&&ink->position().x<=size.width+1,"morphing item center remains inside its own glass capsule");}
            }
            if(out)out<<"]}";
        }
        if(out)out<<"]}";
        settle();frame();
        for(const auto& group:state.right.groups)expect(!group.view->layer()->presentation(),"group morphs finish without orphaned presentation layers");
    }
    // Retarget an in-flight standalone split into a join, and reorder the same
    // identifiers. No retiring completion may remove a newly active control.
    auto standalone=new_shared<UINavigationBar>(NXRect{0,0,402,54});root->view()->addSubview(standalone);auto item=std::make_shared<UINavigationItem>();item->setRightBarButtonItems(groupingItems("pair"));standalone->setItems({item});
    auto& live=Internal::NavigationBarAccess::state(*standalone);item->setRightBarButtonItems(groupingItems("fixed-0"),true);
    for(const auto& group:live.right.groups)group.view->layer()->animateAt(Timer(150));
    const auto kept=live.right.groups.back().view;
    auto visible=[](const auto& view){const auto p=view->layer()->presentationOrSelf();const auto size=p->bounds().size;auto rect=NXRect{-size.width*.5f,-size.height*.5f,size.width,size.height}.applying(p->transform());rect.origin+=p->position();return rect;};
    const auto beforeJoin=visible(kept);item->setRightBarButtonItems(groupingItems("pair"),true);
    kept->layer()->animateAt(Timer());const auto afterJoin=visible(kept);
    expect(std::abs(beforeJoin.width()-afterJoin.width())<.1f&&std::abs(beforeJoin.minX()-afterJoin.minX())<.1f,"interrupted morph retargets from the visible capsule, including its pulse transform");
    settle();frame();
    expect(live.right.groups.size()==1&&live.right.groups.front().view->superview().lock()!=nullptr,"interrupted split/join retains its active group");
    auto ids=item->rightBarButtonItems();const auto firstControl=live.right.buttons.front()->control;std::reverse(ids.begin(),ids.end());item->setRightBarButtonItems(ids,true);settle();
    expect(live.right.buttons.back()->control==firstControl,"identifier matching preserves item presentation across reorder");
    standalone->removeFromSuperview();
    auto markerHost=new_shared<UIView>(NXRect{0,0,36,44}),marker=new_shared<UIView>(NXRect{8,14,8,8});
    // Use fixed ink for the RGB centroid probe. Glass adjusts semantic reds.
    marker->setBackgroundColor(UIColor(255,0,0));markerHost->addSubview(marker);
    auto markerItem=std::make_shared<UIBarButtonItem>(markerHost);root->navigationItem()->setRightBarButtonItem(markerItem);frame();
    const auto glass=state.right.backgrounds.front();const auto control=state.right.buttons.front()->control;
    const auto contact=control->convertToView({18,22},window);auto [touch,event]=UIGestureRecognizerTestHarness::begin(window,contact);
    UIGestureRecognizerTestHarness::send(window,touch,event,UITouchPhase::moved,contact+NXKit::NXPoint{8,5});GlassInteractionTestHarness::advance(glass,.25);
    const auto local=marker->convertToView({4,4},glass);const auto expected=glass->convertToView(local.applying(glass->interactionTransform()),window);
    auto surface=SkSurfaces::Raster(SkImageInfo::MakeN32Premul(1206,2622));surface->getCanvas()->scale(3,3);surface->getCanvas()->clear(SK_ColorBLACK);window->drawAndLayoutTreeIfNeeded();window->layer()->skiaRender(surface->getCanvas());
    SkBitmap pixels;pixels.allocN32Pixels(1206,2622);surface->readPixels(pixels,0,0);double sumX=0,sumY=0,count=0;
    for(int y=186;y<348;++y)for(int x=900;x<1206;++x){const auto color=pixels.getColor(x,y);if(SkColorGetR(color)>200&&SkColorGetG(color)<100&&SkColorGetB(color)<100){sumX+=(x+.5)/3;sumY+=(y+.5)/3;++count;}}
    expect(count>50&&std::hypot(sumX/std::max(1.,count)-expected.x,sumY/std::max(1.,count)-expected.y)<.4,"rasterized item ink inherits the exact glass contact affine");
    UIGestureRecognizerTestHarness::send(window,touch,event,UITouchPhase::cancelled,contact);GlassInteractionTestHarness::advance(glass,2);
    if(out)out<<"]}\n";
    window->setRootViewController(nullptr);
}
void standalone(){
    operation="standalone";auto bar=new_shared<UINavigationBar>(NXRect{0,0,402,54});auto delegate=std::make_shared<BarDelegate>();bar->setDelegate(delegate);
    expect(!bar->topItem()&&!bar->backItem(),"empty standalone bar defaults");
    auto r=std::make_shared<UINavigationItem>("R"),d=std::make_shared<UINavigationItem>("D");
    bar->pushNavigationItem(r,false);bar->pushNavigationItem(d,false);delegate->veto=true;
    expect(bar->popNavigationItem(false)==d&&bar->items().size()==2,"a vetoed standalone pop returns the attempted item without removing it, like UIKit");
    delegate->veto=false;expect(bar->popNavigationItem(false)==d&&bar->popNavigationItem(false)==r&&bar->items().empty(),"standalone bars can pop their final item");
    const auto count=events.size();bar->setItems({r,d});expect(events.size()==count&&bar->backItem()==r,"setItems does not issue push/pop delegate notifications");
    expect(rejects([&]{bar->setItems({d,d});})&&bar->items().size()==2,"duplicate bar items reject atomically");
}
void opticalMotion(const std::shared_ptr<UIWindow>& window,const std::shared_ptr<Context>& ctx) {
    ctx->size={402,874};ctx->density=3;ctx->dark=true;
    auto root=new_shared<UIViewController>();root->view()->setBackgroundColor(UIColor::black);
    root->navigationItem()->setRightBarButtonItems(groupingItems("pair"));
    auto nav=new_shared<UINavigationController>(root);window->setRootViewController(nav);window->makeKeyAndVisible();frame();settle();UIGestureRecognizerTestHarness::touch(window);
    const auto bar=nav->navigationBar();auto& state=Internal::NavigationBarAccess::state(*bar);
    auto tick=[&](Timer start,double seconds) {
        const long us=start.startTime.tv_usec+long(seconds*1000000);start.startTime.tv_sec+=us/1000000;start.startTime.tv_usec=us%1000000;
        std::function<void(const std::shared_ptr<CALayer>&)> visit=[&](const auto& layer){const auto children=layer->sublayers();layer->animateAt(start);for(const auto& child:children)visit(child);};visit(window->layer());
    };
    auto render=[&] {
        auto surface=SkSurfaces::Raster(SkImageInfo::MakeN32Premul(1206,240));auto canvas=surface->getCanvas();canvas->clear(SK_ColorBLACK);canvas->scale(3,3);canvas->translate(0,12-bar->frame().minY());
        UITraitCollection::setCurrent(window->traitCollection());bar->layer()->presentationOrSelf()->skiaRender(canvas);
        SkBitmap result;result.allocN32Pixels(1206,240);surface->readPixels(result,0,0);return result;
    };
    const auto carrier=state.right.groups.front().view;
    int duringTail=0;auto target=new_shared<UIViewController>();auto targetItems=groupingItems("fixed-0");targetItems.front()->setPrimaryAction(UIAction("Add",[&]{++duringTail;}));target->navigationItem()->setRightBarButtonItems(targetItems);
    const auto start=Timer();nav->pushViewController(target,true);window->drawAndLayoutTreeIfNeeded();
    tick(start,.22);const auto pulse=carrier->layer()->presentationOrSelf();
    expect(pulse->bounds().height()*NXTransform3DGetAffineTransform(pulse->transform()).m22>50,"native split has a visible surface inflation before pinching apart");
    tick(start,.25);auto pixels=render();
    expect(SkColorGetR(pixels.getColor(333*3,34*3))<2,"two-item split has the native clear center gap by the quarter-second checkpoint");
    tick(start,1.0/3);pixels=render();
    expect(SkColorGetR(pixels.getColor(336*3,34*3))<2,"split neck has detached by the native one-third-second checkpoint");
    tick(start,.45);const auto tail=carrier->layer()->presentationOrSelf();
    expect(tail->bounds().height()*NXTransform3DGetAffineTransform(tail->transform()).m22<44,"surface spring undershoots before settling");
    tick(start,.65);DispatchQueueTestHarness::pump();const auto control=state.right.buttons.front()->control;const auto contact=control->convertToView({control->bounds().width()*.5f,22},window);
    auto [touch,event]=UIGestureRecognizerTestHarness::begin(window,contact);UIGestureRecognizerTestHarness::send(window,touch,event,UITouchPhase::ended,contact);
    expect(duringTail==1,"navigation controls accept routed input while the residual optical spring is still running");
    for(const auto& glass:state.right.backgrounds)GlassInteractionTestHarness::advance(glass,2);
    tick(start,1.05);pixels=render();
    expect(SkColorGetR(pixels.getColor(336*3,34*3))<2,"settled capsules have a clear gap after their SDF neck separates");
    expect(!carrier->layer()->presentation()&&carrier->transform().isIdentity(),"surface pulse finishes at its model geometry without leaving a transform");
    // A clear center gap alone is insufficient: a broad blend kernel can
    // still pull the facing contours outward without making a full bridge.
    const auto effect=state.glass->effect();auto unmerged=effect;unmerged.setSpacing(0);state.glass->setEffect(unmerged);const auto independent=render();state.glass->setEffect(effect);
    int maximumContourShift=0;
    for(int y=36;y<168;++y)for(const auto range:{std::pair{280*3,336*3},std::pair{336*3,392*3}}) {
        auto edges=[&](const SkBitmap& b){int first=range.second,last=range.first;for(int x=range.first;x<range.second;++x)if(SkColorGetR(b.getColor(x,y))>8){first=std::min(first,x);last=std::max(last,x);}return std::pair{first,last};};
        const auto a=edges(pixels),b=edges(independent);maximumContourShift=std::max({maximumContourShift,std::abs(a.first-b.first),std::abs(a.second-b.second)});
    }
    expect(maximumContourShift<=1,"resting navigation capsules keep their independent round silhouettes within one raster pixel");
    settle();
    nav->setViewControllers({root},false);root->navigationItem()->setRightBarButtonItems(groupingItems("three"));frame();settle();
    const auto threeCarrier=state.right.groups.front().view;
    auto splitThree=new_shared<UIViewController>();splitThree->navigationItem()->setRightBarButtonItems(groupingItems("fixed-0"));
    const auto threeStart=Timer();nav->pushViewController(splitThree,true);frame();tick(threeStart,.23);
    expect(state.right.groups.front().view==threeCarrier,"removing the visual-leading item retains the trailing array-first carrier");
    pixels=render();expect(SkColorGetR(pixels.getColor(336*3,34*3))>8,"three-item removal keeps a real SDF join while its new carrier separates");settle();
    nav->setViewControllers({root},false);root->navigationItem()->setRightBarButtonItems(groupingItems("three"));frame();settle();
    const auto retainedTextInk=state.right.buttons.front()->ink;
    auto textScreen=new_shared<UIViewController>();textScreen->navigationItem()->setRightBarButtonItems(groupingItems("text-pair"));
    const auto textStart=Timer();nav->pushViewController(textScreen,true);frame();tick(textStart,.05);
    expect(state.right.buttons.front()->ink==retainedTextInk&&retainedTextInk->layer()->presentationOrSelf()->opacity()>.99,"retained array-first image-to-text item updates immediately while the other group separates");
    tick(textStart,.18);const auto movedTextInk=std::dynamic_pointer_cast<Internal::NavigationInkLayer>(state.right.buttons.back()->ink->layer()->presentationOrSelf());
    expect(movedTextInk&&movedTextInk->blur()>2,"text entering the new glass carrier receives the soft reveal");settle();
    // An image update with the same identifier is immediate in native UIKit.
    nav->setViewControllers({root},false);root->navigationItem()->setRightBarButtonItems(groupingItems("single"));
    auto same=new_shared<UIViewController>();auto matched=groupingItems("single");matched.front()->setImage(UIImage::systemImageNamed("trash",20,400,3));same->navigationItem()->setRightBarButtonItems(matched);
    const auto oldInk=state.right.buttons.front()->ink;nav->pushViewController(same,true);
    expect(state.right.buttons.front()->ink==oldInk&&oldInk->alpha()==1&&!oldInk->layer()->presentation(),"matched identifiers replace their image immediately without an invented blur transition");settle();
    auto different=new_shared<UIViewController>();auto unmatched=groupingItems("single");unmatched.front()->setIdentifier("replacement");different->navigationItem()->setRightBarButtonItems(unmatched);
    const auto replacementStart=Timer();nav->pushViewController(different,true);window->drawAndLayoutTreeIfNeeded();tick(replacementStart,.18);
    const auto ink=std::dynamic_pointer_cast<Internal::NavigationInkLayer>(state.right.buttons.front()->ink->layer()->presentationOrSelf());
    expect(ink&&ink->blur()>2,"an unmatched replacement uses a soft foreground reveal");tick(replacementStart,1.05);
    expect(!state.right.buttons.front()->ink->layer()->presentation(),"replacement ink resolves sharply and releases its filter presentation");settle();
    // Retarget before the previous optical tail ends. Retired material cannot
    // remain in the next union or survive an immediate nonanimated update.
    auto item=bar->topItem();item->setRightBarButtonItems(groupingItems("fixed-0"),true);const auto joinStart=Timer();item->setRightBarButtonItems(groupingItems("pair"),true);
    expect(state.glass->contentView()->subviews().size()>state.right.groups.size()+state.left.groups.size(),"join keeps redundant material alive during absorption");
    tick(joinStart,.05);expect(state.glass->contentView()->subviews().size()==state.right.groups.size()+state.left.groups.size(),"native join absorbs its redundant glass within the first 50 ms");
    item->setRightBarButtonItems(groupingItems("single"),false);
    expect(state.glass->contentView()->subviews().size()==state.right.groups.size()+state.left.groups.size(),"retargeting removes superseded glass before the next union");settle();
    // Raster evidence for foreground-only filtering: a sibling marker remains
    // byte-identical while ink spreads beyond its original silhouette.
    auto host=new_shared<UIView>(NXRect{0,0,80,44});auto filter=new_shared<Internal::NavigationInkView>();filter->setFrame({0,0,80,44});host->addSubview(filter);
    auto mark=new_shared<UIView>(NXRect{20,12,4,20});mark->setBackgroundColor(UIColor::white);filter->addSubview(mark);
    auto sibling=new_shared<UIView>(NXRect{60,12,4,20});sibling->setBackgroundColor(UIColor::systemRed);host->addSubview(sibling);
    auto raster=[&]{auto s=SkSurfaces::Raster(SkImageInfo::MakeN32Premul(80,44));s->getCanvas()->clear(SK_ColorBLACK);host->layer()->skiaRender(s->getCanvas());SkBitmap b;b.allocN32Pixels(80,44);s->readPixels(b,0,0);return b;};
    const auto sharp=raster();Internal::navigationInkBlur(filter,3,0,.3);filter->layer()->animateAt(Timer());const auto soft=raster();
    expect(SkColorGetR(soft.getColor(18,22))>SkColorGetR(sharp.getColor(18,22))+10&&SkColorGetR(soft.getColor(22,22))<SkColorGetR(sharp.getColor(22,22))-30,"foreground blur spreads and softens actual raster ink");
    bool unchanged=true;for(int y=0;y<44;++y)for(int x=58;x<67;++x)unchanged&=sharp.getColor(x,y)==soft.getColor(x,y);
    expect(unchanged,"navigation ink blur does not filter its sibling content or backing material");
    // Native eight-layout cycle: supplementing an existing Back delays the
    // star until the Back surface has inflated; root entry has no such wait.
    auto screen=[&](bool star){auto value=new_shared<UIViewController>();value->setTitle(star?"Leading":"Shared");value->navigationItem()->setRightBarButtonItems(groupingItems("pair"));if(star){auto item=std::make_shared<UIBarButtonItem>(UIImage::systemImageNamed("star",20,400,3),UIBarButtonItemStyle::plain);item->setIdentifier("favorite");value->navigationItem()->setLeftItemsSupplementBackButton(true);value->navigationItem()->setLeftBarButtonItem(item);}return value;};
    auto source=screen(false),leading=screen(true);nav->setViewControllers({root,source},false);frame();settle();
    const auto oldTitleHost=state.titleInk;const auto retained=state.left.groups.front().view;
    const auto leadingStart=Timer();nav->pushViewController(leading,true);frame();const auto star=state.left.groups.back().view;
    tick(leadingStart,.1);
    expect(std::abs(NXTransform3DGetAffineTransform(star->layer()->presentationOrSelf()->transform()).m11)<.001f,
           "supplemental leading glass waits at zero size for the Back morph");
    expect(star->layer()->presentationOrSelf()->opacity()==1&&state.left.buttons.back()->ink->layer()->presentationOrSelf()->opacity()<.02,
           "leading birth keeps glass opaque and delays its ink separately");
    const auto incomingHost=leading->view()->superview().lock();const auto travel=NXTransform3DGetAffineTransform(incomingHost->layer()->presentationOrSelf()->transform()).tX;
    expect(!leading->view()->isActionDispatchAllowed(),"controller content rejects actions during its native transition interval");
    expect(travel>160&&travel<270,"native content spring covers roughly half the width in the first 100 ms");
    const auto titleTravel=NXTransform3DGetAffineTransform(state.titleInk->layer()->presentationOrSelf()->transform()).tX;
    expect(std::abs(titleTravel-travel)<4,"incoming title and content share their slide clock");
    expect(oldTitleHost->clipsToBounds()&&oldTitleHost->layer()->presentationOrSelf()->bounds().width()<340,"outgoing title is wiped by the incoming content boundary");
    tick(leadingStart,.22);const auto backPose=NXTransform3DGetAffineTransform(retained->layer()->presentationOrSelf()->transform());
    expect(backPose.m11>1.15f&&backPose.tX>3,"supplemental leading transition inflates Back about its leading top edge");
    const auto backBlur=std::dynamic_pointer_cast<Internal::NavigationInkLayer>(state.left.buttons.front()->ink->layer()->presentationOrSelf());
    expect(backBlur&&backBlur->blur()>5,"Back ink softens during the leading glass split");
    // A fading foreground material used to punch a black hole into Back.
    // Compare only material, with both glyphs hidden, at an interior overlap.
    auto noMaterialHole=[&](const std::shared_ptr<UIView>& glass) {
        std::vector<std::shared_ptr<UIView>> ink;
        std::function<void(const std::shared_ptr<UIView>&)> hide=[&](const auto& view){
            if(std::dynamic_pointer_cast<Internal::NavigationInkView>(view)&&!view->isHidden()){ink.push_back(view);view->setHidden(true);}
            for(const auto& child:view->subviews())hide(child);
        };hide(bar);
        const auto pose=glass->layer()->presentationOrSelf();
        const auto x=int(std::round(pose->position().x*3)),y=int(std::round((pose->position().y+12)*3));
        const auto overlapping=render();glass->setHidden(true);const auto backOnly=render();glass->setHidden(false);
        int loss=0;for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx)
            loss=std::max(loss,int(SkColorGetR(backOnly.getColor(x+dx,y+dy)))-int(SkColorGetR(overlapping.getColor(x+dx,y+dy))));
        for(const auto& view:ink)view->setHidden(false);
        expect(loss<=4,"overlapping leading material does not expose a dark hole through Back");
    };
    tick(leadingStart,.3);noMaterialHole(star);
    tick(leadingStart,.4);const auto starPose=star->layer()->presentationOrSelf();
    expect(starPose->position().x>70&&starPose->position().x<88&&NXTransform3DGetAffineTransform(starPose->transform()).m11>.6f,"leading glass travels from Back before reaching its final center");
    tick(leadingStart,.55);DispatchQueueTestHarness::pump();expect(!source->view()->window()&&!state.transitioning&&leading->view()->isActionDispatchAllowed(),"content completion and navigation actions resume at the native half-second boundary");
    const auto settledBack=std::dynamic_pointer_cast<Internal::NavigationInkLayer>(state.left.buttons.front()->ink->layer()->presentationOrSelf());
    expect(settledBack&&settledBack->blur()<.01,"Back ink is sharp when the content slide completes");
    tick(leadingStart,1.05);DispatchQueueTestHarness::pump();settle();
    const auto returnStart=Timer();nav->popViewController(true);frame();tick(returnStart,.2);
    expect(star->isDescendantOf(bar)&&NXTransform3DGetAffineTransform(star->layer()->presentationOrSelf()->transform()).m11>.3,
           "leading removal absorbs material over hundreds of milliseconds instead of the trailing fast merge");
    tick(returnStart,.25);noMaterialHole(star);
    tick(returnStart,.45);expect(std::abs(NXTransform3DGetAffineTransform(star->layer()->presentationOrSelf()->transform()).m11)<.001f,
                              "absorbed supplemental glass disappears geometrically");settle();
    auto unchangedScreen=screen(false);nav->pushViewController(unchangedScreen,true);frame();const auto unchangedStart=Timer();tick(unchangedStart,.22);
    expect(NXTransform3DGetAffineTransform(state.left.groups.front().view->layer()->presentationOrSelf()->transform()).isIdentity(),"unchanged automatic Back has no invented surface pulse");settle();
    root->navigationItem()->setLeftBarButtonItem(std::make_shared<UIBarButtonItem>(UIImage::systemImageNamed("chevron.left",20,600,3),UIBarButtonItemStyle::plain));
    nav->setViewControllers({root},false);auto rootLeading=screen(true);const auto entryStart=Timer();nav->pushViewController(rootLeading,true);frame();tick(entryStart,.2);
    expect(NXTransform3DGetAffineTransform(state.left.groups.back().view->layer()->presentationOrSelf()->transform()).m11>.6,
           "root-to-leading transition reveals the star earlier than a supplemental Back change");settle();
    const auto rootStar=state.left.groups.back().view;const auto exitStart=Timer();nav->popViewController(true);frame();tick(exitStart,.18);
    expect(NXTransform3DGetAffineTransform(rootStar->layer()->presentationOrSelf()->transform()).m11>.8,
           "pop to the custom root Back delays supplemental absorption");
    nav->setViewControllers({root},false);frame();settle();
    expect(!state.titleInk->layer()->presentation()&&state.titleInk->transform().isIdentity(),"nonanimated retarget clears title motion and leaves correct model geometry");
    window->setRootViewController(nullptr);settle();
}
void navigationInk(const std::shared_ptr<UIWindow>& window,const std::shared_ptr<Context>& ctx) {
    const auto originalDark=ctx->dark;const auto originalDensity=ctx->density;
    auto root=new_shared<UIViewController>(),detail=new_shared<UIViewController>();
    auto image=std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::add);
    auto text=std::make_shared<UIBarButtonItem>("Edit",UIBarButtonItemStyle::plain);
    auto leading=std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::search);
    detail->navigationItem()->setRightBarButtonItems({image,text});
    detail->navigationItem()->setLeftBarButtonItem(leading);
    detail->navigationItem()->setLeftItemsSupplementBackButton(true);
    auto nav=new_shared<UINavigationController>(root);nav->setViewControllers({root,detail},false);
    window->setRootViewController(nav);window->makeKeyAndVisible();frame();settle();
    auto bar=nav->navigationBar();auto& state=Internal::NavigationBarAccess::state(*bar);
    auto ordinaryInk=[&] {
        expect(state.left.buttons.front()->back,"tint fixture includes automatic Back");
        for(const auto* side:{&state.left,&state.right})for(const auto& entry:side->buttons) {
            expect(entry->image->tintColor()==UIColor::label&&entry->label->textColor()==UIColor::label,
                   "plain image, text, supplemental and Back items use label ink");
            const auto resolved=entry->image->tintColor().resolvedColorWithTraitCollection(bar->traitCollection());
            expect(resolved.raw()==(ctx->dark?UIColor::white:UIColor::black).raw(),"label ink resolves for the current theme");
        }
    };
    for(float scale:{1.f,2.f,3.f})for(bool dark:{false,true}) {
        ctx->density=scale;ctx->dark=dark;frame();
        window->setTintColor(UIColor::systemRed);ordinaryInk();
        bar->setTintColor(UIColor::systemBlue);ordinaryInk();
        image->setTintColor(UIColor::systemPink);text->setTintColor(UIColor::systemGreen);
        leading->setTintColor(UIColor::systemOrange);
        expect(state.right.buttons[0]->image->tintColor()==UIColor::systemPink&&
               state.right.buttons[1]->label->textColor()==UIColor::systemGreen&&
               state.left.buttons[1]->image->tintColor()==UIColor::systemOrange,
               "explicit item tints update image and text ink live");
        expect(state.left.buttons.front()->image->tintColor()==UIColor::label,"explicit sibling tint leaves Back neutral");
        image->setTintColor(std::nullopt);text->setTintColor(std::nullopt);leading->setTintColor(std::nullopt);ordinaryInk();
        image->setStyle(UIBarButtonItemStyle::prominent);
        expect(state.right.buttons[0]->image->tintColor()==UIColor::white&&
               state.right.backgrounds[0]->glassEffect()->tintColor()==UIColor::systemBlue,
               "prominent action retains white ink and the bar accent fill");
        image->setTintColor(UIColor::systemPink);
        expect(state.right.buttons[0]->image->tintColor()==UIColor::white&&
               state.right.backgrounds[0]->glassEffect()->tintColor()==UIColor::systemPink,
               "explicit prominent tint changes its glass fill while keeping white ink");
        image->setTintColor(std::nullopt);image->setStyle(UIBarButtonItemStyle::plain);ordinaryInk();
        bar->setTintColor(std::nullopt);ordinaryInk();window->setTintColor(std::nullopt);
    }
    window->setRootViewController(nullptr);ctx->dark=originalDark;ctx->density=originalDensity;frame();settle();
}
void stableBack(const std::shared_ptr<UIWindow>& window,const std::shared_ptr<Context>& ctx) {
    const auto originalDark=ctx->dark;const auto originalDensity=ctx->density;const auto originalSize=ctx->size;
    for(const NXKit::NXSize size:{NXKit::NXSize{402,874},NXKit::NXSize{844,390}})for(float density:{1.f,2.f,3.f})for(bool dark:{false,true})for(bool supplemented:{false,true}) {
        ctx->size=size;ctx->density=density;ctx->dark=dark;
        auto root=new_shared<Screen>("Root"),source=new_shared<Screen>("Source");
        auto configureLeading=[&](const auto& screen){if(supplemented){auto star=std::make_shared<UIBarButtonItem>(UIImage::systemImageNamed("star",20,400,density),UIBarButtonItemStyle::plain);star->setIdentifier("stable.leading");screen->navigationItem()->setLeftItemsSupplementBackButton(true);screen->navigationItem()->setLeftBarButtonItem(star);}};
        configureLeading(source);
        auto nav=new_shared<UINavigationController>(root);nav->setViewControllers({root,source},false);
        window->setRootViewController(nav);window->makeKeyAndVisible();window->drawAndLayoutTreeIfNeeded();frame();settle();
        auto bar=nav->navigationBar();auto& state=Internal::NavigationBarAccess::state(*bar);
        const auto back=state.left.buttons.front();const auto glass=state.left.groups.front().view;
        const auto item=back->item;const auto ink=back->ink;const auto control=back->control;
        const auto identifier=item->identifier();
        expect(identifier.has_value(),"automatic Back has an explicit stable identifier");
        const auto bounds=glass->layer()->bounds();const auto position=glass->layer()->position();
        const auto controlBounds=control->layer()->bounds();const auto controlPosition=control->layer()->position();
        auto inspect=[&] {
            expect(state.left.buttons.front()==back&&state.left.groups.front().view==glass&&back->control==control&&back->ink==ink&&back->item==item&&item->identifier()==identifier,"unchanged Back retains item, control, ink and glass identity");
            const auto material=glass->layer()->presentationOrSelf(),button=control->layer()->presentationOrSelf();
            const auto soft=std::dynamic_pointer_cast<Internal::NavigationInkLayer>(ink->layer()->presentationOrSelf());
            expect(material->bounds()==bounds&&material->position()==position&&material->transform()==NXTransform3D::identity&&material->opacity()==1,"unchanged Back glass never moves, resizes, pulses or fades");
            expect(button->bounds()==controlBounds&&button->position()==controlPosition&&button->transform()==NXTransform3D::identity&&ink->layer()->presentationOrSelf()->opacity()==1&&soft&&soft->blur()==0,"unchanged Back glyph stays sharp and stationary");
        };
        for(int cycle=0;cycle<3;++cycle) {
            auto target=new_shared<Screen>(cycle%2?"Short":"A longer title with different trailing items");
            configureLeading(target);
            target->navigationItem()->setRightBarButtonItems(groupingItems(cycle%2?"prominent":"pair"));
            for(bool pop:{false,true}) {
                const auto origin=Timer();if(pop)nav->popViewController(true);else nav->pushViewController(target,true);
                inspect();
                for(int i=0;i<=132;++i) {
                    auto now=origin;const auto micros=origin.startTime.tv_usec+i*1000000L/120;now.startTime.tv_sec+=micros/1000000;now.startTime.tv_usec=micros%1000000;
                    std::function<void(const std::shared_ptr<CALayer>&)> tick=[&](const auto& layer){const auto children=layer->sublayers();layer->animateAt(now);for(const auto& child:children)tick(child);};tick(window->layer());DispatchQueueTestHarness::pump();inspect();
                }
                settle();inspect();
            }
        }
        int invoked=0;auto custom=std::make_shared<UIBarButtonItem>("Custom",UIBarButtonItemStyle::plain,UIAction("Custom",[&]{++invoked;}));custom->setIdentifier(identifier);
        auto replacement=new_shared<Screen>("Custom leading");replacement->navigationItem()->setLeftBarButtonItem(custom);nav->pushViewController(replacement,false);
        const auto customControl=state.left.buttons.front()->control;
        expect(customControl!=control&&!state.left.buttons.front()->back,"a custom identifier cannot reuse automatic Back's control");
        customControl->performPrimaryAction();expect(invoked==1&&nav->topViewController()==replacement,"a colliding custom identifier keeps its own action");
        nav->popViewController(false);
        expect(state.left.buttons.front()->back&&state.left.buttons.front()->item==item&&item->identifier()==identifier&&state.left.buttons.front()->control!=customControl,"Back keeps its semantic identity after a custom leading replacement");
        window->setRootViewController(nullptr);settle();
    }
    ctx->dark=originalDark;ctx->density=originalDensity;ctx->size=originalSize;frame();
}
}
namespace {
class LargeTitleScreen:public UIViewController {
public:
    std::shared_ptr<UIScrollView> scroll;
    explicit LargeTitleScreen(std::string name){setTitle(std::move(name));}
    void loadView()override {
        scroll=new_shared<UIScrollView>();scroll->setBounceVertically(true);scroll->setContentSize({402,2000});scroll->setBackgroundColor(UIColor::systemBackground);
        for(int i=0;i<30;++i){auto label=new_shared<UILabel>();label->setText("Content row "+std::to_string(i));label->setFrame({20,NXFloat(i*50),360,44});scroll->addSubview(label);}setView(scroll);
    }
};
void shortLargeTitle(const std::shared_ptr<UIWindow>& window){
 class ShortScreen:public UIViewController{public:std::shared_ptr<UIScrollView> scroll;void viewDidLoad()override{UIViewController::viewDidLoad();scroll=new_shared<UIScrollView>();scroll->setContentSize({402,496});view()->addSubview(scroll);setContentScrollView(scroll);}void viewDidLayoutSubviews()override{UIViewController::viewDidLayoutSubviews();scroll->setFrame(view()->bounds());}};
 class CollectionScreen:public UIViewController{public:std::shared_ptr<UICollectionView> collection;using Source=UICollectionViewDiffableDataSource<int,int>;std::shared_ptr<Source> source;void viewDidLoad()override{UIViewController::viewDidLoad();collection=new_shared<UICollectionView>(NXRect{},std::make_shared<UICollectionViewFlowLayout>());view()->addSubview(collection);setContentScrollView(collection);collection->registerClass([]{return new_shared<UICollectionViewListCell>();},"List");source=std::make_shared<Source>(collection,[](auto c,auto p,const int&){auto cell=std::dynamic_pointer_cast<UICollectionViewListCell>(c->dequeueReusableCellWithReuseIdentifier("List",p));auto config=cell->defaultContentConfiguration();config.text="Short list content";cell->setContentConfiguration(config);return cell;});collection->dataSource=source;UICollectionLayoutListConfiguration config(UICollectionLayoutListConfiguration::Appearance::insetGrouped);collection->setCollectionViewLayout(UICollectionViewCompositionalLayout::list(config));Source::Snapshot snapshot;snapshot.appendSections({0});snapshot.appendItems({0,1,2,3,4});source->apply(snapshot,false);}void viewDidLayoutSubviews()override{UIViewController::viewDidLayoutSubviews();collection->setFrame(view()->bounds());}};
 auto collectionRoot=new_shared<CollectionScreen>();collectionRoot->setTitle("Collection profile");auto collectionNav=new_shared<UINavigationController>(collectionRoot);collectionNav->navigationBar()->setPrefersLargeTitles(true);auto otherNav=new_shared<UINavigationController>(new_shared<LargeTitleScreen>("Other"));otherNav->navigationBar()->setPrefersLargeTitles(true);auto collectionTabs=new_shared<UITabBarController>();collectionTabs->setViewControllers({otherNav,collectionNav});window->setRootViewController(collectionTabs);window->makeKeyAndVisible();frame();collectionTabs->setSelectedIndex(1);frame();frame();expect(collectionNav->navigationBar()->frame().height()==106,"deferred self-sizing short collection retains the initial expanded title");
 auto first=new_shared<LargeTitleScreen>("Catalog");auto secondary=new_shared<ShortScreen>();secondary->setTitle("Profile");auto firstNav=new_shared<UINavigationController>(first);firstNav->navigationBar()->setPrefersLargeTitles(true);auto secondNav=new_shared<UINavigationController>(secondary);secondNav->navigationBar()->setPrefersLargeTitles(true);auto tabs=new_shared<UITabBarController>();tabs->setViewControllers({firstNav,secondNav});window->setRootViewController(tabs);window->makeKeyAndVisible();frame();tabs->setSelectedIndex(1);frame();frame();expect(secondNav->navigationBar()->frame().height()==106,"switching to a previously loaded short-list tab retains its expanded title");
 auto root=new_shared<ShortScreen>();root->setTitle("Short list");auto nav=new_shared<UINavigationController>(root);nav->navigationBar()->setPrefersLargeTitles(true);window->setRootViewController(nav);window->makeKeyAndVisible();frame();frame();expect(nav->navigationBar()->frame().height()==106,"a non-bouncing short list initially retains its expanded title");expect(root->scroll->contentOffset().y==-root->scroll->adjustedContentInset().top,"a short list rests at its live adjusted top inset");
}
void shortNavigationAccessories(const std::shared_ptr<UIWindow>& window) {
    class SizedRow final : public UICollectionViewListCell {
    public:
        explicit SizedRow(NXFloat height) : _height(height) {}
        UICollectionViewLayoutAttributes preferredLayoutAttributesFitting(
            UICollectionViewLayoutAttributes attributes) override {
            attributes.frame.size.height = _height;
            return attributes;
        }
    private:
        NXFloat _height;
    };
    auto contentHeight = std::make_shared<NXFloat>(2000);
    auto layout = UICollectionViewCompositionalLayout::list(
        UICollectionLayoutListConfiguration(UICollectionLayoutListConfiguration::Appearance::plain));
    auto collection = new_shared<UICollectionView>(NXRect{}, layout);
    using Source = UICollectionViewDiffableDataSource<int, int>;
    auto source = std::make_shared<Source>(collection, [contentHeight](auto, auto, const int&) {
        return new_shared<SizedRow>(*contentHeight);
    });
    collection->dataSource = source;
    Source::Snapshot snapshot;
    snapshot.appendSections({0});
    snapshot.appendItems({1});
    source->apply(snapshot, false);
    auto root = new_shared<UIViewController>();
    root->setTitle("Short content");
    root->setView(collection);
    auto search = new_shared<UISearchController>();
    root->navigationItem()->setSearchController(search);
    auto nav = new_shared<UINavigationController>(root);
    const auto bar = nav->navigationBar();
    bar->setPrefersLargeTitles(true);
    window->setRootViewController(nav);
    window->makeKeyAndVisible();
    frame();

    const auto& state = Internal::NavigationBarAccess::state(*bar);
    const auto full = bar->frame().height();
    const auto searchHeight = search->searchBar()->frame().height();
    const auto titleHeight = state.largeTitleClip->frame().height();
    const auto top = collection->adjustedContentInset().top;
    const auto capacity = collection->bounds().height() - collection->adjustedContentInset().bottom
        - top + titleHeight + searchHeight;
    const auto resizeContent = [&](NXFloat room) {
        *contentHeight = capacity - room;
        layout->invalidateLayout();
        frame();
    };
    struct DragResult {
        NXFloat offset;
        NXFloat heldTitleHeight;
        NXFloat heldBarHeight;
        NXFloat returningBarHeight = 0;
        Internal::ScrollPocketSnapshot heldPocket;
        Internal::ScrollPocketSnapshot returningPocket;
    };
    const auto topPocket = [&] {
        return Internal::scrollPocketSnapshot(*root, collection->superview().lock(), 0);
    };
    const auto drag = [&](NXFloat delta) {
        const auto origin = Timer();
        const auto [touch, event] = UIGestureRecognizerTestHarness::begin(window, {200, 500});
        for (auto [fraction, time] : {std::pair{.12f, 50}, {.25f, 100}, {.65f, 190}, {1.f, 275}})
            UIGestureRecognizerTestHarness::sendAt(window, touch, event, UITouchPhase::moved,
                                                   {200, 500 + fraction * delta}, origin, time);
        DragResult result{collection->contentOffset().y, state.largeTitleClip->frame().height(),
                          bar->frame().height()};
        result.heldPocket = topPocket();
        UIGestureRecognizerTestHarness::sendAt(window, touch, event, UITouchPhase::ended,
                                               {200, 500 + delta}, origin, 500);
        UIScrollViewPhysicsTestHarness::advance(collection, .10);
        result.returningBarHeight = bar->frame().height();
        result.returningPocket = topPocket();
        UIScrollViewPhysicsTestHarness::settle(collection);
        frame();
        return result;
    };

    resizeContent(titleHeight + searchHeight + 20);
    const auto both = drag(-220);
    expect(both.offset > -top + 20 && std::abs(collection->contentOffset().y + top) < .01f,
           "fully fitting content rubber-bands and returns to its expanded top");
    expect(both.heldTitleHeight < titleHeight && both.returningBarHeight > both.heldBarHeight &&
               both.returningBarHeight < full,
           "fitting title and search collapse during the upward stretch and reopen during spring return");
    expect(bar->frame().height() == full, "both fitting accessories finish fully expanded");

    resizeContent(titleHeight + searchHeight * .45f);
    drag(-60);
    expect(bar->frame().height() == full - searchHeight && search->searchBar()->frame().height() == 0,
           "a partially fitting search row collapses fully while the fitting title remains");
    expect(std::abs(collection->contentOffset().y + top - searchHeight) < .01f,
           "the collapsed search settles at the whole-row boundary");
    const auto onlyTitle = drag(-160);
    expect(onlyTitle.heldTitleHeight < titleHeight && state.largeTitleClip->frame().height() == titleHeight &&
               search->searchBar()->frame().height() == 0,
           "the resting title also collapses temporarily when pulling past the collapsed search");
    drag(170);
    expect(bar->frame().height() == full, "pulling back to the top expands search");

    collection->setBounces(false);
    drag(-170);
    expect(bar->frame().height() == full - searchHeight,
           "collapsing a row is ordinary scroll travel with bounce disabled");
    drag(170);
    expect(bar->frame().height() == full, "the collapsed fitting list still admits a pan to expand search");
    collection->setBounces(true);

    resizeContent(titleHeight * .5f);
    drag(-240);
    expect(bar->frame().height() == full - titleHeight - searchHeight,
           "the title and search can both collapse fully when neither fits");

    resizeContent(titleHeight + searchHeight + 20);
    expect(bar->frame().height() == full && std::abs(collection->contentOffset().y + top) < .01f,
           "shortening collapsed content restores fitting rows and their resting scroll inset");

    root->navigationItem()->setHidesSearchBarWhenScrolling(false);
    resizeContent(searchHeight + 10);
    drag(-170);
    expect(bar->frame().height() == full - titleHeight && search->searchBar()->frame().height() == searchHeight,
           "explicitly pinned search stays expanded when the title does not fit alongside it");

    root->navigationItem()->setSearchController(nullptr);
    resizeContent(titleHeight + 20);
    const auto title = drag(-87);
    expect(title.heldTitleHeight > 0 && title.heldTitleHeight < titleHeight &&
               title.returningBarHeight > title.heldBarHeight &&
               state.largeTitleClip->frame().height() == titleHeight,
           "a short list with only a title collapses it during the pull and restores it on release");
    expect(title.heldPocket.strength < .001f,
           "a partially collapsed title does not blur content aligned with the visible bar");

    collection->topEdgeEffect()->setStyle(UIScrollEdgeEffectStyle::soft);
    const auto deepPull = drag(-280);
    const auto topOfBar = bar->frame().minY();
    const auto followsBar = [&](const auto& pocket, NXFloat height) {
        return pocket.visible && std::abs(pocket.safeExtent - topOfBar - height) < .01f &&
               std::abs(pocket.effectExtent - pocket.safeExtent - 12) < .01f;
    };
    expect(followsBar(deepPull.heldPocket, deepPull.heldBarHeight) &&
               followsBar(deepPull.returningPocket, deepPull.returningBarHeight),
           "soft blur uses the visible bar plus its normal feather during the pull and spring");
    expect(!topPocket().visible, "the top pocket clears at the restored resting offset");

    root->setAdditionalSafeAreaInsets({13, 0, 0, 0});
    frame();
    const auto paddedPull = drag(-280);
    expect(paddedPull.heldPocket.visible &&
               std::abs(paddedPull.heldPocket.safeExtent - topOfBar - paddedPull.heldBarHeight - 13) < .01f,
           "elastic collapse preserves the controller's additional safe area outside the bar");
}
std::shared_ptr<UIView> visibleSearchAccessory(const std::shared_ptr<UIView>& field) {
    for (const auto& view : field->subviews()) {
        if (!view->isHidden() && std::dynamic_pointer_cast<UIControl>(view) &&
            !std::dynamic_pointer_cast<UITextField>(view))
            return view;
    }
    throw std::runtime_error("Expected a visible search accessory");
}

void searchCollapse(const std::shared_ptr<UIWindow>& window) {
    auto root=new_shared<LargeTitleScreen>("Catalog");
    auto controller=new_shared<UISearchController>();
    root->navigationItem()->setSearchController(controller);
    root->navigationItem()->setHidesSearchBarWhenScrolling(true);
    auto nav=new_shared<UINavigationController>(root);
    auto bar=nav->navigationBar();
    bar->setPrefersLargeTitles(true);
    window->setRootViewController(nav);window->makeKeyAndVisible();frame();

    const auto& state=Internal::NavigationBarAccess::state(*bar);
    const auto search=controller->searchBar();
    const auto titleHeight=state.largeTitleClip->frame().height();
    const auto expandedTitle=state.largeTitle->frame();
    const auto searchHeight=search->frame().height();
    const auto expandedInset=root->scroll->adjustedContentInset().top;
    const auto scroll=[&](NXFloat distance){root->scroll->setContentOffset({0,-expandedInset+distance},false);frame();};
    expect(searchHeight==54&&titleHeight==52&&search->frame().minY()==state.largeTitleClip->frame().maxY(),
           "expanded search sits below the large title");

    const auto text=search->searchTextField();
    const auto field=text->superview().lock();
    const auto magnifier=field->subviews()[2];
    expect(field->bounds().height()==44&&text->alpha()==1&&magnifier->alpha()==1,
           "the expanded field starts at full height and opacity");
    scroll(1);
    expect(field->bounds().height()<44&&text->alpha()<1&&magnifier->alpha()<1,
           "the first point of scroll shrinks the visible field and starts the fade");

    for(const auto [remaining,opacity]:{std::pair{40.5f,.5f},std::pair{27.f,0.f},std::pair{6.f,0.f}}) {
        scroll(searchHeight-remaining);
        expect(search->frame().height()==remaining&&state.largeTitleClip->frame().height()==titleHeight&&
               state.largeTitle->frame()==expandedTitle&&state.title->isHidden(),
               "search gives up height while the large title and inline title stay put");
        const auto centerY=field->bounds().midY();
        expect(field->clipsToBounds()&&std::abs(field->bounds().height()-44*remaining/searchHeight)<.01&&
               text->frame().height()==44&&std::abs(text->frame().midY()-centerY)<.01&&
               magnifier->frame().height()==21&&std::abs(magnifier->frame().midY()-centerY)<.01,
               "the capsule clips full-size centered search text and magnifier evenly");
        expect(text->alpha()==opacity&&magnifier->alpha()==opacity,
               "search ink fades to zero halfway through collapse");
    }

    scroll(searchHeight);
    expect(search->frame().height()==0&&field->isHidden()&&state.largeTitle->frame()==expandedTitle,
           "search is fully hidden at the boundary before the title starts to collapse");
    scroll(searchHeight+titleHeight/2);
    expect(search->frame().height()==0&&state.largeTitleClip->frame().height()==titleHeight/2&&
           state.largeTitle->frame().minY()==expandedTitle.minY()-titleHeight/2,
           "the large title starts moving after search is fully hidden");
    scroll(searchHeight+titleHeight);
    expect(!state.title->isHidden()&&bar->frame().height()==54,"inline title appears at full collapse");
    expect(window->handleStatusBarTap(), "a status bar tap starts from collapsed search and title");
    UIScrollViewPhysicsTestHarness::advance(root->scroll, 1);
    frame();
    expect(search->frame().height()==searchHeight && state.largeTitleClip->frame().height()==titleHeight &&
           root->scroll->contentOffset().y == -expandedInset, "scroll-to-top reveals both navigation rows");
    scroll(searchHeight+titleHeight);
    expect(state.accessories.snap(searchHeight-1,0)==searchHeight&&state.accessories.snap(searchHeight+1,0)==searchHeight,
           "scroll settling uses the boundary between search and title collapse");
    scroll(searchHeight-40.5f);
    expect(search->frame().height()==40.5f&&state.largeTitle->frame()==expandedTitle&&text->alpha()==.5f,
           "the large title expands before search reopens and restores its ink along the same curve");
    scroll(0);
    expect(text->frame().minY()==0&&text->alpha()==1&&search->frame().height()==searchHeight,
           "returning to the top restores the search field at full size");

    root->navigationItem()->setHidesSearchBarWhenScrolling(false);frame();
    scroll(titleHeight);
    expect(search->frame().height()==searchHeight&&text->alpha()==1&&!state.title->isHidden(),
           "pinned search stays full size and opacity while the title collapses");
}
void searchTransitions(const std::shared_ptr<UIWindow>& window) {
    auto catalog=new_shared<LargeTitleScreen>("Catalog");
    auto details=new_shared<LargeTitleScreen>("Details");
    auto searchController=new_shared<UISearchController>();
    catalog->navigationItem()->setSearchController(searchController);
    auto nav=new_shared<UINavigationController>(catalog);
    auto bar=nav->navigationBar();bar->setPrefersLargeTitles(true);
    window->setRootViewController(nav);window->makeKeyAndVisible();frame();
    const auto search=searchController->searchBar();
    const auto& state=Internal::NavigationBarAccess::state(*bar);
    const auto searchFrame=search->frame();

    const auto outgoing=state.titleInk;
    nav->pushViewController(details,true);frame();
    expect(search->superview().lock()==outgoing&&outgoing->clipsToBounds()&&outgoing->layer()->presentation(),
           "push keeps the departing search inside the sliding, clipped title carrier");
    expect(search->frame()==searchFrame&&!search->isActionDispatchAllowed(),
           "outgoing search preserves its geometry without accepting actions during the push");
    settle();frame();
    expect(!search->window(),"search on the covered screen is no longer visible after push");

    nav->popViewController(true);frame();
    expect(search->superview().lock()==state.titleInk&&state.titleInk->clipsToBounds()&&state.titleInk->layer()->presentation(),
           "pop reveals the incoming search through the same moving mask as the large title");
    expect(search->frame()==searchFrame&&state.titleInk->layer()->presentationOrSelf()->bounds().maxY()>=searchFrame.maxY(),
           "the incoming title carrier includes the full search row during the pop");
    settle();frame();
    expect(search->superview().lock()==bar&&search->isActionDispatchAllowed()&&
           bar->hitTest({100,searchFrame.minY()+22},nullptr)==search->searchTextField(),
           "settled search is mounted above the glass and its field receives hits");
}
void searchActivation(const std::shared_ptr<UIWindow>& window) {
    auto catalog=new_shared<LargeTitleScreen>("Catalog");
    auto controller=new_shared<UISearchController>();
    controller->searchBar()->setPlaceholder("Search");
    catalog->navigationItem()->setSearchController(controller);
    catalog->navigationItem()->setRightBarButtonItem(std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::add));
    auto nav=new_shared<UINavigationController>(catalog);
    auto bar=nav->navigationBar();bar->setPrefersLargeTitles(true);
    window->setRootViewController(nav);window->makeKeyAndVisible();frame();
    const auto search=controller->searchBar();
    const auto& state=Internal::NavigationBarAccess::state(*bar);
    const auto searchFrame=search->frame();
    const auto expandedInset=catalog->scroll->adjustedContentInset().top;
    const auto text=search->searchTextField();
    const auto placeholder=text->subviews().front();
    const auto placeholderImage=placeholder->layer()->contents();
    const auto placeholderSize=placeholder->bounds().size;
    const auto expandedFieldWidth=text->bounds().width();
    const auto field=text->superview().lock();
    const auto fieldMaterial=std::dynamic_pointer_cast<BackdropEffectView>(field->superview().lock());
    expect(bool(fieldMaterial), "search content is hosted by a backdrop");
    const auto content=fieldMaterial->superview().lock();
    const auto glass=std::dynamic_pointer_cast<GlassContainerView>(content->superview().lock());
    expect(glass && glass->contentView()==content, "search backdrop is grouped with its cancel control");
    const auto materialOpacity=[&] {
        return std::any_cast<NXFloat>(*fieldMaterial->layer()->presentationOrSelf()->value("backdropOpacity"));
    };
    expect(field->superview().lock()==fieldMaterial&&materialOpacity()==0&&text->alpha()==1,
           "inactive search keeps its contents in the field with the backdrop disabled");
    controller->setActive(true);
    expect(search->layer()->presentation()!=nullptr,"activating search animates its move to the inline row");
    frame();
    expect(static_cast<Context&>(*SkiaCtx::main()).requestedFrameRate==120,
           "search activation requests 120 fps");
    expect(placeholderImage && text->bounds().width()<expandedFieldWidth &&
           placeholder->layer()->contents()==placeholderImage &&
           placeholder->layer()->presentationOrSelf()->bounds().size==placeholderSize,
           "search reuses its full-size placeholder raster while the text field narrows");
    fieldMaterial->layer()->animateAt(Timer(130));
    expect(materialOpacity()>0&&materialOpacity()<1&&fieldMaterial->layer()->presentationOrSelf()->opacity()==1,
           "activation fades the glass backdrop while the field contents stay visible");
    settle();frame();
    expect(bar->frame().height()==54&&search->frame()==NXKit::NXRect{0,0,402,54}&&
           state.largeTitleClip->alpha()==0&&state.glass->alpha()==0,
           "active search takes over the inline bar and hides regular navigation chrome");
    expect(catalog->scroll->adjustedContentInset().top==116&&catalog->scroll->contentOffset().y==-116,
           "active search moves the catalog to the inline bar's content inset");
    const auto close=std::dynamic_pointer_cast<UIButton>(glass->contentView()->subviews().back());
    const auto closeMaterial=std::dynamic_pointer_cast<BackdropEffectView>(close->subviews().front());
    expect(fieldMaterial->bounds()==field->frame()&&field->frame().width()==315&&
           field->superview().lock()==fieldMaterial&&materialOpacity()==1&&
           close->frame()==NXKit::NXRect{342,0,44,44}&&close->alpha()==1&&
           !close->clipsToBounds()&&fieldMaterial->glassEffect()->isInteractive()&&
           closeMaterial->glassEffect()->isInteractive(),
           "search and the 44-point close button share a glass container");
    const auto scroll=catalog->scroll;
    const auto activeInset=scroll->adjustedContentInset().top;
    scroll->setContentOffset({0,1-activeInset},false);frame();
    const auto scrolledOffset=scroll->contentOffset();
    expect(search->frame().minY()==0&&bar->frame().height()==54,"scrolling results keeps the focused search in place");

    class InkProbeLayer final : public CALayer {
    public:
        SkPoint origin{0,0};
        void draw(SkCanvas* canvas) override { origin=canvas->getTotalMatrix().mapPoint({0,0}); }
    };
    const auto addInkProbe=[](const std::shared_ptr<UIView>& host, NXKit::NXPoint location) {
        const auto layer=new_shared<InkProbeLayer>();
        const auto probe=new_shared<UIView>(NXRect{location,{1,1}},layer);
        probe->setUserInteractionEnabled(false);
        host->addSubview(probe);
        return layer;
    };
    const auto centerProbe=[&](const std::shared_ptr<UIView>& host) {
        return addInkProbe(host,{host->bounds().midX(),host->bounds().midY()});
    };
    const auto probeLayer=addInkProbe(text,{3,3});
    // Probe the actual rendered positions. An independent glyph at the same
    // model center would miss the pressed glass's translation.
    const auto closeGlyph=close->contentView() ? close->contentView() : close->subviews().back();
    const auto cancelInk=centerProbe(closeGlyph);
    const auto cancelSurface=centerProbe(closeMaterial);
    const auto renderProbes=[&] {
        auto surface=SkSurfaces::Raster(SkImageInfo::MakeN32Premul(402,120));
        window->layer()->skiaRender(surface->getCanvas());
    };
    const auto probeDistance=[](SkPoint first, SkPoint second) {
        return std::hypot(first.x()-second.x(),first.y()-second.y());
    };
    renderProbes();
    const auto restingInkOrigin=probeLayer->origin;
    const auto restingCancelCenter=cancelSurface->origin;
    expect(probeDistance(cancelInk->origin,restingCancelCenter)<.01f,
           "the resting Cancel glyph is centered on its glass");
    const auto checkInkMotion=[&](bool moving) {
        renderProbes();
        const auto distance=probeDistance(probeLayer->origin,restingInkOrigin);
        expect(moving ? distance>0.1f : distance<0.01f,
               "the search field's rendered text coordinates follow the glass and return to rest");
    };
    int fieldActions=0;
    const UIAction fieldAction("",[&]{++fieldActions;});
    text->addAction(fieldAction,UIControlEvent::primaryActionTriggered);
    auto press=[&](const std::shared_ptr<UIView>& view,const std::shared_ptr<BackdropEffectView>& material,
                   const std::shared_ptr<BackdropEffectView>& other) {
        const auto point=view->convertToView({view->bounds().midX(),view->bounds().midY()},window);
        const auto [touch,event]=UIGestureRecognizerTestHarness::begin(window,point);
        GlassInteractionTestHarness::advance(material,.15);
        expect(!material->interactionTransform().isIdentity()&&other->interactionTransform().isIdentity(),
               "each control presses only its own glass surface");
        if (material==fieldMaterial) checkInkMotion(true);
        auto releasePoint=point;
        if (material==closeMaterial) {
            releasePoint=point+NXKit::NXPoint{18,16};
            UIGestureRecognizerTestHarness::send(window,touch,event,UITouchPhase::moved,releasePoint);
            GlassInteractionTestHarness::advance(material,.15);
            renderProbes();
            const auto displacement=probeDistance(cancelSurface->origin,restingCancelCenter);
            const auto centerError=probeDistance(cancelInk->origin,cancelSurface->origin);
            if (displacement<=.05f || centerError>=.01f)
                std::cerr << "Cancel drag displacement=" << displacement << ", center error=" << centerError << '\n';
            expect(displacement>.05f && centerError<.01f,
                   "the Cancel glyph follows the center of the dragged glass");
        }
        UIGestureRecognizerTestHarness::send(window,touch,event,UITouchPhase::ended,releasePoint);
        GlassInteractionTestHarness::advance(material,2);
        if (material==fieldMaterial) checkInkMotion(false);
    };
    press(text,fieldMaterial,closeMaterial);
    text->removeAction(fieldAction,UIControlEvent::primaryActionTriggered);
    expect(fieldActions==1&&controller->isActive(),"the field receives a touch without dismissing search");
    search->setText("Manga");frame();
    const auto clear=visibleSearchAccessory(field);
    const auto clearPoint=clear->convertToView({clear->bounds().midX(),clear->bounds().midY()},window);
    const auto [clearTouch,clearEvent]=UIGestureRecognizerTestHarness::begin(window,clearPoint);
    GlassInteractionTestHarness::advance(fieldMaterial,.15);
    expect(!fieldMaterial->interactionTransform().isIdentity()&&closeMaterial->interactionTransform().isIdentity(),
           "inline clear presses the field glass without pressing close");
    UIGestureRecognizerTestHarness::send(window,clearTouch,clearEvent,UITouchPhase::ended,clearPoint);
    GlassInteractionTestHarness::advance(fieldMaterial,2);
    expect(search->text().empty()&&controller->isActive(),"inline clear still clears the query without dismissing search");
    press(close,closeMaterial,fieldMaterial);
    const auto midDismissal=Timer(130);
    scroll->layer()->animateAt(midDismissal);
    state.largeTitleClip->layer()->animateAt(midDismissal);
    expect(scroll->layer()->presentationOrSelf()->bounds().origin==scrolledOffset&&
           state.largeTitleClip->layer()->presentationOrSelf()->opacity()==0,
           "scrolled dismissal keeps the content stationary and never fades in the large title");
    settle();frame();
    expect(!controller->isActive()&&close&&close->alpha()==0&&state.glass->alpha()==1,
           "glass close dismisses active search and restores the navigation chrome");
    expect(!state.title->isHidden()&&search->bounds().height()==0&&
           scroll->adjustedContentInset().top==activeInset&&scroll->contentOffset()==scrolledOffset,
           "even one point of scroll dismisses to the inline title");

    scroll->setContentOffset({0,12-expandedInset},false);frame();
    expect(search->bounds().height()>0&&search->bounds().height()<searchFrame.height(),
           "pulling down after dismissal can reveal the accessories again");
    controller->setActive(true);settle();frame();
    scroll->setContentOffset({0,-scroll->adjustedContentInset().top},false);frame();
    controller->setActive(false);settle();frame();
    expect(state.title->isHidden()&&search->frame()==searchFrame&&
           scroll->adjustedContentInset().top==expandedInset&&scroll->contentOffset().y==-expandedInset,
           "dismissing at the active top restores the fully expanded title and search");

    controller->setActive(true);settle();frame();
    auto& context=static_cast<Context&>(*SkiaCtx::main());
    const auto originalSize=context.size;
    context.size.width=430;frame();
    expect(fieldMaterial->frame().minX()==20 && close->frame().maxX()==410 &&
           close->frame().minX()-fieldMaterial->frame().maxX()==11,
           "wider navigation search insets both edges without changing the Cancel gap");
    context.size=originalSize;frame();
    expect(fieldMaterial->frame().minX()==16 && close->frame().maxX()==386,
           "resizing to a narrow navigation row restores the smaller edges");
    const auto glyphImage=std::dynamic_pointer_cast<UIImageView>(close->contentView()->subviews().front())->image();
#ifdef __APPLE__
    const auto closeSymbol=UIImageSymbolConfiguration::configurationWithPointSize(
        17,UIImageSymbolWeight::medium,UIImageSymbolScale::large);
    expect(glyphImage && glyphImage->symbolConfiguration()==closeSymbol,
           "the Cancel artwork uses the body-sized large system close symbol");
#else
    expect(glyphImage || close->contentView()->bounds().width()==24,
           "the Cancel glyph has a visible portable fallback when the symbol is unavailable");
#endif
    controller->setActive(false);settle();frame();
}
void statusBarTap(const std::shared_ptr<UIWindow>& window) {
    struct Delegate : UIScrollViewDelegate {
        int requests = 0, completions = 0;
        bool allow = false;
        bool scrollViewShouldScrollToTop(std::shared_ptr<UIScrollView>) override { ++requests; return allow; }
        void scrollViewDidScrollToTop(std::shared_ptr<UIScrollView>) override { ++completions; }
    };
    const auto first = new_shared<LargeTitleScreen>("Other");
    const auto active = new_shared<LargeTitleScreen>("Catalog");
    const auto nav = new_shared<UINavigationController>(active);
    nav->navigationBar()->setPrefersLargeTitles(true);
    const auto tabs = new_shared<UITabBarController>();
    tabs->setViewControllers({first, nav});
    window->setRootViewController(tabs);
    window->makeKeyAndVisible();
    frame();
    first->scroll->setContentOffset({0, 100}, false);
    tabs->setSelectedIndex(1);
    frame();
    const auto scroll = active->scroll;
    const auto expanded = scroll->adjustedContentInset().top;
    const auto probe = std::make_shared<Delegate>();
    scroll->delegate = probe;
    scroll->setContentOffset({0, 420}, false);
    frame();
    expect(scroll->scrollsToTop(), "scroll-to-top is enabled by default");
    scroll->setScrollsToTop(false);
    expect(!window->handleStatusBarTap() && !probe->requests, "opt-out precedes delegate consultation");
    scroll->setScrollsToTop(true);
    expect(!window->handleStatusBarTap() && probe->requests == 1, "the delegate can veto a status bar tap");
    probe->allow = true;
    expect(window->handleStatusBarTap(), "the selected tab routes to the visible navigation screen");
    UIScrollViewPhysicsTestHarness::advance(scroll, .1);
    expect(scroll->contentOffset().y < 420 && scroll->contentOffset().y > -expanded && !probe->completions,
           "scroll-to-top passes through intermediate offsets");
    scroll->setContentOffset({0, 300}, false);
    UIScrollViewPhysicsTestHarness::advance(scroll, 1);
    expect(!probe->completions && scroll->contentOffset().y == 300, "interruption cancels completion");
    expect(window->handleStatusBarTap(), "a subsequent tap restarts the action");
    UIScrollViewPhysicsTestHarness::advance(scroll, 1);
    frame();
    expect(probe->completions == 1 && scroll->contentOffset().y == -expanded &&
           scroll->adjustedContentInset().top == expanded && first->scroll->contentOffset().y == 100,
           "the large title expands and only the active view finishes");
    expect(!window->handleStatusBarTap() && probe->completions == 1, "tapping at the top is a no-op");
    scroll->setContentOffset({0, 250}, false);
    nav->pushViewController(new_shared<LargeTitleScreen>("Details"), false);
    frame();
    tabs->setSelectedIndex(1);
    expect(nav->viewControllers().size() == 2, "programmatic reselection preserves the stack");
    tabs->tabBarDidSelect(tabs->tabBar(), nav->tabBarItem());
    settle();
    frame();
    UIScrollViewPhysicsTestHarness::advance(scroll, 1);
    expect(nav->topViewController() == active && scroll->contentOffset().y == 250 && probe->completions == 1,
           "the first repeat tap pops to root without scrolling");
    tabs->tabBarDidSelect(tabs->tabBar(), nav->tabBarItem());
    UIScrollViewPhysicsTestHarness::advance(scroll, 1);
    frame();
    expect(scroll->contentOffset().y == -expanded && probe->completions == 2,
           "a repeat tap at root uses the status bar scroll action");
    const auto selected = new_shared<UIScrollView>(NXRect{0, 0, 150, 200});
    selected->setContentSize({500, 900});
    scroll->addSubview(selected);
    active->setContentScrollView(selected, NSDirectionalRectEdge::top);
    frame();
    selected->setContentOffset({35, 250}, false);
    expect(window->handleStatusBarTap(), "explicit top-edge selection overrides automatic discovery");
    UIScrollViewPhysicsTestHarness::advance(selected, 1);
    expect(selected->contentOffset().x == 35 && selected->contentOffset().y == -selected->adjustedContentInset().top,
           "the selected view preserves its horizontal position");
}
void rotateGrid(const std::shared_ptr<UIWindow>& window, const std::shared_ptr<Context>& ctx) {
    auto root = new_shared<UIViewController>();
    auto layout = std::make_shared<UICollectionViewFlowLayout>();
    layout->setMinimumInteritemSpacing(0);
    layout->setItemSize({130,200});
    auto grid = new_shared<UICollectionView>(NXRect{},layout);
    root->setView(grid);
    root->setTitle("Grid");
    root->navigationItem()->setSearchController(new_shared<UISearchController>());
    using Source = UICollectionViewDiffableDataSource<int,int>;
    auto source = std::make_shared<Source>(grid, [](auto,auto,const int&){return new_shared<UICollectionViewCell>();});
    grid->dataSource = source;
    Source::Snapshot snapshot;
    snapshot.appendSections({0});
    std::vector<int> ids;
    for (int i=0; i<300; ++i) ids.push_back(i);
    snapshot.appendItems(ids);
    source->apply(snapshot,false);
    auto nav = new_shared<UINavigationController>(root);
    nav->navigationBar()->setPrefersLargeTitles(true);
    window->setRootViewController(nav); window->makeKeyAndVisible(); frame();
    const IndexPath path{123,0};
    grid->setContentOffset({0, layout->layoutAttributesForItemAtIndexPath(path)->frame.minY()},false);
    frame();
    const auto clipped = [&] {
        const auto row = layout->layoutAttributesForItemAtIndexPath(path)->frame;
        return (grid->contentOffset().y + grid->adjustedContentInset().top - row.minY()) / row.height();
    };
    const auto before = clipped();
    const auto originalInsets = ctx->deviceInsets;
    ctx->deviceInsets = {0, 49, 21, 49};
    ctx->size = {874,402};
    layout->setItemSize({160,240});
    frame();
    expect(before > 0 && before < 1 && grid->cellForItemAtIndexPath(path) &&
           std::abs(clipped() - before) < .001f, "rotation keeps a partially visible card under collapsed navigation");
    window->setRootViewController(nullptr);
    ctx->deviceInsets = originalInsets;
    ctx->size = {402,874};
    frame();
}
void pullNavigationRows(const std::shared_ptr<UIWindow>& window) {
    for (const auto [large, search] : {std::pair{true,true}, {true,false}, {false,true}, {false,false}}) {
        auto root = new_shared<LargeTitleScreen>("Catalog");
        if (search) root->navigationItem()->setSearchController(new_shared<UISearchController>());
        auto nav = new_shared<UINavigationController>(root);
        auto bar = nav->navigationBar();
        bar->setPrefersLargeTitles(large);
        window->setRootViewController(nav); window->makeKeyAndVisible(); frame();
        const auto& state = Internal::NavigationBarAccess::state(*bar);
        const auto scroll = root->scroll;
        const auto inset = scroll->adjustedContentInset().top;
        const auto height = bar->bounds().height();
        const auto inlineTitle = state.title->frame();
        std::vector<NXRect> resting;
        for (const auto& row : state.accessories.rows) resting.push_back(row.view->frame());
        expect(resting.size() == size_t(large) + size_t(search), "requested navigation rows are present");
        auto check = [&] {
            const auto pull = -scroll->contentOffset().y - inset;
            expect(std::abs(scroll->adjustedContentInset().top - inset) < .01f &&
                   state.title->frame() == inlineTitle, "pull keeps the inset and inline title stationary");
            expect(std::abs(bar->bounds().height() - height - (resting.empty() ? 0 : pull)) < .01f,
                   "bar contains the moving rows without stretching inline-only bars");
            for (size_t i = 0; i < resting.size(); ++i) {
                const auto row = state.accessories.rows[i].view->frame();
                expect(row.size == resting[i].size && std::abs(row.minY() - resting[i].minY() - pull) < .01f,
                       "navigation rows follow content without changing height");
            }
            return pull;
        };
        const auto origin = Timer();
        const auto [touch,event] = UIGestureRecognizerTestHarness::begin(window,{200,400});
        for (auto [y,t] : {std::pair{420.f,50}, {470.f,150}, {550.f,250}})
            UIGestureRecognizerTestHarness::sendAt(window,touch,event,UITouchPhase::moved,{200,y},origin,t);
        frame();
        const auto held = check();
        expect(held > 0, "drag stretches past the adjusted top");
        UIGestureRecognizerTestHarness::sendAt(window,touch,event,UITouchPhase::ended,{200,550},origin,500);
        UIScrollViewPhysicsTestHarness::advance(scroll,.10); frame();
        const auto returning = check();
        expect(returning > 0 && returning < held, "rows track the returning spring");
        UIScrollViewPhysicsTestHarness::settle(scroll); frame();
        expect(std::abs(check()) < .01f, "navigation rows settle at the original top");
    }
}
void largeTitles(const std::shared_ptr<UIWindow>& window) {
    auto root=new_shared<LargeTitleScreen>("Collection");auto nav=new_shared<UINavigationController>(root);
    expect(!nav->navigationBar()->prefersLargeTitles(),"large titles opt in, matching UIKit's default");
    nav->navigationBar()->setPrefersLargeTitles(true);window->setRootViewController(nav);window->makeKeyAndVisible();frame();
    auto bar=nav->navigationBar();auto& state=Internal::NavigationBarAccess::state(*bar);
    const auto range=state.accessories.expandedHeight();

    expect(range==52&&bar->frame().height()==54+range,"large title adds its measured accessory extent");
    const auto expanded=root->scroll->adjustedContentInset().top;
    expect(root->scroll->contentOffset().y==-expanded,"initial content rests below the expanded title");
    expect(state.title->isHidden()&&!state.largeTitleClip->isHidden(),"expanded title replaces inline title");
    for(int i=0;i<=8;++i) {
        const auto collapse=range*i/8;root->scroll->setContentOffset({0,-expanded+collapse},false);frame();
        if(const auto directory=std::getenv("NXKIT_LARGE_TITLE_PICTURES");directory&&(i==0||i==4||i==8)){std::filesystem::create_directories(directory);snapshot(window,std::string(directory)+"/large-"+std::to_string(i)+".ppm",3);}

        expect(std::abs(bar->frame().height()-(54+range-collapse))<.01,"accessory collapses one point for each point of content travel");
        expect(std::abs(root->scroll->contentOffset().y-(-expanded+collapse))<.01,"changing bar safe area does not displace the scrolling content");
    }
    expect(!state.title->isHidden(),"fully collapsed bar reveals inline title");
    struct ScrollDelegate:UIScrollViewDelegate {
        int releases=0,scrolls=0;bool overrideDestination=false;NXFloat destination=0;
        void scrollViewDidScroll(std::shared_ptr<UIScrollView>)override{++scrolls;}
        void scrollViewWillEndDragging(std::shared_ptr<UIScrollView>,NXKit::NXPoint velocity,NXKit::NXPoint* target)override {
            ++releases;expect(std::isfinite(velocity.y),"will-end-dragging exposes finite content velocity");
            if(overrideDestination)target->y=destination;
        }
    };
    auto observer=std::make_shared<ScrollDelegate>();root->scroll->delegate=observer;
    for(float fraction:{.25f,.75f}) {
        root->scroll->setContentOffset({0,-expanded+range*fraction},false);frame();
        const auto origin=Timer();const auto input=UIGestureRecognizerTestHarness::begin(window,{200,500});
        UIGestureRecognizerTestHarness::sendAt(window,input.first,input.second,UITouchPhase::moved,{200,489},origin,50);
        UIGestureRecognizerTestHarness::sendAt(window,input.first,input.second,UITouchPhase::moved,{200,488},origin,250);
        const auto releasedOffset=root->scroll->contentOffset().y;
        UIGestureRecognizerTestHarness::sendAt(window,input.first,input.second,UITouchPhase::ended,{200,488},origin,300);
        const auto destination=-expanded+(fraction<.5?0:range);const auto rate=fraction<.5?12.1:16.8;
        for(double time:{.02,.05,.1,.2}) {
            UIScrollViewPhysicsTestHarness::advance(root->scroll,time);frame();
            const auto expected=destination+(releasedOffset-destination)*std::exp(-rate*time);
            expect(std::abs(root->scroll->contentOffset().y-expected)<=.34,"container settling follows the measured asymmetric UIKit response at every sampled frame");
        }
        UIScrollViewPhysicsTestHarness::settle(root->scroll);frame();
        expect(std::abs(bar->frame().height()-(fraction<.5?106:54))<.01,"partial drag settles to the nearest accessory boundary");
    }
    expect(observer->releases==2&&observer->scrolls>0&&root->scroll->delegate.lock()==observer,"container snapping preserves the application's public delegate and callbacks");
    observer->overrideDestination=true;observer->destination=-expanded+range;
    root->scroll->setContentOffset({0,-expanded+range*.2f},false);frame();
    const auto origin=Timer();const auto input=UIGestureRecognizerTestHarness::begin(window,{200,500});
    UIGestureRecognizerTestHarness::sendAt(window,input.first,input.second,UITouchPhase::moved,{200,489},origin,50);
    UIGestureRecognizerTestHarness::sendAt(window,input.first,input.second,UITouchPhase::moved,{200,488},origin,250);
    UIGestureRecognizerTestHarness::sendAt(window,input.first,input.second,UITouchPhase::ended,{200,488},origin,300);
    UIScrollViewPhysicsTestHarness::settle(root->scroll);frame();
    expect(bar->frame().height()==54,"the app may override the container's proposed target content offset");
    auto automatic=new_shared<LargeTitleScreen>("Automatic");nav->pushViewController(automatic,false);frame();
    expect(bar->frame().height()>54,"automatic inherits request even from a scrolled/collapsed predecessor");
    automatic->navigationItem()->setLargeTitleDisplayMode(UINavigationItemLargeTitleDisplayMode::never);frame();
    expect(bar->frame().height()==54,"never removes the out-of-line accessory");
    auto inherited=new_shared<LargeTitleScreen>("Inherited");nav->pushViewController(inherited,false);frame();
    expect(bar->frame().height()==54,"automatic inherits a previous never request");
    inherited->navigationItem()->setLargeTitleDisplayMode(UINavigationItemLargeTitleDisplayMode::always);frame();
    expect(bar->frame().height()>54,"always overrides a previous never request");
    nav->popToRootViewController(false);frame();expect(bar->frame().height()==54,"pop restores the root's collapsed scroll state");
    expect(nav->avoidanceInsets().top==bar->frame().maxY()&&window->overlayInsets().top==bar->frame().height(),
           "collapsed chrome publishes its current edge insets");
    root->scroll->setContentOffset({0,-expanded},false);frame();expect(bar->frame().height()>54,"scrolling back restores the expanded title");
    expect(nav->avoidanceInsets().top==bar->frame().maxY()&&window->overlayInsets().top==bar->frame().height(),
           "the large title expands the window's top overlay inset");
    nav->setNavigationBarHidden(true);frame();expect(root->view()->safeAreaInsets().top==62,"hidden bar releases all accessory safe-area reservation");
    expect(nav->avoidanceInsets().top==window->safeAreaInsets().top&&window->overlayInsets().top==0,
           "hiding the bar releases its overlay inset");
    nav->setNavigationBarHidden(false);frame();expect(bar->frame().height()>54,"showing the bar restores its accessory");
    class LoadedPolicyScreen final:public LargeTitleScreen {
    public:
        LoadedPolicyScreen():LargeTitleScreen("Configured while loading"){}
        void loadView()override {LargeTitleScreen::loadView();navigationItem()->setLargeTitleDisplayMode(UINavigationItemLargeTitleDisplayMode::never);navigationItem()->setRightBarButtonItem(std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::add));}
    };
    auto loadedPolicy=new_shared<LoadedPolicyScreen>();nav->pushViewController(loadedPolicy,true);frame();
    expect(bar->frame().height()==54&&!state.accessories.expandedHeight(),"configuration made during loading determines the incoming accessory layout");
    expect(state.titleInk->layer()->presentation()!=nullptr,"load-time navigation-item configuration does not erase the incoming title animation");
    settle();nav->popViewController(false);frame();
    auto manual=new_shared<UIViewController>();manual->setTitle("Manual selection");manual->navigationItem()->setLargeTitleDisplayMode(UINavigationItemLargeTitleDisplayMode::always);
    auto content=new_shared<UIView>();content->addSubview(new_shared<UIView>());
    auto first=new_shared<UIScrollView>(NXRect{0,0,402,874});first->setBounceVertically(true);first->setContentSize({402,1800});content->addSubview(first);manual->setView(content);manual->setContentScrollView(first,NSDirectionalRectEdge::top);
    nav->pushViewController(manual,false);frame();
    const auto firstTop=first->adjustedContentInset().top;first->setContentOffset({0,-firstTop+80},false);frame();
    expect(bar->frame().height()==54,"explicit content-scroll selection coordinates a non-first branch");
    auto replacement=new_shared<UIScrollView>(NXRect{0,0,402,874});replacement->setBounceVertically(true);replacement->setContentSize({402,1800});content->addSubview(replacement);manual->setContentScrollView(replacement,NSDirectionalRectEdge::top);frame();
    expect(bar->frame().height()==106,"replacing the content scroll view resets to its own expanded resting position");
    first->setContentOffset({0,-firstTop},false);frame();expect(bar->frame().height()==106,"the previous scroll view no longer controls navigation geometry");
    replacement->setContentOffset({0,-replacement->adjustedContentInset().top+80},false);frame();expect(bar->frame().height()==54,"the new scroll view controls subsequent collapse");
    manual->setContentScrollView(nullptr,NSDirectionalRectEdge::top);frame();expect(bar->frame().height()==106,"an obstructed automatic chain leaves a static expanded title after clearing manual selection");
    expect(rejects([&]{root->navigationItem()->setLargeTitleDisplayMode(static_cast<UINavigationItemLargeTitleDisplayMode>(99));}),"invalid large-title modes are rejected");
}
void landscapeSafeAreas(const std::shared_ptr<UIWindow>& window, const std::shared_ptr<Context>& ctx) {
    auto home=new_shared<Screen>("Home");
    auto detail=new_shared<UIViewController>();
    auto list=UICollectionViewCompositionalLayout::list(UICollectionLayoutListConfiguration(
        UICollectionLayoutListConfiguration::Appearance::plain));
    auto collection=new_shared<UICollectionView>(NXRect{},list);
    collection->setAlwaysBounceVertical(true);
    auto background=new_shared<UIView>();
    collection->setBackgroundView(background);
    using Source=UICollectionViewDiffableDataSource<int,int>;
    auto source=std::make_shared<Source>(collection,[](auto,auto,const int& row) -> std::shared_ptr<UICollectionViewCell> {
        if(row==0)return new_shared<UICollectionViewListCell>();
        auto cell=new_shared<UICollectionViewCell>();
        cell->contentView()->setPreservesSuperviewLayoutMargins(true);
        return cell;
    });
    collection->dataSource=source;
    Source::Snapshot items;items.appendSections({0});items.appendItems({0,1},0);source->apply(items,false);
    detail->setView(collection);
    detail->navigationItem()->setRightBarButtonItem(std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::add));
    auto nav=new_shared<UINavigationController>(home);
    window->setRootViewController(nav);
    window->makeKeyAndVisible();
    nav->pushViewController(detail,false);
    auto bar=nav->navigationBar();
    const auto& state=Internal::NavigationBarAccess::state(*bar);

    ctx->size={932,430};ctx->deviceInsets={0,59,21,49};ctx->deviceCorners={55,47,47,55};frame();
    expect(bar->frame().minY()>0 && bar->frame().height()==54,
           "rounded compact landscape reserves a floating row below the top edge");
    expect(!state.left.backgrounds.empty() && state.left.backgrounds.front()->frame().midX()==59 &&
           !state.right.backgrounds.empty() && bar->bounds().width()-state.right.backgrounds.front()->frame().midX()==49,
           "each navigation capsule aligns with its side inset even when asymmetric");
    expect(collection->safeAreaInsets().top==bar->frame().maxY() &&
           collection->adjustedContentInset().top==bar->frame().maxY(),
           "the child reserves the bar region down to its lower edge");
    auto row=list->layoutAttributesForItemAtIndexPath({0,0});
    const auto listCell=collection->cellForItemAtIndexPath({0,0});
    const auto customCell=collection->cellForItemAtIndexPath({1,0});
    expect(row && row->frame.minX()==0 && row->frame.width()==932 && background->frame()==collection->bounds(),
           "plain list cells and the background keep edge-to-edge frames");
    expect(listCell && listCell->contentView()->frame().minX()==59 && listCell->contentView()->frame().maxX()==883 &&
           customCell && customCell->contentView()->layoutMargins().left==75 && customCell->contentView()->layoutMargins().right==65,
           "list and custom cell content respect the lateral safe area");

    collection->setInsetsLayoutMarginsFromSafeArea(false);
    const auto initialBarTop=bar->frame().minY();
    ctx->deviceInsets={0,49,21,59};ctx->deviceCorners={47,68,50,55};frame();
    expect(bar->frame().minY()>initialBarTop && state.left.backgrounds.front()->frame().midX()==49 &&
           bar->bounds().width()-state.right.backgrounds.front()->frame().midX()==68,
           "window geometry changes move the bar down and recalculate both end anchors");
    expect(listCell && listCell->contentView()->frame().minX()==49 && listCell->contentView()->frame().maxX()==873 &&
           customCell && customCell->contentView()->layoutMargins().left==65 && collection->contentOffset().x==0,
           "visible cells adapt to asymmetric safe area changes at the same viewport size");
    collection->setContentInsetAdjustmentBehavior(UIScrollViewContentInsetAdjustmentBehavior::always);frame();
    row=list->layoutAttributesForItemAtIndexPath({0,0});
    expect(row && row->frame.minX()-collection->contentOffset().x==49 && row->frame.width()==824 &&
           list->collectionViewContentSize().width==824 && listCell && listCell->contentView()->frame().minX()==0,
           "horizontal scroll adjustment and list layout reserve the cutout only once");
    nav->setNavigationBarHidden(true);frame();
    expect(collection->safeAreaInsets().top==0 && collection->safeAreaInsets().left==49,
           "hiding the compact bar removes its vertical reservation and keeps hardware insets");
    nav->setNavigationBarHidden(false);frame();

    ctx->deviceCorners={};nav->view()->setNeedsLayout();frame();
    expect(bar->frame().minY()==16 && state.left.backgrounds.front()->frame().minX()==65 &&
           collection->safeAreaInsets().top==60,
           "rectangular insets preserve the full side safe area and add top glass clearance");
    ctx->deviceInsets={0,0,21,0};frame();
    expect(bar->frame().minY()==16 && state.left.backgrounds.front()->frame().minX()==16 &&
           collection->safeAreaInsets().top==60,
           "compact navigation uses the same edge margin at the top and sides");

    ctx->size={1280,720};ctx->deviceInsets={};ctx->density=1;frame();
    expect(bar->frame()==NXRect{0,16,1280,54} &&
           collection->adjustedContentInset().top==bar->frame().maxY(),
           "regular-height fullscreen navigation reserves the missing top clearance once");
    const auto control=state.right.buttons.front()->control;
    const auto glass=state.right.backgrounds.front();
    const auto contact=control->convertToView({control->bounds().midX(),control->bounds().midY()},window);
    const auto [touch,event]=UIGestureRecognizerTestHarness::begin(window,contact);
    GlassInteractionTestHarness::advance(glass,.15);
    const auto scaledOrigin=glass->bounds().origin.applying(glass->interactionTransform());
    const auto scaledTop=glass->convertToView(scaledOrigin,window).y;
    expect(!glass->interactionTransform().isIdentity() && scaledTop>=window->bounds().minY(),
           "a pressed corner button can grow without crossing the window's top edge");
    UIGestureRecognizerTestHarness::send(window,touch,event,UITouchPhase::cancelled,contact);
    GlassInteractionTestHarness::advance(glass,2);

    nav->setNavigationBarHidden(true);frame();
    expect(collection->safeAreaInsets().top==0,"hiding the bar also releases its fallback top clearance");
    nav->setNavigationBarHidden(false);frame();
    ctx->deviceInsets={10,0,0,0};frame();
    expect(bar->frame().minY()==10 && collection->safeAreaInsets().top==64,
           "a reported top safe area supplies the full bar offset without fallback padding");

    ctx->size={402,874};ctx->deviceInsets={62,0,34,0};ctx->deviceCorners={62,54,46,38};ctx->density=3;frame();
    row=list->layoutAttributesForItemAtIndexPath({0,0});
    expect(bar->frame()==NXKit::NXRect{0,62,402,54} && collection->safeAreaInsets().top==116 &&
           row && row->frame.minX()==0 && row->frame.width()==402,
           "rotation restores portrait navigation and full-width list geometry");
}
}
void backHistory(const std::shared_ptr<UIWindow>& window) {
    using namespace std::chrono_literals;
    auto root = new_shared<Screen>("Library");
    auto series = new_shared<Screen>("Series");
    auto chapters = new_shared<Screen>("Chapters");
    auto reader = new_shared<Screen>("Reader");
    auto nav = new_shared<UINavigationController>(root);
    nav->setViewControllers({root, series, chapters, reader});
    window->setRootViewController(nav);
    window->makeKeyAndVisible();
    frame(); settle();
    auto& state = Internal::NavigationBarAccess::state(*nav->navigationBar());
    const auto button = state.left.buttons.front()->menuButton;
    expect(button && button->menu() && !button->showsMenuAsPrimaryAction(),
           "automatic Back keeps a short tap separate from the history menu");
    if (!button || !button->menu()) return;
    const auto history = [&] {
        std::vector<std::string> titles;
        for (const auto& action : button->menu()->children()) titles.push_back(action->title());
        return titles;
    };
    expect(history() == std::vector<std::string>{"Chapters", "Series", "Library"},
           "history excludes the top and lists all earlier controllers nearest first");
    series->setTitle("Updated");
    root->navigationItem()->setBackButtonTitle("Home");
    auto custom = std::make_shared<UIBarButtonItem>("Custom", UIBarButtonItemStyle::plain);
    root->navigationItem()->setBackBarButtonItem(custom);
    custom->setTitle("First");
    expect(history() == std::vector<std::string>{"Chapters", "Updated", "First"},
           "history observes controller titles and custom Back titles take precedence");
    root->navigationItem()->setBackBarButtonItem(nullptr);
    expect(history().back() == "Home", "backButtonTitle takes precedence over the controller title");
    root->navigationItem()->setBackButtonTitle(std::nullopt);
    chapters->navigationItem()->setTitle("Updated");
    const auto stale = std::dynamic_pointer_cast<UIAction>(button->menu()->children().back());
    const auto point = button->convertToView({button->bounds().midX(), button->bounds().midY()}, window);
    auto [touch, event] = UIGestureRecognizerTestHarness::begin(window, point);
    std::this_thread::sleep_for(540ms);
    DispatchQueueTestHarness::pump();
    expect(button->isHeld() && nav->topViewController() == reader,
           "holding Back presents history without popping");
    UIGestureRecognizerTestHarness::send(window, touch, event, UITouchPhase::ended, point);
    expect(button->isHeld() && nav->topViewController() == reader, "release does not also perform Back");
    const auto target = std::dynamic_pointer_cast<UIAction>(button->menu()->children()[1]);
    target->perform();
    settle(); frame();
    expect(!button->isHeld() && nav->topViewController() == series && nav->viewControllers().size() == 2 &&
               chapters->appearances == 0 && chapters->parent().expired(),
           "duplicate labels target the selected controller in one pop without showing skipped screens");
    expect(history() == std::vector<std::string>{"Library"}, "single destination still has a menu");
    stale->perform();
    expect(nav->topViewController() == series, "actions from a former stack cannot pop the current one");
    std::this_thread::sleep_for(580ms);
    DispatchQueueTestHarness::pump();
    frame(); settle();
    auto [tap, tapEvent] = UIGestureRecognizerTestHarness::begin(window, point);
    UIGestureRecognizerTestHarness::send(window, tap, tapEvent, UITouchPhase::ended, point);
    settle(); frame();
    expect(nav->topViewController() == root && state.left.buttons.empty() && !state.backButton->menu(),
           "a tap pops once and removes the automatic item and history at the root");
    nav->setViewControllers({root, series, reader});
    frame(); settle();
    const auto carrier = state.left.groups.front().view;
    const auto back = state.left.buttons.front()->menuButton;
    auto [hold, holdEvent] = UIGestureRecognizerTestHarness::begin(window, point);
    std::this_thread::sleep_for(540ms);
    DispatchQueueTestHarness::pump();
    UIGestureRecognizerTestHarness::send(window, hold, holdEvent, UITouchPhase::ended, point);
    std::this_thread::sleep_for(560ms);
    DispatchQueueTestHarness::pump();
    expect(back->isHeld(), "history reopens on a replacement stack");
    std::dynamic_pointer_cast<UIAction>(back->menu()->children().back())->perform();
    std::this_thread::sleep_for(450ms);
    frame();
    expect(nav->topViewController() == root &&
               (carrier->superview().expired() || carrier->isHidden() || carrier->alpha() == 0),
           "returning menu glass cannot revive the discarded Back button at the root");
    settle(); frame();
    reader->navigationItem()->setHidesBackButton(true);
    nav->pushViewController(reader, false);
    expect(state.left.buttons.empty() && !state.backButton->menu(), "hidden Back has no history control");
    reader->navigationItem()->setHidesBackButton(false);
    reader->navigationItem()->setLeftBarButtonItem(custom);
    expect(!state.left.buttons.front()->back && !state.left.buttons.front()->menuButton,
           "custom leading actions do not inherit history");
    reader->navigationItem()->setLeftItemsSupplementBackButton(true);
    expect(state.left.buttons.size() == 2 && state.left.buttons.front()->menuButton,
           "supplemental items preserve history");
    window->setRootViewController(nullptr);
    settle();
}

void navigationMenuGlassLifecycle(const std::shared_ptr<UIWindow>& window) {
    using namespace std::chrono_literals;
    for (const bool sharesBackground : {true, false}) {
        auto controller = new_shared<LargeTitleScreen>("Menus");
        auto searchController = new_shared<UISearchController>();
        controller->navigationItem()->setSearchController(searchController);
        std::vector<std::shared_ptr<UIMenuElement>> actions;
        for (const auto* title : {"Copy", "Move", "Rename", "Share", "Open", "Print", "Save"})
            actions.push_back(std::make_shared<UIAction>(title));
        auto menu = UIMenu::menuWithChildren(actions);
        auto item = std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::add, menu);
        auto neighbor = std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::search);
        item->setSharesBackground(sharesBackground);
        controller->navigationItem()->setRightBarButtonItems({item, neighbor});

        auto navigation = new_shared<UINavigationController>(controller);
        navigation->navigationBar()->setPrefersLargeTitles(true);
        window->setRootViewController(navigation);
        window->makeKeyAndVisible();
        frame();
        settle();

        auto& bar = Internal::NavigationBarAccess::state(*navigation->navigationBar());
        const auto glassGroup = bar.glass->contentView();
        const auto normalMembers = glassGroup->subviews();
        const auto host = bar.right.buttons.front()->control->superview().lock();
        const auto restingTransform = host->transform();
        const auto restingAlpha = host->alpha();
        const auto button = bar.right.buttons.front()->menuButton;
        const auto search = searchController->searchBar();
        const auto marker = new_shared<UIView>(NXRect{search->bounds().width() - 112, search->bounds().midY() - 8, 16, 16});
        marker->setBackgroundColor(UIColor(255, 0, 0));
        marker->setUserInteractionEnabled(false);
        search->addSubview(marker);
        const auto sample = marker->convertToView({8, 8}, window);
        const auto sampleWindow = [&] {
            constexpr int scale = 3;
            auto surface = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(
                window->bounds().width() * scale, window->bounds().height() * scale));
            auto* canvas = surface->getCanvas();
            canvas->clear(SK_ColorWHITE);
            canvas->scale(scale, scale);
            window->layer()->presentationOrSelf()->skiaRender(canvas);
            SkBitmap pixel;
            pixel.allocN32Pixels(1, 1);
            expect(surface->readPixels(pixel, sample.x * scale, sample.y * scale), "menu overlap pixel is readable");
            return pixel.getColor(0, 0);
        };
        expect(sampleWindow() == SK_ColorRED, "the search accessory is visible before presentation");
        button->performPrimaryAction();

        const auto bubble = std::dynamic_pointer_cast<BackdropEffectView>(glassGroup->subviews().back());
        expect(button->isHeld() && glassGroup->subviews().size() == normalMembers.size() + 1 &&
               bubble,
               "navigation menu mounts its glass in the bar's Glass container");
        if (!bubble) return;
        std::this_thread::sleep_for(580ms);
        DispatchQueueTestHarness::pump();
        window->drawAndLayoutTreeIfNeeded();
        expect(bubble->superview().lock() == glassGroup,
               "resting navigation menu retains its glass container and material identity");
        auto opaqueMaterial = *bubble->glassEffect();
        opaqueMaterial.setTintOpacity(1);
        opaqueMaterial.setTintColor(UIColor::white);
        bubble->setEffect(opaqueMaterial);
        const auto sampleInMenu = window->convertToView(sample, bubble);
        expect(bubble->bounds().contains(sampleInMenu), "the menu face overlaps the search accessory");
        expect(SkColorGetG(sampleWindow()) > 180, "the menu glass covers the overlapping search accessory");

        const auto bounds = window->bounds();
        const NXKit::NXPoint outside{bounds.minX() + bounds.width() * .15f, bounds.minY() + bounds.height() * .75f};
        const auto dismissalControl = std::dynamic_pointer_cast<UIControl>(window->hitTest(outside, nullptr));
        expect(dismissalControl && dismissalControl == window->subviews().back(),
               "an outside touch hits the menu's dismissal control above the Glass container");
        const auto [touch, event] = UIGestureRecognizerTestHarness::begin(window, outside);
        UIGestureRecognizerTestHarness::send(window, touch, event, UITouchPhase::ended, outside);
        expect(!button->isHeld() && bubble->superview().lock() == glassGroup,
               "dismissal keeps the same material grouped during closing");
        std::this_thread::sleep_for(570ms);
        DispatchQueueTestHarness::pump();
        expect(glassGroup->subviews() == normalMembers && bubble->superview().expired() &&
               host->transform() == restingTransform && host->alpha() == restingAlpha,
               "closing removes the bubble and restores the original navigation platter");
        expect(sampleWindow() == SK_ColorRED, "the search accessory is visible after dismissal");
        window->setRootViewController(nullptr);
        settle();
    }
}

void preferredZoomLifecycle(const std::shared_ptr<NXKit::UIWindow>& window) {
    using namespace NXKit;
    auto root = new_shared<Screen>("Zoom source");
    auto destination = new_shared<Screen>("Zoom destination");
    auto sourceView = new_shared<UIView>(NXRect{32, 132, 84, 48});
    root->view()->addSubview(sourceView);
    auto navigation = new_shared<UINavigationController>(root);
    window->setRootViewController(navigation);
    window->makeKeyAndVisible();
    frame();
    settle();

    int calls = 0;
    destination->setPreferredTransition(UIViewController::Transition::zoom([&](const auto& context) {
        ++calls;
        expect(context.zoomedViewController == destination && context.sourceViewController == root,
               "zoom provider receives the same controller roles in each direction");
        return sourceView;
    }));
    navigation->pushViewController(destination, true);
    expect(calls == 1, "animated push asks the zoom source provider");
    settle();
    expect(navigation->visibleViewController() == destination && destination->appearances == 1,
           "preferred push zoom completes through normal navigation lifecycle");
    navigation->popViewController(true);
    expect(calls == 2, "animated pop resolves its source again");
    settle();
    expect(navigation->visibleViewController() == root && destination->disappearances == 1,
           "preferred pop zoom restores navigation content");
    destination->setPreferredTransition(std::nullopt);
    window->setRootViewController(nullptr);
    settle();
}

static void keyboardAnimationTiming() {
    auto field = new_shared<UIView>();
    auto title = new_shared<UIView>();
    bool finished = false;
    UIView::animate(.22, 0, UIViewAnimationOptions(curveLinear | allowUserInteraction), [&] {
        Internal::PresentationViewAccess::paceKeyboardTransition();
        field->setAlpha(0);
        title->setAlpha(0);
    }, [&](bool completed) { finished = completed; });
    const Timer first(75), second(160), later(240), end(400);
    for (auto layer : {field->layer(), title->layer()}) {
        layer->animateAt(first);
        layer->animateAt(first);
    }
    const auto alpha = [](const auto& view) { return view->layer()->presentationOrSelf()->opacity(); };
    expect(alpha(field) > .9f && alpha(field) < 1 && alpha(field) == alpha(title),
           "native focus delay does not skip the start of the search collapse");
    for (auto layer : {title->layer(), field->layer()}) layer->animateAt(second);
    expect(alpha(field) > .8f && alpha(field) < .9f && alpha(field) == alpha(title),
           "first keyboard layout cannot advance one layer ahead of another");
    for (auto layer : {field->layer(), title->layer()}) layer->animateAt(later);
    expect(!finished && alpha(field) > .4f && alpha(field) < .6f,
           "completion and interpolation share the adjusted clock");
    for (auto layer : {field->layer(), title->layer()}) layer->animateAt(end);
    expect(finished && !field->layer()->presentation() && !title->layer()->presentation(),
           "search presentation completes on the adjusted timeline");
}

int main(int argc,char**argv){
    auto ctx=std::make_shared<Context>();if(argc>3)ctx->dark=std::string(argv[3])=="dark";SkiaCtx::_main=ctx;UIApplication::shared=new_shared<UIApplication>();UIApplication::shared->delegate=std::make_shared<UIApplicationDelegate>();
    keyboardAnimationTiming();
    auto a=new_shared<Screen>("Home"),b=new_shared<Screen>("Details"),c=new_shared<Screen>("Editor");
    int invoked=0;
    auto more=std::make_shared<UIBarButtonItem>(UIImage::systemImageNamed("ellipsis",20,400,3),UIBarButtonItemStyle::plain,UIAction("More",[&]{++invoked;}));
    a->navigationItem()->setLeftBarButtonItem(std::make_shared<UIBarButtonItem>("Close",UIBarButtonItemStyle::plain));
    a->navigationItem()->setRightBarButtonItems({std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::add),more});b->navigationItem()->setRightBarButtonItems({more});c->navigationItem()->setRightBarButtonItem(std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::done));
    auto nav=new_shared<UINavigationController>(a);auto delegate=std::make_shared<Delegate>();nav->setDelegate(delegate);
    expect(a->navigationController()==nav&&!a->viewIsLoaded()&&!nav->viewIsLoaded(),"navigation containment precedes loading");
    expect(nav->avoidanceInsets()==UIEdgeInsets::zero&&!nav->viewIsLoaded(),"reading avoidance insets preserves lazy loading");
    auto window=new_shared<UIWindow>();UIApplication::shared->delegate->window=window;window->setRootViewController(nav);window->makeKeyAndVisible();frame();
    auto bar=nav->navigationBar();auto& state=Internal::NavigationBarAccess::state(*bar);
    expect(bar->delegate()==nav&&bar->items().size()==1,"controller owns and synchronizes bar delegate/items");
    expect(rejects([&]{bar->setItems({});})&&rejects([&]{bar->setDelegate(nullptr);}),"managed bar mutations route through the controller");
    expect(a->view()->safeAreaInsets().top==116,"inline bar reservation matches native portrait UIKit");
    expect(nav->avoidanceInsets().top==116&&window->overlayInsets().top==54,
           "the inline navigation bar extends the top avoidance area beyond the device safe area");
    expect(state.right.buttons[0]->control->frame().minX()>state.right.buttons[1]->control->frame().minX(),"right bar button array is rightmost first");
    state.right.buttons[1]->control->performPrimaryAction();expect(invoked==1,"bar action invokes the latest closure");
    more->setEnabled(false);state.right.buttons[1]->control->performPrimaryAction();expect(invoked==1&&!state.right.buttons[1]->control->canBecomeFocused(),"disabled bar buttons neither activate nor focus");more->setEnabled(true);
    std::ofstream report;if(argc>1)report.open(argv[1]);
    bool first=true;auto capture=[&](const char* name){frame();if(!report)return;if(!first)report<<',';first=false;report<<"{\"name\":\""<<name<<"\",\"stack\":[";bool comma=false;for(const auto& child:nav->viewControllers()){if(comma)report<<',';comma=true;report<<'"'<<child->title()<<'"';}report<<"],\"top\":\""<<(nav->topViewController()?nav->topViewController()->title():"nil")<<"\",\"bar\":";rect(report,bar->frame());const auto safe=nav->topViewController()->view()->safeAreaInsets();report<<",\"safe\":["<<safe.top<<','<<safe.bottom<<"],\"groups\":[";bool delimiter=false;for(const auto* side:{&state.left,&state.right})for(const auto& bg:side->backgrounds)if(!bg->isHidden()&&bg->alpha()>.01f){if(delimiter)report<<',';delimiter=true;rect(report,bg->frame());}report<<"]}";};
    if(report)report<<"{\"states\":[";
    UIGestureRecognizerTestHarness::touch(window);settle();
    capture("root");if(argc>2)snapshot(window,std::string(argv[2])+"/root.ppm",2);
    standalone();
    {
        auto search = new_shared<UISearchBar>();
        const auto searchField=search->searchTextField()->superview().lock();
        search->setFrame({0,0,402,0});search->layoutIfNeeded();
        expect(searchField->clipsToBounds() && searchField->bounds().height()==0,
               "collapsed search clips its private content to the zero-height row");
        search->setFrame({0,0,402,54});search->layoutIfNeeded();
        expect(searchField->bounds().height()==44,
               "expanded search restores the native field height");
        search->setText("Search");search->setShowsCancelButton(true);
        search->setFrame({0,0,402,22});search->layoutIfNeeded();
        const auto clear=visibleSearchAccessory(searchField);
        const auto fieldMaterial=searchField->superview().lock();
        const auto cancel=std::dynamic_pointer_cast<UIButton>(fieldMaterial->superview().lock()->subviews().back());
        expect(bool(cancel), "the separate Cancel control is a button");
        expect(clear->frame().midY()==11&&clear->subviews().front()->frame().height()==20&&
               cancel->frame().height()==22&&cancel->frame().midY()==11,
               "the clear icon stays centered and the glass close fits the standalone row");
        const auto centerInSearch=[&](const std::shared_ptr<UIView>& view) {
            return view->convertToView({view->bounds().midX(),view->bounds().midY()},search);
        };
        expect(search->hitTest(centerInSearch(clear),nullptr)==clear&&
               search->hitTest(centerInSearch(cancel),nullptr)==cancel,
               "clear and cancel remain tappable at their visible centers");
        expect(search->searchTextField()->alpha()==1&&searchField->subviews()[2]->alpha()==1,
               "a standalone search bar retains its content opacity when constrained");
        search->setFrame({0,0,42,18});search->layoutIfNeeded();
        const auto cancelGlyph=cancel->contentView();
        expect(cancelGlyph && cancel->frame().maxX()<=34 && cancelGlyph->bounds().height()<=18 &&
               centerInSearch(cancelGlyph)==centerInSearch(cancel),
               "the centered Cancel glyph fits a narrow row without extending past its trailing margin");
        auto grouped = new_shared<UINavigationBar>(NXKit::NXRect{0,0,402,54});
        auto iconSurface = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(78,78));
        auto icon = std::make_shared<UIImage>(std::make_shared<NXKit::CGImage>(iconSurface->makeImageSnapshot()),3);
        auto item = std::make_shared<UINavigationItem>();
        auto firstItem = std::make_shared<UIBarButtonItem>();firstItem->setImage(icon);
        auto secondItem = std::make_shared<UIBarButtonItem>();secondItem->setImage(icon);
        item->setTrailingItemGroups({UIBarButtonItemGroup::fixedGroup({firstItem,secondItem})});
        grouped->setItems({item});grouped->layoutIfNeeded();
        const auto& groups = Internal::NavigationBarAccess::state(*grouped).right.groups;
        expect(groups.size()==1 && groups.front().view->frame()==NXKit::NXRect{282,0,104,44},
               "grouped twenty-six-point symbols retain native item padding and right alignment");
    }
    struct Motion {double t;NXRect left,right;};std::vector<Motion> motion,popMotion;
    const auto originalLeft=state.left.backgrounds.front()->frame(),originalRight=state.right.backgrounds.front()->frame();
    operation="push";const auto background=state.right.backgrounds.front();const auto oldWidth=background->frame().width();
    const auto transform=NXAffineTransform::scale(.97f);a->view()->setTransform(transform);
    const auto motionOrigin=Timer();nav->pushViewController(b,true);expect(nav->topViewController()==b&&nav->visibleViewController()==b&&a->disappearances==0,"animated push updates stack before appearance completion");
    for(const auto& screen:{a,b}) {
        const auto host=screen->view()->superview().lock();
        expect(host->clipsToBounds()&&host->effectiveRadius(UIRectCorner::topLeft)==62&&host->effectiveRadius(UIRectCorner::bottomRight)==38,"animated push cards preserve independent screen corners");
    }
    expect(state.right.backgrounds.front()==background&&background->layer()->presentation(),"morph retains and animates the trailing glass carrier");
    expect(background->frame().width()<oldWidth&&background->layer()->presentation()->bounds().width()>background->frame().width(),"presentation width starts at the outgoing shared capsule");
    auto sampleMotion=[&](Timer origin,std::vector<Motion>& output){
        if(report)for(int i=0;i<=120;++i) {
        const auto t=i/120.0;auto now=origin;const auto micros=long(t*1000000)+now.startTime.tv_usec;
        now.startTime.tv_sec+=micros/1000000;now.startTime.tv_usec=micros%1000000;
        const auto left=state.left.backgrounds.front()->layer(),right=state.right.backgrounds.front()->layer();
        left->animateAt(now);right->animateAt(now);
        auto presentedFrame=[](const auto& layer){const auto p=layer->presentationOrSelf();const auto size=p->bounds().size;const auto pos=p->position(),anchor=p->anchorPoint();return NXRect{pos.x-size.width*anchor.x,pos.y-size.height*anchor.y,size.width,size.height};};
        output.push_back({t,presentedFrame(left),presentedFrame(right)});
    }
    };
    sampleMotion(motionOrigin,motion);
    capture("push-immediate");settle();capture("pushed");if(argc>2)snapshot(window,std::string(argv[2])+"/pushed.ppm",2);
    expect(!b->view()->superview().lock()->clipsToBounds()&&b->view()->superview().lock()->effectiveRadius(UIRectCorner::allCorners)==0,"push completion clears temporary card styling");
    expect(a->view()->transform()==transform&&a->disappearances==1&&b->appearances==1,"container transitions preserve content transforms and balance appearance");
    a->view()->setTransform(NXAffineTransform::identity);
    operation="push-prominent";nav->pushViewController(c,true);settle();capture("editor");
    operation="pop";expect(nav->popViewController(true)==c,"pop returns its removed controller");capture("pop-immediate");
    for(const auto& screen:{b,c})expect(screen->view()->superview().lock()->clipsToBounds()&&screen->view()->superview().lock()->effectiveRadius(UIRectCorner::topLeft)==62,"animated pop clips both moving cards");
    settle();capture("popped");
    expect(c->parent().expired()&&b->navigationController()==nav,"completed pop detaches only removed children");
    const auto popLeft=state.left.backgrounds.front()->frame(),popRight=state.right.backgrounds.front()->frame();
    operation="pop-root";const auto popOrigin=Timer();nav->popToRootViewController(true);sampleMotion(popOrigin,popMotion);settle();capture("root-restored");expect(!nav->popViewController(false),"a navigation controller preserves its root");
    operation="replace";nav->setViewControllers({a,c},false);capture("replaced");
    operation="hidden";nav->setNavigationBarHidden(true);capture("hidden");
    operation="shown";nav->setNavigationBarHidden(false);capture("shown");
    if(report){report<<"],\"events\":[";bool comma=false;for(const auto& [op,event]:events){if(comma)report<<',';comma=true;report<<"{\"operation\":\""<<op<<"\",\"event\":\""<<event<<"\"}";}report<<"],\"motionFrom\":[";rect(report,originalLeft);report<<',';rect(report,originalRight);report<<"],\"motion\":[";
        bool delimiter=false;for(const auto& sample:motion){if(delimiter)report<<',';delimiter=true;report<<"{\"t\":"<<sample.t<<",\"groups\":[";rect(report,sample.left);report<<',';rect(report,sample.right);report<<"]}";}report<<"],\"popMotionFrom\":[";rect(report,popLeft);report<<',';rect(report,popRight);report<<"],\"popMotion\":[";
        delimiter=false;for(const auto& sample:popMotion){if(delimiter)report<<',';delimiter=true;report<<"{\"t\":"<<sample.t<<",\"groups\":[";rect(report,sample.left);report<<',';rect(report,sample.right);report<<"]}";}report<<"]}\n";report.close();}
    expect(rejects([&]{nav->pushViewController(c,false);})&&rejects([&]{nav->pushViewController(nav,false);}),"duplicates and cycles reject before mutation");
    a->onDisappear=[&]{a->onDisappear=nullptr;nav->pushViewController(c,true);};nav->setViewControllers({a},false);nav->pushViewController(b,true);settle();
    expect(nav->topViewController()==c&&nav->viewControllers().size()==3,"reentrant lifecycle pushes serialize and preserve requests");
    nav->popToRootViewController(false);nav->pushViewController(b,true);expect(nav->popViewController(true)==b,"queued pop reserves the requested stack result");expect(nav->topViewController()==b,"queued pop does not mutate the active push");settle();expect(nav->topViewController()==a,"queued pop drains after push completion");
    {
        struct InteractiveTitle final : UIView {
            NXKit::NXSize sizeThatFits(NXKit::NXSize) override { return {180, 44}; }
        };
        auto title = new_shared<InteractiveTitle>();
        a->navigationItem()->setTitleView(title);
        frame();
        for (int i = 0; i < 3; ++i) {
            auto control = new_shared<UIControl>();
            control->setFrame({60.f * i, 0, 60, 44});
            title->addSubview(control);
            auto point = control->convertToView({30, 22}, bar);
            expect(bar->hitTest(point, nullptr) == control, "bar item glass passes taps to custom title controls");
        }
    }
    auto customTitle=new_shared<UILabel>();customTitle->setText("Custom title");a->navigationItem()->setTitleView(customTitle);frame();
    expect(customTitle->superview().lock()==bar&&customTitle->frame().width()>0,"custom title views mount and lay out in the bar");
    a->navigationItem()->setTitleView(nullptr);expect(customTitle->superview().expired(),"clearing a title view detaches it");
    auto custom=new_shared<UIButton>();custom->setFrame({0,0,80,44});auto customItem=std::make_shared<UIBarButtonItem>(custom);
    a->navigationItem()->setLeftBarButtonItem(customItem);frame();expect(custom->isDescendantOf(state.left.buttons[0]->control),"custom bar button views mount through their item");
    window->setTintColor(UIColor::systemRed);expect(state.right.buttons[0]->image->tintColor()==UIColor::label,"ancestor accent does not replace ordinary navigation label ink");window->setTintColor(std::nullopt);
    a->show(b);settle();expect(nav->topViewController()==b,"child show routes through its UIKit navigation container");
    expect(nav->registeredAction("UIKit.navigationController.back")->canPerform(),"semantic Back is discoverable through Core responders");
    b->navigationItem()->setHidesBackButton(true);expect(state.left.buttons.empty(),"hidesBackButton removes the automatic back presentation");
    auto supplemental=std::make_shared<UIBarButtonItem>("Edit",UIBarButtonItemStyle::plain);
    b->navigationItem()->setLeftBarButtonItem(supplemental);b->navigationItem()->setHidesBackButton(false);b->navigationItem()->setLeftItemsSupplementBackButton(true);
    expect(state.left.buttons.size()==2&&state.left.buttons.front()->back,"custom left items can supplement the automatic back button");
    b->navigationItem()->setLeftBarButtonItem(nullptr);b->navigationItem()->setLeftItemsSupplementBackButton(false);
    state.left.buttons.front()->control->performPrimaryAction();settle();
    expect(nav->topViewController()==a&&!nav->registeredAction("UIKit.navigationController.back")->canPerform(),"automatic bar Back pops and becomes unavailable at the root");
    a->setTitle("Updated");expect(a->navigationItem()->title()=="Updated"&&bar->topItem()->title()=="Updated","default navigation title updates live");a->navigationItem()->setTitle("Explicit");a->setTitle("Other");expect(bar->topItem()->title()=="Explicit","explicit navigation title survives controller title changes");
    const auto add=a->navigationItem()->rightBarButtonItems().front();
    const auto originalAction=add->primaryAction();int adds=0;add->setPrimaryAction(UIAction("Add",[&]{++adds;}));
    for(const auto style:{UIBarButtonItemStyle::plain,UIBarButtonItemStyle::prominent}) {
        add->setStyle(style);frame();
        for(size_t index:{size_t(0),size_t(1)}) {
            const auto control=state.right.buttons[index]->control;
            const auto point=control->convertToView({control->bounds().width()*.5f,22},window);
            const auto before=index==0?adds:invoked;
            auto [touch,event]=UIGestureRecognizerTestHarness::begin(window,point);
            int responding=0;
            for(const auto& glass:state.right.backgrounds){GlassInteractionTestHarness::advance(glass,.15);responding+=!glass->interactionTransform().isIdentity();}
            expect(responding==1,"routed button presses deform exactly their shared or prominent glass carrier");
            UIGestureRecognizerTestHarness::send(window,touch,event,UITouchPhase::ended,point);
            expect((index==0?adds:invoked)==before+1,"interactive glass preserves single button action delivery");
            for(const auto& glass:state.right.backgrounds){GlassInteractionTestHarness::advance(glass,2);expect(glass->interactionTransform().isIdentity(),"released navigation glass returns to rest");}
        }
    }
    const auto moreControl=state.right.buttons[1]->control;
    const auto contact=moreControl->convertToView({moreControl->bounds().width()*.5f,22},window);
    const auto beforeCancel=invoked;auto [contactTouch,contactEvent]=UIGestureRecognizerTestHarness::begin(window,contact);
    UIGestureRecognizerTestHarness::send(window,contactTouch,contactEvent,UITouchPhase::moved,contact+NXKit::NXPoint(-10,8));
    for(const auto& glass:state.right.backgrounds)GlassInteractionTestHarness::advance(glass,.15);
    expect(!state.right.backgrounds[1]->interactionTransform().isIdentity(),"dragged navigation presses retain material feedback");
    UIGestureRecognizerTestHarness::send(window,contactTouch,contactEvent,UITouchPhase::cancelled,contact);
    for(const auto& glass:state.right.backgrounds){GlassInteractionTestHarness::advance(glass,2);expect(glass->interactionTransform().isIdentity(),"cancelled navigation presses settle");}
    expect(invoked==beforeCancel,"cancelled material tracking does not invoke its button");
    more->setEnabled(false);auto [disabledTouch,disabledEvent]=UIGestureRecognizerTestHarness::begin(window,contact);
    for(const auto& glass:state.right.backgrounds){GlassInteractionTestHarness::advance(glass,.15);expect(glass->interactionTransform().isIdentity(),"disabled navigation buttons do not press their material");}
    UIGestureRecognizerTestHarness::send(window,disabledTouch,disabledEvent,UITouchPhase::ended,contact);more->setEnabled(true);
    add->setStyle(UIBarButtonItemStyle::plain);add->setPrimaryAction(originalAction);
    a->setAdditionalSafeAreaInsets({7,0,0,0});frame();expect(a->additionalSafeAreaInsets().top==7&&a->view()->safeAreaInsets().top==123,"navigation reservations preserve application insets");
    nav->setNavigationBarHidden(true,true);settle();frame();expect(a->view()->safeAreaInsets().top==69,"hiding chrome removes only the bar reservation");nav->setNavigationBarHidden(false,true);settle();frame();expect(!bar->isHidden()&&bar->alpha()==1,"animated show restores chrome visibility");
    for(float scale:{1.f,2.f,3.f})for(bool dark:{false,true}){ctx->density=scale;ctx->dark=dark;frame();bar->drawAndLayoutTreeIfNeeded();expect(bar->traitCollection()->displayScale()==scale,"bar inherits density and theme");}
    ctx->size={844,390};frame();expect(bar->frame().width()==844&&bar->sizeThatFits({844,390}).height==44,"compact-height layout uses the inline compact bar");
    backHistory(window);
    navigationMenuGlassLifecycle(window);
    preferredZoomLifecycle(window);
    window->setRootViewController(nullptr);UIApplication::shared->delegate->window.reset();std::weak_ptr<UINavigationController> weak=nav;nav.reset();expect(weak.expired()&&!bar->delegate(),"retaining a managed bar does not retain its controller");
    UIApplication::shared->delegate->window=window;grouping(window,ctx,argc>4?argv[4]:nullptr,argc>5?argv[5]:nullptr);opticalMotion(window,ctx);navigationInk(window,ctx);stableBack(window,ctx);ctx->size={402,874};ctx->density=3;ctx->dark=true;frame();shortLargeTitle(window);shortNavigationAccessories(window);searchCollapse(window);searchTransitions(window);searchActivation(window);statusBarTap(window);pullNavigationRows(window);rotateGrid(window,ctx);largeTitles(window);landscapeSafeAreas(window,ctx);UIApplication::shared->delegate->window.reset();
    UIApplication::shared.reset();SkiaCtx::_main.reset();if(!failures)std::cout<<"UIKit navigation tests passed\n";return failures?1:0;
}
