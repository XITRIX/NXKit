//
// Created by Даниил Виноградов on 26.01.2025.
//

#pragma once

#include <UIMenuElement.h>
#include <string>
#include <functional>
#include <utility>
#include <memory>

namespace NXKit {
class UIResponder;
using UIActionIdentifier = std::string;

// UIKit exposes this policy through UIMenuLeaf::repeatBehavior. NXKit's
// portable hierarchy folds the leaf contract into UIAction, exposing the same
// policy directly for menu leaves and responder commands.
enum class UIMenuElementRepeatBehavior {
    automatic,
    repeatable,
    nonRepeatable,
};

class UIAction: public UIMenuElement {
public:
    explicit UIAction(std::string title = "", std::function<void()> handler = []() {});
    UIAction(std::string title, UIActionIdentifier identifier,
             std::function<void(const UIAction&)> handler);

    [[nodiscard]] const UIActionIdentifier& identifier() const { return _identifier; }
    [[nodiscard]] std::shared_ptr<UIResponder> sender() const { return _sender.lock(); }

    UIMenuElementAttributes attributes() const { return _attributes; }
    void setAttributes(UIMenuElementAttributes value) { _attributes=value; }
    UIMenuElementState state() const { return _state; }
    void setState(UIMenuElementState value) { _state=value; }

    [[nodiscard]] UIMenuElementRepeatBehavior repeatBehavior() const {
        return _repeatBehavior;
    }
    void setRepeatBehavior(UIMenuElementRepeatBehavior repeatBehavior) {
        _repeatBehavior = repeatBehavior;
    }

//    uint identifier() { return _id; }
    void perform() const { if (_handler) _handler(*this); }
private:
    friend class UIControl;

    std::function<void(const UIAction&)> _handler;
    UIActionIdentifier _identifier;
    std::weak_ptr<UIResponder> _sender;
    UIMenuElementAttributes _attributes=UIMenuElementAttributes::none;
    UIMenuElementState _state=UIMenuElementState::off;
    UIMenuElementRepeatBehavior _repeatBehavior =
        UIMenuElementRepeatBehavior::automatic;
//    uint _id;
};

}
