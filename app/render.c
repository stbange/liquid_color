#include "studio.h"
#include <SDL3/SDL_opengl.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GL_FUNCTIONS(X)                                                                                \
    X(void, ActiveTexture, (GLenum))                                                                   \
    X(void, BindTexture, (GLenum, GLuint))                                                             \
    X(void, GenTextures, (GLsizei, GLuint *))                                                          \
    X(void, DeleteTextures, (GLsizei, const GLuint *))                                                 \
    X(void, TexParameteri, (GLenum, GLenum, GLint))                                                    \
    X(void, TexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *)) \
    X(void, TexSubImage2D,                                                                             \
      (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *))                   \
    X(GLuint, CreateShader, (GLenum))                                                                  \
    X(void, ShaderSource, (GLuint, GLsizei, const GLchar *const *, const GLint *))                     \
    X(void, CompileShader, (GLuint)) X(void, GetShaderiv, (GLuint, GLenum, GLint *)) X(                \
        void, GetShaderInfoLog,                                                                        \
        (GLuint, GLsizei, GLsizei *, GLchar *)) X(GLuint, CreateProgram, (void)) X(void, AttachShader, \
                                                                                   (GLuint, GLuint))   \
        X(void, LinkProgram, (GLuint)) X(void, GetProgramiv, (GLuint, GLenum, GLint *)) X(             \
            void, DeleteShader, (GLuint)) X(void, DeleteProgram, (GLuint))                             \
            X(void, UseProgram, (GLuint)) X(GLint, GetUniformLocation, (GLuint, const GLchar *)) X(    \
                GLint, GetAttribLocation,                                                              \
                (GLuint, const GLchar *)) X(void, Uniform1i, (GLint, GLint))                           \
                X(void, Uniform1f, (GLint, GLfloat)) X(void, Uniform2f, (GLint, GLfloat, GLfloat)) X(  \
                    void,                                                                              \
                    Uniform4f, (GLint, GLfloat, GLfloat, GLfloat, GLfloat))                            \
                    X(void, GenBuffers, (GLsizei, GLuint *)) X(void, BindBuffer, (GLenum, GLuint))     \
                        X(void, BufferData, (GLenum, GLsizeiptr, const void *, GLenum)) X(             \
                            void,                                                                      \
                            DeleteBuffers,                                                             \
                            (GLsizei, const GLuint *)) X(void, GenVertexArrays, (GLsizei, GLuint *))   \
                            X(void, BindVertexArray, (GLuint)) X(                                      \
                                void,                                                                  \
                                DeleteVertexArrays,                                                    \
                                (GLsizei, const GLuint *)) X(void, EnableVertexAttribArray, (GLuint))  \
                                X(void, VertexAttribPointer,                                           \
                                  (GLuint, GLint, GLenum, GLboolean, GLsizei,                          \
                                   const void *)) X(void, Viewport, (GLint, GLint, GLsizei, GLsizei))  \
                                    X(void, Scissor, (GLint, GLint, GLsizei, GLsizei))                 \
                                        X(void, Enable, (GLenum)) X(void, Disable, (GLenum)) X(        \
                                            void,                                                      \
                                            BlendFuncSeparate, (GLenum, GLenum, GLenum, GLenum))       \
                                            X(void, ClearColor, (GLfloat, GLfloat, GLfloat, GLfloat))  \
                                                X(void, Clear, (GLbitfield)) X(                        \
                                                    void, DrawElements,                                \
                                                    (GLenum, GLsizei, GLenum, const void *))           \
                                                    X(void, GenFramebuffers, (GLsizei, GLuint *))      \
                                                        X(void, BindFramebuffer, (GLenum, GLuint))     \
                                                            X(void, FramebufferTexture2D,              \
                                                              (GLenum, GLenum, GLenum, GLuint, GLint)) \
                                                                X(GLenum, CheckFramebufferStatus,      \
                                                                  (GLenum))                            \
                                                                    X(void, ReadPixels,                \
                                                                      (GLint, GLint, GLsizei, GLsizei, \
                                                                       GLenum, GLenum, void *))        \
                                                                        X(void, DeleteFramebuffers,    \
                                                                          (GLsizei, const GLuint *))
