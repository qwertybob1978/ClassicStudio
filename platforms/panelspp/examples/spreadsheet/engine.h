#ifndef CMS_PP_EX_ENGINE_H
#define CMS_PP_EX_ENGINE_H

/*
 * The portable spreadsheet engine in C (sheet.c), for C++. On DOS it keeps numbers in fixed point:
 * an 8088 has no coprocessor and the tasks do not save one.
 */

#if defined(__WATCOMC__) && !defined(SS_FIXED)
#define SS_FIXED
#endif

extern "C" {
#include "../../../../src/ClassicMacIde.Core/Platforms/Source/Apps/sheet.h"
}

#endif
