/* MIT license. Integer raster primitives for the active gfx viewport. */
#include "gfx.h"

static void swap(int *a, int *b)
{
    int t = *a;
    *a = *b;
    *b = t;
}

/* y is already visible. Circle endpoints may extend beyond a signed int. */
static void span(long left, long right, int y, int width, int color)
{
    int x;
    if (left < 0) left = 0;
    if (right >= width) right = width - 1;
    if (left > right) return;
    for (x = (int)left; x <= (int)right; ++x)
        gfx_pixel(x, y, color);
}

void gfx_line(int x0, int y0, int x1, int y1, int color)
{
    int w, h, steep, step, first, last, i, minor, err;
    long dx = (long)x1 - x0, dy = (long)y1 - y0;
    long major, rise, skip, position, remainder;
    unsigned long phase;

    gfx_size(&w, &h);
    if (!w || (x0 < 0 && x1 < 0) || (x0 >= w && x1 >= w) ||
        (y0 < 0 && y1 < 0) || (y0 >= h && y1 >= h)) return;
    /* The common unclipped path fits comfortably in 16-bit registers. */
    if (x0 >= 0 && x0 < w && x1 >= 0 && x1 < w &&
        y0 >= 0 && y0 < h && y1 >= 0 && y1 < h) {
        int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        int sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1;
        err = ax - ay;
        for (;;) {
            gfx_pixel(x0, y0, color);
            if (x0 == x1 && y0 == y1) return;
            i = err * 2;
            if (i > -ay) { err -= ay; x0 += sx; }
            if (i < ax) { err += ax; y0 += sy; }
        }
    }

    /* Skip directly to the first visible major-axis coordinate. Keeping the
     * rounding phase gives exactly the pixels of the unclipped Bresenham
     * line. For signed 16-bit endpoints the product plus bias fits ulong. */
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    steep = dy > dx;
    if (steep) { swap(&x0, &y0); swap(&x1, &y1); swap(&w, &h); }
    major = steep ? dy : dx;
    rise = steep ? dx : dy;
    step = x1 >= x0 ? 1 : -1;
    minor = y1 >= y0 ? 1 : -1;
    first = x0 < 0 ? 0 : (x0 >= w ? w - 1 : x0);
    last = x1 < 0 ? 0 : (x1 >= w ? w - 1 : x1);
    skip = ((long)first - x0) * step;
    phase = (unsigned long)skip * rise + (major - 1) / 2;
    position = y0 + minor * (long)(phase / major);
    remainder = phase % major;
    for (i = first;; i += step) {
        if (position >= 0 && position < h) {
            if (steep) gfx_pixel((int)position, i, color);
            else gfx_pixel(i, (int)position, color);
        }
        if (i == last) break;
        remainder += rise;
        if (remainder >= major) { remainder -= major; position += minor; }
    }
}

static void rectangle(int x0, int y0, int x1, int y1, int color, int filled)
{
    int w, h, y;
    gfx_size(&w, &h);
    if (x0 > x1) swap(&x0, &x1);
    if (y0 > y1) swap(&y0, &y1);
    if (x1 < 0 || x0 >= w) return;
    for (y = y0 < 0 ? 0 : y0; y < h && y <= y1; ++y) {
        if (filled || y == y0 || y == y1) span((long)x0, (long)x1, y, w, color);
        else {
            if (x0 >= 0) gfx_pixel(x0, y, color);
            if (x1 != x0 && x1 < w) gfx_pixel(x1, y, color);
        }
    }
}

void gfx_rect(int x0, int y0, int x1, int y1, int color)
{
    rectangle(x0, y0, x1, y1, color, 0);
}

void gfx_fill_rect(int x0, int y0, int x1, int y1, int color)
{
    rectangle(x0, y0, x1, y1, color, 1);
}

/* Find the last pixel inside x*x + dy*dy <= r*r. Binary search costs
 * at most 15 iterations even for a circle mostly outside the viewport. */
static long extent(long r, long dy)
{
    long lo = 0, hi = r, mid, limit;
    if (dy > r) return -1;
    limit = (r - dy) * (r + dy);
    while (lo < hi) {
        mid = (lo + hi + 1) / 2;
        if (mid * mid <= limit) lo = mid;
        else hi = mid - 1;
    }
    return lo;
}

static void circle(int cx, int cy, int r, int color, int filled)
{
    int w, h, y;
    long dy, edge, inner, first = (long)cy - r, last = (long)cy + r;
    gfx_size(&w, &h);
    if (r < 0 || (long)cx + r < 0 || (long)cx - r >= w) return;
    if (first < 0) first = 0;
    if (last >= h) last = h - 1;
    if (first > last) return;
    for (y = (int)first; y <= (int)last; ++y) {
        dy = (long)y - cy;
        if (dy < 0) dy = -dy;
        edge = extent((long)r, dy);
        /* Outline pixels have at least one axial neighbour outside the disk.
         * Emit disjoint spans so XOR touches each boundary pixel once. */
        inner = filled ? -1 : extent((long)r, dy + 1);
        if (inner >= edge) inner = edge - 1;
        if (inner < 0) span(cx - edge, cx + edge, y, w, color);
        else {
            span(cx - edge, cx - inner - 1, y, w, color);
            span(cx + inner + 1, cx + edge, y, w, color);
        }
    }
}

void gfx_circle(int cx, int cy, int radius, int color)
{
    circle(cx, cy, radius, color, 0);
}

void gfx_fill_circle(int cx, int cy, int radius, int color)
{
    circle(cx, cy, radius, color, 1);
}