#define GL_PTR(ret, n, args) static ret(APIENTRY *lcgl##n) args;
GL_FUNCTIONS(GL_PTR)
typedef struct {
    float xy[2], uv[2];
    unsigned char color[4];
} Vertex;
enum { SURFACE_GRID = 80, SURFACE_ROW = SURFACE_GRID + 1 };
typedef struct {
    Vertex vertices[SURFACE_ROW * SURFACE_ROW];
    unsigned short indices[6 * SURFACE_GRID * SURFACE_GRID];
    double camera[8];
} SurfaceMesh;
struct LcRenderer {
    SurfaceMesh *inspection;
    GLuint program, vao, vbo, ebo, font, sheet, grain, flakes, film;
    bool wash_map, film_map;
    GLint viewport, image, mode, page, light, object, physical, tooth, ground;
    int w, h;
    unsigned char *upload;
    size_t upload_size;
    struct nk_font_atlas atlas;
    struct nk_draw_null_texture null;
    struct nk_buffer cmds;
    int paper;
    unsigned pack_revision;
    const LcCatalog *pack;
};
static GLuint texture(int w, int h, const void *pixels, bool repeat) {
    GLuint t = 0;
    lcglGenTextures(1, &t);
    lcglBindTexture(GL_TEXTURE_2D, t);
    lcglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    lcglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    lcglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    lcglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    lcglTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    return t;
}
static GLuint shader(Studio *a, const char *file, GLenum kind) {
    char path[1250];
    snprintf(path, sizeof path, "%sassets/shaders/%s", a->root, file);
    LcBytes b = {0};
    if (!lc_read_file(path, 65536, &b))
        return 0;
#ifdef __EMSCRIPTEN__
    const char *prefix = "#version 300 es\nprecision highp float;\n";
#else
    const char *prefix = "#version 150\n";
#endif
    const char *sources[] = {prefix, (char *)b.data};
    GLuint id = lcglCreateShader(kind);
    lcglShaderSource(id, 2, sources, NULL);
    lcglCompileShader(id);
    lc_free_bytes(&b);
    GLint ok = 0;
    lcglGetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512];
        lcglGetShaderInfoLog(id, sizeof log, NULL, log);
        SDL_Log("%s: %s", file, log);
        lcglDeleteShader(id);
        return 0;
    }
    return id;
}
static void attr(GLuint prog, const char *name, int n, GLenum type, size_t offset) {
    GLuint loc = (GLuint)lcglGetAttribLocation(prog, name);
    lcglEnableVertexAttribArray(loc);
    lcglVertexAttribPointer(loc, n, type, type == GL_UNSIGNED_BYTE, sizeof(Vertex),
                            (const void *)offset);
}
static bool load_grain(Studio *a) {
    LcRenderer *r = a->renderer;
    int i = lc_find_preset(a->pack, LC_PAPER, a->sheet.settings.ids[2]);
    const LcPreset *p = i >= 0 ? &a->pack->presets[2][i] : NULL;
    lcglActiveTexture(GL_TEXTURE1);
    if (r->grain)
        lcglDeleteTextures(1, &r->grain);
    if (a->sheet.settings.has_relief || (p && p->has_tile)) {
        const unsigned char *relief = a->sheet.settings.has_relief ? a->sheet.settings.relief : p->tile;
        unsigned char tile[64 * 4];
        for (int j = 0; j < 64; j++) {
            memset(tile + j * 4, relief[j], 3);
            tile[j * 4 + 3] = 255;
        }
        r->grain = texture(8, 8, tile, true);
    } else {
        char path[1200];
        snprintf(path, sizeof path, "%sassets/papers/cotton.png", a->root);
        SDL_Surface *src = SDL_LoadPNG(path);
        if (!src)
            return false;
        SDL_Surface *image = SDL_ConvertSurface(src, SDL_PIXELFORMAT_RGBA32);
        SDL_DestroySurface(src);
        if (!image)
            return false;
        r->grain = texture(image->w, image->h, image->pixels, true);
        SDL_DestroySurface(image);
    }
    lcglActiveTexture(GL_TEXTURE0);
    r->paper = i;
    r->pack = a->pack;
    r->pack_revision = a->pack_revision;
    return true;
}
bool lc_render_init(Studio *a) {
#define GET_GL(ret, n, args)                                                                           \
    lcgl##n = (ret(APIENTRY *) args)SDL_GL_GetProcAddress("gl" #n);                                    \
    if (!lcgl##n) {                                                                                    \
        SDL_Log("Missing GL function %s", #n);                                                         \
        return false;                                                                                  \
    }
    GL_FUNCTIONS(GET_GL)
    LcRenderer *r = a->renderer = calloc(1, sizeof *r);
    if (!r)
        return false;
    GLuint v = shader(a, "studio.vert", GL_VERTEX_SHADER),
           f = shader(a, "studio.frag", GL_FRAGMENT_SHADER);
    if (!v || !f)
        return false;
    r->program = lcglCreateProgram();
    lcglAttachShader(r->program, v);
    lcglAttachShader(r->program, f);
    lcglLinkProgram(r->program);
    lcglDeleteShader(v);
    lcglDeleteShader(f);
    GLint ok = 0;
    lcglGetProgramiv(r->program, GL_LINK_STATUS, &ok);
    if (!ok)
        return false;
    lcglUseProgram(r->program);
#define UNIFORM(field, key) r->field = lcglGetUniformLocation(r->program, key)
    UNIFORM(viewport, "viewport");
    UNIFORM(image, "image");
    UNIFORM(mode, "mode");
    UNIFORM(page, "page");
    UNIFORM(light, "light");
    UNIFORM(object, "object");
    UNIFORM(physical, "sheetMM");
    UNIFORM(tooth, "tooth");
    UNIFORM(ground, "groundColor");
    lcglUniform1i(r->image, 0);
    lcglUniform1i(lcglGetUniformLocation(r->program, "grain"), 1);
    lcglUniform1i(lcglGetUniformLocation(r->program, "flakeMap"), 2);
    lcglUniform1i(lcglGetUniformLocation(r->program, "filmMap"), 3);
    lcglGenVertexArrays(1, &r->vao);
    lcglBindVertexArray(r->vao);
    lcglGenBuffers(1, &r->vbo);
    lcglBindBuffer(GL_ARRAY_BUFFER, r->vbo);
    lcglGenBuffers(1, &r->ebo);
    lcglBindBuffer(GL_ELEMENT_ARRAY_BUFFER, r->ebo);
    attr(r->program, "Position", 2, GL_FLOAT, offsetof(Vertex, xy));
    attr(r->program, "TexCoord", 2, GL_FLOAT, offsetof(Vertex, uv));
    attr(r->program, "Color", 4, GL_UNSIGNED_BYTE, offsetof(Vertex, color));
    char path[1200];
    nk_font_atlas_init_default(&r->atlas);
    nk_font_atlas_begin(&r->atlas);
    snprintf(path, sizeof path, "%sassets/fonts/DM-Sans.ttf", a->root);
    a->body = nk_font_atlas_add_from_file(&r->atlas, path, 16, NULL);
    a->small = nk_font_atlas_add_from_file(&r->atlas, path, 13, NULL);
    snprintf(path, sizeof path, "%sassets/fonts/Instrument-Serif.ttf", a->root);
    a->title = nk_font_atlas_add_from_file(&r->atlas, path, 34, NULL);
    if (!a->body || !a->small || !a->title)
        return false;
    int w = 0, h = 0;
    const void *atlas = nk_font_atlas_bake(&r->atlas, &w, &h, NK_FONT_ATLAS_RGBA32);
    if (!atlas)
        return false;
    r->font = texture(w, h, atlas, false);
    nk_font_atlas_end(&r->atlas, nk_handle_id((int)r->font), &r->null);
    nk_init_default(&a->nk, &a->body->handle);
    nk_buffer_init_default(&r->cmds);
    unsigned char clear[4] = {0};
    r->film = texture(1, 1, clear, false);
    r->flakes = texture(1, 1, clear, false);
    lcglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    lcglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    r->sheet = texture(1, 1, NULL, false);
    lc_full_dirty(&a->sheet);
    return load_grain(a);
}
int lc_sheet_texture(const Studio *a) {
    return (int)a->renderer->sheet;
}
static void upload(Studio *a) {
    LcRenderer *r = a->renderer;
    LcSheet *s = &a->sheet;
    if (r->pack_revision != a->pack_revision || r->pack != a->pack ||
        r->paper != lc_find_preset(a->pack, 2, s->settings.ids[2]))
        load_grain(a);
    lcglActiveTexture(GL_TEXTURE0);
    lcglBindTexture(GL_TEXTURE_2D, r->sheet);
    bool resized = r->w != s->w || r->h != s->h;
    bool has_flakes = s->wash && s->tools.flake_supplied > 0;
    bool has_film = s->film.count || s->oil.count || s->beads.count || s->settings.v[LC_WEAVE_MM] > 0;
    GLuint textures[] = {r->flakes, r->film};
    bool needed[] = {has_flakes, has_film};
    bool old[] = {r->wash_map, r->film_map};
    for (int k = 0; k < 2; k++)
        if (old[k] != needed[k] || (resized && needed[k])) {
            unsigned char blank[4] = {0};
            lcglActiveTexture(GL_TEXTURE2 + k);
            lcglBindTexture(GL_TEXTURE_2D, textures[k]);
            lcglTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, needed[k] ? s->w : 1, needed[k] ? s->h : 1, 0,
                           GL_RGBA, GL_UNSIGNED_BYTE, needed[k] ? NULL : blank);
            lcglActiveTexture(GL_TEXTURE0);
            lc_full_dirty(s);
        }
    r->wash_map = has_flakes;
    r->film_map = has_film;
    if (resized) {
        lcglTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, s->w, s->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        r->w = s->w;
        r->h = s->h;
        lc_full_dirty(s);
    }
    LcRect d = s->dirty;
    if (lc_rect_empty(d))
        return;
    int w = d.x1 - d.x0, h = d.y1 - d.y0;
    size_t bytes = (size_t)w * h * 4;
    if (r->upload_size < bytes) {
        void *grown = realloc(r->upload, bytes);
        if (!grown)
            return;
        r->upload = grown;
        r->upload_size = bytes;
    }
    unsigned char *p = r->upload;
    for (int y = d.y0; y < d.y1; y++)
        for (int x = d.x0; x < d.x1; x++, p += 4)
            lc_ink_pixel(s, x, y, p);
    lcglTexSubImage2D(GL_TEXTURE_2D, 0, d.x0, d.y0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, r->upload);
    for (int k = 0; k < 2; k++)
        if (needed[k]) {
            p = r->upload;
            for (int y = d.y0; y < d.y1; y++)
                for (int x = d.x0; x < d.x1; x++, p += 4) {
                    if (k == 0)
                        lc_flake_pixel(s, y * s->w + x, p);
                    else
                        lc_surface_pixel(s, y * s->w + x, p);
                }
            lcglActiveTexture(GL_TEXTURE2 + k);
            lcglBindTexture(GL_TEXTURE_2D, textures[k]);
            lcglTexSubImage2D(GL_TEXTURE_2D, 0, d.x0, d.y0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, r->upload);
            lcglActiveTexture(GL_TEXTURE0);
        }
    s->dirty = (LcRect){LC_MAX_DIM, LC_MAX_DIM, 0, 0};
}
static void uniforms(Studio *a, int viewport_w, int viewport_h, Box page) {
    LcRenderer *r = a->renderer;
    const double *v = a->sheet.settings.v;
    double az = v[LC_LAMP] * .0174532925199433;
    lcglUseProgram(r->program);
    lcglBindVertexArray(r->vao);
    lcglUniform2f(r->viewport, (float)viewport_w, (float)viewport_h);
    lcglUniform4f(r->page, page.x, page.y, page.w, page.h);
    lcglUniform4f(r->light, (float)cos(az), (float)sin(az),
                  (float)(v[LC_ELEVATION] * .0174532925199433), (float)v[LC_INTENSITY]);
    lcglUniform4f(r->object, (float)(v[LC_CAP_X] / 100), (float)(v[LC_CAP_Y] / 100),
                  (float)v[LC_CAP_HEIGHT], 0);
    lcglUniform2f(r->physical, (float)a->sheet.width_mm,
                  (float)(a->sheet.width_mm * a->sheet.h / a->sheet.w));
    lcglUniform4f(r->ground, (float)v[LC_GROUND_R], (float)v[LC_GROUND_G], (float)v[LC_GROUND_B], 1);
    lcglUniform1f(r->tooth, (float)v[LC_TOOTH]);
    lcglActiveTexture(GL_TEXTURE3);
    lcglBindTexture(GL_TEXTURE_2D, r->film);
    lcglActiveTexture(GL_TEXTURE2);
    lcglBindTexture(GL_TEXTURE_2D, r->flakes);
    lcglActiveTexture(GL_TEXTURE1);
    lcglBindTexture(GL_TEXTURE_2D, r->grain);
    lcglActiveTexture(GL_TEXTURE0);
}
static void buffers(LcRenderer *r, const void *vertices, size_t vs, const void *indices, size_t is) {
    lcglBindBuffer(GL_ARRAY_BUFFER, r->vbo);
    lcglBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)vs, vertices, GL_STREAM_DRAW);
    lcglBindBuffer(GL_ELEMENT_ARRAY_BUFFER, r->ebo);
    lcglBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)is, indices, GL_STREAM_DRAW);
}
/* The inspector is frozen. Interpolate the sampled material colour across shared vertices
   and reuse its mesh while the eye, light and viewport stay still. */
