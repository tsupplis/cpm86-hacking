/*
 * Licensed under the MIT license. See LICENSE in the project root.
 * IBM PC graphics: BIOS on BDOS 22h, >= 60h and non-Concurrent BDOS 41h
 * (DOS Plus); console escape modes on Concurrent BDOS 31h..5Fh.
 */
#include <stdio.h>
#include <regs.h>
#include <conio.h>
#include <util.h>
#include <gfx.h>
#include "gfxpriv.h"

int gfx_bios_mode(), gfx_bios_palette(), gfx_bios_pixel();
int gfx_cga_clear(), gfx_cga_palette();
int gfx_ega_caps(), gfx_ega_clear();
int gfx_hgc_detect(), gfx_hgc_graphics(), gfx_hgc_text();
int gfx_hgc_clear();
int gfx_vga_clear(), gfx_vga_dac();
int gfx_bios_palette_entry(), gfx_bios_dac();

#define BACKEND_BIOS    1
#define BACKEND_KERNEL  2

static int backend = 0;
static int hgc_direct = 0;      /* Hercules driven by the program itself */
static gfx_view_t view = { MODE_TEXT, 0, 0 };
static const gfx_render_t *render;
static int palette_reg = 0;

/* Native XIOS capability bits returned by the selector-30 probe. */
#define CAP_HERCULES    16

static int is_cga(mode)
    int mode;
{
    return mode == MODE_CGA_320X200 || mode == MODE_CGA_640X200;
}

static int is_hgc(mode)
    int mode;
{
    return mode == MODE_HERCULES;
}

/* Enhanced modes reached through the patched XIOS. 0Fh stays BIOS-only. */
static int native_cap(mode)
    int mode;
{
    switch (mode) {
    case MODE_EGA_640X350:
        return GFX_CAP_EGA_350;
    case MODE_EGA_320X200:
    case MODE_EGA_640X200:
        return GFX_CAP_EGA_200;
    case MODE_VGA_640X480_MONO:
    case MODE_VGA_640X480:
    case MODE_VGA_320X200:
        return GFX_CAP_VGA;
    case MODE_HERCULES:
        return CAP_HERCULES;
    }
    return 0;
}

static int mode_width(mode)
    int mode;
{
    if (mode == MODE_HERCULES)
        return 720;
    return mode == MODE_CGA_320X200 || mode == MODE_EGA_320X200 ||
           mode == MODE_VGA_320X200 ? 320 : 640;
}

static int mode_height(mode)
    int mode;
{
    if (mode == MODE_HERCULES)
        return 348;
    if (mode == MODE_EGA_640X350 || mode == MODE_EGA_640X350_MONO)
        return 350;
    if (mode == MODE_VGA_640X480 || mode == MODE_VGA_640X480_MONO)
        return 480;
    return 200;
}

/* Shared read-only state for optional raster modules. */
const gfx_view_t *gfx_viewport(void)
{
    return &view;
}

/* A zero-sized viewport also covers startup before the first mode set. */
void gfx_size(int *width, int *height)
{
    *width = view.width;
    *height = view.height;
}

static int select_backend()
{
    int version = osver();
    int concurrent = ostype() & OSTYPE_MULTIUSER;

    if (version == 0x22 || version >= 0x60 ||
        (version == 0x41 && !concurrent))
        return BACKEND_BIOS;
    if (version >= 0x31 && concurrent)
        return BACKEND_KERNEL;
    return 0;
}

/* Preserve direct CGA palette writes for existing kernels. The function-30
 * escape back door is accepted by the enhanced XIOS; older XIOS versions
 * consume the complete packet and reject the call without printing it.
 * Use this extension on the Concurrent 3.1 and 4.1 XIOS.
 */
static int enhanced_xios_version()
{
    int version = osver();
    return (version == 0x31 || version == 0x41) &&
           (ostype() & OSTYPE_MULTIUSER);
}

/* INT 10h is only available to BIOS clients. The display combination
 * identifies the active adapter, while the EGA configuration call also
 * distinguishes 64 KB cards from those able to drive 350-line color. */
