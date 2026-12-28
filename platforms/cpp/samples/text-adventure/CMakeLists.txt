# Built using ClassicStudio, the retro IDE by Maarten Roest (https://github.com/qwertybob1978/ClassicStudio).
# Licensed under the GNU General Public License v3 (GPLv3). See LICENSE-NOTICE.md.
# The C++ copy of tutorial/samples/text-adventure. designer_form.* is what the form designer writes for that project.

cmake_minimum_required(VERSION 3.13)
# Retro68 has no C++ runtime to link a test program against, and the C compiler links.
set(CMAKE_CXX_COMPILER_WORKS TRUE)
project(TextAdventureCpp C CXX)

add_application(TextAdventureCpp
    main.cpp
    designer_form.c
    designer_form.r
    user_events.cpp
)

set_target_properties(TextAdventureCpp PROPERTIES
    COMPILE_OPTIONS "-ffunction-sections;$<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions;-fno-rtti;-fcheck-new;-std=gnu++98>"
    LINKER_LANGUAGE C
    LINK_FLAGS "-Wl,-gc-sections -Wl,--mac-single"
)
