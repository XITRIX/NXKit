#include <UIApplication.h>
#include <UIKeyInput.h>
#include <UITextInput.h>
#include <UITouch.h>
#include <UIPress.h>
#include <UIPressesEvent.h>
#include <SDL3/SDL.h>
#include <SkiaCtx.h>
#include "PointerAppearance.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#ifndef PLATFORM_IOS
#include "SpringLoading.hpp"
#include <DispatchQueue.h>

namespace NXKit::Internal {
namespace {
struct DragHover {
    SpringTarget target;
    NXPoint point;
    size_t generation = 0;
    bool hovering = false;
};
std::vector<std::weak_ptr<DragHover>> dragTargets;

void updateDragTargets(const SDL_Event &event) {
    std::erase_if(dragTargets, [](const auto &item) { return item.expired(); });
    const auto targets = dragTargets;
    for (const auto &weak : targets) {
        auto hover = weak.lock();
        if (!hover) continue;
        hover->point = {event.drop.x, event.drop.y};
        const bool inside = event.type == SDL_EVENT_DROP_POSITION &&
                            hover->target.contains(hover->point);
        if (inside == hover->hovering) continue;
        hover->hovering = inside;
        const auto generation = ++hover->generation;
        hover->target.highlight(inside);
        if (inside) DispatchQueue::main()->asyncAfter(.75, [weak, generation] {
            auto current = weak.lock();
            if (!current || generation != current->generation) return;
            current->target.highlight(false);
            if (current->target.contains(current->point)) current->target.activate();
        });
    }
}
}
std::shared_ptr<void> observeSpringLoading(SpringTarget target) {
    auto hover = std::make_shared<DragHover>();
    hover->target = std::move(target);
    std::erase_if(dragTargets, [](const auto &item) { return item.expired(); });
    dragTargets.push_back(hover);
    return hover;
}
}
#endif

using namespace NXKit;

void NXKit::Internal::setPointerHidden(const void* owner, bool hidden) {
    static const void* hiddenOwner = nullptr;
    if (!owner) return;
    if (hidden) {
        hiddenOwner = owner;
        SDL_HideCursor();
    } else if (hiddenOwner == owner) {
        hiddenOwner = nullptr;
        SDL_ShowCursor();
    }
}

namespace {
Timer touchSampleTime(Uint64 timestamp) {
    // SDL timestamps describe sampling, not when a queued event is drained.
    // Map its monotonic clock into Timer's existing wall-clock domain.
    const auto now = SDL_GetTicksNS();
    const double age = timestamp && now >= timestamp ? double(now - timestamp) / 1e6 : 0;
    Timer sample(-age);
    // Timer's offset constructor can leave tv_usec above one second. Keep a
    // canonical timeval for consumers that inspect/compare its public fields.
    sample.startTime.tv_sec += sample.startTime.tv_usec / 1000000;
    sample.startTime.tv_usec %= 1000000;
    return sample;
}
}

std::shared_ptr<UIApplication> UIApplication::shared = nullptr;

void UIApplication::setOverrideGlassTintAmount(std::optional<NXFloat> amount) {
    if (amount && (!std::isfinite(*amount) || *amount < 0 || *amount > 1))
        throw std::invalid_argument("Glass tint amount must be finite and between 0 and 1");
    _overrideGlassTintAmount = amount;
}

NXFloat UIApplication::glassTintAmount() const {
    if (_overrideGlassTintAmount) return *_overrideGlassTintAmount;
    const auto context = SkiaCtx::main();
    const auto amount = context ? context->getGlassTintAmount() : UITraitCollection::defaultGlassTintAmount;
    return std::isfinite(amount) && amount >= 0 && amount <= 1
        ? amount : UITraitCollection::defaultGlassTintAmount;
}

UIApplication::UIApplication() {
//    // TODO: Replace with Bunbles
//#ifdef USE_LIBROMFS
//    Utils::resourcePath = "";
//#elif __SWITCH__
//    Utils::resourcePath = "romfs:/";
//#elif SDL_PLATFORM_APPLE
//#include <TargetConditionals.h>
//#if TARGET_IPHONE_SIMULATOR || TARGET_OS_IPHONE
//    Utils::resourcePath = std::string(SDL_GetBasePath()) + "/assets/";
//#endif
//#endif

//    UIFont.loadSystemFonts();
}

std::map<SDL_JoystickID, SDL_Gamepad*> gamepads;

UIApplication::~UIApplication() {
    if (lifecycleEventWatchInstalled) {
        SDL_RemoveEventWatch(handleSDLLifecycleEvent, this);
    }

    for (const auto& [id, gamepad] : gamepads) {
        SDL_CloseGamepad(gamepad);
    }
    gamepads.clear();
}

