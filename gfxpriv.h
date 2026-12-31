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
const gfx_view_t *gfx_viewport(void);
const gfx_render_t *gfx_renderer(void);
extern const gfx_render_t gfx_direct_render;
extern const gfx_render_t gfx_bios_render;
#endif
