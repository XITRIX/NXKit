#pragma once
#include <UIButton.h>
#include <UINavigationBar.h>
#include <BackdropEffectView.h>
#include <GlassContainerView.h>
#include <UIControl.h>
#include <UILabel.h>
#include <UIImageView.h>
#include "NavigationBarAccessory.hpp"
namespace NXKit::Internal {
struct NavigationButton {
    std::shared_ptr<UIBarButtonItem> item;
    std::shared_ptr<UIControl> control;
    std::shared_ptr<UILabel> label;
    std::shared_ptr<UIImageView> image;
    std::shared_ptr<UIView> ink;
    std::shared_ptr<UIView> custom;
    std::shared_ptr<UIButton> menuButton;
    std::weak_ptr<UIMenu> configuredMenu;
    bool back=false,spacer=false;
    NXFloat width=44;
};
struct NavigationSide {
    struct Group {
        std::shared_ptr<UIView> view;
        std::vector<std::shared_ptr<NavigationButton>> buttons;
        std::optional<UIColor> tint;
        bool hiddenBackground=false;
    };
    std::vector<std::shared_ptr<NavigationButton>> buttons;
    std::vector<std::shared_ptr<BackdropEffectView>> backgrounds;
    std::vector<Group> groups;
};
struct NavigationBarState {
    std::vector<std::shared_ptr<UINavigationItem>> items;
    std::weak_ptr<UINavigationBarDelegate> delegate;
    std::weak_ptr<UIViewController> owner;
    std::function<void(const std::shared_ptr<UINavigationItem>&)> backAction;
    size_t historyRevision = 0;
    std::shared_ptr<GlassContainerView> glass;
    std::shared_ptr<UILabel> title;
    std::shared_ptr<UIView> titleInk;
    std::shared_ptr<UILabel> largeTitle,largeTitleMeasure;
    NXFloat largeTitleRowHeight=0,largeTitleFittedWidth=-1;
    std::string largeTitleSource;
    std::shared_ptr<UIView> largeTitleClip, searchBar;
    NavigationBarAccessoryLayout accessories;
    bool prefersLargeTitles=false;
    bool searchActive=false;
    std::optional<UIEdgeInsets> floatingInsets;
    std::optional<UIEdgeInsets> previewSafeArea;
    NXFloat accessoryOffset=0;
    NXFloat elasticAccessoryCollapse=0;
    std::function<void()> metricsChanged;
    std::weak_ptr<UINavigationItem> renderedItem;
    std::shared_ptr<UIView> customTitle;
    std::shared_ptr<UIBarButtonItem> backButton;
    NavigationSide left,right;
    std::vector<std::weak_ptr<UIView>> retiring;
    bool transitioning=false;
    bool refreshing=false;
    size_t revision=0,generation=0;
    std::optional<std::vector<std::shared_ptr<UINavigationItem>>> interactiveSource;
    std::shared_ptr<UIView> interactiveTitle;
    std::shared_ptr<UILabel> interactiveTitleLabel,interactiveLargeTitle;
    std::shared_ptr<UIView> interactiveLargeTitleClip;
    std::weak_ptr<UIView> interactiveRetiringTitle;
    double interactiveHandoff=-1;
};
class NavigationBarAccess {
public:
    static auto& state(UINavigationBar& bar) {return *bar._state;}
    static void setItems(UINavigationBar& bar,std::vector<std::shared_ptr<UINavigationItem>> items,bool animated,int direction) {bar.install(std::move(items),animated,direction);}
    static bool requestsLargeTitle(const UINavigationBar& bar,const std::shared_ptr<UINavigationItem>& item);
    static NXFloat inlineHeight(const UINavigationBar& bar);
    static std::optional<UIEdgeInsets> floatingInsets(UIView& container);
    static NXFloat fallbackTopInset(UIView& container,NXFloat accessoryInset);
    static NXFloat minimumAccessoryHeight(UINavigationBar& bar,const std::shared_ptr<UINavigationItem>& item);
    static NXFloat expandedAccessoryHeight(UINavigationBar& bar,const std::shared_ptr<UINavigationItem>& item);
    static NXFloat fittingAccessoryHeight(UINavigationBar& bar,
        const std::shared_ptr<UINavigationItem>& item, NXFloat expanded, NXFloat available);
    static bool isSearchActive(const std::shared_ptr<UINavigationItem>& item);
    static void updateSearchPresentation(UINavigationBar& bar,const UIView& search);
    static void setAccessoryOffset(UINavigationBar& bar,NXFloat offset) {
        if (bar._state->accessoryOffset == offset) return;
        // The controller lays out the bar after updating its frame. Arrange
        // once with that final geometry.
        bar._state->accessoryOffset = offset;
        bar.setNeedsLayout();
    }
    static void beginInteractivePop(UINavigationBar&,std::vector<std::shared_ptr<UINavigationItem>>,double span,NXFloat accessoryOffset=0);
    static void endInteractivePop(UINavigationBar&,bool commit,double progress);
    static void finishInteractivePop(UINavigationBar&);
};
}
