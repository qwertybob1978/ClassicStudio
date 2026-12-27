/* The DOS tracker's sources (sequencer.c, songfile.c) include <dos.h>; on the ST there are no far pointers. */
#ifndef CMS_ST_COMPAT_DOS_H
#define CMS_ST_COMPAT_DOS_H
#define __far
#endif