void UIApplication::finishActivePressEvent(
    std::shared_ptr<UIPressesEvent> event,
    UIPressPhase phase
) {
    if (!event) {
        return;
    }
    bool finished = false;
    for (const auto& press : event->allPresses()) {
        if (!press || press->phase() != UIPressPhase::began) {
            continue;
        }
        press->_timestamp = Timer();
        press->_phase = phase;
        finished = true;
    }
    // Detach before callbacks: an action can quit, cancel all held inputs or
    // replace the same physical source. Keep this event alive independently.
    std::erase(UIPressesEvent::activePressesEvents, event);
    if (finished) sendEvent(event);
}

void UIApplication::cancelGamepadPresses(SDL_JoystickID gamepadID) {
    std::vector<std::shared_ptr<UIPressesEvent>> events;
    const auto collect = [gamepadID, &events](const auto& entry) {
        if (entry.first.first == gamepadID
            && std::find(events.begin(), events.end(), entry.second)
                == events.end()) {
            events.push_back(entry.second);
        }
    };
    std::for_each(
        _gamepadButtonPresses.begin(),
        _gamepadButtonPresses.end(),
        collect
    );
    std::for_each(
        _gamepadAxisPresses.begin(),
        _gamepadAxisPresses.end(),
        collect
    );
    std::erase_if(_gamepadButtonPresses, [gamepadID](const auto& entry) {
        return entry.first.first == gamepadID;
    });
    std::erase_if(_gamepadAxisPresses, [gamepadID](const auto& entry) {
        return entry.first.first == gamepadID;
    });
    for (const auto& event : events) {
        finishActivePressEvent(event, UIPressPhase::cancelled);
    }
}

void UIApplication::cancelAllActivePresses() {
    auto activeEvents = std::move(UIPressesEvent::activePressesEvents);
    UIPressesEvent::activePressesEvents.clear();
    _gamepadButtonPresses.clear();
    _gamepadAxisPresses.clear();
    for (const auto& event : activeEvents) {
        finishActivePressEvent(event, UIPressPhase::cancelled);
    }
}

UIGamepadKey UIApplication::mapGamepadButtonEventToUIGamepadKey(SDL_GamepadButtonEvent event) {
    UIGamepadKey key;
    key._value = event.down ? 1.0f : 0.0f;

    switch (event.button) {
        case SDL_GAMEPAD_BUTTON_DPAD_UP: {
            key._inputType = UIGamepadInputType::up;
            break;
        }
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN: {
            key._inputType = UIGamepadInputType::down;
            break;
        }
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: {
            key._inputType = UIGamepadInputType::right;
            break;
        }
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT: {
            key._inputType = UIGamepadInputType::left;
            break;
        }
        case SDL_GAMEPAD_BUTTON_SOUTH: {
            key._inputType = UIGamepadInputType::buttonA;
            break;
        }
        case SDL_GAMEPAD_BUTTON_EAST: {
            key._inputType = UIGamepadInputType::buttonB;
            break;
        }
        case SDL_GAMEPAD_BUTTON_WEST: {
            key._inputType = UIGamepadInputType::buttonX;
            break;
        }
        case SDL_GAMEPAD_BUTTON_NORTH: {
            key._inputType = UIGamepadInputType::buttonY;
            break;
        }
        case SDL_GAMEPAD_BUTTON_START: {
            key._inputType = UIGamepadInputType::buttonStart;
            break;
        }
        case SDL_GAMEPAD_BUTTON_BACK: {
            key._inputType = UIGamepadInputType::buttonOptions;
            break;
        }
        case SDL_GAMEPAD_BUTTON_GUIDE: {
            key._inputType = UIGamepadInputType::buttonGuide;
            break;
        }
        case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: {
            key._inputType = UIGamepadInputType::leftShoulder;
            break;
        }
        case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: {
            key._inputType = UIGamepadInputType::rightShoulder;
            break;
        }
        case SDL_GAMEPAD_BUTTON_LEFT_STICK: {
            key._inputType = UIGamepadInputType::leftThumbstickButton;
            break;
        }
        case SDL_GAMEPAD_BUTTON_RIGHT_STICK: {
            key._inputType = UIGamepadInputType::rightThumbstickButton;
            break;
        }
        case SDL_GAMEPAD_BUTTON_MISC1: {
            key._inputType = UIGamepadInputType::misc1;
            break;
        }
        case SDL_GAMEPAD_BUTTON_RIGHT_PADDLE1: {
            key._inputType = UIGamepadInputType::rightPaddle1;
            break;
        }
        case SDL_GAMEPAD_BUTTON_LEFT_PADDLE1: {
            key._inputType = UIGamepadInputType::leftPaddle1;
            break;
        }
        case SDL_GAMEPAD_BUTTON_RIGHT_PADDLE2: {
            key._inputType = UIGamepadInputType::rightPaddle2;
            break;
        }
        case SDL_GAMEPAD_BUTTON_LEFT_PADDLE2: {
            key._inputType = UIGamepadInputType::leftPaddle2;
            break;
        }
        case SDL_GAMEPAD_BUTTON_TOUCHPAD: {
            key._inputType = UIGamepadInputType::touchpad;
            break;
        }
        case SDL_GAMEPAD_BUTTON_MISC2: {
            key._inputType = UIGamepadInputType::misc2;
            break;
        }
        case SDL_GAMEPAD_BUTTON_MISC3: {
            key._inputType = UIGamepadInputType::misc3;
            break;
        }
        case SDL_GAMEPAD_BUTTON_MISC4: {
            key._inputType = UIGamepadInputType::misc4;
            break;
        }
        case SDL_GAMEPAD_BUTTON_MISC5: {
            key._inputType = UIGamepadInputType::misc5;
            break;
        }
        case SDL_GAMEPAD_BUTTON_MISC6: {
            key._inputType = UIGamepadInputType::misc6;
            break;
        }
        default: break;
    }

    return key;
}

