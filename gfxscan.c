/* MIT license. Copy rows and tiles of palette indices into the active page.
 * Keep the packing buffer and the transfer routines out of applications
 * that link only the pixel or shape interfaces. */
#include "gfx.h"
#include "gfxpriv.h"

extern void gfx_vga_row(unsigned offset, const unsigned char *src, int count);
extern void gfx_bit_row(unsigned segment, unsigned offset, const unsigned char *src,
                        int groups);
extern void gfx_cga4_row(unsigned offset, const unsigned char *src, int groups);
extern void gfx_ega_row(unsigned offset, const unsigned char *src, int groups,
                        unsigned char *planes);

extern void gfx_cga_byte(int offset, int mask, int bits, int op);
extern void gfx_hgc_byte(int offset, int mask, int bits, int op);

/* The CGA layouts and the Hercules page pack 1 << shift pixels per byte,
 * the first in the top bits. offset: of the line in its page. Partial bytes
 * at the edges take one masked write each. */
static void packed_scanline(unsigned offset, int x, const unsigned char *pixels, int count,
                            int shift, int hercules)
{
    int depth = 8 >> shift, last = (1 << shift) - 1, ink = (1 << depth) - 1;
    int groups, mask, bits;

    offset += x >> shift;
    x &= last;
    while (count) {
        if (!x && count > last) {
            groups = count >> shift;
            if (depth == 1)
                gfx_bit_row(hercules ? 0xb000 : 0xb800, offset, pixels, groups);
            else
                gfx_cga4_row(offset, pixels, groups);
            offset += groups;
            pixels += groups << shift;
            count &= last;
            continue;
        }
        mask = bits = 0;
        do {
            mask = (mask << depth) | ink;
            bits = (bits << depth) | (*pixels++ & ink);
            ++x;
        } while (--count && x <= last);
        x = (last + 1 - x) * depth;
        if (hercules)
            gfx_hgc_byte(offset++, mask << x, bits << x, GFX_COPY);
        else
            gfx_cga_byte(offset++, mask << x, bits << x, GFX_COPY);
        x = 0;
    }
}

int gfx_scanline(int x, int y, const unsigned char *pixels, int count)
{
    static unsigned char planes[4 * 80];
    const gfx_view_t *v = gfx_viewport();
    int groups, mask;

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

    mask = 1;
    switch (v->mode) {
    case MODE_CGA_320X200:      /* odd lines are in the second 8 KB bank */
    case MODE_CGA_640X200:
        packed_scanline((unsigned)(y >> 1) * 80 + ((y & 1) ? 8192 : 0), x, pixels, count,
                        v->mode == MODE_CGA_320X200 ? 2 : 3, 0);
        return 0;
    case MODE_HERCULES:         /* four banks, 90 bytes a line */
        packed_scanline((unsigned)(y & 3) * 8192 + (y >> 2) * 90, x, pixels, count, 3, 1);
        return 0;
    case MODE_EGA_320X200:
    case MODE_EGA_640X200:
    case MODE_EGA_640X350:
    case MODE_VGA_640X480:
        /* Eight adjacent pixels share one byte of each plane. Short edges use
         * the normal pixel path, with bit 7 stripped to avoid XOR. */
        mask = 15;
        while (count && (x & 7)) {
            gfx_pixel(x++, y, *pixels++ & mask);
            --count;
        }
        groups = count >> 3;
        if (groups) {
            gfx_ega_row((unsigned)y * (v->width >> 3) + (x >> 3), pixels, groups, planes);
            pixels += groups * 8;
            x += groups * 8;
            count &= 7;
        }
    }
    while (count--)
        gfx_pixel(x++, y, *pixels++ & mask);
    return 0;
}

/* Clip the origin before adding offsets: int is only 16 bits on target.
 * A clear mask bit skips the write even when the source colour is zero. */
int gfx_tile_draw(int x, int y, const gfx_tile_t *tile, int op)
{
    const gfx_view_t *v = gfx_viewport();
    const gfx_render_t *render = gfx_renderer();
    int row, col;

    if (!v->width || !render || !tile || op < GFX_COPY || op > GFX_XOR)
        return -1;
    if (x <= -8 || y <= -8 || x >= v->width || y >= v->height)
        return 0;
    for (row = y < 0 ? -y : 0; row < 8 && y + row < v->height; ++row) {
        if (op == GFX_COPY && !tile->mask) {
            gfx_scanline(x, y + row, tile->pixels[row], 8);
            continue;
        }
        for (col = x < 0 ? -x : 0; col < 8 && x + col < v->width; ++col)
            if (!tile->mask || (tile->mask[row] & (0x80 >> col)))
                render->pixel(v, x + col, y + row, tile->pixels[row][col], op);
    }
    return 0;
}
