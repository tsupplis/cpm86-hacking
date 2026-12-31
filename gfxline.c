/* MIT license. Draws the runs of gfx_line and of the filled shapes: straight
 * into the active page where its layout is known, else pixel by pixel. */
#include "gfx.h"
#include "gfxpriv.h"

/* The block of gfx_run_plot. gfxrun.asm reads the fields by position. */
typedef struct {
    unsigned segment, offset;
    unsigned mask;          /* of the first pixel in its byte */
    unsigned value;         /* the colour, in every pixel of a packed byte */
    unsigned count, remainder, rise, turn;
    int room;
    unsigned plot, along, across;
    unsigned stride;
} gfx_span_t;

extern void gfx_run_plot(gfx_span_t *span);

/* Routine numbers of gfxrun.asm. A step backwards is the step plus one. */
enum { PLOT_BYTE, PLOT_PACKED, PLOT_PACKED_XOR, PLOT_PLANAR, PLOT_PLANAR_XOR };
enum { STEP_BYTE = 0, STEP_BIT = 2, STEP_PAIR = 4, STEP_LINEAR = 6,
       STEP_CGA = 8, STEP_HGC = 10 };

/* One bit per pixel, the first in bit 7. */
static void one_bit(gfx_span_t *s, int x, int color)
{
    s->offset += x >> 3;
    s->mask = 0x80 >> (x & 7);
    s->value = (color & 1) ? 0xff : 0;
    s->plot = (color & 0x80) ? PLOT_PACKED_XOR : PLOT_PACKED;
}

/* Describe the first pixel and the steps to its neighbours. Returns 0 for a
 * mode whose page this module does not know. */
static int locate(const gfx_view_t *v, int x, int y, int color,
                  gfx_span_t *s, int *right, int *down)
{
    *right = STEP_BIT;
    *down = STEP_LINEAR;
    switch (v->mode) {
    case MODE_VGA_320X200:          /* one byte per pixel, and no XOR */
        s->segment = 0xa000;
        s->offset = (unsigned)y * 320 + x;
        s->stride = 320;
        s->value = color;
        s->plot = PLOT_BYTE;
        *right = STEP_BYTE;
        return 1;
    case MODE_CGA_320X200:
    case MODE_CGA_640X200:          /* odd lines in a second bank */
        s->segment = 0xb800;
        s->offset = (unsigned)(y >> 1) * 80 + ((y & 1) ? 8192 : 0);
        *down = STEP_CGA;
        if (v->mode == MODE_CGA_640X200) {
            one_bit(s, x, color);
            return 1;
        }
        s->offset += x >> 2;
        s->mask = 0xc0 >> ((x & 3) * 2);
        s->value = (color & 3) * 0x55;
        s->plot = (color & 0x80) ? PLOT_PACKED_XOR : PLOT_PACKED;
        *right = STEP_PAIR;
        return 1;
    case MODE_HERCULES:             /* four banks, 90 bytes a line */
        s->segment = 0xb000;
        s->offset = (unsigned)(y & 3) * 8192 + (y >> 2) * 90;
        one_bit(s, x, color);
        *down = STEP_HGC;
        return 1;
    case MODE_EGA_320X200:
    case MODE_EGA_640X200:
    case MODE_EGA_640X350_MONO:
    case MODE_EGA_640X350:
    case MODE_VGA_640X480_MONO:
    case MODE_VGA_640X480:          /* four planes behind one address */
        s->segment = 0xa000;
        s->stride = v->width >> 3;
        s->offset = (unsigned)y * s->stride + (x >> 3);
        s->mask = 0x80 >> (x & 7);
        s->value = color & (v->mode == MODE_VGA_640X480_MONO ? 1 : 15);
        s->plot = (color & 0x80) ? PLOT_PLANAR_XOR : PLOT_PLANAR;
        return 1;
    }
    return 0;
}

static void plot_pixels(const gfx_run_t *run, int color)
{
    int at[2];
    int along = run->steep, room = run->room;
    unsigned count = run->count, remainder = run->remainder;
    unsigned turn = run->major - run->rise;

    at[0] = run->x;
    at[1] = run->y;
    for (;;) {
        gfx_pixel(at[0], at[1], color);
        if (!--count)
            return;
        at[along] += run->step;
        if (remainder < turn) {
            remainder += run->rise;
            continue;
        }
        remainder -= turn;
        if (!room--)
            return;
        at[!along] += run->minor;
    }
}

void gfx_run(const gfx_run_t *run, int color)
{
    gfx_span_t span;
    int right, down;

    if (!locate(gfx_viewport(), run->x, run->y, color, &span, &right, &down)) {
        plot_pixels(run, color);
        return;
    }
    span.count = run->count;
    span.remainder = run->remainder;
    span.rise = run->rise;
    span.turn = run->major - run->rise;
    span.room = run->room;
    span.along = (run->steep ? down : right) + (run->step < 0);
    span.across = (run->steep ? right : down) + (run->minor < 0);
    gfx_run_plot(&span);
}
