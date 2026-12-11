#include <stdio.h>
#include <string.h>
#include <conio.h>
#include <gfx.h>

static int escape_count(float ca, float cb, int limit)
{
    float a = ca, b = cb, t;
    int i;

    for (i = 0; i < limit; ++i) {
        t = a * a - b * b + ca;
        b = 2 * a * b + cb;
        a = t;
        if (a * a + b * b > 4)
            break;
    }
    return i;
}

static void ascii_mandel(void)
{
    int x, y, i;

    for (y = -12; y <= 12; ++y) {
        for (x = -39; x <= 39; ++x) {
            i = escape_count(x * 0.0458, y * 0.08333, 16);
            putchar("0123456789ABCDEF "[i]);
        }
        putchar('\n');
    }
}

static int vga_mandel(void)
{
    int x, y, i, color;
    float cb;

    if (gfx_mode(MODE_VGA_640X480) < 0) {
        fprintf(stderr, "MANDEL: VGA 640x480 mode unavailable\n");
        return 1;
    }

    /* Equal steps on both axes preserve the shape. Conjugate points have
       the same escape count, so each calculation supplies two pixels. */
    for (y = 0; y < 240 && !kbhit(); ++y) {
        cb = (239.5 - y) / 200.0;
        for (x = 0; x < 640; ++x) {
            i = escape_count((x - 319.5) / 200.0 - 0.65, cb, 32);
            color = i == 32 ? 0 : 1 + i % 15;
            gfx_pixel(x, y, color);
            gfx_pixel(x, 479 - y, color);
        }
    }
    getch();
    gfx_mode(MODE_TEXT);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && (!strcmp(argv[1], "-g") || !strcmp(argv[1], "-G")))
        return vga_mandel();

    ascii_mandel();
    return 0;
}
