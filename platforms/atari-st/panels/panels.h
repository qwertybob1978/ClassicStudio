/* panels.h - the windows of the ST Panels and what the program asks of them on every turn of its event loop. */
#ifndef PANELS_H
#define PANELS_H

#include "gemui.h"

extern Window tracker_window, deck_window, link_window;

void tracker_setup(void);
void tracker_poll(void);                /* draws what moved since the last call */
void deck_setup(void);
void deck_poll(void);
void link_setup(void);
int link_poll(void);                    /* 1 while the link listens: the loop then turns often */
void link_quit(void);

/* The commands both music windows share (menu, keys): see main.c. */
enum { C_QUIT = 1, C_PLAY, C_STOP, C_NEXT, C_PREVIOUS, C_REPEAT, C_LOUDER, C_SOFTER, C_TRACKER, C_DECK, C_LINK };
void panels_command(int command);

#endif
