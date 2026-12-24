#include "NativeGlassBlur.hpp"
#include "BackdropShader.hpp"
#include "NativeGlassBlurReference.hpp"
#include "NativeGlassBlurStripeReference.hpp"
#include "NativeGlassProfile.hpp"
#include "NativeGlassShader.hpp"
#include "include/core/SkBitmap.h"
#include "include/effects/SkRuntimeEffect.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkPaint.h"
#include "include/core/SkRRect.h"
#include "include/core/SkSurface.h"
#include <cmath>
#include <algorithm>
#include <iostream>
#include <limits>
#include <vector>
#include <string_view>

using namespace NXKit;
using namespace NXKit::Internal;
namespace {
int failures=0;
void expect(bool v,const char* message) { if(!v) { ++failures;std::cerr<<message<<std::endl; } }
std::array<unsigned char,384> render(float radius,float captureScale,int period=0,bool nativeAtlas=false,bool integral=false) {
    constexpr int width=1206,height=1206;
    auto input=SkSurfaces::Raster(SkImageInfo::MakeN32Premul(width,height));
    auto canvas=input->getCanvas();canvas->clear(SK_ColorBLACK);
    SkPaint white;white.setColor(SK_ColorWHITE);
    if(period>0)for(int x=period*3/2;x<width;x+=period*3)canvas->drawRect(SkRect::MakeLTRB(x,0,x+period*3/2,height),white);
    else canvas->drawRect(SkRect::MakeLTRB(600,0,width,height),white);
    BackdropEffect effect(std::string("uniform shader content; uniform shader sharpContent; uniform float4 backdropPyramidRect; uniform float4 backdropPyramidInfo; uniform float maximumSampleRadius; uniform float filterScale; uniform float nativePyramidStretch; uniform float nativeMinimumBlurRadius; uniform float4 nativeBlurRadii;")+std::string(nativeGlassBlurShaderSource())+"half4 main(float2 p){return nativeAtRadius(p/3,p/3,nativeBlurRadii.x);}");
    effect.setBackdropScale(captureScale);
    effect.setBackdropPyramid(radius*1.600002f,nativeGlassPyramidTaps(),radius*1.6f,nativeGlassPyramidTaps());
    effect.setUniform("nativePyramidStretch",1);
    effect.setUniform("nativeMinimumBlurRadius",radius);
    effect.setUniform("nativeBlurRadii",std::array<NXFloat,4>{radius,0,0,0});
    auto runtime=BackdropShader::compile(effect);
    auto surface=SkSurfaces::Raster(SkImageInfo::MakeN32Premul(width,8));
    surface->getCanvas()->translate(0,-height/2+4);
    SkPaint filtered;
    filtered.setImageFilter(BackdropShader::makeFilter(effect,runtime,{402,402},0,
        CALayerCornerCurve::circular,3,0,{},integral ? canvas : nullptr,nativeAtlas,0,false,nativeAtlas));
    surface->getCanvas()->drawImage(input->makeImageSnapshot(),0,0,SkSamplingOptions(),&filtered);
    SkBitmap bitmap;bitmap.allocN32Pixels(width,8);surface->readPixels(bitmap,0,0);
    std::array<unsigned char,384> result;
    for(int i=0;i<384;++i)result[i]=SkColorGetR(bitmap.getColor((period>0?300:408)+i,4));
    return result;
}

SkBitmap renderSheet(bool shared, float scaleX, float scaleY, float contact, bool direct = false,
                     BackdropPyramidCache* cache = nullptr, int phase = 0) {
    auto surface=SkSurfaces::Raster(SkImageInfo::MakeN32Premul(522,616));
    auto canvas=surface->getCanvas();
    canvas->clear(SkColorSetRGB(46+phase,111,200));
    SkPaint paint;
    for (int x=0;x<522;x+=18) {
        paint.setColor(SkColorSetRGB((x*13+phase)%256,(x*7)%256,(x*11)%256));
        canvas->drawRect(SkRect::MakeXYWH(x,x%45,12,616),paint);
    }
    const NXSize size{168,192};
    canvas->translate(12.37f,15.48f);
    canvas->scale(scaleX,scaleY);
    const auto box=SkRect::MakeWH(size.width,size.height);
    canvas->clipRRect(SkRRect::MakeRectXY(box,32,32),true);
    auto profile=nativeGlassProfile(UIGlassEffect::Style::regular,UIUserInterfaceStyle::light,.5f,{430,500});
    resolveNativeGlassDisplayScale(profile,3);
    const auto effect=makeNativeGlassEffect(profile,UIGlassEffect::Style::regular,UIColor::white,false,72);
    const auto runtime=BackdropShader::compile(effect);
    paint=SkPaint();
    paint.setBlendMode(SkBlendMode::kSrc);
    paint.setImageFilter(BackdropShader::makeFilter(effect,runtime,size,32,
        CALayerCornerCurve::continuous,3,contact,{45,77},shared&&!cache?canvas:nullptr,true,.5f,false,shared,cache));
    canvas->scale(1.f/3,1.f/3);
    const auto pixels=SkRect::MakeWH(size.width*3,size.height*3);
    if (direct) {
        const auto filter=paint.refImageFilter();
        paint.setImageFilter(nullptr);
        canvas->saveLayer(SkCanvas::SaveLayerRec(&pixels,&paint,filter.get(),0));
    } else canvas->saveLayer(SkCanvas::SaveLayerRec(&pixels,&paint,SkCanvas::kInitWithPrevious_SaveLayerFlag));
    canvas->restore();
    SkBitmap result;
    result.allocN32Pixels(522,616);
    surface->readPixels(result,0,0);
    return result;
}

void sheetSampling() {
    BackdropPyramidCache cache;
    int phase = 0;
    for (const auto& pose : {std::array{2.88f,2.88f,0.f},std::array{2.97f,2.85f,.85f}}) {
        const auto legacy=renderSheet(false,pose[0],pose[1],pose[2],false,nullptr,phase);
        const auto optimized=renderSheet(true,pose[0],pose[1],pose[2],true,nullptr,phase);
        const auto reused=renderSheet(true,pose[0],pose[1],pose[2],true,&cache,phase);
        phase += 29;
        double error=0;
        int maxError=0;
        bool matches = true;
        for (int y=0;y<legacy.height();++y) for (int x=0;x<legacy.width();++x) {
            const auto a=legacy.getColor(x,y), b=optimized.getColor(x,y);
            matches = matches && reused.getColor(x,y) == b;
            for (const auto diff : {std::abs(int(SkColorGetR(a))-int(SkColorGetR(b))),
                                    std::abs(int(SkColorGetG(a))-int(SkColorGetG(b))),
                                    std::abs(int(SkColorGetB(a))-int(SkColorGetB(b)))}) {
                error+=diff;
                maxError=std::max(maxError,diff);
            }
        }
        const auto average=error/(legacy.width()*legacy.height()*3);
        std::cout<<"sheet pose "<<pose[0]<<','<<pose[1]<<" mean difference "<<average<<" max "<<maxError<<'\n';
        expect(average<.5 && maxError<10,"direct sheet backdrop retains transformed sampling and contact lighting");
        expect(matches,"the reusable pyramid graph samples the current backdrop and touch pose");
    }
}
}
int main(int argc,char**argv) {
    // At 3x and half-density capture these exercise both a retained base
    // level and an atlas that starts at the first prefiltered level.
    for (float radius : {.5f, 5.f}) {
        expect(render(radius,.5f,8,true)==render(radius,.5f,8,false),
               "native atlas sampling matches the full decal pyramid");
    }
    // Integral transforms let native controls draw each reduction directly.
    // Compare against the filter path with a signed halo and multiple levels.
    for (float scale : {.5f, .125f}) {
        expect(render(5,scale,64,false,true)==render(5,scale,64,true,true),
               "direct glass reductions preserve the stripe response");
        // On the nearly uniform high-blur case the raster backend can
        // round a filtered channel differently at an 8-bit boundary.
        const auto reference=render(12,scale,32,false,true);
        const auto direct=render(12,scale,32,true,true);
        int delta=0;
        for (size_t i=0;i<reference.size();++i)
            delta=std::max(delta,std::abs(int(reference[i])-int(direct[i])));
        expect(delta<=1,"deep glass reductions stay within one channel step");
    }
    double current=0;size_t count=0;
    for(const auto& ref:nativeBlurReferences) {
        const auto a=render(ref.radius,ref.scale);
        double sum=0;
        for(size_t i=0;i<a.size();++i) {sum+=std::abs(int(a[i])-int(ref.samples[i]));}
        std::cout<<"radius="<<ref.radius<<" scale="<<ref.scale<<" nativeMAE="<<sum/a.size()<<std::endl;
        current+=sum;count+=a.size();
    }
    std::cout<<"total MAE "<<current/count<<std::endl;
    expect(current/count<.5,"measured native kernel reconstruction stays within half a byte mean error");

    double stripeError=0;size_t stripeCount=0;
    for(const auto& ref:nativeBlurStripes) {
        auto a=render(ref.radius,ref.scale,ref.period);
        double sum=0;
        for(size_t i=0;i<a.size();++i) {sum+=std::abs(int(a[i])-int(ref.samples[i]));}
        std::cout<<"STRIPE radius="<<ref.radius<<" scale="<<ref.scale<<" period="<<ref.period<<" new="<<sum/a.size()<<std::endl;
        stripeError+=sum;stripeCount+=a.size();
    }
    std::cout<<"holdout stripe MAE "<<stripeError/stripeCount<<std::endl;
    expect(stripeError/stripeCount<1.8,"independent native stripe comparison stays within1.8bytes mean");

    expect(std::abs(nativeGlassBlurLOD(5,3,.5f)-std::log2(12.f))<1e-6,"native radius includes recovered 1.6 host factor");
    expect(std::abs(nativeGlassBlurLOD(1,3,.5f,1)-(1+std::log2(1.6f)))<1e-6,
        "native skip-base halves radius before nonlinear LOD conversion");
    BackdropEffect description("uniform shader content;half4 main(float2 p){return content.eval(p);}");
    description.setBackdropBlurKernel({2,5,.4f});
    expect(description.backdropBlurRadius()==5,"legacy radius exposes full sampling support");
    description.setBackdropBlurRadius(3);
    expect(description.backdropBlurKernel()==BackdropBlurKernel{3,3,0},"single radius clears earlier mixture");
    bool rejected=false;try{description.setBackdropInput("aux",BackdropBlurKernel{1,2,1.1f});}catch(const std::invalid_argument&){rejected=true;}
    expect(rejected,"kernel rejects invalid weights");
    sheetSampling();
    return failures?1:0;
}
