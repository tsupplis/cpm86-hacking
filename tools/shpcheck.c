/* Native regression: read displayed pixels independently through INT 10h. */
#include <stdio.h>
#include "gfx.h"

extern int gfx_bios_read();
static int modes[] = {4, 6, 13, 14, 16, 18, 19};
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

    caps = gfx_color_caps();
    gfx_size(&w, &h);
    if (w || h || gfx_scanline(0, 0, &pixel, 1) != -1) {
        printf("\nFAIL shapes initial viewport %d x %d\n", w, h);
        return 1;
    }
    for (i = 0; i < sizeof(modes) / sizeof(modes[0]); ++i) {
        if (modes[i] >= 18 && !(caps & GFX_CAP_VGA)) continue;
        if (modes[i] == 16 && !(caps & GFX_CAP_EGA_350)) continue;
        if ((modes[i] == 13 || modes[i] == 14) && !(caps & GFX_CAP_EGA_200))
            continue;
        result = check(modes[i]);
        gfx_mode(MODE_TEXT);
        if (result) {
            printf("\nFAIL shapes mode %d check %d\n", modes[i], result);
            return 1;
        }
        ++count;
    }
    printf("\nPASS native: shapes caps=%d modes=%d\n", caps, count);
    return 0;
}
