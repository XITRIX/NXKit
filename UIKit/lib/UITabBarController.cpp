#include <UITabBarController.h>
#include <UINavigationControllerInterface.h>
#include "ScrollViewContainerAccess.hpp"
#include <UIPress.h>
#include <UIWindow.h>
#include "UITabBarViewInternal.hpp"
#include "ViewControllerContainerAccess.hpp"
#include "UIScrollPocket.hpp"
#include <algorithm>
#include <stdexcept>
#include <unordered_set>
#include <utility>

using namespace NXKit;

UITabBarController::UITabBarController() {
    const auto weak = weak_from_base<UITabBarController>();
    for (const int step : {-1, 1}) {
        const auto button = step < 0 ? UIGamepadInputType::leftShoulder : UIGamepadInputType::rightShoulder;
        const auto identifier = step < 0 ? "UIKit.tabBarController.previousTab" : "UIKit.tabBarController.nextTab";
        registerAction(UIResponderAction {
            .identifier = identifier,
            .inputIdentifier = identifier,
            .action = UIAction(step < 0 ? "Previous Tab" : "Next Tab", [weak, step] {
                if (const auto controller = weak.lock()) controller->selectAdjacentTab(step);
            }),
            .matches = [button](const auto& press) {
                return press && !press->isRepeat() && press->gamepadKey()
                    && press->gamepadKey()->inputType() == button;
            }
        });
    }
}

void UITabBarController::selectAdjacentTab(int step) {
    if (!_selectedIndex) return;
    const auto count = static_cast<std::ptrdiff_t>(_controllers.size());
    for (auto index = static_cast<std::ptrdiff_t>(*_selectedIndex) + step;
         index >= 0 && index < count; index += step) {
        const auto item = _controllers[index]->tabBarItem();
        if (item->isEnabled()) {
            handleSelection(item, true, true);
            return;
        }
    }
}

