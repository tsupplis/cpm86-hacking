/* Native regression: read displayed pixels independently through INT 10h. */
#include <stdio.h>
#include "gfx.h"

extern int gfx_bios_read();
static int modes[] = {4, 6, 16, 19};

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
    return 0;
}

int main(void)
{
    int i, result, w, h;
    int expected = GFX_CAP_EGA_200 | GFX_CAP_EGA_350 | GFX_CAP_VGA;

    /* Both test guests use VGA. A probe must leave the viewport alone. */
    result = gfx_color_caps();
    gfx_size(&w, &h);
    if (result != expected || w || h) {
        printf("\nFAIL shapes capabilities %d viewport %d x %d\n", result, w, h);
        return 1;
    }
    for (i = 0; i < 4; ++i) {
        result = check(modes[i]);
        gfx_mode(MODE_TEXT);
        if (result) {
            printf("\nFAIL shapes mode %d check %d\n", modes[i], result);
            return 1;
        }
    }
    printf("\nPASS native: shapes in CGA 4/6, EGA 10h and VGA 13h\n");
    return 0;
}
