cmake_minimum_required(VERSION 3.13)
project(/*@APP_NAME@*/ C)
add_application(/*@APP_NAME@*/ rl_mac.c retrolink.c rl_mac.r)
target_include_directories(/*@APP_NAME@*/ PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
set_target_properties(/*@APP_NAME@*/ PROPERTIES
    COMPILE_OPTIONS -ffunction-sections
    LINK_FLAGS "-Wl,-gc-sections -Wl,--mac-single"
)

