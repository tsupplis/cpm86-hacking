#ifndef _GFX_H_
#define _GFX_H_

/*
  Licensed under the MIT license. See LICENSE file in the project root for details.
*/

#define CGA_PALETTE_CMW         0x101
#define CGA_PALETTE_GRY         0x100

#define MODE_TEXT               3
#define MODE_CGA_320X200        4
#define MODE_CGA_640X200        6
#define MODE_EGA_320X200        13      /* 0x0D: 320x200, 16 colors */
#define MODE_EGA_640X200        14      /* 0x0E: 640x200, 16 colors */
#define MODE_EGA_640X350_MONO   15      /* 0x0F: 640x350, monochrome */
#define MODE_EGA_640X350        16      /* 0x10: 640x350, 16 colors */
#define MODE_VGA_640X480_MONO   17      /* 0x11: 640x480, 2 colors */
#define MODE_VGA_640X480        18      /* 0x12: 640x480, 16 colors */
#define MODE_VGA_320X200        19      /* 0x13: 320x200, 256 colors */
#define MODE_HERCULES           127     /* 0x7F: 720x348, monochrome */

/* Non-destructive color-mode probe. The flags describe modes available
 * through the active backend. Zero does not rule out CGA or Hercules. */
#define GFX_CAP_EGA_350  1      /* 10h, 16 colors */
#define GFX_CAP_EGA_200  2      /* 0Dh and 0Eh */
#define GFX_CAP_VGA      4      /* 11h through 13h */

/* Each pixel is a palette index. An optional 8-byte mask selects the
 * visible pixels (bit 7 is the left edge). A null mask draws all 64. */
typedef struct gfx_tile {
    unsigned char pixels[8][8];
    const unsigned char *mask;
} gfx_tile_t;

#define GFX_COPY 0
#define GFX_OR   1
#define GFX_XOR  2

/* gfx_mode returns 0 when issued, -1 for an unsupported OS or mode.
 * BIOS: BDOS 22h, >=60h or non-Concurrent 41h (DOS Plus), modes 3/4/6 and
 * 0Dh..13h.
 * Hercules (MODE_HERCULES): the BIOS systems drive the card directly after
 * detection (the BIOS has no such mode); the patched Concurrent XIOS needs
 * capability bit 4. 720x348, colour bit 0 is the pixel, bit 7 requests XOR;
 * 90x43 text cells.
 * XIOS: Concurrent 31h..5Fh. Modes 3/4/6 require CGA, except
 * patched ccpm86-kernel also supports EGA/VGA. Native modes 0Dh/0Eh/10h and
 * VGA 11h/12h/13h require the matching capability bit; 0Fh is BIOS-only.
 * XIOS text: 8x8 PC ROM in CGA, BIOS-selected ROM font otherwise
 * (8x8 in 0Dh/0Eh/13h, 8x14 in 10h, 8x16 with 30 rows in 11h/12h).
 * gfx_palette_entry uses raw 6-bit EGA colors (0..63), indices 0..15, in
 * planar modes 0Dh..12h. gfx_dac_entry sets VGA DAC entries 0..255 with
 * 6-bit RGB in modes 11h..13h. In mode 13h, gfx_pixel stores the full
 * colour byte (no XOR); elsewhere colour bit 7 requests XOR.
 * See GRAPHICS.md for adapter and OS restrictions.
 */
#ifndef __STDC__
int gfx_scanline();
int gfx_color_caps();
void gfx_size();
void gfx_line();
void gfx_rect();
void gfx_fill_rect();
void gfx_circle();
void gfx_fill_circle();
int gfx_tile_draw();
int gfx_mode();
void gfx_palette();
int gfx_palette_entry();
int gfx_dac_entry();
void gfx_pixel();
void gfx_text();
#else
/* Copy count palette indices, clipped horizontally. Returns -1 for a
 * null source, negative count or inactive graphics, otherwise zero. */
int gfx_scanline(int x, int y, const unsigned char *pixels, int count);
int gfx_color_caps(void);
void gfx_size(int *width, int *height);
void gfx_line(int x0, int y0, int x1, int y1, int color);
void gfx_rect(int x0, int y0, int x1, int y1, int color);
void gfx_fill_rect(int x0, int y0, int x1, int y1, int color);
void gfx_circle(int cx, int cy, int radius, int color);
void gfx_fill_circle(int cx, int cy, int radius, int color);
int gfx_tile_draw(int x, int y, const gfx_tile_t *tile, int op);
int gfx_mode(int mode);
void gfx_palette(int palette);
int gfx_palette_entry(int index, int color);
int gfx_dac_entry(int index, int red, int green, int blue);
void gfx_pixel(int x, int y, int palette);
void gfx_text(int col, int row, char *str, int color);
#endif

#endif
