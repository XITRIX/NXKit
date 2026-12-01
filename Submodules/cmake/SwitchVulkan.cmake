# Configure the native Vulkan dependency and the shared renderer shader ABI.
# Baked native pipelines are driver/Skia/shader specific; never reuse blindly.
set(NXKIT_SWITCH_SKIA_OUT "${EXTERN_PATH}/skia/out/horizon-vulkan" CACHE PATH "Graphite Vulkan archives")
if(PLATFORM_SWITCH2)
    set(_switch_vulkan_dir "${DEVKITPRO}/portlibs/switch2/lib")
    # SDL's Switch video backend also links EGL. OunceVK's combined archive
    # supplies both APIs and avoids linking a second copy of Vulkan.
    set(NXKIT_SWITCH_VULKAN_LIB "${_switch_vulkan_dir}/libouncevk-gl.a")
    if(NOT EXISTS "${NXKIT_SWITCH_VULKAN_LIB}")
        message(FATAL_ERROR "OunceVK is missing from the Switch 2 devkit")
    endif()
else()
    set(NXKIT_SWITCH_NVK_ROOT "${EXTERN_PATH}/nvk-switch" CACHE PATH "Horizon NVK SDK")
    set(NXKIT_SWITCH_VULKAN_LIB "${NXKIT_SWITCH_NVK_ROOT}/lib/libvulkan.a")
    if(NOT EXISTS "${NXKIT_SWITCH_VULKAN_LIB}")
        message(FATAL_ERROR "Horizon NVK is missing. Run python3 ${UIKIT_PATH}/scripts/switch/fetch_nvk.py")
    endif()
endif()
if(NOT EXISTS "${NXKIT_SWITCH_SKIA_OUT}/libskia.a")
    message(FATAL_ERROR "Graphite/Vulkan Skia is missing. Run sh ${UIKIT_PATH}/scripts/switch/build_skia.sh")
endif()

# Track shader sources, their renderer call sites, the bake recipes and backend
# libraries. Application sources and assets do not participate in this ABI.
file(GLOB_RECURSE _nxkit_shader_inputs CONFIGURE_DEPENDS
        "${UIKIT_PATH}/UIKitCore/lib/*Shader*"
        "${UIKIT_PATH}/UIKitCore/lib/*Effect*"
        "${UIKIT_PATH}/UIKitCore/lib/CA*.cpp"
        "${UIKIT_PATH}/UIKitCore/lib/CGImage.cpp"
        "${UIKIT_PATH}/UIKitCore/lib/UIImage.cpp"
        "${UIKIT_PATH}/UIKitCore/lib/*Rendering*"
        "${UIKIT_PATH}/UIKitCore/lib/UILabel.cpp"
        "${UIKIT_PATH}/UIKitCore/lib/platforms/SkiaCtx.cpp"
        "${UIKIT_PATH}/UIKitCore/lib/platforms/Vulkan*.hpp"
        "${UIKIT_PATH}/UIKitCore/lib/platforms/switch/*.cpp"
        "${UIKIT_PATH}/UIKitCore/lib/platforms/switch/*.hpp"
        "${UIKIT_PATH}/UIKit/lib/*Shader*"
        "${UIKIT_PATH}/UIKit/lib/*Effect*"
        "${UIKIT_PATH}/UIKit/lib/*Glass*"
        "${UIKIT_PATH}/UIKit/lib/*Lens*"
        "${UIKIT_PATH}/UIKit/lib/ProgressiveBlur*"
        "${UIKIT_PATH}/UIKit/include/*Effect*"
        "${UIKIT_PATH}/Tools/SwitchShaderBaker/*.cpp"
        "${UIKIT_PATH}/Tools/SwitchShaderBaker/CMakeLists.txt")
list(REMOVE_DUPLICATES _nxkit_shader_inputs)
list(SORT _nxkit_shader_inputs)
set(NXKIT_SWITCH_SHADER_BAKE_RECIPE_SOURCES "" CACHE STRING "Optional Switch baker recipe translation units")
list(APPEND _nxkit_shader_inputs ${NXKIT_SWITCH_SHADER_BAKE_RECIPE_SOURCES}
        "${NXKIT_SWITCH_VULKAN_LIB}" "${NXKIT_SWITCH_SKIA_OUT}/libskia.a")
