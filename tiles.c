/* TILES -- mode 13h tile operations. The board owns the scenery; moving
 * the train restores at most two 8x8 cells rather than saving video RAM. */
#include <stdio.h>
#include "gfx.h"
#include "conio.h"

#define LEFT 32
#define RIGHT 288
#define TRACK_Y 96

static gfx_tile_t ground[2], rail, train, frame;
static const unsigned char silhouette[8] =
    { 0x00, 0x68, 0x78, 0x7e, 0xff, 0xff, 0x5a, 0x00 };
static const unsigned char outline[8] =
    { 0xff, 0x81, 0x81, 0x81, 0x81, 0x81, 0x81, 0xff };

static void make_tiles(void)
{
    int r, c;
    for (r = 0; r < 8; ++r) {
        for (c = 0; c < 8; ++c) {
            ground[0].pixels[r][c] = 1;
            ground[1].pixels[r][c] = 3;
            rail.pixels[r][c] = r == 6 ? 8 : c == 3 && r >= 5 ? 4 : 0;
            train.pixels[r][c] = r == 6 ? 0 : r == 4 ? 15 : 132;
            frame.pixels[r][c] = 15;
        }
    }
    train.mask = silhouette;
    frame.mask = outline;
}

static void scenery(int x)
{
    gfx_tile_draw(x, TRACK_Y, &ground[(x / 8) & 1], GFX_COPY);
    gfx_tile_draw(x, TRACK_Y, &rail, GFX_OR);
}

int main(void)
{
    int x, next, cell, key, selected = 0;

    make_tiles();
    if (gfx_mode(MODE_VGA_320X200) < 0) {
        puts("TILES requires VGA mode 13h.");
        return 1;
    }
    gfx_dac_entry(132, 63, 26, 4);
    gfx_text(4, 6, "Single-track railway", 15);
    gfx_text(4, 16, "A/D move   X select   Q quit", 7);
    for (cell = LEFT; cell < RIGHT; cell += 8) scenery(cell);
    x = LEFT;
    gfx_tile_draw(x, TRACK_Y, &train, GFX_COPY);
    for (;;) {
        key = getch();
        if (key == 'q' || key == 'Q' || key == 27) break;
        if (key == 'x' || key == 'X') {
            gfx_tile_draw(x, TRACK_Y, &frame, GFX_XOR);
            selected = !selected;
            continue;
        }
        next = x;
        if ((key == 'a' || key == 'A') && x > LEFT) --next;
        if ((key == 'd' || key == 'D') && x < RIGHT - 8) ++next;
        if (next == x) continue;
        cell = x & ~7;
        scenery(cell);
        if (cell != x) scenery(cell + 8);
        x = next;
        gfx_tile_draw(x, TRACK_Y, &train, GFX_COPY);
        if (selected) gfx_tile_draw(x, TRACK_Y, &frame, GFX_XOR);
    }
    gfx_mode(MODE_TEXT);
    clrscr();
    return 0;
}
