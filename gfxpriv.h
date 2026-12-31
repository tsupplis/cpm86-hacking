/* Private raster interface. gfx_mode owns the viewport and selects the
 * renderer after a successful mode change. Pixel coordinates passed to a
 * direct renderer are already clipped. */
#ifndef GFXPRIV_H
#define GFXPRIV_H
typedef struct {
    int mode, width, height;
} gfx_view_t;

typedef struct {
    void (*pixel)(const gfx_view_t *, int, int, int, int);
    void (*text)(const gfx_view_t *, int, int, char *, int);
} gfx_render_t;

/* A run of visible pixels of a line: count pixels from (x, y), one step
 * along the major axis each (y if steep), and one step across whenever
 * the remainder reaches major. rise <= major, remainder < major. The run
 * ends early after room steps across, where it leaves the view. */
typedef struct {
    int x, y;
    int steep;
    int step, minor;        /* 1 or -1: along and across */
    unsigned count;
    int room;
    unsigned remainder, rise, major;
} gfx_run_t;

void gfx_run(const gfx_run_t *run, int color);
/* The block of gfx_run_plot. gfxrun.asm reads the fields by position. */
typedef struct {
    unsigned segment, offset;
    unsigned mask;          /* of the first pixel in its byte */
    unsigned value;         /* the colour, in every pixel of a packed byte */
    unsigned count, remainder, rise, turn;
    int room;
    unsigned plot, along, across;
    unsigned stride;
} gfx_span_t;

extern void gfx_run_plot(gfx_span_t *span);

/* Routine numbers of gfxrun.asm. A step backwards is the step plus one. */
enum { PLOT_BYTE, PLOT_PACKED, PLOT_PACKED_XOR, PLOT_PLANAR, PLOT_PLANAR_XOR };
enum { STEP_BYTE = 0, STEP_BIT = 2, STEP_PAIR = 4, STEP_LINEAR = 6,
       STEP_CGA = 8, STEP_HGC = 10 };

const gfx_view_t *gfx_viewport(void);
const gfx_render_t *gfx_renderer(void);
extern const gfx_render_t gfx_direct_render;
extern const gfx_render_t gfx_bios_render;
#endif