string(TOUPPER "${CMAKE_BUILD_TYPE}" _nxkit_shader_config)
set(_nxkit_shader_identity "NXKit-Vulkan-cache-v2;${CMAKE_BUILD_TYPE};${CMAKE_CXX_FLAGS};${CMAKE_CXX_FLAGS_${_nxkit_shader_config}};${UIKIT_BUILD_UIKIT};${UIKIT_BUILD_NXKIT}")
if(PLATFORM_SWITCH2)
    string(APPEND _nxkit_shader_identity ";Switch2")
endif()
foreach(_input IN LISTS _nxkit_shader_inputs)
    file(SHA256 "${_input}" _digest)
    # Content hashes, not absolute checkout paths, allow reproducible packaging.
    string(APPEND _nxkit_shader_identity ";${_digest}")
endforeach()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${_nxkit_shader_inputs})
string(SHA256 NXKIT_SWITCH_SHADER_ABI "${_nxkit_shader_identity}")
set(NXKIT_SWITCH_SHADER_ABI "${NXKIT_SWITCH_SHADER_ABI}" CACHE INTERNAL "Current Switch shader ABI" FORCE)
set(NXKIT_SWITCH_SHADER_SEED_ROOT "${CMAKE_SOURCE_DIR}/build/switch-shaders" CACHE PATH
    "Root containing shared Switch cache bundles indexed by NXKit shader ABI")
set(NXKIT_SWITCH_SHADER_CACHE_DIR "${NXKIT_SWITCH_SHADER_SEED_ROOT}/${NXKIT_SWITCH_SHADER_ABI}")
set(NXKIT_SWITCH_SHADER_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(WRITE "${CMAKE_BINARY_DIR}/switch-shader-abi.txt" "${NXKIT_SWITCH_SHADER_ABI}\n")
file(WRITE "${CMAKE_BINARY_DIR}/switch-shader-cache-dir.txt" "${NXKIT_SWITCH_SHADER_CACHE_DIR}\n")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/SwitchShaderABI.hpp"
        CONTENT "#pragma once\n#define NXKIT_SWITCH_SHADER_ABI \"${NXKIT_SWITCH_SHADER_ABI}\"\n")
target_include_directories(UIKitCore PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
find_program(NXKIT_HOST_PYTHON NAMES python3 NO_CMAKE_FIND_ROOT_PATH REQUIRED)
set(_nxkit_seed_cpp "${CMAKE_CURRENT_BINARY_DIR}/generated/SwitchPipelineSeed.cpp")
file(MAKE_DIRECTORY "${NXKIT_SWITCH_SHADER_CACHE_DIR}")
# Optional seed files are tracked with CONFIGURE_DEPENDS so a completed bake is
# picked up by the next ordinary NRO build, without editing source resources.
file(GLOB _nxkit_seed_files CONFIGURE_DEPENDS
        "${NXKIT_SWITCH_SHADER_CACHE_DIR}/pipeline.cache"
        "${NXKIT_SWITCH_SHADER_CACHE_DIR}/pipeline.keys"
        "${NXKIT_SWITCH_SHADER_CACHE_DIR}/runtime.effects")
add_custom_command(OUTPUT "${_nxkit_seed_cpp}"
        COMMAND "${NXKIT_HOST_PYTHON}" "${UIKIT_PATH}/scripts/switch/embed_pipeline_cache.py"
                --directory "${NXKIT_SWITCH_SHADER_CACHE_DIR}" --output "${_nxkit_seed_cpp}"
        DEPENDS "${UIKIT_PATH}/scripts/switch/embed_pipeline_cache.py" ${_nxkit_seed_files}
        VERBATIM)
add_custom_target(NXKitSwitchPipelineSeed DEPENDS "${_nxkit_seed_cpp}")
add_dependencies(UIKitCore NXKitSwitchPipelineSeed)
target_sources(UIKitCore PRIVATE "${_nxkit_seed_cpp}")
