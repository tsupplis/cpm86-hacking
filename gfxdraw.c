/* Licensed under the MIT license. Raster backends for IBM PC graphics. */
#include "gfx.h"
#include "gfxpriv.h"

int gfx_bios_pixel(), gfx_bios_text(), gfx_bios_read();
int gfx_cga_byte(), gfx_hgc_byte(), gfx_ega_byte(), gfx_vga_byte();
int gfx_cga_font(), gfx_ega_font();

/* Coordinates are clipped by the caller. op is independent of colour,
 * including in mode 13h where bit 7 belongs to the palette index. */
static void direct_pixel(const gfx_view_t *view, int x, int y, int color, int op)
{
    int shift, mask, bits, offset;

    if (view->mode == MODE_VGA_320X200) {
        gfx_vga_byte((unsigned)y * 320 + x, color, op);
        return;
    }
    if (view->mode == MODE_HERCULES) {
        /* Four interleaved 8 KB banks, 90 bytes per line. */
        shift = 7 - (x & 7);
        gfx_hgc_byte((y & 3) * 8192 + (y >> 2) * 90 + (x >> 3),
                     1 << shift, (color & 1) << shift, op);
        return;
    }
    if (view->mode != MODE_CGA_320X200 && view->mode != MODE_CGA_640X200) {
        if (view->mode == MODE_VGA_640X480_MONO)
            color &= 1;
        gfx_ega_byte((unsigned)y * (view->width >> 3) +
                     (x >> 3), 128 >> (x & 7), color, op);
        return;
    }
    if (view->mode == MODE_CGA_320X200) {
        shift = (3 - (x & 3)) * 2;
        mask = 3 << shift;
        bits = (color & 3) << shift;
        offset = x >> 2;
    } else {
        shift = 7 - (x & 7);
        mask = 1 << shift;
        bits = (color & 1) << shift;
        offset = x >> 3;
    }
    offset += (y >> 1) * 80 + ((y & 1) ? 8192 : 0);
    gfx_cga_byte(offset, mask, bits, op);
}

/* Same cell coordinates as BIOS text, with an opaque black background.
 * The kernel path supports the IBM PC ROM's ASCII font (0..127): 8x8 in
 * CGA, 0Dh, 0Eh and 13h; 8x14 in 10h; 8x16 and 30 rows in 11h/12h.
 */
static void direct_text(const gfx_view_t *view, int col, int row, char *str, int color)
{
    int ch, y, x, bits, columns, rows, height, stride;
    unsigned offset;
    int cga = view->mode == MODE_CGA_320X200 || view->mode == MODE_CGA_640X200;
    int hercules = view->mode == MODE_HERCULES;

    height = view->height == 350 ? 14 : view->height == 480 ? 16 : 8;
    columns = view->width >> 3;
    rows = view->height / height;
    stride = columns;
    if (!color)
        color = 15;
    if (view->mode != MODE_VGA_320X200)
        color &= (view->mode == MODE_VGA_640X480_MONO ||
                  hercules) ? 1 : 15;
    while (row < rows && *str) {
        ch = *str++ & 255;
        if (ch == '\r') {
            col = 0;
            continue;
        }
        if (ch == '\n') {
            row++;
            continue;
        }
        if (col >= columns) {
            col = 0;
            row++;
        }
        if (row >= rows)
            break;
        if (ch >= 128)
            ch = '?';
        for (y = 0; y < height; y++) {
            if (cga || hercules) {
                bits = gfx_cga_font(ch, y);
            } else {
                bits = gfx_ega_font(ch, y, height);
            }
            if (hercules) {
                /* Byte-aligned cell: 90 cells of 8 pixels, opaque background. */
                offset = ((row * 8 + y) & 3) * 8192 +
                         ((row * 8 + y) >> 2) * 90 + col;
                gfx_hgc_byte(offset, 255, color ? bits : 0, 0);
            } else if (cga || view->mode == MODE_VGA_320X200) {
                for (x = 0; x < 8; x++)
                    direct_pixel(view, col * 8 + x, row * height + y,
                                 (bits & (128 >> x)) ? color : 0, GFX_COPY);
            } else {
                /* Planar cells are byte aligned: foreground then background. */
                offset = (unsigned)(row * height + y) * stride + col;
                gfx_ega_byte(offset, bits, color, color & 0x80 ? GFX_XOR : GFX_COPY);
                gfx_ega_byte(offset, ~bits & 255, 0, GFX_COPY);
            }
        }
        col++;
    }
}

static void bios_pixel(const gfx_view_t *view, int x, int y, int color, int op)
{
    int dest;
    if (op != GFX_COPY) {
        dest = gfx_bios_read(x, y);
        color = op == GFX_OR ? dest | color : dest ^ color;
    }
    if (view->mode != MODE_VGA_320X200) color &= 0x7f;
    gfx_bios_pixel(x, y, color);
}

static void bios_text(const gfx_view_t *view, int col, int row, char *str, int color)
{
    gfx_bios_text(col, row, str, color);
}

const gfx_render_t gfx_bios_render = { bios_pixel, bios_text };
const gfx_render_t gfx_direct_render = { direct_pixel, direct_text };