static void draw_surface(Studio *a, float sx, float sy) {
    LcRenderer *r = a->renderer;
    const LcSheet *s = &a->sheet;
    const Box plot = a->inspect_plot;
    const double camera[] = {a->view_angle, a->view_azimuth, a->inspect_span, s->settings.v[LC_LAMP],
                             plot.x,        plot.y,          plot.w,          plot.h};
    if (!r->inspection) {
        r->inspection = calloc(1, sizeof *r->inspection);
        if (!r->inspection)
            return;
        size_t index = 0;
        for (int j = 0; j < SURFACE_GRID; j++)
            for (int i = 0; i < SURFACE_GRID; i++) {
                unsigned short p = (unsigned short)(j * SURFACE_ROW + i);
                const unsigned short quad[] = {
                    p, p + 1, p + SURFACE_ROW + 1, p, p + SURFACE_ROW + 1, p + SURFACE_ROW};
                memcpy(r->inspection->indices + index, quad, sizeof quad);
                index += 6;
            }
    }
    SurfaceMesh *mesh = r->inspection;
    if (a->inspect_refresh || memcmp(camera, mesh->camera, sizeof camera)) {
        const double rad = .017453292519943295, step = a->inspect_span / SURFACE_GRID;
        double yaw = a->view_azimuth * rad, cs = cos(yaw), sn = sin(yaw);
        double pitch = a->view_angle * rad, cp = cos(pitch), sp = sin(pitch);
        double az = s->settings.v[LC_LAMP] * rad, el = s->settings.v[LC_ELEVATION] * rad;
        double lx = cos(az) * cos(el), ly = sin(az) * cos(el), lz = sin(el);
        double hx = lx - sn * cp, hy = ly + cs * cp, hz = lz + sp;
        double half_length = fmax(1e-8, sqrt(hx * hx + hy * hy + hz * hz));
        for (int j = 0; j < SURFACE_ROW; j++)
            for (int i = 0; i < SURFACE_ROW; i++) {
                double u = (i - SURFACE_GRID * .5) * step, v = (j - SURFACE_GRID * .5) * step;
                double x = a->inspect_x + u * cs - v * sn, y = a->inspect_y + u * sn + v * cs;
                double height = lc_surface_height(s, x, y);
                double gx =
                    (lc_surface_height(s, x + step * .5, y) - lc_surface_height(s, x - step * .5, y)) /
                    step;
                double gy =
                    (lc_surface_height(s, x, y + step * .5) - lc_surface_height(s, x, y - step * .5)) /
                    step;
                double length = sqrt(1 + gx * gx + gy * gy);
                double diffuse = .66 + .36 * fmax(0., (lz - gx * lx - gy * ly) / length);
                double spec = pow(fmax(0., (hz - gx * hx - gy * hy) / (length * half_length)), 36);
                int col = (int)SDL_clamp(floor(x * s->w / s->width_mm), 0, s->w - 1);
                int row = (int)SDL_clamp(floor(y * s->w / s->width_mm), 0, s->h - 1);
                Vertex *out = &mesh->vertices[j * SURFACE_ROW + i];
                out->xy[0] = (float)(plot.x + plot.w * .5 + u * a->inspect_scale);
                out->xy[1] = (float)(plot.y + plot.h * .58 + (v * sp - height * cp) * a->inspect_scale);
                lc_ink_sample(s, col, row, x, y, out->color);
                double gloss = out->color[3] / 255.;
                int cell = row * s->w + col;
                if (s->oil.index && s->oil.index[cell])
                    gloss =
                        fmax(gloss, .72 - .30 * lc_oil_cure(&s->oil.cells[s->oil.index[cell] - 1].mix));
                else if (s->film.top && s->film.top[cell]) {
                    unsigned char film[4];
                    lc_acrylic_pixel(s, cell, film);
                    gloss = fmax(gloss, film[1] / 255.);
                }
                double sheen = 130 * spec * gloss * s->settings.v[LC_INTENSITY];
                for (int k = 0; k < 3; k++)
                    out->color[k] = (unsigned char)SDL_clamp(
                        out->color[k] * s->settings.v[LC_GROUND_R + k] * diffuse + sheen, 0., 255.);
                out->color[3] = 255;
            }
        memcpy(mesh->camera, camera, sizeof camera);
        a->inspect_refresh = false;
    }
    lcglScissor((int)(plot.x * sx), (int)((a->h - plot.y - plot.h) * sy), (int)ceilf(plot.w * sx),
                (int)ceilf(plot.h * sy));
    buffers(r, mesh->vertices, sizeof mesh->vertices, mesh->indices, sizeof mesh->indices);
    lcglUniform1i(r->mode, 3);
    lcglDrawElements(GL_TRIANGLES, 6 * SURFACE_GRID * SURFACE_GRID, GL_UNSIGNED_SHORT, NULL);
}

