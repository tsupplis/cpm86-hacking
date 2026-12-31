/* MIT license. Integer raster primitives for the active gfx viewport. */
#include "gfx.h"
#include "gfxpriv.h"

static void swap(int *a, int *b)
{
    int t = *a;
    *a = *b;
    *b = t;
}

/* y is already visible. Circle endpoints may extend beyond a signed int. */
static void span(long left, long right, int y, int width, int color)
{
    gfx_run_t run;

    if (left < 0) left = 0;
    if (right >= width) right = width - 1;
    if (left > right) return;
    run.x = (int)left;
    run.y = y;
    run.steep = 0;
    run.step = run.minor = 1;
    run.count = (unsigned)(right - left) + 1;
    run.room = 0;
    run.remainder = run.rise = 0;
    run.major = 1;
    gfx_run(&run, color);
}

/* The common line inside the view fits in 16-bit registers. */
static void line_inside(int x0, int y0, int x1, int y1, int color)
{
    int dx = x1 - x0, dy = y1 - y0;
    int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    gfx_run_t run;

    run.x = x0;
    run.y = y0;
    run.steep = ay > ax;
    run.step = (run.steep ? dy : dx) < 0 ? -1 : 1;
    run.minor = (run.steep ? dx : dy) < 0 ? -1 : 1;
    run.major = run.steep ? ay : ax;
    run.rise = run.steep ? ax : ay;
    run.count = run.major + 1;
    if (!run.major) run.major = 1;      /* a single point */
    run.remainder = (run.major - 1) >> 1;
    run.room = run.rise;                /* it never leaves */
    gfx_run(&run, color);
}

void gfx_line(int x0, int y0, int x1, int y1, int color)
{
    int w, h, steep, first, last;
    long dx, dy, major, rise, position, remainder;
    unsigned long phase;
    gfx_run_t run;

    gfx_size(&w, &h);
    if (!w || (x0 < 0 && x1 < 0) || (x0 >= w && x1 >= w) ||
        (y0 < 0 && y1 < 0) || (y0 >= h && y1 >= h)) return;
    if (x0 >= 0 && x0 < w && x1 >= 0 && x1 < w &&
        y0 >= 0 && y0 < h && y1 >= 0 && y1 < h) {
        line_inside(x0, y0, x1, y1, color);
        return;
    }

    dx = (long)x1 - x0;
    dy = (long)y1 - y0;
    /* Skip directly to the first visible major-axis coordinate. Keeping the
     * rounding phase gives exactly the pixels of the unclipped Bresenham
     * line. For signed 16-bit endpoints the product plus bias fits ulong. */
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    steep = dy > dx;
    if (steep) { swap(&x0, &y0); swap(&x1, &y1); swap(&w, &h); }
    major = steep ? dy : dx;
    rise = steep ? dx : dy;
    if (!major) major = 1;      /* a single point */
    run.step = x1 >= x0 ? 1 : -1;
    run.minor = y1 >= y0 ? 1 : -1;
    first = x0 < 0 ? 0 : (x0 >= w ? w - 1 : x0);
    last = x1 < 0 ? 0 : (x1 >= w ? w - 1 : x1);
    position = y0;
    remainder = (major - 1) >> 1;
    if (first != x0) {          /* only a clipped start costs a division */
        phase = (unsigned long)(((long)first - x0) * run.step) * rise + remainder;
        position += run.minor * (long)(phase / major);
        remainder = phase % major;
    }
    run.count = (last - first) * run.step + 1;
    /* Walk to where the line enters the view across the minor axis. */
    while (position < 0 || position >= h) {
        if (!--run.count) return;
        first += run.step;
        remainder += rise;
        if (remainder >= major) { remainder -= major; position += run.minor; }
    }
    run.room = run.minor > 0 ? h - 1 - (int)position : (int)position;
    run.steep = steep;
    run.x = steep ? (int)position : first;
    run.y = steep ? first : (int)position;
    run.remainder = (unsigned)remainder;
    run.rise = (unsigned)rise;
    run.major = (unsigned)major;
    gfx_run(&run, color);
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
