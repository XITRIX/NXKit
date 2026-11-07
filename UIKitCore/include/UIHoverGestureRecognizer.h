#pragma once

#include <Geometry.h>
#include <UIGestureRecognizer.h>

namespace NXKit {

class UIWindow;

// Mouse hover recognizer. Hover is paused while a mouse button is down and is
// independent of touch and hardware/controller press recognition.
class UIHoverGestureRecognizer: public UIGestureRecognizer {
public:
    using UIGestureRecognizer::UIGestureRecognizer;
    NXPoint locationInView(const std::shared_ptr<UIView>& view) const;
    NXFloat zOffset() const { return 0; }
    NXFloat azimuthAngleInView(const std::shared_ptr<UIView>&) const { return 0; }
    NXPoint azimuthUnitVectorInView(const std::shared_ptr<UIView>&) const { return NXPoint::zero; }
    NXFloat altitudeAngle() const { return 0; }
    NXFloat rollAngle() const { return 0; }
    bool canPrevent(const std::shared_ptr<UIGestureRecognizer>&) const override { return false; }
    bool canBePreventedBy(const std::shared_ptr<UIGestureRecognizer>&) const override { return false; }
protected:
    void didBecomeUnavailable() override;
    void reset() override;
private:
    void updateHover(bool inside, NXPoint point, const std::shared_ptr<UIWindow>& window,
                     const std::shared_ptr<UIEvent>& event);
    bool _hovering = false;
    NXPoint _location;
    std::weak_ptr<UIWindow> _window;
    friend class UIWindow;
};

}
