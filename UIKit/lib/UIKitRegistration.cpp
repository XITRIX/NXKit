#include <UIKitRegistration.h>
#include "TextInputInternal.hpp"
#include "MenuPresentation.hpp"
#include "UIKitSheetPresentationController.hpp"
#include <UINib.h>
#include <UINavigationBar.h>
#include <UIToolbar.h>
#include <UIButton.h>
#include <UISlider.h>
#include <UISwitch.h>
#include <UITabBarView.h>
#include <BackdropEffectView.h>
#include <UIVisualEffectView.h>
#include <GlassContainerView.h>
#include <LensView.h>
#include <UIActivityIndicatorView.h>
#include <UISearchBar.h>
#include <UISegmentedControl.h>
#include <UICollectionViewListCell.h>

void NXKit::registerUIKitViews() {
    Internal::textInputChrome().lens = [](const std::shared_ptr<UIView>& ink) -> std::shared_ptr<UIView> {
        auto lens = new_shared<LensView>(LensView::Style::large);
        lens->contentView()->addSubview(ink);
        lens->setInteractionSource(LensView::InteractionSource::viewMotion);
        lens->setInteractive(true);
        lens->setLifted(true, true);
        return lens;
    };
    Internal::textInputChrome().expand = [](const std::shared_ptr<UIView>& anchor,
                                            const std::shared_ptr<UIMenu>& menu) -> std::function<void()> {
        auto presentation = new_shared<Internal::MenuPresentation>(
            menu, anchor, nullptr, nullptr, nullptr, nullptr, true, false, false,
            UIContextMenuConfigurationElementOrder::fixed,
            [](const auto& action) { action->perform(); },
            [](auto& overlay, bool animated) { overlay.close(animated); });
        if (!presentation->open()) return {};
        return [weak = std::weak_ptr(presentation)] {
            if (auto overlay = weak.lock()) overlay->close(false);
        };
    };
    Internal::registerUIKitPresentationControllers();
    UINib::registerXIB("UINavigationBar", UINavigationBar::init);
    UINib::registerXIB("UIToolbar", UIToolbar::init);
    UINib::registerXIB("UITabBarView", UITabBarView::init);
    UINib::registerXIB("UITabBar", UITabBarView::init);
    UINib::registerXIB("UIButton", UIButton::init);
    UINib::registerXIB("UISlider", UISlider::init);
    UINib::registerXIB("UISwitch", UISwitch::init);
    UINib::registerXIB("UIVisualEffectView", UIVisualEffectView::init);
    UINib::registerXIB("BackdropEffectView", BackdropEffectView::init);
    UINib::registerXIB("GlassContainerView", GlassContainerView::init);
    UINib::registerXIB("LensView", LensView::init);
    UINib::registerXIB("UICollectionViewListCell", UICollectionViewListCell::init);
    UINib::registerXIB("UISegmentedControl", UISegmentedControl::init);
    UINib::registerXIB("UISearchBar", UISearchBar::init);
    UINib::registerXIB("UIActivityIndicatorView", UIActivityIndicatorView::init);
}
