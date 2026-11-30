message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")

set(EXTERN_PATH ${UIKIT_PATH}/Submodules)

# Include Submodules
function(check_libromfs_generator)
    if (NOT DEFINED LIBROMFS_PREBUILT_GENERATOR OR NOT EXISTS "${LIBROMFS_PREBUILT_GENERATOR}")
        if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libromfs-generator")
            set(LIBROMFS_PREBUILT_GENERATOR "${CMAKE_CURRENT_SOURCE_DIR}/libromfs-generator" PARENT_SCOPE)
        else ()
            message(FATAL_ERROR "libromfs-generator has not been built, please refer to build_libromfs_generator.sh for more information")
        endif ()
    endif()
endfunction()

# LibRomFS Init functions
function(add_libromfs app res)
    message(STATUS "USE LIBROMFS")
    add_definitions(-DUSE_LIBROMFS)
    set(LIBROMFS_PROJECT_NAME ${app} PARENT_SCOPE)
    set(LIBROMFS_RESOURCE_LOCATION "${res}" PARENT_SCOPE)
endfunction()

function(ios_bundle iosStoryBoard assets plist)
    set(IOS_CODE_SIGN_IDENTITY "" CACHE STRING "The code sign identity to use when building the IPA.")
    set(IOS_GUI_IDENTIFIER "" CACHE STRING "The package name")
    if(IOS_CODE_SIGN_IDENTITY STREQUAL "")
        set(IOS_CODE_SIGNING_ENABLED NO)
    else()
        set(IOS_CODE_SIGNING_ENABLED YES)
    endif()
    if (IOS_GUI_IDENTIFIER STREQUAL "")
        set(IOS_GUI_IDENTIFIER "${PACKAGE_NAME}")
        message(WARNING "Using default package name: ${PACKAGE_NAME}")
    endif ()

    set(IOS_SPLASH_STORYBOARD "${iosStoryBoard}")

    set(IOS_ASSETS ${assets})
    set_target_properties(${PROJECT_NAME} PROPERTIES
            MACOSX_BUNDLE_GUI_IDENTIFIER "${IOS_GUI_IDENTIFIER}"
            XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${IOS_GUI_IDENTIFIER}"
            XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "${IOS_CODE_SIGN_IDENTITY}"
            XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED YES
            XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED "${IOS_CODE_SIGNING_ENABLED}"
            BUNDLE TRUE
            MACOSX_BUNDLE_INFO_PLIST ${plist}
            XCODE_ATTRIBUTE_ENABLE_BITCODE NO
            XCODE_ATTRIBUTE_SKIP_INSTALL NO
    )
    set_property(
            SOURCE ${IOS_ASSETS}
            PROPERTY MACOSX_PACKAGE_LOCATION "Resources"
    )
    set_property(
            SOURCE ${IOS_SPLASH_STORYBOARD}
            PROPERTY MACOSX_PACKAGE_LOCATION "Resources"
    )
    target_sources(${PROJECT_NAME} PRIVATE
            ${IOS_ASSETS}
            ${IOS_SPLASH_STORYBOARD}
    )
endfunction()

# Platform specific configs
if (PLATFORM_SWITCH2)
    if (PLATFORM_DESKTOP OR PLATFORM_IOS OR PLATFORM_ANDROID OR ANDROID)
        message(FATAL_ERROR "Switch 2 cannot be combined with another NXKit platform")
    endif ()
    set(PLATFORM_SWITCH ON)
endif ()
if (PLATFORM_ANDROID OR ANDROID)
    # Gradle supplies the NDK toolchain. Direct CMake users pass it explicitly.
    if (PLATFORM_DESKTOP OR PLATFORM_IOS OR PLATFORM_SWITCH)
        message(FATAL_ERROR "Android cannot be combined with another NXKit platform")
    endif ()
    set(PLATFORM_ANDROID ON)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
    add_definitions(-DPLATFORM_ANDROID)
elseif (PLATFORM_DESKTOP)
    message("Building for Desktop")
    add_definitions( -DPLATFORM_DESKTOP )
    if (APPLE)
        set(PLATFORM_MAC ON)
        add_definitions( -DPLATFORM_MAC )
    endif ()

    set(CMAKE_TOOLCHAIN_FILE ${EXTERN_PATH}/vcpkg/scripts/buildsystems/vcpkg.cmake CACHE PATH "vcpkg toolchain file")
