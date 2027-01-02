cmake_minimum_required(VERSION 3.13)
project(/*@APP@*/ C)

add_application(/*@APP@*//*@CREATOR@*/
    main.c
    designer_form.c
    designer_form.r
    user_events.c
)

set_target_properties(/*@APP@*/ PROPERTIES
    COMPILE_OPTIONS -ffunction-sections
    LINK_FLAGS "-Wl,-gc-sections -Wl,--mac-single"
)
