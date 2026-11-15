#include "SwitchShaderBake.hpp"

#if defined(__SWITCH__) || defined(PLATFORM_ANDROID)
#include <UIKit.h>
#include <CADisplayLink.h>
#include <UIApplication.h>
#include <SDL3/SDL.h>
#include "Screens/GlassDemoViewController/GlassDemoScene.hpp"
#include "Screens/GlassDemoViewController/GlassStressView.hpp"
#include "Screens/GlassDemoViewController/LensTabBarView.hpp"
#include "Screens/TabBarDemoController/TabBarDemoController.hpp"
#include "Screens/IBTestController/IBTestController.h"
#ifdef PLATFORM_ANDROID
#include <NXKit.h>
#include "DemoRootControllers.hpp"
#include "Screens/GlassDemoViewController/GlassScreenViewController.hpp"
#include "Screens/GlassDemoViewController/SystemControlsDemoViewController.hpp"
#endif
#include <cstdio>

namespace NXKit {
namespace {
bool requested = false;
bool exitTestRequested = false;
std::unique_ptr<CADisplayLink> exitTestLink;

// Device compilation fixture. It runs the real materials and renderer rather
// than substituting standalone fragment shaders for Graphite paint pipelines.
class ShaderBakeController final : public UIViewController {
public:
    void viewDidLoad() override {
        UIViewController::viewDidLoad();
        artwork = UIImage::fromRes("img/moonlight_store_logo.png");
        view()->setBackgroundColor(UIColor::secondarySystemBackground);
        showStage();
    }
    void viewDidAppear(bool animated) override {
        UIViewController::viewDidAppear(animated);
        pulse = std::make_unique<CADisplayLink>([this] { advance(); });
    }
    void viewWillDisappear(bool animated) override {
        pulse.reset();
        UIViewController::viewWillDisappear(animated);
    }
    void viewDidLayoutSubviews() override {
        UIViewController::viewDidLayoutSubviews();
        if (content) content->setFrame(view()->bounds());
        if (bar) bar->setFrame({view()->bounds().width() * .1f, view()->bounds().height() * .4f,
                              view()->bounds().width() * .8f, view()->bounds().height() * .1f});
    }
private:
    static constexpr int framesPerStage = 16;
    static constexpr int stageCount = GlassDemoCount + 8 + 3
#ifdef PLATFORM_ANDROID
        + 8
#endif
        ;
    int stage = 0, frame = 0;
    std::unique_ptr<CADisplayLink> pulse;
    std::shared_ptr<UIImage> artwork;
    std::shared_ptr<UIView> content;
    std::shared_ptr<GlassDemoScene> glass;
    std::shared_ptr<LensTabBarView> bar;
    std::shared_ptr<UIViewController> child;
#ifdef PLATFORM_ANDROID
    std::shared_ptr<NXTabBarController> menuTabs;
    std::shared_ptr<NXNavigationController> menuNavigation;
    std::shared_ptr<GlassScreenViewController> menuScreen;
#endif