std::optional<UIGamepadKey> UIApplication::mapGamepadAxisEventToUIGamepadKey(SDL_GamepadAxisEvent event) {
    UIGamepadKey key;
    key._value = float(event.value) / 32767.0f;

    switch (event.axis) {
        case SDL_GAMEPAD_AXIS_LEFTX: {
            if (key._value < 0) {
                key._inputType = UIGamepadInputType::leftThumbstickAxisLeft;
                break;
            }
            if (key._value > 0) {
                key._inputType = UIGamepadInputType::leftThumbstickAxisRight;
                break;
            }
            return std::nullopt;
        }
        case SDL_GAMEPAD_AXIS_LEFTY: {
            if (key._value < 0) {
                key._inputType = UIGamepadInputType::leftThumbstickAxisUp;
                break;
            }
            if (key._value > 0) {
                key._inputType = UIGamepadInputType::leftThumbstickAxisDown;
                break;
            }
            return std::nullopt;
        }
        case SDL_GAMEPAD_AXIS_RIGHTX: {
            if (key._value < 0) {
                key._inputType = UIGamepadInputType::rightThumbstickAxisLeft;
                break;
            }
            if (key._value > 0) {
                key._inputType = UIGamepadInputType::rightThumbstickAxisRight;
                break;
            }
            return std::nullopt;
        }
        case SDL_GAMEPAD_AXIS_RIGHTY: {
            if (key._value < 0) {
                key._inputType = UIGamepadInputType::rightThumbstickAxisUp;
                break;
            }
            if (key._value > 0) {
                key._inputType = UIGamepadInputType::rightThumbstickAxisDown;
                break;
            }
            return std::nullopt;
        }
        case SDL_GAMEPAD_AXIS_LEFT_TRIGGER: {
            key._inputType = UIGamepadInputType::leftTrigger;
            break;
        }
        case SDL_GAMEPAD_AXIS_RIGHT_TRIGGER: {
            key._inputType = UIGamepadInputType::rightTrigger;
            break;
        }
    }

    key._value = std::abs(key._value);
    return key;
}

UIPressType UIApplication::mapGamepadInputToUIPressType(UIGamepadInputType key) {
    switch (key) {
        case UIGamepadInputType::up:
        case UIGamepadInputType::leftThumbstickAxisUp:
        case UIGamepadInputType::rightThumbstickAxisUp:
            return UIPressType::upArrow;

        case UIGamepadInputType::down:
        case UIGamepadInputType::leftThumbstickAxisDown:
        case UIGamepadInputType::rightThumbstickAxisDown:
            return UIPressType::downArrow;

        case UIGamepadInputType::left:
        case UIGamepadInputType::leftThumbstickAxisLeft:
        case UIGamepadInputType::rightThumbstickAxisLeft:
            return UIPressType::leftArrow;

        case UIGamepadInputType::right:
        case UIGamepadInputType::leftThumbstickAxisRight:
        case UIGamepadInputType::rightThumbstickAxisRight:
            return UIPressType::rightArrow;

#if defined(PLATFORM_SWITCH) // TODO: Add other cases when B can handle "select" action (Japanese localization i.e.)
        case UIGamepadInputType::buttonB:
            return UIPressType::select;
        case UIGamepadInputType::buttonA:
            return UIPressType::menu;
#else
        case UIGamepadInputType::buttonA:
            return UIPressType::select;
        case UIGamepadInputType::buttonB:
            return UIPressType::menu;
#endif

        default: return UIPressType::none;
    }
}

void UIApplication::handleEventsIfNeeded() {
    auto e = SDL_Event();

    while (!quitRequested && SDL_PollEvent(&e)) {
        handleSDLEvent(e);
    }

    if (!quitRequested) {
        sendPressRepeatsIfNeeded(Timer());
    }
}

