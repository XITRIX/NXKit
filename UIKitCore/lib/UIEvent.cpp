#include <UIEvent.h>
#include <UITouch.h>
#include <stdexcept>
#include <cmath>

namespace NXKit {

std::vector<std::shared_ptr<UIEvent>> UIEvent::activeEvents;

UIEvent::UIEvent() {};
UIEvent::UIEvent(std::shared_ptr<UITouch> touch) {
    _allTouches.insert(touch);
}

UIHoverEvent::UIHoverEvent(NXPoint location, bool pointerPresent, bool buttonsPressed)
    : _location(location), _pointerPresent(pointerPresent), _buttonsPressed(buttonsPressed) {
    if (!std::isfinite(location.x) || !std::isfinite(location.y))
        throw std::invalid_argument("Hover location must be finite");
}

}

