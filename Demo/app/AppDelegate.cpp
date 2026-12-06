#include <NXKit.h>
#include <UIKit.h>
#include <UIApplication.h>
#include <Screens/TestViewController/TestViewController.hpp>
#include <Screens/IBTestController/IBTestController.h>
#include <Screens/YogaTestViewController/YogaTestViewController.hpp>
#include <Screens/TestScrollController/TestScrollController.hpp>
#include <Screens/NavigationTestViewController/NavigationTestViewController.hpp>
#include <Screens/GlassDemoViewController/GlassDemoViewController.hpp>
#include <Screens/GlassDemoViewController/GlassStressView.hpp>
#include <Screens/ControllerTestViewController/ControllerTestViewController.hpp>
#include <Screens/TabBarDemoController/TabBarDemoController.hpp>
// #include <TextViewController/TextViewController.hpp>
#include <romfs/romfs.hpp>
#include <cstdlib>
#include "SwitchShaderBake.hpp"
#include "DemoRootControllers.hpp"
#include "GlassAppearanceSettings.hpp"
#include "DemoPerformanceReplay.hpp"
#include "../MenuComparison/PortableMenuReference.hpp"
#include "../PresentationComparison/PortablePresentationReference.hpp"

namespace NXKit {

DemoRootControllers makeDemoRootControllers() {
    auto vc = new_shared<IBTestController>();
    auto vc1 = new_shared<TestViewController>();
    auto vc2 = new_shared<YogaTestViewController>();
    auto vc3 = new_shared<TestScrollController>();
    auto navigationTestController = new_shared<NavigationTestViewController>();
    auto glassDemoController = new_shared<GlassDemoViewController>();
    auto controllerTestController = new_shared<ControllerTestViewController>();
//    auto vc4 = new_shared<TextViewController>();
    std::vector<std::shared_ptr<UIViewController>> vcs1 = {
        vc,
        vc1,
        glassDemoController,
        new_shared<TabBarDemoController>()
    };
    std::vector<std::shared_ptr<UIViewController>> vcs2 = { vc2, vc3 };
    std::vector<std::shared_ptr<UIViewController>> navigationTests = {
        navigationTestController
    };
    std::vector<std::shared_ptr<UIViewController>> controllerTests = {
        controllerTestController
    };
    std::vector<std::vector<std::shared_ptr<UIViewController>>> vcs;

    vcs.push_back(vcs1);
    vcs.push_back(vcs2);
    vcs.push_back(navigationTests);
    vcs.push_back(controllerTests);

    auto tbvc = new_shared<NXTabBarController>(vcs);
    tbvc->setTitle("NXKit Demo");
    auto nvc = new_shared<NXNavigationController>(tbvc);
    nvc->navigationItemFor(tbvc)->setIcon(UIImage::fromRes("img/moonlight_96.png", 3));
    return {nvc, tbvc};
}

bool UIApplicationDelegate::applicationDidFinishLaunchingWithOptions(UIApplication* application, std::map<std::string, std::any> launchOptions) {
    registerUIKitViews();
    DemoGlassSettings::restore();
    DEFAULT_ROMFS_REGISTRATION
    window = new_shared<UIWindow>();
#if defined(__SWITCH__) || defined(PLATFORM_ANDROID)
    if (switchShaderBakeRequested()) {
#ifdef PLATFORM_ANDROID
        window->setBackgroundColor(UIColor::secondarySystemBackground);
        window->setTintColor(UIColorThemed(UIColor::systemBlue, UIColor::systemTeal, "_tint"));
#endif
        window->setRootViewController(makeSwitchShaderBakeController());
        window->makeKeyAndVisible();
        return true;
    }
#endif
    NXResponderAction {
        .button = NXActionButton::b,
        .isEnabled = true,
        .action = UIAction("Exit", [
            weakApplication = std::weak_ptr<UIApplication>(UIApplication::shared)
        ]() {
            if (const auto application = weakApplication.lock()) {
                application->handleSDLQuit();
            }
        }),
        .identifier = "NXKit.application.exit",
        .priority = -100,
    }.registerOn(window);

    const auto presentationComparison = std::getenv("NXKIT_PRESENTATION_COMPARISON");
    if (presentationComparison && std::string_view(presentationComparison) == "1") {
        const auto dark = std::getenv("NXKIT_PRESENTATION_DARK");
        window->setOverrideUserInterfaceStyle(dark && std::string_view(dark) == "1"
            ? UIUserInterfaceStyle::dark : UIUserInterfaceStyle::light);
        window->setRootViewController(makePresentationComparison());
        window->makeKeyAndVisible();
        return true;
    }

    const auto menuComparison = std::getenv("NXKIT_MENU_COMPARISON");
    if (menuComparison && std::string_view(menuComparison) == "1") {
        window->setRootViewController(makeMenuComparisonController());
        window->makeKeyAndVisible();
        return true;
    }

    // Direct launch for Instruments/Metal captures without navigating the Demo.
    const auto demoReplay = std::getenv("NXKIT_IOS_DEMO_REPLAY");
    if (demoReplay && std::string_view(demoReplay) == "1") {
        auto screen=new_shared<GlassScreenViewController>();
        window->setRootViewController(screen);
        window->makeKeyAndVisible();
        DemoPerformance::start(screen);
        return true;
    }
    const auto stress = std::getenv("NXKIT_GLASS_STRESS");
    const auto stressReplay = std::getenv("NXKIT_GLASS_STRESS_REPLAY");
    if ((stress && std::string(stress) == "1") || (stressReplay && std::string(stressReplay) == "1")) {
        window->setRootViewController(new_shared<GlassStressViewController>());
        window->makeKeyAndVisible();
        return true;
    }

    auto [nvc, tbvc] = makeDemoRootControllers();
    window->setRootViewController(nvc);
    window->makeKeyAndVisible();
//    window->setBackgroundColor(UIColor::systemBackground);
    window->setBackgroundColor(UIColor::secondarySystemBackground);
    window->setTintColor(UIColorThemed(UIColor::systemBlue, UIColor::systemTeal, "_tint"));
#ifdef __SWITCH__
    installSwitchExitTest([weakTabs = std::weak_ptr<NXTabBarController>(tbvc)](size_t index) {
        if (const auto tabs = weakTabs.lock()) tabs->setSelectedIndex(index);
    });
#endif
//    window->setTintColor(UIColorThemed(UIColor::systemTeal, UIColor::systemTeal));

    return true;
}

}
