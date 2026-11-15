# Cache identity covers the application, material sources and exact Skia archive.
file(GLOB_RECURSE _android_shader_inputs CONFIGURE_DEPENDS
    "${UIKIT_PATH}/UIKitCore/include/*.h" "${UIKIT_PATH}/UIKitCore/include/*.hpp"
    "${UIKIT_PATH}/UIKitCore/lib/*.h" "${UIKIT_PATH}/UIKitCore/lib/*.hpp" "${UIKIT_PATH}/UIKitCore/lib/*.cpp"
    "${UIKIT_PATH}/UIKit/include/*.h" "${UIKIT_PATH}/UIKit/include/*.hpp"
    "${UIKIT_PATH}/UIKit/lib/*.h" "${UIKIT_PATH}/UIKit/lib/*.hpp" "${UIKIT_PATH}/UIKit/lib/*.cpp"
    "${UIKIT_PATH}/NXKit/include/*.h" "${UIKIT_PATH}/NXKit/include/*.hpp"
    "${UIKIT_PATH}/NXKit/lib/*.h" "${UIKIT_PATH}/NXKit/lib/*.hpp" "${UIKIT_PATH}/NXKit/lib/*.cpp"
    "${CMAKE_SOURCE_DIR}/app/*.h" "${CMAKE_SOURCE_DIR}/app/*.hpp" "${CMAKE_SOURCE_DIR}/app/*.cpp")
list(APPEND _android_shader_inputs "${SKIA_ANDROID_OUT_DIR}/libskia.a" ${NXKIT_ANDROID_SHADER_SOURCES})
list(SORT _android_shader_inputs)
set(_android_shader_identity "NXKit-Android-Vulkan-v1;${CMAKE_BUILD_TYPE};${UIKIT_BUILD_UIKIT};${UIKIT_BUILD_NXKIT};${CMAKE_CXX_FLAGS}")
set(_android_shader_report "")
foreach(_input IN LISTS _android_shader_inputs)
    file(SHA256 "${_input}" _digest)
    string(APPEND _android_shader_identity ";${_digest}")
    file(REAL_PATH "${_input}" _canonical)
    string(APPEND _android_shader_report "${_canonical}\t${_digest}\n")
endforeach()
file(WRITE "${CMAKE_BINARY_DIR}/android-shader-inputs.txt" "${_android_shader_report}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${_android_shader_inputs})
string(SHA256 NXKIT_ANDROID_SHADER_ABI "${_android_shader_identity}")
set(NXKIT_ANDROID_SHADER_SEED_ROOT "${CMAKE_SOURCE_DIR}/build/android-shaders" CACHE PATH "Android Vulkan bake output root")
set(NXKIT_ANDROID_SHADER_SEED_DIR "${NXKIT_ANDROID_SHADER_SEED_ROOT}/${NXKIT_ANDROID_SHADER_ABI}")
file(WRITE "${CMAKE_BINARY_DIR}/android-shader-abi.txt" "${NXKIT_ANDROID_SHADER_ABI}\n")
file(WRITE "${CMAKE_BINARY_DIR}/android-shader-seed-dir.txt" "${NXKIT_ANDROID_SHADER_SEED_DIR}\n")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/AndroidShaderABI.hpp"
    CONTENT "#pragma once\n#define NXKIT_ANDROID_SHADER_ABI \"${NXKIT_ANDROID_SHADER_ABI}\"\n")
target_include_directories(UIKitCore PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
find_program(NXKIT_HOST_PYTHON NAMES python3 NO_CMAKE_FIND_ROOT_PATH REQUIRED)
file(MAKE_DIRECTORY "${NXKIT_ANDROID_SHADER_SEED_DIR}")
file(GLOB _android_seed_files CONFIGURE_DEPENDS "${NXKIT_ANDROID_SHADER_SEED_DIR}/pipeline.cache"
    "${NXKIT_ANDROID_SHADER_SEED_DIR}/pipeline.keys" "${NXKIT_ANDROID_SHADER_SEED_DIR}/runtime.effects")
set(_android_seed_cpp "${CMAKE_CURRENT_BINARY_DIR}/generated/AndroidPipelineSeed.cpp")
add_custom_command(OUTPUT "${_android_seed_cpp}"
    COMMAND "${NXKIT_HOST_PYTHON}" "${UIKIT_PATH}/scripts/android/embed_pipeline_cache.py"
        --directory "${NXKIT_ANDROID_SHADER_SEED_DIR}" --output "${_android_seed_cpp}"
    DEPENDS "${UIKIT_PATH}/scripts/android/embed_pipeline_cache.py" ${_android_seed_files} VERBATIM)
add_custom_target(NXKitAndroidPipelineSeed DEPENDS "${_android_seed_cpp}")
add_dependencies(UIKitCore NXKitAndroidPipelineSeed)
target_sources(UIKitCore PRIVATE "${_android_seed_cpp}")