static int bios_color_caps(void)
{
    union REGS r;

    r.x.ax = 0x1a00;
    r.x.bx = 0;
    int86(0x10, &r, &r);
    if (r.h.al == 0x1a) {
        if (r.h.bl == 7 || r.h.bl == 8)
            return GFX_CAP_VGA | GFX_CAP_EGA_200 | GFX_CAP_EGA_350;
        if (r.h.bl != 4)
            return 0;
    }
    r.x.ax = 0x1200;
    r.x.bx = 0xff10;
    int86(0x10, &r, &r);
    if (r.h.bh != 0 || r.h.bl > 3)
        return 0;
    return GFX_CAP_EGA_200 | (r.h.bl ? GFX_CAP_EGA_350 : 0);
}

/* Query before entering graphics. Keep the viewport, status line and
 * console ownership untouched, including on unsupported XIOS releases. */
int gfx_color_caps(void)
{
    int selected = select_backend();

    if (selected == BACKEND_BIOS)
        return bios_color_caps();
    if (selected == BACKEND_KERNEL && enhanced_xios_version())
        return gfx_ega_caps() & (GFX_CAP_EGA_350 | GFX_CAP_EGA_200 | GFX_CAP_VGA);
    return 0;
}

static void kernel_palette(value)
    int value;
{
    int i;
    static unsigned char request[8] = { 30, 0, 0, 0, 0, 2, 0, 0 };

    gfx_cga_palette(value);
    if (!enhanced_xios_version())
        return;
    request[4] = value;
    cputc((char)27);
    cputc((char)'!');
    for (i = 0; i < 8; i++)
        cputc((char)request[i]);
}

/* Hercules text restore. ESC a cannot do it: the Hercules XIOS accepts only
 * native text modes 09h and 01h, and no ESC a parameter maps to either. Use
 * the function-30 back door with CH=0 (set mode). CL must be 01h, not 09h:
 * the packet goes through BDOS console output, which expands a TAB (09h).
 */
static void kernel_hgc_text()
{
    int i;
    static unsigned char request[8] = { 30, 0, 0, 0, 1, 0, 0, 0 };

    cputc((char)27);
    cputc((char)'!');
    for (i = 0; i < 8; i++)
        cputc((char)request[i]);
}

/* No display changes on unsupported requests. Escape output itself has
 * no acknowledgement: success means the mode request was issued.
 */
int gfx_mode(mode)
    int mode;
{
    int selected = select_backend();
    int cap = native_cap(mode);
    int native = selected == BACKEND_KERNEL && cap && enhanced_xios_version();
    /* CP/M-86 has no Hercules mode in its BIOS: program the card directly. */
    int direct = is_hgc(mode) && selected == BACKEND_BIOS && gfx_hgc_detect();

    if (!selected)
        return -1;
    if (native && !(gfx_ega_caps() & cap))
        return -1;
    if (mode != MODE_TEXT && !is_cga(mode) && !native && !direct &&
        !(selected == BACKEND_BIOS && mode >= MODE_EGA_320X200 &&
          mode <= MODE_VGA_320X200))
        return -1;
    if (mode != MODE_TEXT)
        statline(STATLINE_OFF);
    if (selected == BACKEND_BIOS) {
        if (direct)
            gfx_hgc_graphics();
        else if (hgc_direct)
            gfx_hgc_text();
        if (!direct && !(hgc_direct && mode == MODE_TEXT))
            gfx_bios_mode(mode);
    } else {
        if (mode == MODE_TEXT && is_hgc(view.mode)) {
            kernel_hgc_text();
        } else {
            cputc((char)27);
            cputc((char)'a');
            cputc((char)mode);
        }
        if (mode == MODE_VGA_320X200) {
            gfx_vga_clear();
        } else if (is_hgc(mode)) {
            /* The kernel redraws the status line into B000:0F00, inside the
             * graphics page. Turn it off again, then clear the page.
             */
            statline(STATLINE_OFF);
            gfx_hgc_clear();
        } else if (native) {
            /* Words per plane: 40 or 80 bytes per line. */
            gfx_ega_clear((unsigned)(mode_width(mode) >> 3) *
                          mode_height(mode) / 2);
        } else if (mode != MODE_TEXT) {
            gfx_cga_clear();
            palette_reg = mode == MODE_CGA_320X200 ? 0x30 : 0x0f;
            kernel_palette(palette_reg);
        }
    }
    if (mode == MODE_TEXT && view.mode != MODE_TEXT)
        statline(STATLINE_ON);
    hgc_direct = direct;
    backend = direct ? BACKEND_KERNEL : selected;
    render = backend == BACKEND_KERNEL ? &gfx_direct_render : &gfx_bios_render;
    view.mode = mode;
    view.width = mode == MODE_TEXT ? 0 : mode_width(mode);
    view.height = mode == MODE_TEXT ? 0 : mode_height(mode);
    return 0;
}

