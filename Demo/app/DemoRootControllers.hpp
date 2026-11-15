#pragma once
#include <memory>

namespace NXKit {
class NXNavigationController;
class NXTabBarController;
struct DemoRootControllers {
    std::shared_ptr<NXNavigationController> navigation;
    std::shared_ptr<NXTabBarController> tabs;
};
// Shared by ordinary startup and the device pipeline-capture fixture.
DemoRootControllers makeDemoRootControllers();
}