void lc_render_frame(Studio *a) {
    LcRenderer *r = a->renderer;
    upload(a);
    int w, h;
    SDL_GetWindowSizeInPixels(a->window, &w, &h);
    Box b = a->board, p = a->paper;
    uniforms(a, a->w, a->h, (Box){(p.x - b.x) / b.w, (p.y - b.y) / b.h, p.w / b.w, p.h / b.h});
    lcglViewport(0, 0, w, h);
    lcglDisable(GL_SCISSOR_TEST);
    lcglClearColor(.94f, .93f, .90f, 1);
    lcglClear(GL_COLOR_BUFFER_BIT);
    lcglEnable(GL_BLEND);
    lcglBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    lcglEnable(GL_SCISSOR_TEST);
    static const struct nk_draw_vertex_layout_element layout[] = {
        {NK_VERTEX_POSITION, NK_FORMAT_FLOAT, offsetof(Vertex, xy)},
        {NK_VERTEX_TEXCOORD, NK_FORMAT_FLOAT, offsetof(Vertex, uv)},
        {NK_VERTEX_COLOR, NK_FORMAT_R8G8B8A8, offsetof(Vertex, color)},
        {NK_VERTEX_LAYOUT_END}};
    struct nk_convert_config c = {0};
    c.vertex_layout = layout;
    c.vertex_size = sizeof(Vertex);
    c.vertex_alignment = NK_ALIGNOF(Vertex);
    c.tex_null = r->null;
    c.circle_segment_count = 18;
    c.curve_segment_count = 18;
    c.arc_segment_count = 18;
    c.global_alpha = 1;
    /* Internal edges of the surface mesh must meet without translucent outlines. */
    c.shape_AA = a->inspect == 2 ? NK_ANTI_ALIASING_OFF : NK_ANTI_ALIASING_ON;
    c.line_AA = NK_ANTI_ALIASING_ON;
    struct nk_buffer vb, eb;
    nk_buffer_init_default(&vb);
    nk_buffer_init_default(&eb);
    nk_buffer_clear(&r->cmds);
    nk_convert(&a->nk, &r->cmds, &vb, &eb, &c);
    buffers(r, nk_buffer_memory_const(&vb), vb.allocated, nk_buffer_memory_const(&eb), eb.allocated);
    const struct nk_draw_command *cmd;
    size_t offset = 0;
    float sx = (float)w / a->w, sy = (float)h / a->h;
    nk_draw_foreach(cmd, &a->nk, &r->cmds) {
        if (!cmd->elem_count)
            continue;
        lcglScissor((int)(cmd->clip_rect.x * sx),
                    (int)((a->h - cmd->clip_rect.y - cmd->clip_rect.h) * sy),
                    (int)ceilf(cmd->clip_rect.w * sx), (int)ceilf(cmd->clip_rect.h * sy));
        lcglUniform1i(r->mode, (GLuint)cmd->texture.id == r->sheet ? 1 : 0);
        lcglBindTexture(GL_TEXTURE_2D, (GLuint)cmd->texture.id);
        lcglDrawElements(GL_TRIANGLES, (GLsizei)cmd->elem_count, GL_UNSIGNED_SHORT,
                         (const void *)offset);
        offset += (size_t)cmd->elem_count * sizeof(nk_draw_index);
    }
    if (a->inspect == 2 && a->view_angle > 0)
        draw_surface(a, sx, sy);
    nk_buffer_free(&vb);
    nk_buffer_free(&eb);
    nk_clear(&a->nk);
    lcglDisable(GL_SCISSOR_TEST);
    SDL_GL_SwapWindow(a->window);
}
bool lc_render_png(Studio *a, const char *path, bool scene) {
    LcRenderer *r = a->renderer;
    upload(a);
    double scale = (double)a->output / SDL_max(a->sheet.w, a->sheet.h);
    int w = SDL_max(1, (int)lrint(a->sheet.w * scale)), h = SDL_max(1, (int)lrint(a->sheet.h * scale));
    GLuint fbo = 0, tex = texture(w, h, NULL, false);
    lcglGenFramebuffers(1, &fbo);
    lcglBindFramebuffer(GL_FRAMEBUFFER, fbo);
    lcglFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    bool ok = false;
    if (lcglCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) {
        Box page = scene ? (Box){.05f, .06f, .90f, .88f} : (Box){0, 0, 1, 1};
        uniforms(a, w, h, page);
        lcglViewport(0, 0, w, h);
        lcglDisable(GL_SCISSOR_TEST);
        lcglDisable(GL_BLEND);
        Vertex v[] = {{{0, 0}, {0, 0}, {255, 255, 255, 255}},
                      {{(float)w, 0}, {1, 0}, {255, 255, 255, 255}},
                      {{(float)w, (float)h}, {1, 1}, {255, 255, 255, 255}},
                      {{0, (float)h}, {0, 1}, {255, 255, 255, 255}}};
        const unsigned short ix[] = {0, 1, 2, 0, 2, 3};
        buffers(r, v, sizeof v, ix, sizeof ix);
        lcglUniform1i(r->mode, scene ? 1 : 2);
        lcglBindTexture(GL_TEXTURE_2D, r->sheet);
        lcglDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0);
        SDL_Surface *s = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_RGBA32);
        if (s) {
            lcglReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, s->pixels);
            SDL_FlipSurface(s, SDL_FLIP_VERTICAL);
            ok = SDL_SavePNG(s, path);
            SDL_DestroySurface(s);
        }
    }
    lcglBindFramebuffer(GL_FRAMEBUFFER, 0);
    lcglDeleteFramebuffers(1, &fbo);
    lcglDeleteTextures(1, &tex);
    return ok;
}
void lc_render_close(Studio *a) {
    LcRenderer *r = a->renderer;
    if (!r)
        return;
    if (a->nk.style.font)
        nk_free(&a->nk);
    if (r->cmds.pool.alloc)
        nk_buffer_free(&r->cmds);
    if (r->atlas.permanent.alloc)
        nk_font_atlas_clear(&r->atlas);
    GLuint tex[] = {r->sheet, r->font, r->grain, r->flakes, r->film};
    lcglDeleteTextures(5, tex);
    GLuint buf[] = {r->vbo, r->ebo};
    lcglDeleteBuffers(2, buf);
    lcglDeleteVertexArrays(1, &r->vao);
    lcglDeleteProgram(r->program);
    free(r->inspection);
    free(r->upload);
    free(r);
    a->renderer = NULL;
}
