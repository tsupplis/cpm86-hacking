/* CLIP -- compare the same geometry before and after it crosses the
 * four edges of the mode 13h framebuffer. All coordinates, including
 * negative endpoints, go straight to the public drawing primitives. */
#include <stdio.h>
#include "conio.h"
#include "gfx.h"

static void shapes(int offset, int erase)
{
    int x = 26 - offset;
    int y = 22 - offset;

    gfx_fill_circle(x, 65, 20, erase ? 0 : 11);
    gfx_circle(319 - x, 135, 20, erase ? 0 : 14);
    gfx_rect(102, y - 16, 158, y + 16, erase ? 0 : 10);
    gfx_fill_rect(175, 199 - y - 16, 222, 199 - y + 16, erase ? 0 : 9);

    /* Each diagonal crosses two adjacent edges in the clipped view. */
    gfx_line(8 - offset, 54, 75, 8 - offset, erase ? 0 : 13);
    gfx_line(244, 191 + offset, 311 + offset, 145, erase ? 0 : 13);
}

int main(void)
{
    int offset = 32, key;
    if (gfx_mode(MODE_VGA_320X200) < 0) {
        puts("CLIP requires VGA mode 13h.");
        return 1;
    }
    gfx_text(8, 12, "SPACE compares    Q quits", 7);
    for (;;) {
        shapes(offset, 0);
        gfx_text(14, 10, offset ? "Clipped view" : "Inside view ", 15);
        do {
            key = getch();
        } while (key != ' ' && key != 'q' && key != 'Q' && key != 27);
        if (key != ' ') break;
        shapes(offset, 1);
        offset = offset ? 0 : 32;
    }
    gfx_mode(MODE_TEXT);
    clrscr();
    return 0;
}