void UIApplication::sendPressRepeatsIfNeeded(const Timer& timestamp) {
    // Match Borealis's controller/keyboard behavior: the first repeat arrives
    // after 250 ms, followed by one delivery every 100 ms. A delayed frame
    // emits at most one repeat instead of replaying a burst of missed ticks.
    constexpr double initialRepeatDelayMilliseconds = 250.0;
    constexpr double repeatIntervalMilliseconds = 100.0;

    const auto window = keyWindow.lock();
    if (!window) {
        return;
    }

    // Action callbacks may release active presses or clear the application, so
    // iterate snapshots and confirm each physical press is still active.
    const auto activeEvents = UIPressesEvent::activePressesEvents;
    for (const auto& event : activeEvents) {
        if (!event || std::find(
                UIPressesEvent::activePressesEvents.begin(),
                UIPressesEvent::activePressesEvents.end(),
                event
            ) == UIPressesEvent::activePressesEvents.end()) {
            continue;
        }

        for (const auto& press : event->allPresses()) {
            if (!press || press->phase() != UIPressPhase::began) {
                continue;
            }

            const auto& referenceTimestamp = press->_hasDeliveredRepeat
                ? press->_lastRepeatTimestamp
                : press->_timestamp;
            const double requiredDelay = press->_hasDeliveredRepeat
                ? repeatIntervalMilliseconds
                : initialRepeatDelayMilliseconds;
            if (timestamp - referenceTimestamp < requiredDelay) {
                continue;
            }

            press->_hasDeliveredRepeat = true;
            press->_lastRepeatTimestamp = timestamp;

            auto repeatedPress = new_shared<UIPress>(timestamp);
            repeatedPress->_isRepeat = true;
            repeatedPress->_type = press->_type;
            repeatedPress->_key = press->_key;
            repeatedPress->_gamepadKey = press->_gamepadKey;
            repeatedPress->setForWindow(window);

            auto repeatedEvent = std::shared_ptr<UIPressesEvent>(
                new UIPressesEvent(repeatedPress)
            );
            sendEvent(repeatedEvent);

            repeatedPress->_phase = UIPressPhase::ended;
            sendEvent(repeatedEvent);

            if (quitRequested) {
                return;
            }
        }
    }
}

void UIApplication::startHandlingLifecycleEvents() {
    if (lifecycleEventWatchInstalled) {
        return;
    }

    lifecycleEventWatchInstalled = SDL_AddEventWatch(handleSDLLifecycleEvent, this);
    if (!lifecycleEventWatchInstalled) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "Could not register the SDL lifecycle event watch: %s",
                     SDL_GetError());
    }
}

bool SDLCALL UIApplication::handleSDLLifecycleEvent(void* userdata, SDL_Event* event) {
    auto* application = static_cast<UIApplication*>(userdata);
    if (!application || !event) {
        return true;
    }

    switch (event->type) {
        case SDL_EVENT_WILL_ENTER_BACKGROUND:
            onWillEnterBackground();
            break;
        case SDL_EVENT_DID_ENTER_BACKGROUND:
            onDidEnterBackground();
            break;
        case SDL_EVENT_WILL_ENTER_FOREGROUND:
            onWillEnterForeground();
            break;
        case SDL_EVENT_DID_ENTER_FOREGROUND:
            onDidEnterForeground();
            break;
        default:
            break;
    }

    return true;
}

