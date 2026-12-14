/* MIT license. Copy a row of palette indices into the active page.
 * Keep the packing buffer and both transfer routines out of applications
 * that link only the pixel, tile or shape interfaces. */
#include "gfx.h"
#include "gfxpriv.h"

extern void gfx_vga_row(unsigned offset, const unsigned char *src, int count);
extern void gfx_ega_row(unsigned offset, const unsigned char *src, int groups,
                        unsigned char *planes);

int gfx_scanline(int x, int y, const unsigned char *pixels, int count)
{
    static unsigned char planes[4 * 80];
    const gfx_view_t *v = gfx_viewport();
    int groups, mask;
    unsigned offset;

    if (!pixels || count < 0 || !v->width)
        return -1;
    /* Compare before adding coordinates or negating x. Both x + count
     * and -INT_MIN can overflow on the 8086. */
    if (!count || y < 0 || y >= v->height || x >= v->width || x <= -count)
        return 0;
    if (x < 0) {
        pixels += -x;
        count += x;
        x = 0;
    }
    if (count > v->width - x)
        count = v->width - x;

    if (v->mode == MODE_VGA_320X200) {
        gfx_vga_row((unsigned)y * 320 + x, pixels, count);
        return 0;
    }

    /* Only the four-plane color modes share this memory layout. Short
     * edges use the normal pixel path, with bit 7 stripped to avoid XOR. */
    mask = 15;
    switch (v->mode) {
    case MODE_EGA_320X200:
    case MODE_EGA_640X200:
    case MODE_EGA_640X350:
    case MODE_VGA_640X480:
        while (count && (x & 7)) {
            gfx_pixel(x++, y, *pixels++ & mask);
            --count;
        }
        groups = count >> 3;
        if (groups) {
            offset = (unsigned)y * (v->width >> 3) + (x >> 3);
            gfx_ega_row(offset, pixels, groups, planes);
            pixels += groups * 8;
            x += groups * 8;
            count &= 7;
        }
        break;
    case MODE_CGA_320X200:
        mask = 3;
        break;
    default:
        mask = 1;
        break;
    }
    while (count--)
        gfx_pixel(x++, y, *pixels++ & mask);
    return 0;
}
