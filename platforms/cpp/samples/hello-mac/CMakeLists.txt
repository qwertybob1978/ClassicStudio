# Built using ClassicStudio, the retro IDE by Maarten Roest (https://github.com/qwertybob1978/ClassicStudio).
# Licensed under the GNU General Public License v3 (GPLv3). See LICENSE-NOTICE.md.

cmake_minimum_required(VERSION 3.13)
# Retro68 has no C++ runtime to link a test program against, and the C compiler links.
set(CMAKE_CXX_COMPILER_WORKS TRUE)
project(HelloMacCpp C CXX)

add_application(HelloMacCpp
    hello_mac.cpp
    hello_mac.r
)

set_target_properties(HelloMacCpp PROPERTIES
    COMPILE_OPTIONS "-ffunction-sections;-fno-exceptions;-fno-rtti;-fcheck-new;-std=gnu++98"
    LINKER_LANGUAGE C
    LINK_FLAGS "-Wl,-gc-sections -Wl,--mac-single"
)