void UIApplication::handleSDLEvent(SDL_Event e) {
#ifdef PLATFORM_ANDROID
    // SDL consumes hardware Back as AC_BACK. Until navigation routing exists,
    // forward its release to Android so hardware and gesture Back agree.
    if ((e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_KEY_UP) &&
        e.key.scancode == SDL_SCANCODE_AC_BACK) {
        if (e.type == SDL_EVENT_KEY_UP) SDL_SendAndroidBackButton();
        return;
    }
    // SDL Android mouse coordinates use window pixels; hover and synthesized
    // touch delivery must share NXKit's density-independent point coordinates.
    if (e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
        e.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        const auto id = e.type == SDL_EVENT_MOUSE_MOTION ? e.motion.windowID : e.button.windowID;
        int width = 0, height = 0;
        if (auto window = SDL_GetWindowFromID(id)) SDL_GetWindowSize(window, &width, &height);
        if (width <= 0 || height <= 0 || !SkiaCtx::main()) return;
        const auto size = SkiaCtx::main()->getSize();
        if (e.type == SDL_EVENT_MOUSE_MOTION) {
            e.motion.x *= size.width / width;
            e.motion.y *= size.height / height;
            e.motion.xrel *= size.width / width;
            e.motion.yrel *= size.height / height;
        } else {
            e.button.x *= size.width / width;
            e.button.y *= size.height / height;
        }
    }
#endif
#ifndef PLATFORM_IOS
    if (e.type == SDL_EVENT_DROP_POSITION || e.type == SDL_EVENT_DROP_COMPLETE ||
        e.type == SDL_EVENT_DROP_BEGIN) {
        Internal::updateDragTargets(e);
        return;
    }
#endif
    switch (e.type) {
        case SDL_EVENT_QUIT: {
            handleSDLQuit();
            return;
        }
        case SDL_EVENT_FINGER_DOWN: {
            const auto screenSize = SkiaCtx::main()->getSize();
            auto renderSize = screenSize;
            auto fingerPoint = NXPoint(renderSize.width * e.tfinger.x, renderSize.height * e.tfinger.y);
//                printf("Touch id: %llu Begin, X:%f - Y:%f\n", e.tfinger.fingerID, fingerPoint.x, fingerPoint.y);
            auto touch = new_shared<UITouch>(e.tfinger.fingerID, fingerPoint, touchSampleTime(e.tfinger.timestamp));
            auto event = std::shared_ptr<UIEvent>(new UIEvent(touch));
            UIEvent::activeEvents.push_back(event);
            sendEvent(event);
            break;
        }
        case SDL_EVENT_FINGER_MOTION: {
            const auto screenSize = SkiaCtx::main()->getSize();
            auto renderSize = screenSize;
            auto fingerPoint = NXPoint(renderSize.width * e.tfinger.x, renderSize.height * e.tfinger.y);
//                printf("Touch id: %llu Moved, X:%f - Y:%f\n", e.tfinger.fingerID, fingerPoint.x, fingerPoint.y);

            std::shared_ptr<UIEvent> event;
            std::shared_ptr<UITouch> touch;

            for (auto& levent: UIEvent::activeEvents) {
                for (auto& ltouch: levent->allTouches()) {
                    if (ltouch->touchId() == e.tfinger.fingerID) {
                        event = levent;
                        touch = ltouch;
                    }
                }
            }

            if (!event || !touch) return;

            touch->updateAbsoluteLocation(fingerPoint);
            touch->_timestamp = touchSampleTime(e.tfinger.timestamp);
            touch->_phase = UITouchPhase::moved;

            sendEvent(event);

            break;
        }
        case SDL_EVENT_FINGER_UP:
        case SDL_EVENT_FINGER_CANCELED: {
//                printf("Touch id: %llu Ended, X:%f - Y:%f\n", e.tfinger.fingerID, fingerPoint.x, fingerPoint.y);

            std::shared_ptr<UIEvent> event;
            std::shared_ptr<UITouch> touch;

            for (auto& levent: UIEvent::activeEvents) {
                for (auto& ltouch: levent->allTouches()) {
                    if (ltouch->touchId() == e.tfinger.fingerID) {
                        event = levent;
                        touch = ltouch;
                    }
                }
            }

            if (!event || !touch) return;

            touch->_timestamp = touchSampleTime(e.tfinger.timestamp);
            touch->_phase = e.type == SDL_EVENT_FINGER_CANCELED
                ? UITouchPhase::cancelled
                : UITouchPhase::ended;

            sendEvent(event);
            UIEvent::activeEvents.erase(std::remove(UIEvent::activeEvents.begin(), UIEvent::activeEvents.end(), event), UIEvent::activeEvents.end());

            break;
        }
        case SDL_EVENT_MOUSE_BUTTON_DOWN: {
            if (e.button.which == SDL_TOUCH_MOUSEID) break;
            sendEvent(new_shared<UIHoverEvent>(NXPoint(e.button.x, e.button.y), true, true));
#ifndef PLATFORM_IOS
            const auto screenSize = SkiaCtx::main()->getSize();
            // Simulate touch
            auto touchEvent = SDL_Event();
            touchEvent.type = SDL_EVENT_FINGER_DOWN;
            touchEvent.tfinger.timestamp = e.button.timestamp;

            auto renderSize = screenSize;
            touchEvent.tfinger.x = float(e.button.x) / renderSize.width;
            touchEvent.tfinger.y = float(e.button.y) / renderSize.height;
            touchEvent.tfinger.fingerID = static_cast<SDL_FingerID>(-1);

            handleSDLEvent(touchEvent);
#endif
            break;
        }
        case SDL_EVENT_MOUSE_MOTION: {
            if (e.motion.which == SDL_TOUCH_MOUSEID) break;
            sendEvent(new_shared<UIHoverEvent>(NXPoint(e.motion.x, e.motion.y), true,
                                               e.motion.state != 0));
            if (!e.motion.state) break;
#ifndef PLATFORM_IOS
            const auto screenSize = SkiaCtx::main()->getSize();
            // Simulate touch
            auto touchEvent = SDL_Event();
            touchEvent.type = SDL_EVENT_FINGER_MOTION;
            touchEvent.tfinger.timestamp = e.motion.timestamp;

            auto renderSize = screenSize;
            touchEvent.tfinger.x = e.motion.x / renderSize.width;
            touchEvent.tfinger.y = e.motion.y / renderSize.height;
            touchEvent.tfinger.fingerID = static_cast<SDL_FingerID>(-1);

            handleSDLEvent(touchEvent);
#endif
            break;
        }
        case SDL_EVENT_MOUSE_BUTTON_UP: {
            if (e.button.which == SDL_TOUCH_MOUSEID) break;
#ifndef PLATFORM_IOS
            const auto screenSize = SkiaCtx::main()->getSize();
            // Simulate touch
            auto touchEvent = SDL_Event();
            touchEvent.type = SDL_EVENT_FINGER_UP;
            touchEvent.tfinger.timestamp = e.button.timestamp;

            auto renderSize = screenSize;
            touchEvent.tfinger.x = float(e.button.x) / renderSize.width;
            touchEvent.tfinger.y = float(e.button.y) / renderSize.height;
            touchEvent.tfinger.fingerID = static_cast<SDL_FingerID>(-1);

            handleSDLEvent(touchEvent);
#endif
            sendEvent(new_shared<UIHoverEvent>(NXPoint(e.button.x, e.button.y), true,
                                               SDL_GetMouseState(nullptr, nullptr) != 0));
            break;
        }
        case SDL_EVENT_GAMEPAD_ADDED: {
            printf("Gamepad added\n");

            SDL_Gamepad* gamepad = SDL_OpenGamepad(e.gdevice.which);
            if (gamepad) {
                gamepads.emplace(e.gdevice.which, gamepad);
            } else {
                SDL_LogError(SDL_LOG_CATEGORY_INPUT,
                             "Could not open gamepad %u: %s",
                             e.gdevice.which,
                             SDL_GetError());
            }

            break;
        }
        case SDL_EVENT_GAMEPAD_REMOVED: {
            printf("Gamepad removed\n");
            cancelGamepadPresses(e.gdevice.which);
            const auto gamepad = gamepads.find(e.gdevice.which);
            if (gamepad != gamepads.end()) {
                SDL_CloseGamepad(gamepad->second);
                gamepads.erase(gamepad);
            }
            break;
        }
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN: {
            printf("Gamepad button pressed\n");

            const GamepadControlKey controlKey {
                e.gbutton.which,
                e.gbutton.button
            };
            if (_gamepadButtonPresses.contains(controlKey)) {
                break;
            }

            auto press = new_shared<UIPress>();
            press->_phase = UIPressPhase::began;
            press->setForWindow(delegate->window);
            press->_gamepadKey = mapGamepadButtonEventToUIGamepadKey(e.gbutton);
            press->_type = mapGamepadInputToUIPressType(press->_gamepadKey->inputType());

            auto event = std::shared_ptr<UIPressesEvent>(new UIPressesEvent(press));
            UIPressesEvent::activePressesEvents.push_back(event);
            _gamepadButtonPresses.emplace(controlKey, event);
            sendEvent(event);

            break;
        }
        case SDL_EVENT_GAMEPAD_BUTTON_UP: {
            printf("Gamepad button released\n");

            const GamepadControlKey controlKey {
                e.gbutton.which,
                e.gbutton.button
            };
            const auto active = _gamepadButtonPresses.find(controlKey);
            if (active == _gamepadButtonPresses.end()) {
                break;
            }
            for (const auto& press : active->second->allPresses()) {
                if (press) {
                    press->_gamepadKey =
                        mapGamepadButtonEventToUIGamepadKey(e.gbutton);
                }
            }
            auto event = active->second;
            _gamepadButtonPresses.erase(active);
            finishActivePressEvent(std::move(event), UIPressPhase::ended);

            break;
        }
        case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
            printf("Gamepad axis moved\n");

            auto gamepadKey = mapGamepadAxisEventToUIGamepadKey(e.gaxis);
            const GamepadControlKey controlKey {
                e.gaxis.which,
                e.gaxis.axis
            };
            auto active = _gamepadAxisPresses.find(controlKey);
            if (active != _gamepadAxisPresses.end()) {
                const auto activePress = *active->second->allPresses().begin();
                const bool continuesSameDirection = gamepadKey
                    && gamepadKey->isPressed()
                    && activePress && activePress->gamepadKey()
                    && activePress->gamepadKey()->inputType()
                        == gamepadKey->inputType();
                if (continuesSameDirection) {
                    activePress->_gamepadKey = gamepadKey;
                    break;
                }
                auto event = active->second;
                _gamepadAxisPresses.erase(active);
                finishActivePressEvent(std::move(event), UIPressPhase::ended);
            }

            if (quitRequested || _gamepadAxisPresses.contains(controlKey)
                || !gamepadKey || !gamepadKey->isPressed()) {
                break;
            }

            auto press = new_shared<UIPress>();
            press->_phase = UIPressPhase::began;
            press->_gamepadKey = gamepadKey;
            press->_type = mapGamepadInputToUIPressType(
                gamepadKey->inputType()
            );
            press->setForWindow(delegate->window);

            auto event = std::shared_ptr<UIPressesEvent>(
                new UIPressesEvent(press)
            );
            UIPressesEvent::activePressesEvents.push_back(event);
            _gamepadAxisPresses.emplace(controlKey, event);
            sendEvent(event);

            break;
        }
        case SDL_EVENT_JOYSTICK_BUTTON_DOWN: {
            printf("Joystick button pressed\n");
            break;
        }
        case SDL_EVENT_JOYSTICK_BUTTON_UP: {
            printf("Joystick button released\n");
            break;
        }
        case SDL_EVENT_TEXT_INPUT: {
            if (auto field = std::dynamic_pointer_cast<UIKeyInput>(UIResponder::currentFirstResponder())) {
                if (auto input = std::dynamic_pointer_cast<UITextInput>(field); input && !input->usesSDLEvents()) break;
                field->insertText(e.text.text ? e.text.text : "");
            }
            break;
        }
        case SDL_EVENT_TEXT_EDITING: {
            if (auto field = std::dynamic_pointer_cast<UIKeyInput>(UIResponder::currentFirstResponder())) {
                if (auto input = std::dynamic_pointer_cast<UITextInput>(field); input && !input->usesSDLEvents()) break;
                field->setMarkedText(e.edit.text ? e.edit.text : "");
            }
            break;
        }
        case SDL_EVENT_KEY_DOWN: {
            if(auto field=std::dynamic_pointer_cast<UIKeyInput>(UIResponder::currentFirstResponder())) {
                if (auto input=std::dynamic_pointer_cast<UITextInput>(field)) {
                    if (!input->usesSDLEvents()) break;
                    const bool shift=e.key.mod & SDL_KMOD_SHIFT;
                    const bool command=e.key.mod & (SDL_KMOD_CTRL|SDL_KMOD_GUI);
                    const bool word=e.key.mod & (SDL_KMOD_ALT|SDL_KMOD_CTRL);
                    if (command && e.key.key==SDLK_A) { input->selectAll(); break; }
                    if (command && e.key.key==SDLK_C) { input->copy(); break; }
                    if (command && e.key.key==SDLK_X) { input->cut(); break; }
                    if (command && e.key.key==SDLK_V) { input->paste(); break; }
                    if (e.key.key==SDLK_DELETE) { input->deleteForward(); break; }
                    if (e.key.key==SDLK_LEFT || e.key.key==SDLK_RIGHT || e.key.key==SDLK_UP || e.key.key==SDLK_DOWN) {
                        input->moveCaret(e.key.key==SDLK_LEFT ? UITextLayoutDirection::left :
                            e.key.key==SDLK_RIGHT ? UITextLayoutDirection::right :
                            e.key.key==SDLK_UP ? UITextLayoutDirection::up : UITextLayoutDirection::down,shift,word);
                        break;
                    }
                }
                if(e.key.key==SDLK_BACKSPACE){field->deleteBackward();break;}
                if(e.key.key==SDLK_RETURN||e.key.key==SDLK_KP_ENTER){field->insertReturn();break;}
                if(e.key.key==SDLK_ESCAPE){UIResponder::currentFirstResponder()->resignFirstResponder();break;}
                // Text input owns keyboard commands while editing; SDL_TEXT_INPUT
                // supplies committed text separately from physical key events.
                break;
            }
            // NXKit supplies consistent controller-style timing itself. Ignore
            // platform keyboard repeats so every backend uses the same cadence.
            if (e.key.repeat) {
                break;
            }

            const bool isAlreadyPressed = std::any_of(
                UIPressesEvent::activePressesEvents.begin(),
                UIPressesEvent::activePressesEvents.end(),
                [&e](const std::shared_ptr<UIPressesEvent>& event) {
                    return event && std::any_of(
                        event->allPresses().begin(),
                        event->allPresses().end(),
                        [&e](const std::shared_ptr<UIPress>& press) {
                            return press && press->phase() == UIPressPhase::began
                                && press->key()
                                && press->key()->_keyCode
                                    == static_cast<UIKeyboardHIDUsage>(
                                        e.key.scancode
                                    );
                        }
                    );
                }
            );
            if (isAlreadyPressed) {
                break;
            }

            if (e.key.key == SDLK_Q) {
                handleSDLQuit();
                break;
            }

            auto press = new_shared<UIPress>();
            auto key = UIKey();
            key._keyCode = (UIKeyboardHIDUsage) e.key.scancode;
            key._modifierFlags = OptionSet<UIKeyModifierFlags>(e.key.mod);
            press->_key = key;
            press->_phase = UIPressPhase::began;
            press->setForWindow(delegate->window);

            switch (key._keyCode) {
                case UIKeyboardHIDUsage::keyboardRightArrow:
                    press->_type = UIPressType::rightArrow;
                    break;
                case UIKeyboardHIDUsage::keyboardUpArrow:
                    press->_type = UIPressType::upArrow;
                    break;
                case UIKeyboardHIDUsage::keyboardLeftArrow:
                    press->_type = UIPressType::leftArrow;
                    break;
                case UIKeyboardHIDUsage::keyboardDownArrow:
                    press->_type = UIPressType::downArrow;
                    break;
                case UIKeyboardHIDUsage::keyboardReturnOrEnter:
                    press->_type = UIPressType::select;
                    break;
                case UIKeyboardHIDUsage::keyboardEscape:
                    press->_type = UIPressType::menu;
                    break;
                default: break;
            }

            auto event = std::shared_ptr<UIPressesEvent>(new UIPressesEvent(press));
            UIPressesEvent::activePressesEvents.push_back(event);
            sendEvent(event);

            break;
        }
        case SDL_EVENT_KEY_UP: {
            std::shared_ptr<UIPressesEvent> event;
            std::shared_ptr<UIPress> press;

            for (auto& levent: UIPressesEvent::activePressesEvents) {
                for (auto& lpress: levent->allPresses()) {
                    if (!lpress->_key.has_value()) continue;

                    if ((int) lpress->_key->_keyCode == (int) e.key.scancode) {
                        event = levent;
                        press = lpress;
                    }
                }
            }

            if (!event || !press) return;

            finishActivePressEvent(std::move(event), UIPressPhase::ended);

            break;

//#if DEBUG
//                let keyModifier = SDL_Keymod(UInt32(e.key.mod))
//                if keyModifier.contains(SDL_KMOD_LSHIFT) || keyModifier.contains(SDL_KMOD_RSHIFT) {
//                    switch e.key.key {
//                    case 43, 61: // +/*, +/= keys. TODO send key events via UIEvent
//                        break
//                    case 45: break // -/_ key
//                    case 118: // "V"
//                        keyWindow?.printViewHierarchy()
//                    default:
//                        print(e.key.key)
//                    }
//                }
//
//                if keyModifier.contains(SDL_KMOD_LGUI) || keyModifier.contains(SDL_KMOD_RGUI) {
//                    if e.key.key == 114 { // CMD-R
//                        UIScreen.main = nil
//                        UIScreen.main = UIScreen()
//                    }
//                }
//#endif
//
//                let scancode = e.key.scancode
//                if scancode == .androidHardwareBackButton || scancode == .escapeKey {
//                    keyWindow?.deepestPresentedView().handleHardwareBackButtonPress()
//                }
        }
        case SDL_EVENT_WILL_ENTER_BACKGROUND: {
            break;
        }
        case SDL_EVENT_DID_ENTER_BACKGROUND: {
            cancelAllActivePresses();
            break;
        }
        case SDL_EVENT_WILL_ENTER_FOREGROUND: {
            break;
        }
        case SDL_EVENT_DID_ENTER_FOREGROUND: {
            break;
        }
        case SDL_EVENT_WINDOW_RESIZED: {
//                    UIRenderer::main()->refreshScreenResolution(e.window.data1, e.window.data2);
            break;
        }
        case SDL_EVENT_WINDOW_FOCUS_LOST: {
            sendEvent(new_shared<UIHoverEvent>(NXPoint::zero, false));
            cancelAllActivePresses();
            break;
        }
        case SDL_EVENT_WINDOW_MOUSE_LEAVE: {
            sendEvent(new_shared<UIHoverEvent>(NXPoint::zero, false,
                                               SDL_GetMouseState(nullptr, nullptr) != 0));
            break;
        }
        default:
            break;
    }
}

