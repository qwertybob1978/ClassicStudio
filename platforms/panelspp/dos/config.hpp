#ifndef CMS_PP_DOS_CONFIG_HPP
#define CMS_PP_DOS_CONFIG_HPP

/*
 * Put in front of every C++ file of a DOS build (wpp -fi). The kernel's configuration declares a C
 * function, which C++ must be told about.
 */

extern "C" {
#include "FreeRTOSConfig.h"
}

#endif
