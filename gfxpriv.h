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

const gfx_view_t *gfx_viewport(void);
const gfx_render_t *gfx_renderer(void);
extern const gfx_render_t gfx_direct_render;
extern const gfx_render_t gfx_bios_render;
#endif
