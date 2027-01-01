/* Native regression: read displayed pixels independently through INT 10h. */
#include <stdio.h>
#include <string.h>
#include <regs.h>
#include <x86.h>
#include "gfx.h"

extern int gfx_bios_read();
static int modes[] = {4, 6, 13, 14, 16, 18, 19};
static int line_modes[] = {15, 17, MODE_HERCULES};
static int caps;

/* Independent BIOS reads cover the high half of the VGA page, all
 * four planes, unaligned edges, clipping and adjacent sentinel pixels. */
static int check_row(int mode, int width, int height)
{
    static unsigned char pixels[640];
    int i, y = height - 1;
    int mask = mode == 19 ? 255 : mode == 4 ? 3 : mode == 6 ? 1 : 15;

    for (i = 0; i < width; ++i)
        pixels[i] = (i * 13 + (i >> 2) + 193) & 255;
    if (gfx_scanline(0, y, pixels, width)) return 7;
    /* Repeated detection must preserve both mode and pixel contents. */
    if (gfx_color_caps() != caps) return 13;
    for (i = 0; i < width; ++i)
        if (gfx_bios_read(i, y) != (pixels[i] & mask)) return 8;
    if (gfx_scanline(3, y, pixels + 1, 25)) return 9;
    for (i = 2; i < 29; ++i)
        if (gfx_bios_read(i, y) != (pixels[i == 2 || i == 28 ? i : i-2] & mask))
            return 10;
    if (gfx_scanline(0, y, pixels, 0) ||
        gfx_scanline(width, y, pixels, 32767) ||
        gfx_scanline(-3, y, pixels, 12) ||
        gfx_scanline(width - 1, y, pixels, 20) ||
        gfx_scanline(-32767-1, y, pixels, 32767) ||
        gfx_scanline(0, height, pixels, 5) ||
        gfx_scanline(0, y, pixels, -1) != -1 ||
        gfx_scanline(0, y, NULL, 1) != -1) return 11;
    if (gfx_bios_read(0, y) != (pixels[3] & mask) ||
        gfx_bios_read(8, y) != (pixels[11] & mask) ||
        gfx_bios_read(width-1, y) != (pixels[0] & mask)) return 12;
    /* A register or map mask left behind by a transfer breaks later writes. */
    gfx_pixel(32, y, mask);
    if (gfx_bios_read(32, y) != mask) return 14;
    return 0;
}

/* The textbook line, pixel by pixel. gfx_line must draw the same pixels.
 * gfx_pixel does not clip on every system. */
static void slow_line(int x, int y, int a, int b, int color)
{
    int dx = a > x ? a - x : x - a, dy = b > y ? b - y : y - b;
    int sx = a < x ? -1 : 1, sy = b < y ? -1 : 1, err = dx - dy, twice;
    int w, h;

    gfx_size(&w, &h);
    for (;;) {
        if (x >= 0 && x < w && y >= 0 && y < h)
            gfx_pixel(x, y, color);
        if (x == a && y == b) return;
        twice = 2 * err;
        if (twice > -dy) { err -= dy; x += sx; }
        if (twice < dx) { err += dx; y += sy; }
    }
}

/* Every direction and slope, every pixel position in a byte, lines that
 * cross each edge, a point and a filled row. */
static void draw_lines(int w, int h, int color,
                       void (*line)(int, int, int, int, int))
{
    static int reach[][2] = {
        {63, 0}, {0, 47}, {63, 47}, {63, 13}, {13, 47}, {40, 40}, {5, 1},
        {1, 5}, {0, 0}
    };
    int i;

    for (i = 0; i < 9; ++i) {
        line(i, 2, i + reach[i][0], 2 + reach[i][1], color);
        line(70 + reach[i][0], 60 + reach[i][1], 70, 60, color);
        line(i + 150 + reach[i][0], 4, i + 150, 4 + reach[i][1], color);
        line(90, 112 + reach[i][1], 90 + reach[i][0], 112 + i, color);
    }
    line(-20, 10, 30, -15, color);
    line(w - 30, h - 10, w + 25, h + 12, color);
    line(w - 10, -5, w + 5, 20, color);
    line(-5, h - 20, 10, h + 5, color);
    line(w + 100, h + 50, -200, -100, color);
    line(w / 2, -3, w / 2, h + 3, color);
    line(-3, h / 2, w + 3, h / 2, color);
}

