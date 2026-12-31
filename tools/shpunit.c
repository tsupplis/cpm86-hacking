/* Host regression: compare clipped output with independently rasterized lines.
 * Count every write so repeated corners and XOR cancellation are visible. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gfx.h"
#include "gfxpriv.h"

#define W 19
#define H 13
static unsigned char actual[H][W], expected[H][W];
static int active = 1;

void gfx_size(int *w, int *h) { *w = active ? W : 0; *h = active ? H : 0; }
/* A mode without a known page: gfx_run must draw through gfx_pixel. */
const gfx_view_t *gfx_viewport(void)
{
    static gfx_view_t view = { MODE_TEXT, W, H };
    return &view;
}
void gfx_run_plot(gfx_span_t *span) { (void)span; abort(); }
void gfx_pixel(int x, int y, int c)
{
    assert(active && x >= 0 && x < W && y >= 0 && y < H && c == 129);
    ++actual[y][x];
}

static void line(int x, int y, int a, int b)
{
    int dx = abs(a-x), dy = abs(b-y), err = dx-dy;
    int sx = a < x ? -1 : 1, sy = b < y ? -1 : 1;
    memset(actual, 0, sizeof actual);
    memset(expected, 0, sizeof expected);
    gfx_line(x,y,a,b,129);
    for (;;) {
        int twice = 2*err;
        if (x >= 0 && x < W && y >= 0 && y < H) ++expected[y][x];
        if (x == a && y == b) break;
        if (twice > -dy) { err -= dy; x += sx; }
        if (twice < dx) { err += dx; y += sy; }
    }
    assert(!memcmp(expected, actual, sizeof actual));
}

int main(void)
{
    int x,y,i,j;
    for (x = -8; x <= W+8; x += 3)
        for (y = -9; y <= H+9; y += 3)
            for (i = -7; i <= W+7; i += 4)
                for (j = -8; j <= H+8; j += 4)
                    line(x,y,i,j);
    line(-32768,-32768,32767,32767);
    line(32767,32767,-32768,-32768);
    line(32767,4,-32768,5);
    memset(actual, 0, sizeof actual);
    gfx_fill_circle(-32768,0,32767,129);
    gfx_circle(7,7,-1,129);
    gfx_rect(-32768,-32768,32767,32767,129);
    gfx_circle(0,0,0,129);
    gfx_fill_circle(32767,0,32767,129);
    for (y=0; y<H; ++y)
        for (x=0; x<W; ++x)
            assert(actual[y][x] == (x>0 || y==0) + (x==0 && y==0));
    active = 0;
    gfx_rect(0,0,1,1,129);
    gfx_fill_rect(0,0,1,1,129);
    gfx_circle(0,0,1,129);
    gfx_fill_circle(0,0,1,129);
    gfx_line(-1,-1,1,1,129);
    puts("PASS shapes: clipping, line phase, extreme coordinates and text mode");
    return 0;
}
