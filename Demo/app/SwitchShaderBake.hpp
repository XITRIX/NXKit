#pragma once

#if defined(__SWITCH__) || defined(PLATFORM_ANDROID)
#include <UIViewController.h>
#include <functional>

namespace NXKit {
bool switchShaderBakeRequested();
void requestSwitchShaderBake(bool requested = true);
std::shared_ptr<UIViewController> makeSwitchShaderBakeController();
void requestSwitchExitTest();
void installSwitchExitTest(std::function<void(size_t)> selectScreen);
}
#endif