/* Read the whole page, apart from the drawing routines. Plane 0 stands for
 * the planar modes, so their test colours have bit 0 set. */
static int blank(int mode, int w, int h)
{
    unsigned segment = mode == MODE_HERCULES ? 0xb000 :
                       mode == 4 || mode == 6 ? 0xb800 : 0xa000;
    unsigned size = mode == MODE_HERCULES ? 32768U : mode == 19 ? 64000U :
                    mode == 4 || mode == 6 ? 16384 : (unsigned)(w >> 3) * h;
    static char chunk[256];
    struct SREGS regs;
    unsigned at, part;

    segread(&regs);
    for (at = 0; at < size; at += part) {
        part = size - at < sizeof(chunk) ? size - at : sizeof(chunk);
        movblock(at, segment, chunk, regs.ds, part);
        if (chunk[0] || memcmp(chunk, chunk + 1, part - 1)) return 0;
    }
    return 1;
}

/* A patterned row with a lit pixel on each side, over a lit background.
 * Inverting what should now be lit, pixel by pixel, leaves a blank page
 * only if the transfer wrote exactly its own pixels. */
static int check_packed_row(int mode, int w, int h)
{
    static unsigned char row[61];
    int i, x = 3, y = 5, count = sizeof(row);

    for (i = -1; i <= count; ++i)
        gfx_pixel(x + i, y, 1);
    for (i = 0; i < count; ++i)
        row[i] = ((i * 13 + (i >> 2)) & 2) >> 1;
    if (gfx_scanline(x, y, row, count)) return 30;
    gfx_pixel(x - 1, y, 129);
    gfx_pixel(x + count, y, 129);
    for (i = 0; i < count; ++i)
        if (row[i])
            gfx_pixel(x + i, y, 129);
    return blank(mode, w, h) ? 0 : 31;
}

static int check_lines(int mode)
{
    int w, h, y, color = mode == 19 ? 193 : mode == 4 ? 3 : mode >= 13 &&
                      mode != 15 && mode != 17 && mode != MODE_HERCULES ? 11 : 1;

    if (gfx_mode(mode)) return 20;
    gfx_size(&w, &h);
    if (!blank(mode, w, h)) return 21;
    draw_lines(w, h, color, gfx_line);
    if (blank(mode, w, h)) return 22;
    draw_lines(w, h, 0, slow_line);         /* nothing beyond the textbook */
    if (!blank(mode, w, h)) return 23;
    draw_lines(w, h, color, slow_line);
    draw_lines(w, h, 0, gfx_line);          /* nothing missing */
    if (!blank(mode, w, h)) return 24;
    gfx_fill_rect(9, 9, 45, 14, color);     /* filled rows are runs too */
    if (blank(mode, w, h)) return 29;
    for (y = 9; y <= 14; ++y)
        slow_line(9, y, 45, y, 0);
    if (!blank(mode, w, h)) return 25;
    if (mode == 19) return 0;
    draw_lines(w, h, color | 128, gfx_line);        /* XOR */
    if (blank(mode, w, h)) return 26;
    draw_lines(w, h, color | 128, slow_line);
    if (!blank(mode, w, h)) return 27;
    if (mode == MODE_HERCULES)              /* no BIOS reads for check_row */
        return check_packed_row(mode, w, h);
    if (mode == 4) {                        /* both bits of a pixel */
        gfx_line(3, 3, 60, 40, 2);
        if (gfx_bios_read(3, 3) != 2 || gfx_bios_read(60, 40) != 2) return 28;
    } else if (color == 11) {
        gfx_line(3, 3, 60, 40, 6);
        if (gfx_bios_read(3, 3) != 6 || gfx_bios_read(60, 40) != 6) return 28;
    }
    return 0;
}

