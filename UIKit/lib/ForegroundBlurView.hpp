#pragma once

#include <UIView.h>
#include <CABasicAnimation.h>
#include <algorithm>

namespace NXKit { class BackdropEffectView; }

namespace NXKit::Internal {
class ForegroundBlurLayer final : public CALayer {
public:
    ForegroundBlurLayer()=default;
    explicit ForegroundBlurLayer(ForegroundBlurLayer* other)
        : CALayer(other), _blur(other->_blur), _glassRefraction(other->_glassRefraction),
          _glassLensHeight(other->_glassLensHeight), _interactionSource(other->_interactionSource) {}
    std::shared_ptr<CALayer> copy() override{return new_shared<ForegroundBlurLayer>(this);}
    NXFloat blur() const{return _blur;}
    void setBlur(NXFloat value) {
        if (_blur == value) return;
        _blur = value;
        setNeedsDisplay();
    }
    void setGlassRefraction(NXFloat displacement, NXFloat lensHeight);
    void setInteractionSource(const std::shared_ptr<BackdropEffectView>& source) { _interactionSource = source; }
    NXAffineTransform renderingTransform() const override;
protected:
    void update(std::shared_ptr<CALayer> presentation,std::shared_ptr<CABasicAnimation> animation,float progress) override {
        if(animation->keyPath=="navigationInkBlur"){
            if(!animation->fromValue||!animation->toValue)return;
            const auto from=std::any_cast<NXFloat>(&*animation->fromValue),to=std::any_cast<NXFloat>(&*animation->toValue);
            if(from&&to)std::static_pointer_cast<ForegroundBlurLayer>(presentation)->_blur=std::max(0.f,*from+(*to-*from)*progress);
        }else CALayer::update(std::move(presentation),std::move(animation),progress);
    }
    void renderSublayers(SkCanvas* canvas) override;
private:
    NXFloat _blur = 0;
    NXFloat _glassRefraction = 0;
    NXFloat _glassLensHeight = 0;
    std::weak_ptr<BackdropEffectView> _interactionSource;
};
class ForegroundBlurView final : public UIView {
public:
    ForegroundBlurView():UIView({},new_shared<ForegroundBlurLayer>()){}
    void setBlur(NXFloat blur) { std::static_pointer_cast<ForegroundBlurLayer>(layer())->setBlur(blur); }
    void setGlassRefraction(NXFloat displacement, NXFloat lensHeight) {
        std::static_pointer_cast<ForegroundBlurLayer>(layer())->setGlassRefraction(displacement, lensHeight);
    }
    void setInteractionSource(const std::shared_ptr<BackdropEffectView>& source) {
        std::static_pointer_cast<ForegroundBlurLayer>(layer())->setInteractionSource(source);
    }
};
}
