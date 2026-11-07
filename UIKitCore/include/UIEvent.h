#pragma once

#include <Timer.h>
#include <Geometry.h>
#include <set>
#include <memory>
#include <vector>

namespace NXKit {

class UITouch;
class UIEvent {
public:
    std::set<std::shared_ptr<UITouch>> allTouches() { return _allTouches; }
    Timer timestamp() { return _timestamp; }

    UIEvent();
    virtual ~UIEvent() {}
private:
    UIEvent(std::shared_ptr<UITouch> touch);

    static std::vector<std::shared_ptr<UIEvent>> activeEvents;
    std::set<std::shared_ptr<UITouch>> _allTouches;
    Timer _timestamp = Timer();

    friend class UIApplicationMain;
    friend class UIApplication;
    friend class UIView;
    friend class UIGestureRecognizerTestHarness;
    friend class UIWindow;
};

// Portable input-backend extension: a mouse pointer sample in window coordinates.
// Hover samples carry no UITouch and do not participate in touch/press arbitration.
class UIHoverEvent final: public UIEvent {
public:
    explicit UIHoverEvent(NXPoint location, bool pointerPresent = true,
                          bool buttonsPressed = false);
    NXPoint location() const { return _location; }
    bool isPointerPresent() const { return _pointerPresent; }
    bool areButtonsPressed() const { return _buttonsPressed; }
private:
    NXPoint _location;
    bool _pointerPresent, _buttonsPressed;
};

}
