/* Native regression for gfx_run_plot (gfxrun.asm), without an adapter: the
 * page is an array in the data segment. Each line is drawn by the routine
 * and removed pixel by pixel from the textbook line, and the reverse, so
 * both must cover the same pixels. Planar pages need the adapter and are
 * checked by shpcheck.c. */
#include <stdio.h>
#include <string.h>
#include <regs.h>
#include <x86.h>
#include "gfx.h"
#include "gfxpriv.h"

#define PAGE 32768U

/* The routine tells the banks apart by the bits of the offset, so the page
 * must start at offset 0 of its own segment, as the adapters' pages do. */
static unsigned char room[PAGE + 15];
static unsigned char *page;
static unsigned page_segment;

/* A page layout, from the adapter manuals. */
struct layout {
    char *name;
    int width, height;
    int bits;               /* per pixel */
    int banks;              /* lines are dealt to this many 8 KB banks */
    int stride;             /* bytes per line */
    int right, down;        /* step routines */
};

static struct layout layouts[] = {
    {"mode 13h", 320, 100, 8, 1, 320, STEP_BYTE, STEP_LINEAR},
    {"CGA 320", 320, 200, 2, 2, 80, STEP_PAIR, STEP_CGA},
    {"CGA 640", 640, 200, 1, 2, 80, STEP_BIT, STEP_CGA},
    {"Hercules", 720, 348, 1, 4, 90, STEP_BIT, STEP_HGC}
};

static unsigned where(struct layout *l, int x, int y, int *mask)
{
    int per_byte = 8 / l->bits, slot = x % per_byte;

    *mask = l->bits == 8 ? 0xff :
            ((1 << l->bits) - 1) << (8 - l->bits * (slot + 1));
    return (unsigned)(y % l->banks) * 8192 + (y / l->banks) * l->stride +
           x / per_byte;
}

static void by_routine(struct layout *l, int x, int y, int a, int b, int on)
{
    gfx_span_t s;
    int dx = a > x ? a - x : x - a, dy = b > y ? b - y : y - b;
    int steep = dy > dx, major = steep ? dy : dx, mask;

    if (!major) major = 1;
    s.segment = page_segment;
    s.offset = where(l, x, y, &mask);
    s.mask = mask;
    s.value = on ? 0xff : 0;
    s.count = (steep ? dy : dx) + 1;
    s.remainder = (major - 1) / 2;
    s.rise = steep ? dx : dy;
    s.turn = major - s.rise;
    s.room = 32767;
    s.plot = l->bits == 8 ? PLOT_BYTE : on == 2 ? PLOT_PACKED_XOR : PLOT_PACKED;
    s.along = (steep ? l->down : l->right) + ((steep ? b < y : a < x) ? 1 : 0);
    s.across = (steep ? l->right : l->down) + ((steep ? a < x : b < y) ? 1 : 0);
    s.stride = l->stride;
    gfx_run_plot(&s);
}

static void by_textbook(struct layout *l, int x, int y, int a, int b, int on)
{
    int dx = a > x ? a - x : x - a, dy = b > y ? b - y : y - b;
    int sx = a < x ? -1 : 1, sy = b < y ? -1 : 1, err = dx - dy, twice, mask;
    unsigned char *byte;

    for (;;) {
        byte = page + where(l, x, y, &mask);
        if (on == 2) *byte ^= mask;
        else if (on) *byte |= mask;
        else *byte &= ~mask;
        if (x == a && y == b) return;
        twice = 2 * err;
        if (twice > -dy) { err -= dy; x += sx; }
        if (twice < dx) { err += dx; y += sy; }
    }
}

/* Every byte equals its neighbour and the first is zero. */
static int blank(void)
{
    return !page[0] && !memcmp((char *)page, (char *)page + 1, PAGE - 1);
}

/* Returns 0 if the two ways of drawing differ. */
static int same(struct layout *l, int x, int y, int a, int b)
{
    by_routine(l, x, y, a, b, 1);
    by_textbook(l, x, y, a, b, 0);
    if (!blank()) return 0;
    by_textbook(l, x, y, a, b, 1);
    by_routine(l, x, y, a, b, 0);
    if (!blank()) return 0;
    if (l->bits == 8) return 1;
    by_textbook(l, x, y, a, b, 1);
    by_routine(l, x, y, a, b, 2);
    return blank();
}

int main(void)
{
    static int reach[][2] = {
        {0, 0}, {37, 0}, {0, 29}, {37, 29}, {37, 5}, {5, 29}, {21, 21}, {9, 2}
    };
    struct SREGS regs;
    struct layout *l;
    int i, j, k, x, y, a, b, lines = 0;

    segread(&regs);
    page = room + (-(unsigned)room & 15);
    page_segment = regs.ds + ((unsigned)page >> 4);
    for (i = 0; i < 4; ++i) {
        l = &layouts[i];
        for (j = 0; j < 8; ++j)
            for (k = 0; k < 36; ++k) {
                /* Every position in a byte, every bank, all four ways. */
                x = (k % 9) + (k & 1 ? l->width - 50 : 0);
                y = (k / 9) + (k & 2 ? l->height - 34 : 0);
                a = x + reach[j][0];
                b = y + reach[j][1];
                if (!same(l, x, y, a, b) || !same(l, a, b, x, y) ||
                    !same(l, a, y, x, b) || !same(l, x, b, a, y)) {
                    printf("FAIL run %s from %d,%d to %d,%d\n",
                           l->name, x, y, a, b);
                    return 1;
                }
                lines += 4;
            }
    }
    printf("PASS run: %d lines in 4 page layouts\n", lines);
    return 0;
}
