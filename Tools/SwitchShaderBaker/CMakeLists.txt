add_executable(NXKitShaderBaker EXCLUDE_FROM_ALL main.cpp)
target_compile_features(NXKitShaderBaker PRIVATE cxx_std_20)
target_link_libraries(NXKitShaderBaker PRIVATE Xitrix::UIKitCore)
target_include_directories(NXKitShaderBaker PRIVATE "${NXKIT_SWITCH_SHADER_GENERATED_DIR}")
if(UIKIT_BUILD_UIKIT)
    target_link_libraries(NXKitShaderBaker PRIVATE Xitrix::UIKit)
    target_compile_definitions(NXKitShaderBaker PRIVATE NXKIT_BAKE_UIKIT)
endif()
if(NXKIT_SWITCH_SHADER_BAKE_RECIPE_SOURCES)
    target_sources(NXKitShaderBaker PRIVATE ${NXKIT_SWITCH_SHADER_BAKE_RECIPE_SOURCES})
    target_compile_definitions(NXKitShaderBaker PRIVATE NXKIT_CUSTOM_SHADER_BAKE_RECIPES)
endif()
set(baker_nro "${CMAKE_BINARY_DIR}/NXKitShaderBaker.nro")
set(baker_nacp "${CMAKE_CURRENT_BINARY_DIR}/NXKitShaderBaker.nacp")
add_custom_command(OUTPUT "${baker_nro}"
    COMMAND "${NX_NACPTOOL_EXE}" --create "NXKit Shader Baker" "Xitrix" 1.0.0 "${baker_nacp}"
    COMMAND "${NX_ELF2NRO_EXE}" "$<TARGET_FILE:NXKitShaderBaker>" "${baker_nro}" "--nacp=${baker_nacp}"
    DEPENDS NXKitShaderBaker VERBATIM)
add_custom_target(NXKitShaderBaker.nro DEPENDS "${baker_nro}")

set(NXKIT_SWITCH_ADDRESS "" CACHE STRING "Switch address for importing shader bakes")
set(NXKIT_SWITCH_FTP_PORT "5000" CACHE STRING "Switch FTP port")
set(NXKIT_SWITCH_SD_ROOT "" CACHE PATH "Mounted Switch SD card for importing shader bakes")
add_custom_target(NXKit.switch-shader-import
    COMMAND "${NXKIT_HOST_PYTHON}" "${UIKIT_PATH}/scripts/switch/shared_shader_bake.py"
        import --build-dir "${CMAKE_BINARY_DIR}" "--address=${NXKIT_SWITCH_ADDRESS}"
        "--ftp-port=${NXKIT_SWITCH_FTP_PORT}" "--sd-root=${NXKIT_SWITCH_SD_ROOT}"
    USES_TERMINAL VERBATIM)
