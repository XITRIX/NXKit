project(UIKit)

option(UIKIT_BUILD_UIKIT "Build Apple-styled UIKit components" ON)
option(UIKIT_BUILD_NXKIT "Build Nintendo-styled NXKit components" ON)
option(NXKIT_BUILD_TESTS "Build NXKit regression tests" OFF)
option(UIKITCORE_BUILD_TESTS "Build UIKitCore regression tests" ${NXKIT_BUILD_TESTS})
option(UIKIT_BUILD_TESTS "Build UIKit regression tests" ${NXKIT_BUILD_TESTS})
if (UIKITCORE_BUILD_TESTS OR UIKIT_BUILD_TESTS OR NXKIT_BUILD_TESTS)
    enable_testing()
endif ()

add_subdirectory(UIKitCore)
if (UIKIT_BUILD_UIKIT)
    add_subdirectory(UIKit)
endif ()
if (UIKIT_BUILD_NXKIT)
    add_subdirectory(NXKit)
endif ()

# The checked-in Skia archives are built with is_debug=false. Skia's public
# inline ref-counting code changes with SK_DEBUG/SK_RELEASE, so every consumer
# of those headers must use the same mode or an app-defined SkRefCnt subclass
# can cross the static-library boundary with incompatible disposal semantics.
# trivial_abi also changes sk_sp's by-value calling convention. Export both
# definitions to applications and test targets outside this directory.
target_compile_definitions(UIKitCore PUBLIC SK_RELEASE "SK_TRIVIAL_ABI=[[clang::trivial_abi]]")

list(APPEND platform_libs yogacore tinyxml2)
target_include_directories(UIKitCore PUBLIC ${EXTERN_PATH}/yoga)
target_include_directories(UIKitCore PUBLIC ${EXTERN_PATH}/tinyxml2)

# APPLE
if (APPLE)
    # MAC
    if (PLATFORM_DESKTOP)
        set(SKIA_MAC_OUT_DIR ${EXTERN_PATH}/skia/out/mac-arm64)
        if (NOT EXISTS "${SKIA_MAC_OUT_DIR}/libskia.a")
            message(FATAL_ERROR "Graphite/Metal Skia archive is missing: ${SKIA_MAC_OUT_DIR}/libskia.a")
        endif ()

        list(APPEND platform_libs
                SDL3::SDL3
                ${SKIA_MAC_OUT_DIR}/libskia.a
                ${SKIA_MAC_OUT_DIR}/libskparagraph.a
                ${SKIA_MAC_OUT_DIR}/libskshaper.a
                ${SKIA_MAC_OUT_DIR}/libskunicode_core.a
                ${SKIA_MAC_OUT_DIR}/libskunicode_icu.a
                ${SKIA_MAC_OUT_DIR}/libicu.a
        )
    # IOS
    elseif (PLATFORM_IOS)
        if (PLATFORM MATCHES "^SIMULATOR" OR CMAKE_OSX_SYSROOT MATCHES "[Ss]imulator")
            set(skia_ios_default ${EXTERN_PATH}/skia/out/ios-simulator-arm64)
        else ()
            set(skia_ios_default ${EXTERN_PATH}/skia/out/ios-arm64)
        endif ()
        set(SKIA_IOS_OUT_DIR "${skia_ios_default}" CACHE PATH "Matching iOS device or simulator Skia archives")
        if (NOT EXISTS "${SKIA_IOS_OUT_DIR}/libskia.a")
            message(FATAL_ERROR "Graphite/Metal Skia archive is missing: ${SKIA_IOS_OUT_DIR}/libskia.a")
        endif ()

        list(APPEND platform_libs
                SDL3::SDL3
                ${SKIA_IOS_OUT_DIR}/libskia.a
                ${SKIA_IOS_OUT_DIR}/libskparagraph.a
                ${SKIA_IOS_OUT_DIR}/libskshaper.a
                ${SKIA_IOS_OUT_DIR}/libskunicode_core.a
                ${SKIA_IOS_OUT_DIR}/libskunicode_icu.a
                ${SKIA_IOS_OUT_DIR}/libicu.a
        )
    endif ()
