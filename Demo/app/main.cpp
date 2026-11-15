#include <Application.h>
#include <SDL3/SDL_main.h>
#include <UIApplicationMain.h>
#include "SwitchShaderBake.hpp"
#include <string_view>
#include <string>
#include <cstdlib>

int main(int argc, char *argv[]) {
#if defined(__SWITCH__) || defined(PLATFORM_ANDROID)
    NXKit::requestSwitchShaderBake(false);
    ::unsetenv("NXKIT_SWITCH_BUNDLED_CACHE_ONLY");
#ifdef PLATFORM_ANDROID
    ::unsetenv("NXKIT_ANDROID_BUNDLED_CACHE_ONLY");
    // SDL applies manifest environment values during initialization. Keep the
    // intent override separate so it survives that step and resets on reentry.
    ::unsetenv("NXKIT_ANDROID_PROFILE_REQUEST");
    ::unsetenv("NXKIT_ANDROID_PASS_REQUEST");
    ::unsetenv("NXKIT_ANDROID_INTERMEDIATE_SURFACE");
    ::unsetenv("NXKIT_ANDROID_MSAA");
    for (const auto* name : {"NXKIT_IOS_DEMO_REPLAY", "NXKIT_IOS_DEMO_NO_GLASS",
                            "NXKIT_IOS_DEMO_NO_POCKETS", "NXKIT_IOS_DEMO_LENS_REPLAY",
                            "NXKIT_IOS_DEMO_SCROLL_SECONDS", "NXKIT_IOS_DEMO_SNAPSHOT"}) ::unsetenv(name);
#endif
    for (int i = 1; i < argc; ++i)
        if (std::string_view(argv[i]) == "--nxkit-shader-bake") NXKit::requestSwitchShaderBake();
        else if (std::string_view(argv[i]) == "--nxkit-exit-test") NXKit::requestSwitchExitTest();
        else if (std::string_view(argv[i]) == "--nxkit-bundled-cache-only")
            ::setenv("NXKIT_SWITCH_BUNDLED_CACHE_ONLY", "1", 1);
#ifdef PLATFORM_ANDROID
    for (int i = 1; i < argc; ++i)
        if (std::string_view(argv[i]) == "--nxkit-bundled-cache-only")
            ::setenv("NXKIT_ANDROID_BUNDLED_CACHE_ONLY", "1", 1);
        else if (std::string_view(argv[i]) == "--nxkit-android-profile")
            ::setenv("NXKIT_ANDROID_PROFILE_REQUEST", "1", 1);
        else if (std::string_view(argv[i]) == "--nxkit-android-gpu-passes") {
            ::setenv("NXKIT_ANDROID_PROFILE_REQUEST", "1", 1);
            ::setenv("NXKIT_ANDROID_PASS_REQUEST", "1", 1);
        } else if (std::string_view(argv[i]) == "--nxkit-android-intermediate")
            ::setenv("NXKIT_ANDROID_INTERMEDIATE_SURFACE", "1", 1);
        else if (std::string_view(argv[i]) == "--nxkit-android-msaa")
            ::setenv("NXKIT_ANDROID_MSAA", "1", 1);
        else if (const std::string_view argument = argv[i]; argument.starts_with("--nxkit-performance=")) {
            const auto mode = argument.substr(std::string_view("--nxkit-performance=").size());
            ::setenv("NXKIT_IOS_DEMO_REPLAY", "1", 1);
            if (mode == "no-glass" || mode == "no-effects") ::setenv("NXKIT_IOS_DEMO_NO_GLASS", "1", 1);
            if (mode == "no-pockets" || mode == "no-effects") ::setenv("NXKIT_IOS_DEMO_NO_POCKETS", "1", 1);
            if (mode == "snapshot") ::setenv("NXKIT_IOS_DEMO_SNAPSHOT", "1", 1);
            if (mode == "lens") ::setenv("NXKIT_IOS_DEMO_LENS_REPLAY", "1", 1);
        } else if (const std::string_view argument = argv[i]; argument.starts_with("--nxkit-performance-seconds=")) {
            const auto value = std::string(argument.substr(std::string_view("--nxkit-performance-seconds=").size()));
            ::setenv("NXKIT_IOS_DEMO_SCROLL_SECONDS", value.c_str(), 1);
        }
#endif
#endif
    return NXKit::UIApplicationMain();
}