static int check(int mode)
{
    int w, h, x, y, expected, color;
    if (gfx_mode(mode)) return 1;
    gfx_size(&w, &h);
    color = mode == 19 ? 193 : 1;
    /* A negative column used to write the previous scanline in planar modes. */
    gfx_pixel(w - 1, 13, color);
    gfx_text(-1, 1, " ", 1);
    if (gfx_bios_read(w - 1, 13) != color) return 6;
    gfx_fill_rect(7, 7, -2, -3, color);
    gfx_rect(5, 5, 2, 2, 0);
    gfx_line(-32767-1, -32767-1, 32767, 32767, color);
    gfx_fill_circle(10, 4, 3, color);
    gfx_circle(2, 10, 3, color);
    for (y = 0; y < 15; ++y) {
        for (x = 0; x < 15; ++x) {
            int dx = x - 10, dy = y - 4;
            int ax = x > 2 ? x - 2 : 2 - x;
            int ay = y > 10 ? y - 10 : 10 - y;
            expected = x <= 7 && y <= 7;
            if ((x == 2 || x == 5) && y >= 2 && y <= 5) expected = 0;
            if ((y == 2 || y == 5) && x >= 2 && x <= 5) expected = 0;
            if (x == y || dx*dx + dy*dy <= 9) expected = 1;
            if (ax*ax + ay*ay <= 9 &&
                ((ax+1)*(ax+1) + ay*ay > 9 || ax*ax + (ay+1)*(ay+1) > 9))
                expected = 1;
            if (gfx_bios_read(x, y) != expected * color) return 2;
        }
    }
    gfx_fill_rect(w-2, h-2, 32767, 32767, color);
    if (gfx_bios_read(w-1, h-1) != color) return 3;
    if (mode != 19) {
        gfx_rect(17, 18, 19, 20, 129);
        gfx_circle(26, 18, 2, 129);
        if (gfx_bios_read(17,18) != 1 || gfx_bios_read(26,16) != 1) return 4;
        gfx_rect(17, 18, 19, 20, 129);
        gfx_circle(26, 18, 2, 129);
        if (gfx_bios_read(17,18) || gfx_bios_read(26,16)) return 5;
    }
    return check_row(mode, w, h);
}

int main(void)
{
    int i, result, w, h;
    int count = 0;
    unsigned char pixel = 1;
    int color_crt = peekw(0x63, 0x40) == 0x3d4;     /* BIOS: CRT controller */

    caps = gfx_color_caps();
    gfx_size(&w, &h);
    if (w || h || gfx_scanline(0, 0, &pixel, 1) != -1) {
        printf("\nFAIL shapes initial viewport %d x %d\n", w, h);
        return 1;
    }
    for (i = 0; i < sizeof(modes) / sizeof(modes[0]); ++i) {
        if (modes[i] < 13 && !color_crt) continue;
        if (modes[i] >= 18 && !(caps & GFX_CAP_VGA)) continue;
        if (modes[i] == 16 && !(caps & GFX_CAP_EGA_350)) continue;
        if ((modes[i] == 13 || modes[i] == 14) && !(caps & GFX_CAP_EGA_200))
            continue;
        result = check(modes[i]);
        if (!result) result = check_lines(modes[i]);
        gfx_mode(MODE_TEXT);
        if (result) {
            printf("\nFAIL shapes mode %d check %d\n", modes[i], result);
            return 1;
        }
        ++count;
    }
    /* Modes without BIOS pixel reads: lines and fills only. A system that
     * refuses one of them does not offer it. */
    for (i = 0; i < sizeof(line_modes) / sizeof(line_modes[0]); ++i) {
        /* 0Fh is checked where it matters: on the EGA. The VGA BIOS does
         * not hand over a blank page in that mode. */
        if (line_modes[i] == 15 && (caps & (GFX_CAP_EGA_350 | GFX_CAP_VGA)) !=
            GFX_CAP_EGA_350) continue;
        if (line_modes[i] == 17 && !(caps & GFX_CAP_VGA)) continue;
        if (gfx_mode(line_modes[i])) continue;
        result = check_lines(line_modes[i]);
        gfx_mode(MODE_TEXT);
        if (result) {
            printf("\nFAIL shapes mode %d check %d\n", line_modes[i], result);
            return 1;
        }
        ++count;
    }
    printf("\nPASS native: shapes caps=%d modes=%d\n", caps, count);
    return 0;
}
