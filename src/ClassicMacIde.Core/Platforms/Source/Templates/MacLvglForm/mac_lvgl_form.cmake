cmake_minimum_required(VERSION 3.13)
project(/*@APP_NAME@*/ C)
# CLASSICMAC_RUNTIME_DIR (platforms/mac/runtime) and LVGL_DIR (LVGL 8.3) are passed by scripts/wsl/build-hello-mac.sh
if(NOT CLASSICMAC_RUNTIME_DIR OR NOT LVGL_DIR)
    message(FATAL_ERROR "Set CLASSICMAC_RUNTIME_DIR and LVGL_DIR (the IDE build scripts do this).")
endif()
include("${CLASSICMAC_RUNTIME_DIR}/lvgl_mac.cmake")
classicmac_lvgl_sources(LVGL_SOURCES)
file(GLOB APP_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.c")
/*@SKIP_LEGACY_FORMS@*/
add_application(/*@APP_NAME@*/ ${APP_SOURCES} ${LVGL_SOURCES} "${CLASSICMAC_RUNTIME_DIR}/lvgl_size.r")
target_compile_definitions(/*@APP_NAME@*/ PRIVATE LV_CONF_INCLUDE_SIMPLE LV_LVGL_H_INCLUDE_SIMPLE LV_COLOR_DEPTH=/*@COLOR_DEPTH@*//*@FULLSCREEN_DEFINE@*/)
target_include_directories(/*@APP_NAME@*/ PRIVATE "${CLASSICMAC_RUNTIME_DIR}" "${CLASSICMAC_RUNTIME_DIR}/../../lvgl" "${LVGL_DIR}" "${LVGL_DIR}/src")
target_compile_options(/*@APP_NAME@*/ PRIVATE -w -Os -ffunction-sections)
set_target_properties(/*@APP_NAME@*/ PROPERTIES
    LINK_FLAGS "-Wl,-gc-sections -Wl,--mac-single"
)