elseif (PLATFORM_IOS)
    message(STATUS "building for iOS")
    add_definitions( -DPLATFORM_IOS )

    set(DEPLOYMENT_TARGET "15.0")

    set(USE_GLES ON)

    set(BUILD_SHARED_LIBS OFF)
    if (NOT DEFINED PLATFORM)
        set(PLATFORM OS64)
    endif ()
    set(CMAKE_TOOLCHAIN_FILE ${EXTERN_PATH}/vcpkg/scripts/buildsystems/vcpkg.cmake CACHE PATH "vcpkg toolchain file")
    set(VCPKG_CHAINLOAD_TOOLCHAIN_FILE ${EXTERN_PATH}/cmake/ios.toolchain.cmake CACHE PATH "ios toolchain file")
    set(CMAKE_XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2") # iphone, ipad
elseif (PLATFORM_SWITCH)
    message(STATUS "building for SWITCH")
    set(USE_GLES ON)
    if (NOT DEFINED ENV{DEVKITPRO})
        message(FATAL_ERROR "Please set DEVKITPRO in your environment. export DEVKITPRO=<path to>/devkitpro")
    endif ()
    add_definitions( -DPLATFORM_SWITCH )
    set(DEVKITPRO $ENV{DEVKITPRO} CACHE BOOL "DEVKITPRO")
    set(__SWITCH__ ON)
    # Let devkitPro initialize the compiler flags, including -mtp=soft and
    # -ftls-model=local-exec. Overriding CMAKE_*_FLAGS here hides the cached
    # platform defaults on reconfigure and makes thread_local access use the
    # unsupported TPIDR_EL0 register instead of libnx's thread pointer.
    if (PLATFORM_SWITCH2)
        set(_switch2_toolchain "${DEVKITPRO}/libounce/cmake/Switch2.cmake")
        if (NOT EXISTS "${_switch2_toolchain}")
            message(FATAL_ERROR "Install ounce-devkit under DEVKITPRO for the Switch 2 target")
        endif ()
        set(CMAKE_TOOLCHAIN_FILE "${_switch2_toolchain}" CACHE FILEPATH "Switch 2 toolchain")
        add_compile_definitions(PLATFORM_SWITCH2)
    else ()
        include(${DEVKITPRO}/cmake/Switch.cmake REQUIRED)
    endif ()
    foreach(lang IN ITEMS C CXX)
        if (PLATFORM_SWITCH2)
            list(APPEND CMAKE_${lang}_STANDARD_INCLUDE_DIRECTORIES
                    "${DEVKITPRO}/libounce/include"
                    "${DEVKITPRO}/portlibs/switch2/include")
        else ()
            list(APPEND CMAKE_${lang}_STANDARD_INCLUDE_DIRECTORIES "${DEVKITPRO}/libnx/include")
        endif ()
        list(APPEND CMAKE_${lang}_STANDARD_INCLUDE_DIRECTORIES "${DEVKITPRO}/portlibs/switch/include")
        list(REMOVE_DUPLICATES CMAKE_${lang}_STANDARD_INCLUDE_DIRECTORIES)
        set(CMAKE_${lang}_STANDARD_INCLUDE_DIRECTORIES
                "${CMAKE_${lang}_STANDARD_INCLUDE_DIRECTORIES}"
                CACHE STRING "Switch system include directories" FORCE)
    endforeach()
endif ()

if (USE_GLES)
    add_definitions( -DUSE_GLES )
endif ()

# Setup LibRomFS
check_libromfs_generator()

function(setup_project)
    if (PLATFORM_ANDROID AND NOT ANDROID)
        message(FATAL_ERROR "Android requires the NDK CMake toolchain; use Demo/android or pass android.toolchain.cmake")
    endif ()
    if (APPLE OR PLATFORM_SWITCH OR ANDROID)
        if (ANDROID)
            # SDLActivity loads libSDL3.so before the application's JNI library.
            set(SDL_SHARED ON CACHE BOOL "Build SDL as a shared library" FORCE)
            set(SDL_STATIC OFF CACHE BOOL "Disable static SDL on Android" FORCE)
            set(SDL_OPENGL OFF CACHE BOOL "Disable desktop OpenGL on Android" FORCE)
            set(SDL_OPENGLES OFF CACHE BOOL "Use Vulkan on Android" FORCE)
            set(SDL_VULKAN ON CACHE BOOL "Enable Android Vulkan surfaces" FORCE)
        else ()
            set(SDL_SHARED OFF CACHE BOOL "Build SDL as a static library" FORCE)
            set(SDL_STATIC ON CACHE BOOL "Build SDL as a static library" FORCE)
        endif ()
        set(SDL_TEST_LIBRARY OFF CACHE BOOL "Disable the SDL test library" FORCE)
        set(SDL_TESTS OFF CACHE BOOL "Disable SDL tests" FORCE)
        set(SDL_EXAMPLES OFF CACHE BOOL "Disable SDL examples" FORCE)
        set(SDL_INSTALL OFF CACHE BOOL "Disable SDL install targets" FORCE)
        if (PLATFORM_IOS)
            set(SDL_OPENGL OFF CACHE BOOL "Disable SDL OpenGL support on iOS" FORCE)
            set(SDL_OPENGLES OFF CACHE BOOL "Disable SDL OpenGL ES support on iOS" FORCE)
            # SDL's system iconv probe can succeed against the macOS host while
            # cross-compiling, then leave unresolved iconv symbols in the iOS app.
            # SDL's built-in converter is portable and avoids that host/SDK mismatch.
            set(SDL_SYSTEM_ICONV OFF CACHE BOOL "Use SDL's built-in iconv on iOS" FORCE)
            set(SDL_LIBICONV OFF CACHE BOOL "Disable external libiconv on iOS" FORCE)
        elseif (PLATFORM_MAC)
            set(SDL_OPENGL ON CACHE BOOL "Keep SDL's Cocoa OpenGL support enabled on macOS" FORCE)
            set(SDL_OPENGLES OFF CACHE BOOL "Disable SDL OpenGL ES support on macOS" FORCE)
        elseif (PLATFORM_SWITCH)
            set(SDL_OPENGL OFF CACHE BOOL "Disable desktop OpenGL support on Switch" FORCE)
            set(SDL_OPENGLES ON CACHE BOOL "Enable SDL OpenGL ES support on Switch" FORCE)
        endif ()
        add_subdirectory(${EXTERN_PATH}/SDL EXCLUDE_FROM_ALL)
    endif ()

    if (APPLE)
        set_target_properties(${PROJECT_NAME} PROPERTIES
                MACOSX_BUNDLE TRUE
                MACOSX_BUNDLE_BUNDLE_NAME ${PROJECT_NAME}
                # MACOSX_BUNDLE_ICON_FILE "borealis.icns"
                MACOSX_BUNDLE_COPYRIGHT "Copyright 2024 ${PROJECT_AUTHOR}"
                # RESOURCE "${CMAKE_SOURCE_DIR}/app/borealis.icns"
                XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME "AppIcon"
                MACOSX_BUNDLE_GUI_IDENTIFIER "${PACKAGE_NAME}"
                MACOSX_BUNDLE_BUNDLE_VERSION "${VERSION_BUILD}"
                MACOSX_BUNDLE_SHORT_VERSION_STRING "${VERSION_MAJOR}.${VERSION_MINOR}.${VERSION_ALTER}"
                MACOSX_BUNDLE_LONG_VERSION_STRING "${VERSION_MAJOR}.${VERSION_MINOR}.${VERSION_ALTER}"
                XCODE_ATTRIBUTE_INFOPLIST_KEY_LSApplicationCategoryType "public.app-category.games" # Not work
                XCODE_ATTRIBUTE_INSTALL_PATH $(LOCAL_APPS_DIR)
                XCODE_EMBED_RESOURCES_CODE_SIGN_ON_COPY ON # Not work
                XCODE_EMBED_FRAMEWORKS_CODE_SIGN_ON_COPY ON # Not work
                XCODE_EMBED_FRAMEWORKS "${FRAMEWORKS}"
                INSTALL_RPATH "@executable_path/../Frameworks"
                XCODE_ATTRIBUTE_LD_RUNPATH_SEARCH_PATHS "@executable_path/../Frameworks"
        )
    endif ()

    if (PLATFORM_IOS)
        if (PLATFORM MATCHES "^SIMULATOR")
            set(ios_sdk iphonesimulator)
        else ()
            set(ios_sdk iphoneos)
        endif ()
        ios_bundle("${CMAKE_CURRENT_SOURCE_DIR}/app/platforms/ios/iphoneos/Splash.storyboard"
                "${CMAKE_CURRENT_SOURCE_DIR}/app/platforms/ios/Images.xcassets"
                "${CMAKE_CURRENT_SOURCE_DIR}/app/platforms/ios/iOSBundleInfo.plist.in")

        set_target_properties(${PROJECT_NAME} PROPERTIES
                INSTALL_RPATH @executable_path/Frameworks
                XCODE_EMBED_FRAMEWORKS_CODE_SIGN_ON_COPY ON
                MACOSX_BUNDLE_COPYRIGHT "Copyright 2024 ${PROJECT_AUTHOR}"
                XCODE_ATTRIBUTE_CURRENT_PROJECT_VERSION "${VERSION_BUILD}"
                XCODE_ATTRIBUTE_INFOPLIST_KEY_GCSupportsGameMode YES
                XCODE_ATTRIBUTE_INFOPLIST_KEY_GCSupportsControllerUserInteraction YES
                XCODE_ATTRIBUTE_INFOPLIST_KEY_GCRequiresControllerUserInteraction YES
                XCODE_ATTRIBUTE_INFOPLIST_KEY_LSApplicationCategoryType "public.app-category.games"
                XCODE_ATTRIBUTE_LD_RUNPATH_SEARCH_PATHS "@executable_path/Frameworks"
                XCODE_ATTRIBUTE_SUPPORTED_PLATFORMS "${ios_sdk}"
                XCODE_ATTRIBUTE_SDKROOT "${ios_sdk}"
                XCODE_ATTRIBUTE_INSTALL_PATH $(LOCAL_APPS_DIR))
    elseif (PLATFORM_SWITCH)
        set(_nro_romfs)
        if (PROJECT_NRO_ROMFS)
            set(_nro_romfs "--romfsdir=${PROJECT_NRO_ROMFS}")
        endif ()
        add_custom_target(${PROJECT_NAME}.nro DEPENDS ${PROJECT_NAME}
            COMMAND ${NX_NACPTOOL_EXE} --create "${PROJECT_NAME}" "${PROJECT_AUTHOR}" "${VERSION_MAJOR}.${VERSION_MINOR}.${VERSION_ALTER}" ${PROJECT_NAME}.nacp --titleid=${PROJECT_TITLEID}
            COMMAND ${CMAKE_COMMAND} -E copy_directory ${PROJECT_RESOURCES} ${CMAKE_BINARY_DIR}/resources
#            COMMAND ${CMAKE_COMMAND} -E remove_directory ${CMAKE_BINARY_DIR}/resources/font
            COMMAND ${NX_ELF2NRO_EXE} ${PROJECT_NAME}.elf ${PROJECT_NAME}.nro --icon=${PROJECT_ICON} --nacp=${PROJECT_NAME}.nacp ${_nro_romfs}
            VERBATIM
    )
    endif ()

    # Include Submodules
    add_subdirectory(${UIKIT_PATH})
    add_subdirectory(${EXTERN_PATH})
    # Only include Yoga's library target. Its top-level project unconditionally
    # enables tests and downloads GoogleTest, which is not part of the app build.
    add_subdirectory(${EXTERN_PATH}/yoga/yoga)
    add_subdirectory(${EXTERN_PATH}/tinyxml2)
    add_subdirectory(${EXTERN_PATH}/fmt)

    add_subdirectory(${EXTERN_PATH}/libromfs EXCLUDE_FROM_ALL)
    target_link_libraries(${PROJECT_NAME} ${LIBROMFS_LIBRARY})

#    target_link_libraries(${PROJECT_NAME} fmt tweeny yogacore ${PLATFORM_LIBS})
endfunction()