    void showStage() {
        if (child) {
            child->willMoveToParent(nullptr);
            child->view()->removeFromSuperview();
            child->removeFromParent();
            child.reset();
        }
        if (content) content->removeFromSuperview();
        content.reset(); glass.reset(); bar.reset();
#ifdef PLATFORM_ANDROID
        menuTabs.reset(); menuNavigation.reset(); menuScreen.reset();
#endif
        if (stage < GlassDemoCount) {
            glass = new_shared<GlassDemoScene>(static_cast<GlassDemoID>(stage), artwork);
            content = glass;
        } else if (stage < GlassDemoCount + 8) {
            const int variant = stage - GlassDemoCount;
            content = new_shared<UIView>();
            content->setBackgroundColor(variant & 1 ? UIColor::white : UIColor::black);
            bar = new_shared<LensTabBarView>((variant & 2) != 0, (variant & 4) ? 4 : 3);
            bar->setFrame({view()->bounds().width() * .1f, view()->bounds().height() * .4f,
                           view()->bounds().width() * .8f, view()->bounds().height() * .1f});
            bar->lens()->setContentVibrancyEnabled((variant & 1) != 0);
            content->addSubview(bar);
        } else if (stage == GlassDemoCount + 8) {
            content = new_shared<GlassStressView>();
        } else {
            child = stage == GlassDemoCount + 9
                ? std::static_pointer_cast<UIViewController>(new_shared<TabBarDemoController>())
                : std::static_pointer_cast<UIViewController>(new_shared<IBTestController>());
#ifdef PLATFORM_ANDROID
            if (stage == GlassDemoCount + 11) child = new_shared<GlassScreenViewController>();
            if (stage == GlassDemoCount + 12) child = new_shared<SystemControlsDemoViewController>();
            if (stage == GlassDemoCount + 13) child = new_shared<SystemControlsDemoViewController>(SystemControlsDemoViewController::Page::slider);
            if (stage == GlassDemoCount + 14) child = new_shared<SystemControlsDemoViewController>(SystemControlsDemoViewController::Page::switchControl);
            if (stage == GlassDemoCount + 15) child = new_shared<SystemControlsDemoViewController>(SystemControlsDemoViewController::Page::button);
            if (stage == GlassDemoCount + 16) child = new_shared<GlassNavigationDemoViewController>(0);
            if (stage == GlassDemoCount + 17) child = new_shared<GlassNavigationDemoViewController>(7);
            if (stage == GlassDemoCount + 18) {
                // Cover the ordinary Demo shell and its animated navigation,
                // which introduces pipelines absent from isolated materials.
                auto root = makeDemoRootControllers();
                menuTabs = std::move(root.tabs);
                menuNavigation = std::move(root.navigation);
                child = menuNavigation;
            }
#endif
            addChild(child);
            content = child->view();
            child->didMoveToParent(shared_from_base<UIViewController>());
        }
        content->setFrame(view()->bounds());
        view()->addSubview(content);
        std::printf("NXKIT_SHADER_BAKE_STAGE %d/%d\n", stage + 1, stageCount);
#ifdef PLATFORM_ANDROID
        SDL_Log("NXKIT_SHADER_BAKE_STAGE %d/%d", stage + 1, stageCount);
#endif
        std::fflush(stdout);
    }
    void advance() {
        CALayer::requestFramerate(60);
        if (glass) {
            glass->setProgress(static_cast<float>(frame) / (framesPerStage - 1));
            glass->setBackdrop(frame < framesPerStage / 2 ? 0 : 3);
            for (const auto& control : glass->buttonControls())
                control->setHighlighted((frame & 4) != 0);
        }
        if (bar) {
            bar->setLifted(frame >= framesPerStage / 2, false);
            bar->setSelectionPosition(static_cast<float>(frame) / (framesPerStage - 1) * 2);
        }
#ifdef PLATFORM_ANDROID
        if (menuNavigation) {
            if (frame == 30) menuTabs->setSelectedIndex(2);
            if (frame == 60) {
                menuScreen = new_shared<GlassScreenViewController>();
                menuNavigation->pushViewController(menuScreen, true);
            }
            if (menuScreen && frame >= 100 && frame < 160)
                menuScreen->selectedList()->setScrollPosition(float(frame - 100) * 8);
            if (frame == 180) menuNavigation->popViewController(true);
        }
        if (stage == GlassDemoCount + 11 && (frame == 2 || frame == 8 || frame == 14)) {
            if (const auto screen = std::dynamic_pointer_cast<GlassScreenViewController>(child))
                screen->selectedList()->setScrollPosition(float(frame * 12));
        }
        if (const auto controls = std::dynamic_pointer_cast<SystemControlsDemoViewController>(child)) {
            if (auto slider = controls->slider()) slider->setValue(float(frame) / (framesPerStage - 1), false);
            if (auto toggle = controls->switchControl()) toggle->setOn((frame & 4) != 0, false);
            if (auto button = controls->button()) button->setHighlighted((frame & 4) != 0);
        }
#endif
        const int stageFrames =
#ifdef PLATFORM_ANDROID
            menuNavigation ? 240 :
#endif
            framesPerStage;
        if (++frame < stageFrames) return;
        frame = 0;
        if (++stage < stageCount) { showStage(); return; }
        // The previous stage has already presented. Exit through normal
        // teardown, which drains work and saves the native cache and keys.
        std::puts("NXKIT_SHADER_BAKE_COMPLETE");
#ifdef PLATFORM_ANDROID
        SDL_Log("NXKIT_SHADER_BAKE_COMPLETE");
#endif
        std::fflush(stdout);
        UIApplication::shared->handleSDLQuit();
    }
};
} // namespace

bool switchShaderBakeRequested() { return requested; }
void requestSwitchShaderBake(bool value) { requested = value; }
void requestSwitchExitTest() { exitTestRequested = true; }
void installSwitchExitTest(std::function<void(size_t)> selectScreen) {
    if (!exitTestRequested) return;
    auto frames = std::make_shared<int>(0);
    exitTestLink = std::make_unique<CADisplayLink>([frames, selectScreen] {
        CALayer::requestFramerate(60);
        ++*frames;
        constexpr int stageFrames = 180;
        constexpr int testFrames = 8 * stageFrames;
        const int frame = (*frames - 1) % stageFrames;
        const int stage = (*frames - 1) / stageFrames;
        if (frame == 0 && *frames < testFrames) {
            const auto screen = static_cast<size_t>(stage);
            std::printf("NXKIT_NORMAL_EXIT_SCREEN %zu\n", screen);
            std::fflush(stdout);
            selectScreen(screen);
        }
        if (stage < 8 && frame >= 20 && frame <= 140) {
            SDL_Event event{};
            event.type = frame == 20 ? SDL_EVENT_FINGER_DOWN
                : frame == 140 ? SDL_EVENT_FINGER_UP : SDL_EVENT_FINGER_MOTION;
            event.tfinger.timestamp = SDL_GetTicksNS();
            event.tfinger.touchID = 123;
            event.tfinger.fingerID = 456;
            event.tfinger.x = .55f;
            event.tfinger.y = .7f - static_cast<float>((frame - 20) / 3) * .008f;
            SDL_PushEvent(&event);
        }
        if (*frames < testFrames) return;
        if (*frames == testFrames || *frames == testFrames + 20) {
            std::puts("NXKIT_NORMAL_EXIT_BUTTON_B");
            std::fflush(stdout);
            SDL_Event event{};
            event.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
            event.gbutton.which = 12345;
            event.gbutton.button = SDL_GAMEPAD_BUTTON_SOUTH;
            event.gbutton.down = true;
            SDL_PushEvent(&event);
            event.type = SDL_EVENT_GAMEPAD_BUTTON_UP;
            event.gbutton.down = false;
            SDL_PushEvent(&event);
        }
        if (!UIApplication::shared->isQuitRequested() && *frames < testFrames + 40) return;
        exitTestLink.reset();
        std::puts("NXKIT_NORMAL_EXIT_FAILED: B did not request quit");
        std::fflush(stdout);
        UIApplication::shared->handleSDLQuit();
    });
}
std::shared_ptr<UIViewController> makeSwitchShaderBakeController() {
    return new_shared<ShaderBakeController>();
}
} // namespace NXKit
#endif
