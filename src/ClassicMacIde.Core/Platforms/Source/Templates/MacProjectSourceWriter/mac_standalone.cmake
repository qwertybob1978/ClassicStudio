cmake_minimum_required(VERSION 3.13)
/*@BEFORE_PROJECT@*/
project(/*@APP_NAME@*/ /*@LANGUAGES@*/)
/*@APPLICATION@*/
set_target_properties(/*@APP_NAME@*/ PROPERTIES
    COMPILE_OPTIONS -ffunction-sections
    LINK_FLAGS "-Wl,-gc-sections -Wl,--mac-single"
)
/*@GRAPHICS_OPTIONS@*/
