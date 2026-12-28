/* ss_term.h for the golden test of the spreadsheet: a screen in memory, random keys, every screen hashed. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ss_term.h"

#define COLUMNS 80
#define ROWS 24

static char screen[ROWS][COLUMNS];
static unsigned long seed, hash = 2166136261UL;
static long keys_left = 20000;

static unsigned next(unsigned limit)
{
    seed = seed * 1103515245UL + 12345UL;
    return (unsigned)((seed >> 16) % limit);
}

static void add(int byte) { hash = (hash ^ (unsigned char)byte) * 16777619UL; }

void term_init(void)
{
    const char *value = getenv("CMS_SEED");
    seed = value ? (unsigned long)atol(value) : 1UL;
    term_clear();
}

void term_mixed_case(void) {}
int term_width(void) { return COLUMNS; }
int term_height(void) { return ROWS; }
const char *term_name(void) { return "TEST"; }
void term_clear(void) { memset(screen, ' ', sizeof screen); }

void term_done(void) { printf("done %08lx\n", hash); }

void term_at(int x, int y, const char *text, int inverse)
{
    if (y < 0 || y >= ROWS || x < 0) {
        printf("outside %d %d\n", x, y);
        exit(2);
    }
    for (; *text && x < COLUMNS; ++x, ++text) screen[y][x] = (char)(*text | (inverse ? 0x80 : 0));
}

int term_key(void)
{
    static const char words[] = "0123456789=+-*/.:ABCDabcdSUM()GYN ";
    int row, column;
    for (row = 0; row < ROWS; ++row)
        for (column = 0; column < COLUMNS; ++column) add(screen[row][column]);
    if (keys_left-- % 500 == 0) printf("%ld %08lx\n", keys_left, hash);
    if (keys_left < 0) {
        printf("done %08lx\n", hash);
        exit(0);
    }
    switch (next(16)) {
    case 0: return K_UP;
    case 1: return K_DOWN;
    case 2: return K_LEFT;
    case 3: return K_RIGHT;
    case 4: return K_ENTER;
    case 5: return next(2) ? K_BS : K_HOME;
    case 6: return next(3) ? '/' : K_ESC;
    case 7: return "BCEFGRSLVW"[next(10)];
    default: return words[next(sizeof words - 1)];
    }
}
