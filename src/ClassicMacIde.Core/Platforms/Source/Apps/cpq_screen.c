/* cpq_screen.c - see cpq_screen.h. */
#include <conio.h>
#include <dos.h>
#include <i86.h>
#include <malloc.h>
#include <string.h>
#include "cpq_screen.h"
#include "cpq_font.h"

#define STRIDE 80
#define SIZE ((unsigned)STRIDE * CPQ_H)

static unsigned char __far *buffer;

static void set_mode(unsigned char mode)
{
    union REGS regs;
    regs.h.ah = 0;
    regs.h.al = mode;
    int86(0x10, &regs, &regs);
}

int cpq_open(void)
{
    buffer = (unsigned char __far *)_fmalloc(SIZE);
    if (!buffer) return 1;
    _fmemset(buffer, 0, SIZE);
    set_mode(0x06);
    outp(0x23C6, inp(0x23C6) | 0x01);                   /* the panel's 400 lines */
    _fmemset(MK_FP(0xB800, 0), 0, 32768u);
    return 0;
}

void cpq_close(void)
{
    outp(0x23C6, inp(0x23C6) & ~0x01);
    set_mode(0x03);
    if (buffer) { _ffree(buffer); buffer = 0; }
}

/* The byte of a paint on line y. */
static unsigned char paint_byte(int paint, int y)
{
    if (paint == CPQ_INK) return 0x00;
    if (paint == CPQ_PAPER) return 0xFF;
    if (paint == CPQ_GRAY) return (y & 1) ? 0x55 : 0xAA;
    return (unsigned char)((y & 1) ? 0xFF : ((y & 2) ? 0xDD : 0x77));
}

static void area(int x, int y, int w, int h, int paint, int invert)
{
    int x1 = x + w, y1 = y + h, b0, b1, b;
    unsigned char m0, m1;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x1 > CPQ_W) x1 = CPQ_W;
    if (y1 > CPQ_H) y1 = CPQ_H;
    if (x1 <= x || y1 <= y) return;
    b0 = x >> 3;
    b1 = (x1 - 1) >> 3;
    m0 = (unsigned char)(0xFF >> (x & 7));
    m1 = (unsigned char)(0xFF << (7 - ((x1 - 1) & 7)));
    if (b0 == b1) m0 &= m1;
    for (; y < y1; y++) {
        unsigned char __far *row = buffer + (unsigned)y * STRIDE;
        unsigned char value = paint_byte(paint, y);
        if (invert) {
            row[b0] ^= m0;
            if (b0 != b1) {
                for (b = b0 + 1; b < b1; b++) row[b] = (unsigned char)~row[b];
                row[b1] ^= m1;
            }
        } else {
            row[b0] = (unsigned char)((row[b0] & ~m0) | (value & m0));
            if (b0 != b1) {
                if (b1 > b0 + 1) _fmemset(row + b0 + 1, value, b1 - b0 - 1);
                row[b1] = (unsigned char)((row[b1] & ~m1) | (value & m1));
            }
        }
    }
}

void cpq_fill(int x, int y, int w, int h, int paint) { area(x, y, w, h, paint, 0); }
void cpq_invert(int x, int y, int w, int h) { area(x, y, w, h, CPQ_PAPER, 1); }

void cpq_frame(int x, int y, int w, int h, int paint)
{
    cpq_fill(x, y, w, 1, paint);
    cpq_fill(x, y + h - 1, w, 1, paint);
    cpq_fill(x, y, 1, h, paint);
    cpq_fill(x + w - 1, y, 1, h, paint);
}

/* Up to 16 dots of one line from column x (bit 15 leftmost), in ink or lit. */
static void dots(int x, int y, unsigned short bits, int paint)
{
    unsigned char m[3];
    unsigned char __far *at;
    int shift = x & 7, byte = x >> 3, i;
    if (x < 0 || x >= CPQ_W || y < 0 || y >= CPQ_H) return;
    m[0] = (unsigned char)((bits >> shift) >> 8);
    m[1] = (unsigned char)(bits >> shift);
    m[2] = shift ? (unsigned char)(bits << (8 - shift)) : 0;
    at = buffer + (unsigned)y * STRIDE + byte;
    for (i = 0; i < 3 && byte + i < STRIDE; i++) {
        if (!m[i]) continue;
        if (paint == CPQ_INK) at[i] &= (unsigned char)~m[i];
        else at[i] |= m[i];
    }
}