void UITabBarController::setMode(Mode mode) {
    if (mode != Mode::automatic && mode != Mode::tabBar)
        throw std::invalid_argument("UITabBarController currently supports automatic and tabBar modes");
    _mode = mode;
}
void UITabBarController::validate(const std::vector<std::shared_ptr<UIViewController>>& controllers) {
    std::unordered_set<const UIViewController*> unique;
    std::unordered_set<const UITabBarItem*> items;
    for (const auto& controller : controllers) {
        if (!controller || !unique.insert(controller.get()).second)
            throw std::invalid_argument("Tab view controllers must be non-null and distinct");
        for (auto ancestor=shared_from_this();ancestor;ancestor=ancestor->parent().lock())
            if (ancestor==controller) throw std::invalid_argument("Tab containment cannot form a cycle");
        if (const auto parent=controller->parent().lock();parent && parent.get()!=this)
            throw std::invalid_argument("A tab view controller already belongs to another container");
        if (!items.insert(controller->tabBarItem().get()).second)
            throw std::invalid_argument("Each tab view controller requires a distinct tab bar item");
    }
}
void UITabBarController::runUpdate(std::function<void()> update) {
    if (_updating || _appearanceTransition) { _pending.push_back(std::move(update)); return; }
    const auto keepAlive = shared_from_this();
    _updating = true;
    try {
        update();
        while (!_pending.empty() && !_appearanceTransition) {
            auto next=std::move(_pending.front()); _pending.pop_front(); next();
        }
    } catch (...) {
        _updating=false; _pending.clear(); _refreshFocus=false; _focusWasInContent=false;
        _focusContentAfterShoulderSelection=false;
        throw;
    }
    _updating=false;
    updateSelectionFocus();
}
void UITabBarController::drainUpdates() {
    if (!_pending.empty() && !_appearanceTransition && !_updating) {
        auto next=std::move(_pending.front()); _pending.pop_front(); runUpdate(std::move(next));
    }
}
void UITabBarController::setViewControllers(std::vector<std::shared_ptr<UIViewController>> controllers) {
    setViewControllers(std::move(controllers),false);
}
void UITabBarController::setViewControllers(std::vector<std::shared_ptr<UIViewController>> controllers, bool animated) {
    validate(controllers);
    runUpdate([this,controllers=std::move(controllers),animated]() mutable {
        applyControllers(std::move(controllers),animated);
    });
}
void UITabBarController::applyControllers(std::vector<std::shared_ptr<UIViewController>> controllers, bool animated) {
    validate(controllers);
    const auto previous=_controllers;
    const auto selected=selectedViewController();
    const auto previousIndex=_selectedIndex;
    _controllers=std::move(controllers);
    const auto found=std::find(_controllers.begin(),_controllers.end(),selected);
    if (_controllers.empty()) _selectedIndex.reset();
    else if (found!=_controllers.end()) _selectedIndex=size_t(found-_controllers.begin());
    else _selectedIndex=previousIndex && *previousIndex<_controllers.size()?*previousIndex:0;
    ++_revision;
    const auto self=shared_from_this();
    const auto weak=weak_from_base<UITabBarController>();
    for (const auto& controller:_controllers) {
        if (controller->parent().expired()) { addChild(controller); controller->didMoveToParent(self); }
        Internal::ViewControllerContainerAccess::observeTabBarItem(*controller,self,
            [weak,child=std::weak_ptr<UIViewController>(controller)] {
                if (const auto owner=weak.lock()) {
                    if (const auto value=child.lock(); value && value->parent().lock()==owner)
                        owner->runUpdate([weak] { if (const auto current=weak.lock()) { ++current->_revision; current->synchronizeBar(); } });
                }
            });
    }
    synchronizeBar(animated);
    for (const auto& controller:previous)
        if (std::find(_controllers.begin(),_controllers.end(),controller)==_controllers.end()
            && controller->parent().lock().get()==this) controller->willMoveToParent(nullptr);
    updateDisplayedController();
    for (const auto& controller:previous) {
        if (std::find(_controllers.begin(),_controllers.end(),controller)!=_controllers.end()) continue;
        if (controller->parent().lock().get()==this) {
            if (controller->viewIsLoaded()) controller->view()->removeFromSuperview();
            controller->removeFromParent();
        }
    }
    if (viewIsLoaded()) updateLayout();
}
std::shared_ptr<UIViewController> UITabBarController::selectedViewController() const {
    return _selectedIndex && *_selectedIndex<_controllers.size()?_controllers[*_selectedIndex]:nullptr;
}
bool UITabBarController::setSelectedIndex(size_t index) {
    if (index>=_controllers.size()) return false;
    return setSelectedViewController(_controllers[index]);
}
bool UITabBarController::setSelectedViewController(const std::shared_ptr<UIViewController>& controller) {
    if (!controller) return _controllers.empty();
    if (std::find(_controllers.begin(),_controllers.end(),controller)==_controllers.end()) return false;
    runUpdate([this,controller] {
        if (std::find(_controllers.begin(),_controllers.end(),controller)!=_controllers.end())
            applySelection(controller,false);
    });
    return true;
}
void UITabBarController::applySelection(const std::shared_ptr<UIViewController>& controller, bool animateBar) {
    const auto found=std::find(_controllers.begin(),_controllers.end(),controller);
    if (found==_controllers.end()) return;
    const auto previous=selectedViewController();
    _selectedIndex=size_t(found-_controllers.begin());
    if (previous!=controller) ++_revision;
    if (_tabBar) Internal::TabBarViewAccess::select(*_tabBar,controller->tabBarItem(),animateBar);
    updateDisplayedController();
}
std::shared_ptr<UITabBar> UITabBarController::tabBar() { loadViewIfNeeded(); return _tabBar; }
UIEdgeInsets UITabBarController::avoidanceInsets() {
    auto insets = UIViewController::avoidanceInsets();
    if (!viewIsLoaded() || !_tabBar || _tabBar->isHidden() || _tabBar->alpha() < .01f) return insets;
    const auto root = view();
    if (_tabBar->superview().lock() != root || !root->window()) return insets;

    const auto bounds = root->bounds();
    const auto barFrame = _tabBar->frame();
    const auto top = std::max(barFrame.minY(), bounds.minY());
    if (std::min(barFrame.maxY(), bounds.maxY()) > top
        && std::min(barFrame.maxX(), bounds.maxX()) > std::max(barFrame.minX(), bounds.minX()))
        insets.bottom = std::max(insets.bottom, bounds.maxY() - top);
    return insets;
}

