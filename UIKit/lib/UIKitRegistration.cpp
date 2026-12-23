#include <UIKitRegistration.h>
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