elseif (ANDROID)
    # The NDK legacy toolchain reports CMAKE_SYSTEM_VERSION=1; its actual
    # API level is ANDROID_PLATFORM_LEVEL. CMake's native toolchain uses the former.
    set(nxkit_android_api "${CMAKE_SYSTEM_VERSION}")
    if (DEFINED ANDROID_PLATFORM_LEVEL)
        set(nxkit_android_api "${ANDROID_PLATFORM_LEVEL}")
    endif ()
    if (nxkit_android_api LESS 29)
        message(FATAL_ERROR "NXKit Android requires API 29 or newer")
    endif ()
    if (NOT CMAKE_ANDROID_ARCH_ABI STREQUAL "arm64-v8a")
        message(FATAL_ERROR "NXKit Android currently supports arm64-v8a only")
    endif ()
    set(SKIA_ANDROID_OUT_DIR "${EXTERN_PATH}/skia/out/android-arm64" CACHE PATH
        "Android arm64 Graphite/Vulkan Skia archives")
    foreach(archive IN ITEMS skia skparagraph skshaper skunicode_core skunicode_icu icu)
        if (NOT EXISTS "${SKIA_ANDROID_OUT_DIR}/lib${archive}.a")
            message(FATAL_ERROR "Android Skia archive is missing: ${SKIA_ANDROID_OUT_DIR}/lib${archive}.a. Run scripts/android/build_skia.sh first.")
        endif ()
        list(APPEND platform_libs "${SKIA_ANDROID_OUT_DIR}/lib${archive}.a")
    endforeach()
    list(APPEND platform_libs SDL3::SDL3 android log vulkan dl z)
    target_include_directories(UIKitCore PRIVATE
        ${EXTERN_PATH}/skia/include/third_party/vulkan)
    include(${EXTERN_PATH}/cmake/AndroidShaders.cmake)
elseif (PLATFORM_SWITCH)
        include(${EXTERN_PATH}/cmake/SwitchVulkan.cmake)
        set(SKIA_SWITCH_OUT_DIR ${NXKIT_SWITCH_SKIA_OUT})

        list(APPEND platform_libs SDL3::SDL3)

        target_include_directories(UIKitCore PRIVATE
                ${EXTERN_PATH}/skia/include/third_party/vulkan
                ${EXTERN_PATH}/skia/third_party/externals/vulkanmemoryallocator/include
        )

        target_link_libraries(UIKitCore PUBLIC
                ${SKIA_SWITCH_OUT_DIR}/libskia.a
                ${SKIA_SWITCH_OUT_DIR}/libskparagraph.a
                ${SKIA_SWITCH_OUT_DIR}/libskshaper.a
                ${SKIA_SWITCH_OUT_DIR}/libskunicode_core.a
                ${SKIA_SWITCH_OUT_DIR}/libskunicode_icu.a
                ${SKIA_SWITCH_OUT_DIR}/libicu.a
                ${SKIA_SWITCH_OUT_DIR}/libskcms.a
                "${NXKIT_SWITCH_VULKAN_LIB}"
                freetype
                harfbuzz
                expat
                jpeg
                png
                bz2
                z
                drm_nouveau
                zstd
                nx
        )
endif ()

target_include_directories(UIKitCore PUBLIC
        ${EXTERN_PATH}/skia
        ${EXTERN_PATH}/libromfs/lib/include
)

if (APPLE)
    list(APPEND platform_libs
            "-framework Foundation"
            "-framework VideoToolbox"
            "-framework AVKit"
            "-framework Metal"
            "-framework MetalKit"
            "-framework QuartzCore"
            "-framework CoreText")
endif ()

target_link_libraries(UIKitCore PUBLIC fmt ${platform_libs})

if (UIKIT_BUILD_TESTS AND TARGET Xitrix::UIKit AND TARGET NXKit)
    add_executable(UIKitModuleCompositionTests UIKit/tests/ModuleCompositionTests.cpp
        UIKitCore/lib/UIApplicationMain.cpp)
    target_link_libraries(UIKitModuleCompositionTests PRIVATE Xitrix::UIKit NXKit)
    add_test(NAME UIKitModuleCompositionTests COMMAND UIKitModuleCompositionTests)
endif ()

if(PLATFORM_SWITCH)
    add_subdirectory(Tools/SwitchShaderBaker EXCLUDE_FROM_ALL)
endif()
