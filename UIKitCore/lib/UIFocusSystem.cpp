//
//  UIFocusSystem.cpp
//  SDLTest
//
//  Created by Даниил Виноградов on 02.04.2023.
//

#include <UIFocusSystem.h>
#include "FocusGeometry.hpp"
#include <UIScrollView.h>
#include <UICollectionView.h>
#include <UIPressesEvent.h>
#include <UIPress.h>
#include <UIWindow.h>
#include <UIViewController.h>

#include <functional>
#include <unordered_set>

namespace NXKit {

UIFocusSystem::UIFocusSystem() = default;

bool UIFocusSystem::requestFocusUpdate(
    const std::shared_ptr<UIFocusEnvironment>& environment
) {
    return requestExactFocusUpdate(resolveFocusEnvironment(environment));
}

std::shared_ptr<UIFocusItem> UIFocusSystem::resolveFocusEnvironment(
    const std::shared_ptr<UIFocusEnvironment>& environment
) {
    std::unordered_set<const UIFocusEnvironment*> visited;
    std::function<std::shared_ptr<UIFocusItem>(
        const std::shared_ptr<UIFocusEnvironment>&
    )> resolveItem;
    resolveItem = [&visited, &resolveItem](
        const std::shared_ptr<UIFocusEnvironment>& candidate
    ) -> std::shared_ptr<UIFocusItem> {
        if (!candidate || !visited.insert(candidate.get()).second) {
            return nullptr;
        }
        if (const auto view = std::dynamic_pointer_cast<UIView>(candidate)) {
            return view->searchForFocus();
        }
        if (const auto item = std::dynamic_pointer_cast<UIFocusItem>(candidate);
            item && item->canBecomeFocused()) {
            return item;
        }
        for (const auto& preferred : candidate->preferredFocusEnvironments()) {
            if (const auto item = resolveItem(preferred)) {
                return item;
            }
        }
        if (const auto viewController =
                std::dynamic_pointer_cast<UIViewController>(candidate)) {
            return viewController->view()->searchForFocus();
        }
        return nullptr;
    };

    return resolveItem(environment);
}

bool UIFocusSystem::requestExactFocusUpdate(
    const std::shared_ptr<UIFocusItem>& item
) {
    if (!item || !item->canBecomeFocused()) {
        return false;
    }

    const auto rootWindow = _rootWindow.lock();
    const auto itemView = std::dynamic_pointer_cast<UIView>(item);
    const auto focusRoot = rootWindow ? rootWindow->focusRootView() : nullptr;
    if (!rootWindow || !focusRoot || !itemView
        || itemView->window() != rootWindow
        || !itemView->isDescendantOf(focusRoot)
        || !Internal::isFocusVisible(*itemView) || !Internal::hasFocusArea(itemView->bounds())) {
        return false;
    }

    UIFocusUpdateContext context;
    context._previouslyFocusedItem = _isActive
        ? _focusedItem
        : std::weak_ptr<UIFocusItem> {};
    context._nextFocusedItem = item;
    context._focusHeading = UIFocusHeading::none;

    if (!shouldAllowFocusUpdate(context)) {
        return false;
    }

    if (!_isActive) {
        // Touch input hides the focus appearance, but actions may still update
        // the item that should regain focus when controller input resumes.
        // Retain that destination without turning a touch-driven action into a
        // visible focus update.
        _focusedItem = item;
        return true;
    }

    applyFocusToItem(item, context);
    return true;
}

void UIFocusSystem::setActive(bool active) {
    if (_isActive == active) {
        return;
    }

    auto retainedItem = _focusedItem.lock();
    if (active) {
        const auto rootWindow = _rootWindow.lock();
        const auto focusRoot = rootWindow ? rootWindow->focusRootView() : nullptr;
        const auto retainedView =
            std::dynamic_pointer_cast<UIView>(retainedItem);
        if (!focusRoot || !retainedView
            || !retainedView->isDescendantOf(focusRoot) || !retainedView->canBecomeFocused()
            || !Internal::isFocusVisible(*retainedView)) {
            retainedItem = findItemToFocus();
        }
    }

    UIFocusUpdateContext context;
    context._previouslyFocusedItem = active
        ? std::weak_ptr<UIFocusItem> {}
        : retainedItem;
    context._nextFocusedItem = active
        ? retainedItem
        : std::weak_ptr<UIFocusItem> {};
    context._focusHeading = UIFocusHeading::none;

    _isActive = active;
    applyFocusToItem(retainedItem, context);
}

void UIFocusSystem::sendEvent(const std::shared_ptr<UIEvent>& event) {
    auto pevent = std::dynamic_pointer_cast<UIPressesEvent>(event);
    if (pevent == nullptr) return setActive(false);

    updatePressedFocusHeadings(pevent);
    if (std::ranges::none_of(pevent->allPresses(), [](const auto& press) {
        return press->phase() == UIPressPhase::began;
    })) return;
    if (!_showsFocusOutline && std::ranges::any_of(pevent->allPresses(), [](const auto& press) {
        return press->phase() == UIPressPhase::began && press->gamepadKey().has_value();
    })) _showsFocusOutline = true;
    if (makeFocusHeadingFromEvent(pevent) != UIFocusHeading::none) _showsFocusOutline = true;

    const auto rootWindow = _rootWindow.lock();
    const auto focusRoot = rootWindow ? rootWindow->focusRootView() : nullptr;
    if (!focusRoot) return;

    const bool acquiringFocus = !_isActive || !validFocusedView(focusRoot);
    if (!_isActive) setActive(true);
    if (!validFocusedView(focusRoot)) updateFocus();
    if (_showsFocusOutline) {
        const auto focused = std::dynamic_pointer_cast<UIView>(_focusedItem.lock());
        if (focused) {
            const auto traits = focused->traitCollection();
            focused->setFocusOutlineVisible(!traits || traits->userInterfaceIdiom() != UIUserInterfaceIdiom::tv);
        }
    }
    // The first directional press establishes a destination when focus was absent.
    if (acquiringFocus) return;

    UIFocusUpdateContext context;
    context._previouslyFocusedItem = _focusedItem;
    context._focusHeading = makeFocusHeadingFromEvent(pevent);
    if (context._focusHeading == UIFocusHeading::none) return;

    const auto current = std::dynamic_pointer_cast<UIView>(_focusedItem.lock());
    if (!current) return;
    auto nextItem = resolveFocusEnvironment(current->preferredFocusDestination(context._focusHeading));
    if (const auto view = std::dynamic_pointer_cast<UIView>(nextItem);
        !view || !view->isDescendantOf(focusRoot) || !Internal::isFocusVisible(*view)) {
        nextItem.reset();
    }
    // Give the current scroll container a chance to reveal its next item.
    // Moving between regions uses the original leaf and window geometry.
    if (!nextItem && current != focusRoot) {
        for (auto parent = current->superview().lock(); parent && parent != focusRoot;
             parent = parent->superview().lock()) {
            if (std::dynamic_pointer_cast<UIScrollView>(parent)) {
                nextItem = parent->getNextFocusItem(current, context._focusHeading);
                if (nextItem) break;
            }
        }
        if (!nextItem) nextItem = focusRoot->getNextFocusItem(current, context._focusHeading);
    }
    if (const auto view = std::dynamic_pointer_cast<UIView>(nextItem)) {
        for (auto parent = view->superview().lock(); parent && !current->isDescendantOf(parent);
             parent = parent->superview().lock()) {
            if (const auto collection = std::dynamic_pointer_cast<UICollectionView>(parent)) {
                for (const auto& preferred : collection->preferredFocusEnvironments()) {
                    const auto candidate = std::dynamic_pointer_cast<UIView>(resolveFocusEnvironment(preferred));
                    if (candidate && candidate->isDescendantOf(collection) &&
                        Internal::hasFocusArea(Internal::clippedFocusRect(*candidate, focusRoot))) {
                        nextItem = candidate;
                        break;
                    }
                }
                break;
            }
        }
    }
    if (!nextItem) nextItem = current;

    context._nextFocusedItem = nextItem;
    if (!shouldAllowFocusUpdate(context)) {
        nextItem = _focusedItem.lock();
        context._nextFocusedItem = nextItem;
    }
    applyFocusToItem(nextItem, context);
}

void UIFocusSystem::updatePressedFocusHeadings(
    const std::shared_ptr<UIPressesEvent>& event
) {
    if (!event) {
        return;
    }

    std::erase_if(_pressedFocusHeadings, [](const auto& entry) {
        return entry.first.expired();
    });
    for (const auto& press : event->allPresses()) {
        if (!press || press->isRepeat()) {
            continue;
        }

        UIFocusHeading heading = UIFocusHeading::none;
        switch (press->type()) {
            case UIPressType::upArrow:
                heading = UIFocusHeading::up;
                break;
            case UIPressType::downArrow:
                heading = UIFocusHeading::down;
                break;
            case UIPressType::leftArrow:
                heading = UIFocusHeading::left;
                break;
            case UIPressType::rightArrow:
                heading = UIFocusHeading::right;
                break;
            default:
                break;
        }
        if (heading == UIFocusHeading::none) {
            continue;
        }

        std::erase_if(_pressedFocusHeadings, [&press](const auto& entry) {
            return entry.first.lock() == press;
        });
        if (press->phase() == UIPressPhase::began) {
            _pressedFocusHeadings.emplace_back(press, heading);
        }
    }
}

bool UIFocusSystem::isFocusHeadingPressed(UIFocusHeading heading) {
    std::erase_if(_pressedFocusHeadings, [](const auto& entry) {
        return entry.first.expired();
    });
    return _isActive && std::any_of(
        _pressedFocusHeadings.begin(),
        _pressedFocusHeadings.end(),
        [heading](const auto& entry) {
            return entry.second == heading;
        }
    );
}

bool UIFocusSystem::shouldAllowFocusUpdate(UIFocusUpdateContext context) {
    std::unordered_set<const UIFocusEnvironment*> visited;
    const auto validate = [&visited, &context](
        const std::shared_ptr<UIFocusEnvironment>& environment
    ) {
        return !environment || !visited.insert(environment.get()).second
            || environment->shouldUpdateFocusIn(context);
    };
    const auto validateParentPath = [&validate](
        const std::shared_ptr<UIFocusItem>& item
    ) {
        std::unordered_set<const UIFocusEnvironment*> pathVisited;
        std::shared_ptr<UIFocusEnvironment> environment = item
            ? item->parentFocusEnvironment()
            : nullptr;
        while (environment) {
            if (!pathVisited.insert(environment.get()).second) {
                break;
            }
            if (!validate(environment)) {
                return false;
            }
            environment = environment->parentFocusEnvironment();
        }
        return true;
    };

    const auto previous = context.previouslyFocusedItem().lock();
    const auto next = context.nextFocusedItem().lock();
    return validate(previous)
        && validate(next)
        && validateParentPath(previous)
        && validateParentPath(next);
}

bool UIFocusSystem::validFocusedView(const std::shared_ptr<UIView>& root) {
    const auto view = std::dynamic_pointer_cast<UIView>(_focusedItem.lock());
    return root && view && view->isDescendantOf(root) && view->canBecomeFocused()
        && Internal::isFocusVisible(*view) && Internal::hasFocusArea(view->bounds());
}

void UIFocusSystem::updateFocus() {
    const auto rootWindow = _rootWindow.lock();
    const auto focusRoot = rootWindow ? rootWindow->focusRootView() : nullptr;
    if (validFocusedView(focusRoot)) return;
    const auto item = findItemToFocus();
    if (!_isActive) {
        _focusedItem = item;
        return;
    }
    UIFocusUpdateContext context;
    context._previouslyFocusedItem = _focusedItem;
    context._nextFocusedItem = item;
    context._focusHeading = UIFocusHeading::none;
    applyFocusToItem(item, context);
}

void UIFocusSystem::clearFocus() {
    if (!_isActive) {
        _focusedItem.reset();
        return;
    }
    if (_focusedItem.expired()) return;
    UIFocusUpdateContext context;
    context._previouslyFocusedItem = _focusedItem;
    context._focusHeading = UIFocusHeading::none;
    if (shouldAllowFocusUpdate(context)) applyFocusToItem(nullptr, context);
}

std::shared_ptr<UIFocusItem> UIFocusSystem::findItemToFocus() {
    const auto window = _rootWindow.lock();
    const auto root = window ? window->focusRootView() : nullptr;
    if (!root) return nullptr;
    const auto controller = std::dynamic_pointer_cast<UIViewController>(root->next());
    if (controller) {
        for (const auto& preferred : controller->preferredFocusEnvironments()) {
            const auto view = std::dynamic_pointer_cast<UIView>(resolveFocusEnvironment(preferred));
            if (view && view->isDescendantOf(root) && Internal::isFocusVisible(*view)) return view;
        }
    }
    return root->searchForFocus();
}

void UIFocusSystem::applyFocusToItem(const std::shared_ptr<UIFocusItem>& item, UIFocusUpdateContext context) {
    UIFocusAnimationCoordinator coordinator;
    const auto previous = std::dynamic_pointer_cast<UIView>(context.previouslyFocusedItem().lock());
    const auto next = std::dynamic_pointer_cast<UIView>(context.nextFocusedItem().lock());
    _focusedItem = item;
    if (previous && previous != next) {
        previous->setFocusOutlineVisible(false);
        const auto layer = previous->layer();
        layer->setDrawsAboveSiblingsForFocus(false);
        coordinator.addCoordinatedAnimations([layer] { layer->setFocusRenderScale(1); });
    }
    if (next) {
        const auto traits = next->traitCollection();
        const bool tv = traits && traits->userInterfaceIdiom() == UIUserInterfaceIdiom::tv;
        next->setFocusOutlineVisible(_showsFocusOutline && !tv);
        const auto layer = next->layer();
        // A scroll view can hold focus between items. Its viewport stays in
        // the normal stacking order while it reveals the next focusable item.
        layer->setDrawsAboveSiblingsForFocus(tv && !std::dynamic_pointer_cast<UIScrollView>(next));
        const auto scale = tv ? next->focusedRenderScaleForTV() : NXFloat(1);
        coordinator.addCoordinatedAnimations([layer, scale] { layer->setFocusRenderScale(scale); });
    }

    std::unordered_set<const UIFocusEnvironment*> notified;
    const auto notify = [&](std::shared_ptr<UIFocusEnvironment> environment) {
        while (environment && notified.insert(environment.get()).second) {
            auto parent = environment->parentFocusEnvironment();
            environment->didUpdateFocusIn(context, &coordinator);
            environment = std::move(parent);
        }
    };
    notify(previous);
    notify(next);

    UIFocusAnimationContext animationContext;
    UIView::animate(animationContext.duration(), 0,
                    UIViewAnimationOptions(
                        curveEaseOut
                            | allowUserInteraction
                            | beginFromCurrentState
                    ), [context, coordinator, animationContext]() {
        for (const auto& animation: coordinator._coordinatedAnimations) { animation(); }
        for (const auto& animation: coordinator._coordinatedFocusingAnimations) { animation(animationContext); }
        for (const auto& animation: coordinator._coordinatedUnfocusingAnimations) { animation(animationContext); }
    }, [coordinator](bool res) {
        for (const auto& completion: coordinator._coordinatedAnimationCompletions) { completion(); }
    });
}

UIFocusHeading UIFocusSystem::makeFocusHeadingFromEvent(const std::shared_ptr<UIPressesEvent>& event) {
    if (event == nullptr) return UIFocusHeading::none;

    for (const auto& press: event->allPresses()) {
        if (press->phase() != UIPressPhase::began) continue;

        auto type = press->type();

        if (type == UIPressType::rightArrow) {
            return UIFocusHeading::right;
        }

        if (type == UIPressType::upArrow) {
            return UIFocusHeading::up;
        }

        if (type == UIPressType::leftArrow) {
            return UIFocusHeading::left;
        }

        if (type == UIPressType::downArrow) {
            return UIFocusHeading::down;
        }
    }

    return UIFocusHeading::none;
}


}