void UITabBarController::loadView() {
    auto root=new_shared<UIView>();
    _contentView=new_shared<UIView>(); root->addSubview(_contentView);
    _tabBar=new_shared<UITabBarView>(); root->addSubview(_tabBar);
    auto& bar=Internal::TabBarViewAccess::state(*_tabBar);
    const auto self=shared_from_base<UITabBarController>();
    bar.owner=self; bar.delegate=self;
    bar.managedSelection=[weak=weak_from_base<UITabBarController>()](const auto& item,bool user) {
        const auto owner = weak.lock();
        if (!owner) return false;
        const auto traits = owner->traitCollection();
        if (user && traits && traits->userInterfaceIdiom() == UIUserInterfaceIdiom::tv
            && owner->_tabBar->selectedItem() == item) {
            const auto window = owner->view()->window();
            if (window && window->currentUserInputType() == UIWindowInputType::focus)
                return window->focusSystem()->requestFocusUpdate(owner->_displayed);
        }
        return owner->handleSelection(item,user);
    };
    bar.focusedTabChanged = [weak=weak_from_base<UITabBarController>()](size_t index) {
        if (const auto owner = weak.lock(); owner && index < owner->_controllers.size() && owner->_selectedIndex != index)
            owner->handleSelection(owner->_controllers[index]->tabBarItem(), true);
    };
    bar.contentFocusDestination = [weak=weak_from_base<UITabBarController>()]() -> std::shared_ptr<UIFocusEnvironment> {
        if (const auto owner = weak.lock()) return owner->_displayed;
        return nullptr;
    };
    setView(root);
}
void UITabBarController::viewDidLoad() {
    runUpdate([this] { synchronizeBar(); updateDisplayedController(); updateLayout(); });
}
void UITabBarController::synchronizeBar(bool animated) {
    if (!_tabBar) return;
    std::vector<std::shared_ptr<UITabBarItem>> items;
    for (const auto& controller:_controllers) items.push_back(controller->tabBarItem());
    if (_tabBar->items()!=items) Internal::TabBarViewAccess::setItems(*_tabBar,std::move(items),animated);
    const auto selected=selectedViewController();
    Internal::TabBarViewAccess::select(*_tabBar,selected?selected->tabBarItem():nullptr);
    _tabBar->setHidden(_controllers.empty());
}
bool UITabBarController::handleSelection(const std::shared_ptr<UITabBarItem>& item, bool user, bool fromShoulder) {
    const auto found=std::find_if(_controllers.begin(),_controllers.end(),[&](const auto& value) {
        return value->tabBarItem()==item;
    });
    if (found==_controllers.end() || (user && (!item->isEnabled() || !allowsActionDispatch()))) return false;
    const auto candidate=*found;
    const auto target=_delegate.lock();
    const auto revision=_revision;
    const auto self=shared_from_base<UITabBarController>();
    if (user && target && !target->tabBarControllerShouldSelect(self,candidate)) return false;
    if (_revision!=revision || std::find(_controllers.begin(),_controllers.end(),candidate)==_controllers.end()
        || candidate->tabBarItem()!=item || (user && !item->isEnabled())) return false;
    runUpdate([this,candidate,item,user,target,fromShoulder] {
        if (std::find(_controllers.begin(),_controllers.end(),candidate)==_controllers.end()
            || candidate->tabBarItem()!=item) return;
        _focusContentAfterShoulderSelection |= fromShoulder;
        const bool reselected = user && candidate == selectedViewController();
        applySelection(candidate,user);
        if (reselected) {
            const auto navigation = std::dynamic_pointer_cast<UINavigationControllerInterface>(candidate);
            if (navigation && navigation->viewControllers().size() > 1)
                navigation->popToRootViewController(true);
            else
                Internal::ScrollViewContainerAccess::scrollToTop(navigation ? navigation->topViewController() : candidate);
        }
        if (user && target) target->tabBarControllerDidSelect(shared_from_base<UITabBarController>(),candidate);
    });
    return true;
}
void UITabBarController::tabBarDidSelect(const std::shared_ptr<UITabBar>& bar,
                                        const std::shared_ptr<UITabBarItem>& item) {
    if (bar==_tabBar) handleSelection(item,true);
}
void UITabBarController::updateDisplayedController() {
    if (!_contentView) return;
    const auto next=selectedViewController();
    if (_displayed==next) return;
    const auto previous=std::exchange(_displayed,next);
    const auto window=view()->window();
    auto focused=window?std::dynamic_pointer_cast<UIView>(window->focusSystem()->focusedItem().lock()):nullptr;
    const bool focusWasInContent=focused && previous && previous->viewIsLoaded()
        && focused->isDescendantOf(previous->view());
    const auto nextView=next?next->view():nullptr;
    if (_visible && previous) previous->viewWillDisappear(false);
    if (previous && previous->viewIsLoaded()) previous->view()->removeFromSuperview();
    if (_displayedHost) _displayedHost->removeFromSuperview();
    _displayedHost=next?Internal::makeScrollPocketHost(next):nullptr;
    if (next) {
        _contentView->addSubview(_displayedHost);_displayedHost->setFrame(_contentView->bounds());
        _displayedHost->addSubview(nextView);nextView->setFrame(_contentView->bounds());
        Internal::ViewControllerContainerAccess::setChildSafeAreaInsets(shared_from_this(),next,_reservedInsets);
        Internal::updateScrollPocketHost(_displayedHost);
    }
    if (_visible && next) next->viewWillAppear(false);
    if (_visible && previous) previous->viewDidDisappear(false);
    if (_visible && next) next->viewDidAppear(false);
    if (window && _visible) {
        _refreshFocus=true;
        _focusWasInContent|=focusWasInContent;
    }
}
void UITabBarController::updateSelectionFocus() {
    const bool shoulderSelection = std::exchange(_focusContentAfterShoulderSelection, false);
    if (!std::exchange(_refreshFocus, false)) return;
    const bool focusWasInContent = std::exchange(_focusWasInContent, false);
    const auto window = view()->window();
    if (!_visible || !window) return;
    const auto focus = window->focusSystem();
    if (const auto selected = _displayed; (shoulderSelection || focusWasInContent) && selected) {
        selected->view()->layoutIfNeeded();
        if (selected != _displayed || focus->requestFocusUpdate(selected)) return;
    }
    if (shoulderSelection) {
        const auto focused = std::dynamic_pointer_cast<UIView>(focus->focusedItem().lock());
        if (focused && (focused->window() != window || focused->isDescendantOf(_tabBar))) focus->clearFocus();
        return;
    }
    window->updateFocus();
}
void UITabBarController::updateLayout() {
    if (!_tabBar || !_contentView) return;
    const auto bounds=view()->bounds();
    const auto safe=view()->safeAreaInsets();
    const auto width=std::max(0.0f,bounds.width()-safe.left-safe.right-42);
    // Native floating platters overlap the home-indicator safe area by 13pt.
    // With a 34pt device inset, the 62pt platter ends 21pt above the edge.
    const auto bottomGap=std::max(8.0f,safe.bottom-13);
    const auto height=_controllers.empty()?0.0f:std::min(62.0f,std::max(0.0f,bounds.height()-safe.top-bottomGap));
    const auto barWidth=std::min(520.0f,_tabBar->sizeThatFits({width,height}).width);
    _contentView->setFrame(bounds);
    _tabBar->setFrame({bounds.origin.x+safe.left+(bounds.width()-safe.left-safe.right-barWidth)*.5f,
        bounds.maxY()-bottomGap-height,barWidth,height});
    // Reserve only the part above the inherited safe area, exactly once.
    _reservedInsets={0,0,_controllers.empty()?0.0f:std::max(0.0f,height+bottomGap-safe.bottom),0};
    for (const auto& child:_controllers)
        Internal::ViewControllerContainerAccess::setChildSafeAreaInsets(shared_from_this(),child,_reservedInsets);
    if (_displayed) _displayed->view()->setFrame(_contentView->bounds());
    if (_displayedHost) {_displayedHost->setFrame(_contentView->bounds());Internal::updateScrollPocketHost(_displayedHost);}
}
void UITabBarController::viewDidLayoutSubviews() { runUpdate([this] { updateLayout(); }); }
void UITabBarController::viewSafeAreaInsetsDidChange() { if (viewIsLoaded()) view()->setNeedsLayout(); }
void UITabBarController::viewWillAppear(bool animated) {
    _appearanceTransition=true;
    if (_displayed) _displayed->viewWillAppear(animated);
}
void UITabBarController::viewDidAppear(bool animated) {
    if (_displayed) _displayed->viewDidAppear(animated);
    _visible=true; _appearanceTransition=false; drainUpdates();
    const auto traits = traitCollection();
    if (!std::exchange(_hasAppeared, true) && traits && traits->userInterfaceIdiom() == UIUserInterfaceIdiom::tv) {
        if (const auto window = view()->window()) {
            _tabBar->layoutIfNeeded();
            window->focusSystem()->requestFocusUpdate(_tabBar);
        }
    }
}
void UITabBarController::viewWillDisappear(bool animated) {
    _appearanceTransition=true;
    if (_displayed) _displayed->viewWillDisappear(animated);
}
void UITabBarController::viewDidDisappear(bool animated) {
    if (_displayed) _displayed->viewDidDisappear(animated);
    _visible=false; _appearanceTransition=false; drainUpdates();
}
std::vector<std::shared_ptr<UIFocusEnvironment>> UITabBarController::preferredFocusEnvironments() {
    std::vector<std::shared_ptr<UIFocusEnvironment>> result;
    const auto traits = traitCollection();
    const bool tv = traits && traits->userInterfaceIdiom() == UIUserInterfaceIdiom::tv;
    if (tv && _tabBar) result.push_back(_tabBar);
    if (const auto selected=selectedViewController()) result.push_back(selected);
    if (!tv && _tabBar) result.push_back(_tabBar);
    return result;
}
