#include <UILabel.h>
#include <NSDirectionalEdgeInsets.h>
#include <UIImage.h>
#include <SkiaCtx.h>
#include "include/core/SkBitmap.h"
#ifdef __APPLE__
#include "include/ports/SkFontMgr_mac_ct.h"
#include <TargetConditionals.h>
#endif
#include <cmath>
#include <iostream>
#include <limits>

using namespace NXKit;
namespace NXKit {
class GlassMaterialTestHarness {
public:
    static auto traits(NXFloat scale,bool dark) {
        auto result=std::make_shared<UITraitCollection>();
        result->_displayScale=NXFloat(scale);
        result->_userInterfaceStyle=dark?UIUserInterfaceStyle::dark:UIUserInterfaceStyle::light;
        return result;
    }
};
}
namespace {
int failures=0,cases=0;
void expect(bool result,const char* message){++cases;if(!result){++failures;std::cerr<<"FAIL: "<<message<<'\n';}}
template<class F>bool rejects(F&& body){try{body();}catch(const std::invalid_argument&){return true;}catch(const std::out_of_range&){return true;}return false;}
class Context final:public SkiaCtx {
public:
    Context(){
#ifdef __APPLE__
        fontMgr=SkFontMgr_New_CoreText(nullptr);
#endif
    }
    NXKit::NXSize getSize() override{return {500,500};}
    sk_sp<SkSurface> getBackbufferSurface() override{return nullptr;}
    void swapBuffers() override{}
    bool platformRunLoop(std::function<bool()>) override{return false;}
protected:
    skgpu::graphite::Context* graphiteContext() override{return nullptr;}
    skgpu::graphite::Recorder* graphiteRecorder() override{return nullptr;}
};
class Root final:public UIView {
public:
    explicit Root(std::shared_ptr<UITraitCollection> traits){_traitCollection=std::move(traits);}
};
SkBitmap raster(const std::shared_ptr<UILabel>& label) {
    label->draw();
    auto contents=label->layer()->contents();
    SkBitmap result;
    if(!contents)return result;
    result.allocN32Pixels(int(contents->size().width),int(contents->size().height));
    if(!contents->pointee->readPixels(nullptr,result.pixmap(),0,0))return {};
    return result;
}
void values() {
    const NSDirectionalEdgeInsets insets{1,2,3,4};
    expect(insets.resolvedInsets()==UIEdgeInsets(1,2,3,4)&&insets.resolvedInsets(true)==UIEdgeInsets(1,4,3,2),"directional insets resolve both layout directions");
    UITextAttributes red;red.foregroundColor=UIColor::red;red.fontWeight=600;
    NSAttributedString value("Hello 😀 text",red);
    UITextAttributes larger;larger.fontSize=24;
    value.addAttributes(larger,6,4);
    auto copy=value;
    UITextAttributes blue;blue.foregroundColor=UIColor::blue;copy.addAttributes(blue,0,5);
    expect(value.attributesAtByteIndex(0).foregroundColor==UIColor::red&&copy.attributesAtByteIndex(0).foregroundColor==UIColor::blue,"attributed copies have independent overlapping runs");
    expect(value.attributesAtByteIndex(7).fontSize==24&&value.attributesAtByteIndex(7).fontWeight==600,"overlap merges rather than drops inherited attributes");
    expect(value.resolvedRuns().size()==3,"overlapping attribute input resolves into three disjoint runs");
    expect(rejects([&]{value.addAttributes({},7,1);}),"attributed ranges reject split UTF-8 codepoints");
    expect(rejects([&]{value.addAttributes({},100,1);}),"attributed ranges reject out of bounds");
    expect(rejects([&]{UITextAttributes a;a.fontSize=0;NSAttributedString invalid("bad",a);}),"attributed font sizes reject zero");
    expect(rejects([&]{UITextAttributes a;a.kern=std::numeric_limits<float>::quiet_NaN();NSAttributedString invalid("bad",a);}),"attributed metrics reject nonfinite values");
    expect(rejects([&] {
        UITextAttributes attributes;
        attributes.shadow = UITextShadow{UIColor::red, {0, 0}, -1};
        NSAttributedString invalid("bad", attributes);
    }), "attributed shadows reject negative blur");
    auto symbol=UIImageSymbolConfiguration::configurationWithPointSize(25,UIImageSymbolWeight::bold,UIImageSymbolScale::small);
    auto combined=symbol.configurationByApplyingConfiguration(UIImageSymbolConfiguration::configurationWithWeight(UIImageSymbolWeight::light));
    expect(combined.pointSize()==25&&combined.weight()==UIImageSymbolWeight::light&&combined.scale()==UIImageSymbolScale::small,"symbol configuration merge retains unrelated metrics");
    expect(!combined.configurationWithoutPointSizeAndWeight().pointSize()&&!combined.configurationWithoutWeight().weight()&&!combined.configurationWithoutScale().scale(),"symbol configuration metric removal");
    expect(rejects([]{UIImageSymbolConfiguration::configurationWithPointSize(-1);})&&rejects([]{UIImageSymbolConfiguration::configurationWithScale(UIImageSymbolScale(99));}),"symbol configuration rejects invalid metrics");
    SkBitmap sourcePixels;sourcePixels.allocN32Pixels(20,40);sourcePixels.eraseColor(SK_ColorBLUE);
    auto rasterImage=std::make_shared<UIImage>(std::make_shared<NXKit::CGImage>(sourcePixels.asImage()),2);
    expect(rasterImage->alignmentRectInsets()==UIEdgeInsets{}&&!rasterImage->hasBaseline()&&rasterImage->baselineOffsetFromBottom()==0,"raster images default to zero alignment insets and no baseline");
    const auto aligned=rasterImage->imageWithAlignmentRectInsets({-1,2,3,4});
    const auto baseline=aligned->imageWithBaselineOffsetFromBottom(0);
    expect(baseline->hasBaseline()&&baseline->baselineOffsetFromBottom()==0&&baseline->alignmentRectInsets()==UIEdgeInsets(-1,2,3,4),"defined zero image baseline differs from an absent baseline and preserves alignment");
    const auto negative=baseline->imageWithBaselineOffsetFromBottom(-7);
    expect(negative->baselineOffsetFromBottom()==-7&&negative->imageWithoutBaseline()->hasBaseline()==false,"image baselines permit finite negative offsets and can be removed");
    expect(baseline->cgImage()==rasterImage->cgImage()&&baseline->size()==rasterImage->size()&&!rasterImage->hasBaseline()&&rasterImage->alignmentRectInsets()==UIEdgeInsets{},"image metadata copies share immutable pixels without changing source layout metadata");
    expect(rejects([&]{(void)rasterImage->imageWithAlignmentRectInsets({0,std::numeric_limits<float>::infinity(),0,0});})&&rejects([&]{(void)rasterImage->imageWithBaselineOffsetFromBottom(std::numeric_limits<float>::quiet_NaN());}),"image metadata rejects nonfinite geometry");
#ifdef __APPLE__
    auto small=UIImage::systemImageNamed("star.fill",symbol,3);
#if TARGET_OS_IPHONE
    const auto repeated = UIImage::systemImageNamed("star.fill", symbol, 3);
    expect(small && repeated && small != repeated && small->cgImage() != repeated->cgImage()
        && small->cgImage()->pointee == repeated->cgImage()->pointee,
        "Repeated iOS symbols share raster pixels and have independent image wrappers");
    expect(small && repeated && repeated->size() == small->size()
        && repeated->alignmentRectInsets() == small->alignmentRectInsets()
        && repeated->baselineOffsetFromBottom() == small->baselineOffsetFromBottom(),
        "Cached iOS symbols retain their original logical alignment and baseline");
#endif
    auto large=small?small->imageByApplyingSymbolConfiguration(UIImageSymbolConfiguration::configurationWithScale(UIImageSymbolScale::large)):nullptr;
    expect(small&&large&&small->isSymbolImage()&&large->size().width>small->size().width,"symbol reconfiguration reaches native symbol scale rather than stretching pixels");
    expect(large&&large->scale()==3&&large->symbolConfiguration()->pointSize()==25,"symbol reconfiguration preserves display density and point size");
    const auto dense=small?small->imageByApplyingSymbolConfiguration(UIImageSymbolConfiguration::unspecifiedConfiguration(),2):nullptr;
    expect(dense&&dense->scale()==2&&dense->size()==small->size(),"symbol host-density override retains logical dimensions");
    expect(small&&small->hasBaseline()&&std::isfinite(small->baselineOffsetFromBottom()),"native SF Symbols retain their real typographic baseline");
    const auto customized=small?small->imageWithAlignmentRectInsets({2,3,4,5})->imageWithBaselineOffsetFromBottom(-2):nullptr;
    const auto rendered=customized?customized->imageByApplyingSymbolConfiguration(UIImageSymbolConfiguration::unspecifiedConfiguration(),2):nullptr;
    expect(rendered&&rendered->alignmentRectInsets()==UIEdgeInsets(2,3,4,5)&&rendered->baselineOffsetFromBottom()==-2&&rendered->isSymbolImage(),"portable density rerasterization preserves customized alignment and baseline metadata");
    const auto reconfigured=customized?customized->imageByApplyingSymbolConfiguration(UIImageSymbolConfiguration::unspecifiedConfiguration()):nullptr;
    expect(reconfigured&&reconfigured->alignmentRectInsets()==small->alignmentRectInsets()&&reconfigured->baselineOffsetFromBottom()==small->baselineOffsetFromBottom(),"public symbol reconfiguration restores native layout metadata as documented by UIKit");
#endif
}
void lineBreaking() {
    auto detached=new_shared<UILabel>();detached->setText("Detached drawable label");detached->setFrame({0,0,220,40});
    expect(!raster(detached).empty(),"detached labels rasterize with a safe default display density");
    auto root=new_shared<Root>(GlassMaterialTestHarness::traits(3,false));
    auto label=new_shared<UILabel>();root->addSubview(label);label->setFrame({0,0,120,120});label->setText("A long title that wraps into several distinct lines");
    auto caption=new_shared<UILabel>();root->addSubview(caption);
    caption->setFont(UIFont::systemFontOfSize(12,UIFontWeightSemibold));
    caption->setText("Всеведущий");
    const auto word=caption->sizeThatFits({1000,1000});
    caption->setText("Всеведущий читатель");caption->setNumberOfLines(2);
    const auto balanced=caption->sizeThatFits({104,1000});
    expect(balanced.width>=word.width&&balanced.height>word.height,"two-line balancing preserves a fitting Cyrillic word instead of creating an emergency character break");
    expect(label->numberOfLines()==1&&label->lineBreakMode()==NSLineBreakMode::byTruncatingTail,"UILabel modern public defaults are one line and tail truncation");
    const auto one=label->sizeThatFits({120,1000});
    label->setNumberOfLines(0);
    const auto tailUnlimited=label->sizeThatFits({120,1000});
    expect(tailUnlimited.height>one.height*2,"unlimited default tail mode wraps without SkParagraph's unlimited-ellipsis shortcut");
    label->setLineBreakMode(NSLineBreakMode::byWordWrapping);
    const auto all=label->sizeThatFits({120,1000});
    expect(all.height>one.height*2&&all.width<=121,"unlimited word wrapping expands intrinsic height");
    label->setNumberOfLines(2);
    const auto two=label->sizeThatFits({120,1000});
    expect(two.height>one.height&&two.height<all.height,"numberOfLines limits the actual typographic block");
    label->setNumberOfLines(0);label->setText("👨‍👩‍👧‍👦abcdefghijk日本語の見出し");label->setLineBreakMode(NSLineBreakMode::byCharWrapping);
    const auto wrapped=label->sizeThatFits({55,1000});
    expect(wrapped.height>one.height&&wrapped.width<=56,"character wrapping respects ICU grapheme boundaries and available width");
    label->setNumberOfLines(1);label->setText("Long 😀 multilingual headline 日本語 heading");
    for(auto mode:{NSLineBreakMode::byWordWrapping,NSLineBreakMode::byCharWrapping,NSLineBreakMode::byClipping,NSLineBreakMode::byTruncatingHead,NSLineBreakMode::byTruncatingTail,NSLineBreakMode::byTruncatingMiddle}) {
        label->setLineBreakMode(mode);
        const auto fit=label->sizeThatFits({120,1000});
        const auto pixels=raster(label);
        expect(std::isfinite(fit.width)&&std::isfinite(fit.height)&&fit.height>0&&!pixels.empty(),"all six line break modes measure and rasterize multilingual content");
    }
    label->setAttributedText(NSAttributedString("Styled"));label->setText("Plain");
    expect(!label->attributedText()&&label->text()=="Plain","plain text replaces attributed text instead of retaining stale runs");
    label->setAttributedText(std::nullopt);expect(label->text().empty()&&label->sizeThatFits({100,100})==NXKit::NXSize(),"nil attributed text clears intrinsic content");
    expect(rejects([&]{label->setNumberOfLines(-1);})&&rejects([&]{label->setLineBreakMode(NSLineBreakMode(99));}),"label rejects invalid line break controls");
    expect(label->applyXMLAttribute("numberOfLines","3")&&label->numberOfLines()==3,"numberOfLines XML reaches the same validated API");
    label->setText("Bounded font conversion");
    for(float weight:{std::numeric_limits<float>::max(),-std::numeric_limits<float>::max()}) {
        label->setFontWeight(weight);
        expect(label->fontWeight()==weight&&std::isfinite(label->sizeThatFits({1000,1000}).width),"extreme finite font weight preserves public value with bounded font conversion");
        UITextAttributes attributes;attributes.fontWeight=weight;
        label->setAttributedText(NSAttributedString("Attributed weight",attributes));
        expect(std::isfinite(label->sizeThatFits({1000,1000}).width),"extreme finite attributed weight has bounded backend conversion");
    }
}
void fittingRoundTrip() {
    for (NXFloat scale : {1.f, 1.5f, 3.f}) {
        auto root = new_shared<Root>(GlassMaterialTestHarness::traits(scale, false));
        auto label = new_shared<UILabel>();
        root->addSubview(label);
        label->setNumberOfLines(0);
        label->setLineBreakMode(NSLineBreakMode::byWordWrapping);
        for (const char* text : {"Favorite series  ", "Recently updated manga", "Всеведущий читатель",
                                "Kind of a long title", "日本語の見出し with text", "First line\nSecond line",
                                "First line \nSecond line   ", "More · 17", "Words with a narrow final i",
                                "Available\t today", "  Options  ", "Download\xc2\xa0now", "رد على التعليق",
                                "a line with soft\xc2\xad" "hyphens", "Click to​​ continue", "Click to continue\n"}) {
            label->setText(text);
            for (NXFloat width = 25.25f; width < 250; width += .25f) {
                root->setBounds({0, 0, width, 1000});
                label->sizeToFit();
                const auto fitted = label->bounds().size;
                if (label->sizeThatFits(fitted).height > fitted.height) {
                    std::cerr << text << " at scale " << scale << " and width " << width
                              << " grew after fitting to " << fitted.width << '\n';
                    expect(false, "the fitted width must accommodate the measured lines");
                    break;
                }
            }
        }
        UITextAttributes firstColor;
        firstColor.foregroundColor = UIColor::red;
        UITextAttributes otherColor;
        otherColor.foregroundColor = UIColor::blue;
        label->setAttributedText(NSAttributedString("Leading line", firstColor));
        const auto firstLine = label->sizeThatFits({200, 1000});
        NSAttributedString text("Leading line\nExtra line\nExtra line", otherColor);
        text.addAttributes(firstColor, 0, std::string_view("Leading line").size());
        label->setAttributedText(text);
        label->setFrame({0, 0, 200, firstLine.height});
        const auto pixels = raster(label);
        int red = 0, blue = 0;
        for (int y = 0; y < pixels.height(); ++y) for (int x = 0; x < pixels.width(); ++x) {
            const auto color = pixels.getColor(x, y);
            if (SkColorGetA(color) < 128) continue;
            red += SkColorGetR(color) > SkColorGetB(color);
            blue += SkColorGetB(color) > SkColorGetR(color);
        }
        expect(red > 10 && blue == 0, "an undersized label preserves the first line in its raster");
    }
}
void attributedRaster() {
    auto ambient=UITraitCollection::current();
    for(int scale:{1,2,3})for(bool dark:{false,true}) {
        const auto traits=GlassMaterialTestHarness::traits(scale,dark);
        UITraitCollection::setCurrent(GlassMaterialTestHarness::traits(scale,!dark));
        auto root=new_shared<Root>(traits);
        auto label=new_shared<UILabel>();root->addSubview(label);label->setFrame({0,0,220,80});label->setNumberOfLines(0);
        UITextAttributes red;red.foregroundColor=UIColor::red;red.fontSize=25;red.fontWeight=700;
        UITextAttributes blue;blue.foregroundColor=UIColor::blue;blue.fontSize=15;blue.underline=true;blue.kern=2;
        NSAttributedString text("Red Blue",red);text.addAttributes(blue,4,4);label->setAttributedText(text);
        auto pixels=raster(label);int redPixels=0,bluePixels=0;
        for(int y=0;y<pixels.height();++y)for(int x=0;x<pixels.width();++x){
            const auto c=pixels.getColor(x,y);
            if(SkColorGetA(c)>100&&SkColorGetR(c)>SkColorGetB(c)+80)++redPixels;
            if(SkColorGetA(c)>100&&SkColorGetB(c)>SkColorGetR(c)+80)++bluePixels;
        }
        expect(redPixels>10&&bluePixels>10,"separate attributed run colors survive real glyph rasterization at every display scale");
        expect(pixels.width()==220*scale&&pixels.height()==80*scale,"attributed raster uses inherited display scale");
        const auto small=label->sizeThatFits({1000,1000});
        UITextAttributes big;big.fontSize=40;big.baselineOffset=3;big.strikethrough=true;big.backgroundColor=UIColor::yellow;
        label->setAttributedText(NSAttributedString("Larger",big));
        expect(label->sizeThatFits({1000,1000}).height>small.height,"attributed font metrics expand the actual measured line box");
        UITextAttributes dynamic;dynamic.foregroundColor=UIColor([](auto t){return t->userInterfaceStyle()==UIUserInterfaceStyle::dark?UIColor::blue:UIColor::red;});
        label->setAttributedText(NSAttributedString("Theme",dynamic));pixels=raster(label);redPixels=bluePixels=0;
        for(int y=0;y<pixels.height();++y)for(int x=0;x<pixels.width();++x){const auto c=pixels.getColor(x,y);if(SkColorGetA(c)>100){redPixels+=SkColorGetR(c)>SkColorGetB(c)+80;bluePixels+=SkColorGetB(c)>SkColorGetR(c)+80;}}
        expect(dark?bluePixels>0&&redPixels==0:redPixels>0&&bluePixels==0,"dynamic attributed foreground resolves attached traits rather than ambient traits");
        UITextAttributes shadow;
        shadow.foregroundColor = UIColor::blue;
        label->setAttributedText(NSAttributedString("Shadow", shadow));
        const auto textSize = label->sizeThatFits({1000, 1000});
        shadow.shadow = UITextShadow{UIColor::red, {16, 5}, 1};
        label->setAttributedText(NSAttributedString("Shadow", shadow));
        expect(label->sizeThatFits({1000, 1000}) == textSize, "shadows do not change typographic layout");
        pixels = raster(label);
        redPixels = 0;
        bluePixels = 0;
        for (int y = 0; y < pixels.height(); ++y) for (int x = 0; x < pixels.width(); ++x) {
            const auto color = pixels.getColor(x, y);
            if (SkColorGetA(color) > 100) {
                redPixels += SkColorGetR(color) > SkColorGetB(color) + 80;
                bluePixels += SkColorGetB(color) > SkColorGetR(color) + 80;
            }
        }
        expect(redPixels > 10 && bluePixels > 10, "attributed shadows render under glyphs at each scale");
    }
    UITraitCollection::setCurrent(ambient);
}
}
int main(){
    SkiaCtx::_main=std::make_shared<Context>();
    values();lineBreaking();fittingRoundTrip();attributedRaster();
    std::cout<<"Label configuration cases="<<cases<<" failures="<<failures<<'\n';
    return failures?1:0;
}
