/*
 * cpq_screen.h - the 640 x 400 one-bit screen of the Compaq Portable III and Portable 386 (amber gas plasma), for the
 * applications (Open Watcom, 16-bit). The panel behaves as a CGA; bit 0 of port 23C6h gives it 400 lines in four banks
 * at B800h. Everything is drawn into a buffer and shown with cpq_present, which also draws the mouse pointer and the
 * text caret.
 */
#ifndef CPQ_SCREEN_H
#define CPQ_SCREEN_H

#define CPQ_W 640
#define CPQ_H 400

/* Paint: the panel's dark, its lit amber ("paper" of these programs) and two screens of dots between them. */
#define CPQ_INK 0
#define CPQ_PAPER 1
#define CPQ_GRAY 2      /* every other dot lit */
#define CPQ_LIGHT 3     /* one dot in four dark */

/* Text styles, combined. */
#define CPQ_BOLD 1
#define CPQ_ITALIC 2
#define CPQ_UNDERLINE 4

int cpq_open(void);                                     /* 0, or 1 when there is no memory for the buffer */
void cpq_close(void);                                   /* back to 200 lines and the text mode */
void cpq_fill(int x, int y, int w, int h, int paint);
void cpq_frame(int x, int y, int w, int h, int paint);  /* one pixel wide */
void cpq_invert(int x, int y, int w, int h);
/* An 8 x 16 character, its dots drawn in CPQ_INK or CPQ_PAPER over what is there. */
void cpq_char(int x, int y, unsigned char ch, int style, int paint);
void cpq_text(int x, int y, const char *text, int style, int paint);
/* A whole character cell at once, much faster than a fill and a character: column 0..79, row 0..24 of 8 x 16 dots,
 * dark on paper or (inverse) lit on ink. */
void cpq_cell(int column, int row, unsigned char ch, int style, int inverse);
void cpq_icon(int x, int y, const char *const *rows);   /* 16 rows of 16: '#' is ink */
/* Shows the buffer. The pointer is at (mouse_x, mouse_y), no pointer when mouse_x < 0; the caret is a bar before the
 * character cell at (caret_x, caret_y), none when caret_x < 0. */
void cpq_present(int mouse_x, int mouse_y, int caret_x, int caret_y);

#endif
