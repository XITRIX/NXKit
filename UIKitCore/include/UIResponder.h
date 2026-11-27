#pragma once

#include <UIAction.h>

#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace NXKit {

class UITouch;
class UIPress;
class UIEvent;
class UIPressesEvent;

inline constexpr char UIResponderActionInputSelect[] =
    "UIKit.responderActionInput.select";
inline constexpr char UIResponderActionInputMenu[] =
    "UIKit.responderActionInput.menu";

// An extensible responder command. UI-specific layers provide stable identifiers
// and input matchers while UIResponder owns ordering and chain dispatch.
struct UIResponderAction {
    std::string identifier;
    // Groups semantic actions that compete for the same logical input during
    // action discovery. Matchers remain authoritative for event dispatch.
    std::string inputIdentifier;
    bool isEnabled = true;
    UIAction action;
    std::function<bool(const std::shared_ptr<UIPress>&)> matches;
    // An unavailable action is skipped so another action on this responder or
    // a later responder can handle the input. A disabled available action still
    // consumes matching input without executing.
    std::function<bool()> canPerform = []() { return true; };
    int priority = 0;
};

class UIResponder {
public:
    virtual ~UIResponder() = default;
    virtual std::shared_ptr<UIResponder> next() = 0;
    virtual bool canBecomeFirstResponder() const {return false;}
    virtual bool canResignFirstResponder() const {return true;}
    virtual bool becomeFirstResponder();
    virtual bool resignFirstResponder();
    bool isFirstResponder() const;
    // Portable bridge used by SDL text input; does not retain the responder.
    static std::shared_ptr<UIResponder> currentFirstResponder();

    virtual void touchesBegan(std::set<std::shared_ptr<UITouch>> touches, std::shared_ptr<UIEvent> event);
    virtual void touchesMoved(std::set<std::shared_ptr<UITouch>> touches, std::shared_ptr<UIEvent> event);
    virtual void touchesEnded(std::set<std::shared_ptr<UITouch>> touches, std::shared_ptr<UIEvent> event);
    virtual void touchesCancelled(std::set<std::shared_ptr<UITouch>> touches, std::shared_ptr<UIEvent> event);

    virtual void pressesBegan(std::set<std::shared_ptr<UIPress>> pressees, std::shared_ptr<UIPressesEvent> event);
    virtual void pressesChanged(std::set<std::shared_ptr<UIPress>> pressees, std::shared_ptr<UIPressesEvent> event);
    virtual void pressesEnded(std::set<std::shared_ptr<UIPress>> pressees, std::shared_ptr<UIPressesEvent> event);
    virtual void pressesCancelled(std::set<std::shared_ptr<UIPress>> pressees, std::shared_ptr<UIPressesEvent> event);

    // Portable selector dispatch: selector names are strings; subclasses may
    // resolve them here. The default bridges named registerAction commands.
    virtual bool canPerformAction(const std::string& action, const std::shared_ptr<UIResponder>& sender);
    virtual bool performAction(const std::string& action, const std::shared_ptr<UIResponder>& sender,
                               const std::shared_ptr<UIEvent>& event);

    void registerAction(UIResponderAction action);
    void unregisterAction(const std::string& identifier);
    [[nodiscard]] std::optional<UIResponderAction> registeredAction(
        const std::string& identifier
    ) const;
    [[nodiscard]] const std::vector<UIResponderAction>& registeredActions() const {
        return _registeredActions;
    }

    // Containers can temporarily gate actions originating anywhere below them
    // in the responder chain without changing the responders' own enabled state.
    virtual bool allowsActionDispatch() const { return true; }
    [[nodiscard]] bool isActionDispatchAllowed();

protected:
    virtual std::shared_ptr<UIResponder> responderSharedOwner() {return nullptr;}
    // Returns true for both enabled and disabled matches. A disabled local
    // action still owns the input and prevents parent fallback.
    bool performRegisteredAction(const std::shared_ptr<UIPress>& press);

private:
    std::vector<UIResponderAction> _registeredActions;
    static std::weak_ptr<UIResponder> _firstResponder;
};

}