void UIApplication::handleSDLQuit() {
    quitRequested = true;
    cancelAllActivePresses();
    UIEvent::activeEvents.clear();
}

 void UIApplication::sendEvent(const std::shared_ptr<UIEvent>& event) const {
     for (auto& touch: event->allTouches()) {
         touch->_window = keyWindow;
     }

     if (!keyWindow.expired())
         keyWindow.lock()->sendEvent(event);
 }

void UIApplication::onWillEnterForeground() {
    if (!UIApplication::shared || !UIApplication::shared->delegate) {
        return;
    }
    UIApplication::shared->delegate->applicationWillEnterForeground(UIApplication::shared.get());
//    UIApplication.post(willEnterForegroundNotification)
}

void UIApplication::onDidEnterForeground() {
    if (!UIApplication::shared || !UIApplication::shared->delegate) {
        return;
    }
    UIApplication::shared->delegate->applicationDidBecomeActive(UIApplication::shared.get());
//    UIApplication.post(didBecomeActiveNotification)
}

void UIApplication::onWillEnterBackground() {
    if (!UIApplication::shared || !UIApplication::shared->delegate) {
        return;
    }
    UIApplication::shared->delegate->applicationWillResignActive(UIApplication::shared.get());
//    UIApplication.post(willResignActiveNotification)
}

void UIApplication::onDidEnterBackground() {
    if (!UIApplication::shared || !UIApplication::shared->delegate) {
        return;
    }
    UIApplication::shared->delegate->applicationDidEnterBackground(UIApplication::shared.get());
//    UIApplication.post(didEnterBackgroundNotification)
}