void gfx_palette(palette)
    int palette;
{
    int operation;

    if (backend == BACKEND_BIOS) {
        gfx_bios_palette(palette);
    } else if (backend == BACKEND_KERNEL && is_cga(view.mode)) {
        operation = (palette >> 8) & 255;
        if (operation == 1)
            palette_reg = (palette_reg & ~0x20) | ((palette & 1) << 5);
        else if (operation == 0)
            palette_reg = (palette_reg & ~0x1f) | (palette & 0x1f);
        else
            return;
        kernel_palette(palette_reg);
    }
}

/* Raw six-bit EGA color: bits 0..2 are primary B/G/R, bits 3..5
 * are their secondary components. Kept separate from CGA palette selection.
 * Planar modes 0Dh..12h only; mode 13h uses gfx_dac_entry.
 */
int gfx_palette_entry(index, color)
    int index, color;
{
    int i;
    unsigned char request[8];

    if (index < 0 || index > 15 || color < 0 || color > 63)
        return -1;
    if (view.mode < MODE_EGA_320X200 || view.mode > MODE_VGA_640X480)
        return -1;
    if (backend == BACKEND_BIOS) {
        gfx_bios_palette_entry(index, color);
        return 0;
    }
    if (backend != BACKEND_KERNEL || view.mode == MODE_EGA_640X350_MONO)
        return -1;
    for (i = 0; i < 8; i++)
        request[i] = 0;
    request[0] = 30;
    request[4] = index;
    request[5] = 3;
    request[7] = color;
    /* BDOS 2 expands 09h in either the index or the color. This packet
     * only contains bytes below 40h, safe for direct BDOS 6 output.
     * Leave the application's conout_direct setting unchanged. */
    bdos(6, 27);
    bdos(6, '!');
    for (i = 0; i < 8; i++)
        bdos(6, request[i]);
    return 0;
}

/* VGA DAC entry 0..255 with 6-bit red/green/blue (0..63). VGA modes
 * 11h..13h only. XIOS: direct DAC ports while this program owns graphics.
 */
int gfx_dac_entry(index, red, green, blue)
    int index, red, green, blue;
{
    if (index < 0 || index > 255 || red < 0 || red > 63 ||
        green < 0 || green > 63 || blue < 0 || blue > 63)
        return -1;
    if (view.mode < MODE_VGA_640X480_MONO ||
        view.mode > MODE_VGA_320X200)
        return -1;
    if (backend == BACKEND_BIOS)
        gfx_bios_dac(index, red, green, blue);
    else if (backend == BACKEND_KERNEL)
        gfx_vga_dac(index, red, green, blue);
    else
        return -1;
    return 0;
}

void gfx_pixel(x, y, color)
    int x, y, color;
{
    if (backend == BACKEND_BIOS) {
        gfx_bios_pixel(x, y, color);
        return;
    }
    if (backend != BACKEND_KERNEL || view.mode == MODE_TEXT ||
        x < 0 || y < 0)
        return;
    if (x >= view.width || y >= view.height)
        return;
    render->pixel(&view, x, y, color, view.mode != MODE_VGA_320X200 &&
                 (color & 0x80) ? GFX_XOR : GFX_COPY);
}

/* Clip the origin before adding offsets: int is only 16 bits on target.
 * A clear mask bit skips the write even when the source colour is zero. */
int gfx_tile_draw(int x, int y, const gfx_tile_t *tile, int op)
{
    int width, height, row, col, color;

    if (!backend || view.mode == MODE_TEXT || !tile ||
        op < GFX_COPY || op > GFX_XOR)
        return -1;
    width = view.width;
    height = view.height;
    if (x <= -8 || y <= -8 || x >= width || y >= height)
        return 0;
    for (row = y < 0 ? -y : 0; row < 8 && y + row < height; ++row) {
        for (col = x < 0 ? -x : 0; col < 8 && x + col < width; ++col) {
            if (tile->mask && !(tile->mask[row] & (0x80 >> col)))
                continue;
            color = tile->pixels[row][col];
            render->pixel(&view, x + col, y + row, color, op);
        }
    }
    return 0;
}

void gfx_text(int col, int row, char *str, int color)
{
    if (col < 0 || row < 0) return;
    if (render && (backend == BACKEND_BIOS || view.mode != MODE_TEXT))
        render->text(&view, col, row, str, color);
}
