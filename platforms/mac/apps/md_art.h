#ifndef MD_ART_H
#define MD_ART_H

/* The transport icons of the Tracker and Tune Deck windows: 1-bit pictures drawn for the Macintosh, 16 x 13. */
#include <Quickdraw.h>

enum { ICON_PREVIOUS, ICON_PLAY, ICON_PAUSE, ICON_STOP, ICON_NEXT, ICON_REPEAT, ICON_ORDER_DOWN, ICON_ORDER_UP,
       ICON_LEFT, ICON_RIGHT, ICON_DECK, ICON_TRACKER, ICON_COUNT };

#define ICON_W 16
#define ICON_H 13

void art_initialize(void);
/* Draws an icon in the port's foreground colour; only its black pixels are drawn. */
void art_icon(int icon, short left, short top);

#endif