/* The dots of one row (0..15) of a character in a style, bit 7 leftmost. */
static unsigned char glyph_row(const unsigned char *glyph, int row, int style)
{
    unsigned char bits = glyph[row];
    if (style & CPQ_BOLD) bits |= (unsigned char)(bits >> 1);
    if (style & CPQ_ITALIC) bits >>= (row < 5 ? 2 : row < 10 ? 1 : 0);
    if ((style & CPQ_UNDERLINE) && row == 15) bits = 0xFF;
    return bits;
}

void cpq_char(int x, int y, unsigned char ch, int style, int paint)
{
    const unsigned char *glyph;
    int row;
    if (ch < 32 || ch > 126) ch = '?';
    glyph = cpq_font[ch - 32];
    if (!(x & 7) && x >= 0 && x < CPQ_W && y >= 0 && y <= CPQ_H - 16) {  /* the usual case: whole bytes */
        unsigned char __far *at = buffer + (unsigned)y * STRIDE + (x >> 3);
        for (row = 0; row < 16; row++, at += STRIDE) {
            if (paint == CPQ_INK) *at &= (unsigned char)~glyph_row(glyph, row, style);
            else *at |= glyph_row(glyph, row, style);
        }
        return;
    }
    for (row = 0; row < 16; row++) {
        unsigned char bits = glyph_row(glyph, row, style);
        if (bits) dots(x, y + row, (unsigned short)(bits << 8), paint);
    }
}

void cpq_cell(int column, int row, unsigned char ch, int style, int inverse)
{
    unsigned char __far *at = buffer + (unsigned)(row * 16) * STRIDE + column;
    const unsigned char *glyph;
    int line;
    if (ch < 32 || ch > 126) ch = '?';
    glyph = cpq_font[ch - 32];
    if (ch == ' ' && !(style & CPQ_UNDERLINE)) {
        for (line = 0; line < 16; line++, at += STRIDE) *at = inverse ? 0x00 : 0xFF;
    } else {
        for (line = 0; line < 16; line++, at += STRIDE) {
            unsigned char bits = glyph_row(glyph, line, style);
            *at = inverse ? bits : (unsigned char)~bits;
        }
    }
}

void cpq_text(int x, int y, const char *text, int style, int paint)
{
    for (; *text && x < CPQ_W; x += 8) cpq_char(x, y, (unsigned char)*text++, style, paint);
}

void cpq_icon(int x, int y, const char *const *rows)
{
    int row, col;
    for (row = 0; row < 16; row++) {
        unsigned short bits = 0;
        for (col = 0; col < 16 && rows[row][col]; col++)
            if (rows[row][col] == '#') bits |= (unsigned short)(0x8000u >> col);
        if (bits) dots(x, y + row, bits, CPQ_INK);
    }
}

/* The arrow pointer: '#' dark, 'o' lit, so that it shows on paper and on ink. */
static const char *const pointer[14] = {
    "#", "##", "#o#", "#oo#", "#ooo#", "#oooo#", "#ooooo#", "#oooooo#", "#ooo####", "#o#o#", "## #o#", "#  #o#",
    "    #o#", "    ###"
};

static void screen_row(int y)
{
    _fmemcpy(MK_FP(0xB800, (unsigned)((y & 3) * 0x2000u) + (unsigned)(y >> 2) * STRIDE), buffer + (unsigned)y * STRIDE, STRIDE);
}

void cpq_present(int mouse_x, int mouse_y, int caret_x, int caret_y)
{
    static unsigned char saved[14][STRIDE];
    int y, i, col;
    if (caret_x >= 0) cpq_invert(caret_x, caret_y, 2, 16);
    if (mouse_x >= 0) {
        for (i = 0; i < 14 && mouse_y + i < CPQ_H; i++) {
            _fmemcpy(saved[i], buffer + (unsigned)(mouse_y + i) * STRIDE, STRIDE);
            for (col = 0; pointer[i][col]; col++) {
                if (pointer[i][col] != ' ') dots(mouse_x + col, mouse_y + i, 0x8000u, pointer[i][col] == '#' ? CPQ_INK : CPQ_PAPER);
            }
        }
    }
    for (y = 0; y < CPQ_H; y++) screen_row(y);
    if (mouse_x >= 0) {
        for (i = 0; i < 14 && mouse_y + i < CPQ_H; i++) _fmemcpy(buffer + (unsigned)(mouse_y + i) * STRIDE, saved[i], STRIDE);
    }
    if (caret_x >= 0) cpq_invert(caret_x, caret_y, 2, 16);
}
