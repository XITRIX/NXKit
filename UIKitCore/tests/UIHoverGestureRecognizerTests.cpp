#include <UIHoverGestureRecognizer.h>
#include <UIEvent.h>
#include <UITapGestureRecognizer.h>
#include <UIWindow.h>

#include <iostream>
#include <limits>
#include <stdexcept>

using namespace NXKit;
namespace {
int failures = 0;
void expect(bool value, const char* message) {
    if (!value) { ++failures; std::cerr << "FAIL: " << message << '\n'; }
}
struct Fixture {
    std::shared_ptr<UIWindow> window = new_shared<UIWindow>();
    std::shared_ptr<UIView> view = new_shared<UIView>();
    std::shared_ptr<UIHoverGestureRecognizer> hover = new_shared<UIHoverGestureRecognizer>();
    std::vector<UIGestureRecognizerState> states;
    Fixture() {
        window->setFrame({0, 0, 300, 300});
        view->setFrame({20, 30, 100, 80});
        window->addSubview(view);
        view->addGestureRecognizer(hover);
        hover->onStateChanged = [this](const auto& value) { states.push_back(value->state()); };
    }
    void send(NXPoint point, bool present = true, bool pressed = false) {
        window->sendEvent(new_shared<UIHoverEvent>(point, present, pressed));
    }
};
void entryMovementExit() {
    Fixture f;
    auto tap = new_shared<UITapGestureRecognizer>();
    f.view->addGestureRecognizer(tap);
    f.send({25, 35});
    expect(f.states == std::vector {UIGestureRecognizerState::began}, "enter dispatches began");
    expect(f.hover->locationInView(f.view) == NXPoint(5, 5), "location converts from window to attached view");
    expect(f.hover->locationInView(nullptr) == NXPoint(25, 35), "nil location target uses window coordinates");
    expect(f.hover->numberOfTouches() == 0 && tap->state() == UIGestureRecognizerState::possible,
           "hover never creates touches or drives tap arbitration");
    f.send({30, 40}); f.send({31, 41});
    expect(f.states == std::vector {UIGestureRecognizerState::began, UIGestureRecognizerState::changed,
                                   UIGestureRecognizerState::changed}, "every pointer sample delivers changed");
    f.send({220, 220});
    expect(f.states.back() == UIGestureRecognizerState::ended, "exit dispatches ended");
    expect(f.hover->state() == UIGestureRecognizerState::possible, "terminal callback completes attempt");
    f.send({25, 35});
    expect(f.states.back() == UIGestureRecognizerState::began, "reentry starts a fresh attempt");
    f.send({}, false);
    expect(f.states.back() == UIGestureRecognizerState::ended, "pointer leaving window ends hover");
    expect(f.hover->zOffset() == 0 && f.hover->altitudeAngle() == 0 && f.hover->rollAngle() == 0
           && f.hover->azimuthAngleInView(nullptr) == 0
           && f.hover->azimuthUnitVectorInView(nullptr) == NXPoint::zero,
           "mouse devices report unsupported Pencil telemetry as zero");
}
void pauseAndAncestors() {
    Fixture f;
    auto ancestor = new_shared<UIHoverGestureRecognizer>();
    std::vector<UIGestureRecognizerState> parentStates;
    ancestor->onStateChanged = [&](const auto& value) { parentStates.push_back(value->state()); };
    f.window->addGestureRecognizer(ancestor);
    f.send({25, 35});
    expect(parentStates.size() == 1 && f.states.size() == 1, "hover reaches hit view and ancestors");
    f.send({220, 220}, true, true);
    expect(parentStates.size() == 1 && f.states.size() == 1, "held mouse buttons pause all hover recognition");
    f.send({220, 220});
    expect(parentStates.back() == UIGestureRecognizerState::changed
           && f.states.back() == UIGestureRecognizerState::ended, "release resumes pointer hit testing");
}
void unavailable() {
    for (int reason = 0; reason < 6; ++reason) {
        Fixture f; f.send({25, 35});
        if (reason == 0) f.hover->setEnabled(false);
        if (reason == 1) f.view->setHidden(true);
        if (reason == 2) f.view->setAlpha(0);
        if (reason == 3) f.view->setUserInteractionEnabled(false);
        if (reason == 4) f.view->removeGestureRecognizer(f.hover);
        if (reason == 5) f.view->removeFromSuperview();
        expect(f.states == std::vector {UIGestureRecognizerState::began, UIGestureRecognizerState::cancelled},
               "disable/hide/transparency/interaction/removal cancels active hover immediately");
        f.send({25, 35});
        expect(f.states.size() == 2, "unavailable pointer target cannot restart hover");
    }
    Fixture f; f.send({25, 35}); f.hover->setEnabled(false); f.hover->setEnabled(true); f.send({25, 35});
    expect(f.states.back() == UIGestureRecognizerState::began, "reenabled hover admits a fresh pointer sample");
}
class Veto final: public UIGestureRecognizerDelegate {
public:
    bool event = true, begin = true;
    bool gestureRecognizerShouldReceiveEvent(std::shared_ptr<UIGestureRecognizer>, std::shared_ptr<UIEvent>) override { return event; }
    bool gestureRecognizerShouldBegin(std::shared_ptr<UIGestureRecognizer>) override { return begin; }
};
void delegatesAndReentry() {
    Fixture f; auto veto = std::make_shared<Veto>(); f.hover->delegate = veto;
    veto->event = false; f.send({25, 35});
    expect(f.states.empty(), "delegate may decline pointer event admission");
    veto->event = true; veto->begin = false; f.send({25, 35});
    expect(f.states.size() == 1 && f.states.back() == UIGestureRecognizerState::failed,
           "delegate shouldBegin veto fails the independent hover attempt");
    veto->begin = true; f.send({25, 35});
    expect(f.states.back() == UIGestureRecognizerState::began, "later pointer event may retry vetoed hover");
    f.hover->onStateChanged = [&](const auto& value) {
        f.states.push_back(value->state());
        if (value->state() == UIGestureRecognizerState::changed) f.view->removeFromSuperview();
    };
    f.send({30, 40});
    expect(f.states.back() == UIGestureRecognizerState::cancelled, "callback removal safely cancels same-sample hover");
    bool rejected = false;
    try { (void)new_shared<UIHoverEvent>(NXPoint(std::numeric_limits<NXFloat>::infinity(), 0)); }
    catch (const std::invalid_argument&) { rejected = true; }
    expect(rejected, "public pointer injection rejects infinite coordinates");
}
}
int main() {
    entryMovementExit(); pauseAndAncestors(); unavailable(); delegatesAndReentry();
    if (!failures) std::cout << "Hover gesture tests passed\n";
    return failures ? 1 : 0;
}
