/* hal_sdl2.c -- SDL2 + headless Linux hardware abstraction layer for Guimo.
 *
 * Implements the VGA Mode 13h 320x200 indexed framebuffer, 256-color 6-bit
 * VGA DAC palette, keyboard/port I/O boundary, and deterministic headless
 * mode for automated smoke & parity tests.
 */
#define _POSIX_C_SOURCE 200809L
#include "guimo_hal.h"
#include "guimo_rec.h"

#include <SDL.h>
#include <SDL_opengl.h>
#include <math.h>
#include <stdio.h>
#include <time.h>
#ifdef __vita__
#include "../../vita/vita_port.h"
#endif

#ifndef GL_R8
#define GL_R8 0x8229
#endif
#ifndef GL_RED
#define GL_RED 0x1903
#endif
#ifndef GL_RGBA8
#define GL_RGBA8 0x8058
#endif
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif
#ifndef GL_TEXTURE1
#define GL_TEXTURE1 0x84C1
#endif
#ifndef GL_UNPACK_ROW_LENGTH
#define GL_UNPACK_ROW_LENGTH 0x0CF2
#endif

typedef struct GuimoGL {
    void (APIENTRY *Viewport)(GLint, GLint, GLsizei, GLsizei);
    void (APIENTRY *ClearColor)(GLclampf, GLclampf, GLclampf, GLclampf);
    void (APIENTRY *Clear)(GLbitfield);
    void (APIENTRY *Enable)(GLenum);
    void (APIENTRY *Disable)(GLenum);
    void (APIENTRY *BlendFunc)(GLenum, GLenum);
    void (APIENTRY *PixelStorei)(GLenum, GLint);
    void (APIENTRY *GenTextures)(GLsizei, GLuint *);
    void (APIENTRY *DeleteTextures)(GLsizei, const GLuint *);
    void (APIENTRY *BindTexture)(GLenum, GLuint);
    void (APIENTRY *TexParameteri)(GLenum, GLenum, GLint);
    void (APIENTRY *TexImage2D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const GLvoid *);
    void (APIENTRY *TexSubImage2D)(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const GLvoid *);
    void (APIENTRY *ActiveTexture)(GLenum);
    void (APIENTRY *DrawArrays)(GLenum, GLint, GLsizei);
    GLuint (APIENTRY *CreateShader)(GLenum);
    void (APIENTRY *ShaderSource)(GLuint, GLsizei, const GLchar *const *, const GLint *);
    void (APIENTRY *CompileShader)(GLuint);
    void (APIENTRY *GetShaderiv)(GLuint, GLenum, GLint *);
    void (APIENTRY *DeleteShader)(GLuint);
    GLuint (APIENTRY *CreateProgram)(void);
    void (APIENTRY *AttachShader)(GLuint, GLuint);
    void (APIENTRY *BindAttribLocation)(GLuint, GLuint, const GLchar *);
    void (APIENTRY *LinkProgram)(GLuint);
    void (APIENTRY *GetProgramiv)(GLuint, GLenum, GLint *);
    void (APIENTRY *UseProgram)(GLuint);
    void (APIENTRY *DeleteProgram)(GLuint);
    GLint (APIENTRY *GetUniformLocation)(GLuint, const GLchar *);
    void (APIENTRY *Uniform1i)(GLint, GLint);
    void (APIENTRY *Uniform1f)(GLint, GLfloat);
    void (APIENTRY *EnableVertexAttribArray)(GLuint);
    void (APIENTRY *VertexAttribPointer)(GLuint, GLint, GLenum, GLboolean, GLsizei, const GLvoid *);
} GuimoGL;

static bool          g_initialized = false;
static bool          g_headless    = true;
static bool          g_quit_req    = false;
static SDL_Window   *g_window      = NULL;
static SDL_Renderer *g_renderer    = NULL;
static SDL_Texture  *g_texture     = NULL;

/* Direct OpenGL GL_R8 (1 B/px) + 256x1 palette shader presenter (3x faster on Bay Trail) */
typedef struct GuimoDirtyRect {
    bool    has_rect;
    int32_t x;
    int32_t y;
    int32_t w;
    int32_t h;
} GuimoDirtyRect;

static bool          g_use_gl           = false;
static SDL_GLContext g_gl_ctx           = NULL;
static GuimoGL       g_gl;
static GLuint        g_gl_prog          = 0;
static GLuint        g_gl_vs            = 0;
static GLuint        g_gl_fs            = 0;
static GLint         g_gl_u_key0        = -1;
static GLint         g_gl_u_gain        = -1;
static GLint         g_gl_u_voyage      = -1;
static GLuint        g_gl_vram_tex      = 0;
static GLuint        g_gl_ov_tex[2]     = {0, 0};
static int           g_gl_ov_slot       = 0;
static int32_t       g_gl_ov_w          = 0;
static int32_t       g_gl_ov_h          = 0;
static bool          g_gl_ov_valid[2]   = {false, false};
static GuimoDirtyRect g_gl_ov_prev[2];
static GLuint        g_gl_pal_tex       = 0;
static GLuint        g_gl_mm_tex        = 0;
static GLuint        g_gl_hud_tex       = 0;
static GLuint        g_gl_hires_tex     = 0;
static int32_t       g_gl_hires_w       = 0;
static int32_t       g_gl_hires_h       = 0;
static GLuint        g_gl_hires_font_tex = 0;
static uint32_t      g_gl_up_hires_font_id = 0;
static GLuint        g_gl_sbg_tex       = 0;
static uint32_t      g_gl_up_sbg_id     = 0;
static GLuint        g_gl_voyage_lut_tex = 0;
static uint32_t      g_gl_up_voyage_seq = 0;
#define GUIMO_HIRES_TILE_MAX_BANKS  10
#define GUIMO_HIRES_TILES_MAX       8192
#define GUIMO_HIRES_TILE_TRUNK_BANK 0xFEu
#define GUIMO_HIRES_TRUNK_COLS      3
#define GUIMO_HIRES_TRUNK_ROWS      8
static GLuint        g_gl_tile_tex[GUIMO_HIRES_TILE_MAX_BANKS] = {0};
static uint32_t      g_gl_up_tile_id[GUIMO_HIRES_TILE_MAX_BANKS] = {0};
static int32_t       g_gl_tile_tw[GUIMO_HIRES_TILE_MAX_BANKS] = {0};
static int32_t       g_gl_tile_th[GUIMO_HIRES_TILE_MAX_BANKS] = {0};
static int32_t       g_gl_tile_div[GUIMO_HIRES_TILE_MAX_BANKS] = {0};
static GLuint        g_gl_trunk_tex     = 0;
static uint32_t      g_gl_up_trunk_id   = 0;
static int32_t       g_gl_trunk_tw      = 0;
static int32_t       g_gl_trunk_th      = 0;
static int32_t       g_gl_trunk_div     = 0;
static GLuint        g_gl_tile_hud_tex  = 0;
static int32_t       g_gl_tile_hud_w    = 0;
static int32_t       g_gl_tile_hud_h    = 0;
static uint32_t      g_gl_up_tile_hud_seq = 0;
static uint64_t      g_gl_up_tile_hud_hash = 0;
static bool          g_gl_tile_hud_hash_valid = false;
static GLuint        g_gl_vga_hud_tex   = 0;
static uint32_t      g_gl_up_vga_hud_seq = 0;
static uint32_t      g_gl_up_ov_seq     = 0;
static uint32_t      g_gl_up_vram_seq   = 0;
static uint32_t      g_gl_up_pal_seq    = 0;
static uint32_t      g_gl_up_mm_seq     = 0;
static uint32_t      g_gl_up_hires_seq  = 0;

/* --hi-res true-color replacement screen & sliding-sprite layer */
#define GUIMO_HIRES_CACHE_CAP 128
typedef struct GuimoHiresCacheEntry {
    char     name[64];
    uint32_t id;
    uint8_t *rgba;
    int32_t  w;
    int32_t  h;
} GuimoHiresCacheEntry;

static GuimoHiresCacheEntry g_hires_cache[GUIMO_HIRES_CACHE_CAP];
static int           g_hires_cache_len         = 0;
static uint32_t      g_hires_next_id           = 1;
static SDL_mutex    *g_hires_mtx               = NULL;
static SDL_Thread   *g_hires_prewarm_th        = NULL;
static SDL_atomic_t  g_hires_prewarm_stop;
static SDL_atomic_t  g_hires_prewarm_pause;

/* Single-active-stage owned hi-res BG + tile bank buffers (protected by g_hires_mtx).
 * Keeps RAM bounded to one stage (~30 MB max) instead of accumulating permanently in
 * g_hires_cache, and stages adaptive guttered atlases for background upload during
 * the "loading" screen fade-out. */
static char          g_sbg_stage_name[64]      = {0};
static uint8_t      *g_sbg_stage_rgba          = NULL;
static int32_t       g_sbg_stage_w             = 0;
static int32_t       g_sbg_stage_h             = 0;
static uint32_t      g_sbg_stage_id            = 0;

static char          g_htiles_stage_prefix[64] = {0};
static int32_t       g_htiles_stage_req_banks  = 0;
static int32_t       g_htiles_stage_extra_banks = 0;
static int32_t       g_htiles_stage_num_banks  = 0;
static uint8_t      *g_htiles_stage_rgba[GUIMO_HIRES_TILE_MAX_BANKS]    = {NULL};
static int32_t       g_htiles_stage_w[GUIMO_HIRES_TILE_MAX_BANKS]       = {0};
static int32_t       g_htiles_stage_h[GUIMO_HIRES_TILE_MAX_BANKS]       = {0};
static uint32_t      g_htiles_stage_id[GUIMO_HIRES_TILE_MAX_BANKS]      = {0};
static uint8_t      *g_htiles_stage_gut[GUIMO_HIRES_TILE_MAX_BANKS]     = {NULL};
static int32_t       g_htiles_stage_gut_aw[GUIMO_HIRES_TILE_MAX_BANKS]  = {0};
static int32_t       g_htiles_stage_gut_ah[GUIMO_HIRES_TILE_MAX_BANKS]  = {0};
static int32_t       g_htiles_stage_gut_tw[GUIMO_HIRES_TILE_MAX_BANKS]  = {0};
static int32_t       g_htiles_stage_gut_th[GUIMO_HIRES_TILE_MAX_BANKS]  = {0};
static int32_t       g_htiles_stage_gut_div[GUIMO_HIRES_TILE_MAX_BANKS] = {0};

static uint8_t      *g_htiles_stage_trunk_rgba  = NULL;
static int32_t       g_htiles_stage_trunk_w     = 0;
static int32_t       g_htiles_stage_trunk_h     = 0;
static uint32_t      g_htiles_stage_trunk_id    = 0;
static uint8_t      *g_htiles_stage_trunk_gut   = NULL;
static int32_t       g_htiles_stage_trunk_gut_aw  = 0;
static int32_t       g_htiles_stage_trunk_gut_ah  = 0;
static int32_t       g_htiles_stage_trunk_gut_tw  = 0;
static int32_t       g_htiles_stage_trunk_gut_th  = 0;
static int32_t       g_htiles_stage_trunk_gut_div = 0;
static SDL_atomic_t  g_stage_preupload_pending;

static bool          g_hires_enabled           = false;
static char          g_hires_dir[1536]         = {0};
static char          g_hires_fallback_dir[1536] = {0};
static bool          g_hires_active            = false;
static float         g_hires_fade              = 1.0f;
static float         g_hires_fit               = 0.80f;
static bool          g_hires_fill_h            = false;
static bool          g_hires_is_sprite         = false;
static int32_t       g_hires_virt_w            = GUIMO_SCREEN_W;
static int32_t       g_hires_virt_h            = GUIMO_SCREEN_H;
static int32_t       g_hires_spr_x             = 0;
static int32_t       g_hires_spr_y             = 0;
static int32_t       g_hires_spr_w             = 0;
static int32_t       g_hires_spr_h             = 0;
static float         g_hires_ov_alpha          = 0.0f;
static bool          g_hires_ov_screen         = false;
static int32_t       g_hires_ov_x              = 0;
static int32_t       g_hires_ov_y              = 0;
static bool          g_hires_underlay_ov       = false;
static bool          g_hires_overlay_ov        = false;
static bool          g_hires_grayscale         = false;
static uint32_t      g_game_hires_pos_seq      = 0;
static const uint8_t *g_hires_rgba             = NULL;
static uint32_t      g_hires_asset_id          = 0;
static int32_t       g_hires_w                 = 0;
static int32_t       g_hires_h                 = 0;
static uint32_t      g_game_hires_seq          = 0;
static bool          g_shared_hires_active     = false;
static float         g_shared_hires_fade       = 1.0f;
static float         g_shared_hires_fit        = 0.80f;
static bool          g_shared_hires_fill_h     = false;
static bool          g_shared_hires_is_sprite  = false;
static int32_t       g_shared_hires_virt_w     = GUIMO_SCREEN_W;
static int32_t       g_shared_hires_virt_h     = GUIMO_SCREEN_H;
static int32_t       g_shared_hires_spr_x      = 0;
static int32_t       g_shared_hires_spr_y      = 0;
static int32_t       g_shared_hires_spr_w      = 0;
static int32_t       g_shared_hires_spr_h      = 0;
static float         g_shared_hires_ov_alpha   = 0.0f;
static bool          g_shared_hires_ov_screen  = false;
static int32_t       g_shared_hires_ov_x       = 0;
static int32_t       g_shared_hires_ov_y       = 0;
static bool          g_shared_hires_underlay_ov = false;
static bool          g_shared_hires_overlay_ov  = false;
static bool          g_shared_hires_grayscale   = false;
static uint32_t      g_shared_hires_pos_seq    = 0;
static const uint8_t *g_shared_hires_rgba      = NULL;
static uint32_t      g_shared_hires_asset_id   = 0;
static int32_t       g_shared_hires_w          = 0;
static int32_t       g_shared_hires_h          = 0;
static uint32_t      g_shared_hires_seq        = 0;
static bool          g_pres_hires_active       = false;
static float         g_pres_hires_fade         = 1.0f;
static float         g_pres_hires_fit          = 0.80f;
static bool          g_pres_hires_fill_h       = false;
static bool          g_pres_hires_is_sprite    = false;
static int32_t       g_pres_hires_virt_w       = GUIMO_SCREEN_W;
static int32_t       g_pres_hires_virt_h       = GUIMO_SCREEN_H;
static int32_t       g_pres_hires_spr_x        = 0;
static int32_t       g_pres_hires_spr_y        = 0;
static int32_t       g_pres_hires_spr_w        = 0;
static int32_t       g_pres_hires_spr_h        = 0;
static float         g_pres_hires_ov_alpha     = 0.0f;
static bool          g_pres_hires_ov_screen    = false;
static int32_t       g_pres_hires_ov_x         = 0;
static int32_t       g_pres_hires_ov_y         = 0;
static bool          g_pres_hires_underlay_ov  = false;
static bool          g_pres_hires_overlay_ov   = false;
static bool          g_pres_hires_grayscale    = false;
static uint32_t      g_pres_hires_pos_seq      = 0;
static const uint8_t *g_pres_hires_rgba        = NULL;
static uint32_t      g_pres_hires_asset_id     = 0;
static int32_t       g_pres_hires_w            = 0;
static int32_t       g_pres_hires_h            = 0;
static uint32_t      g_pres_hires_seq          = 0;
static SDL_Texture  *g_sdl_hires_tex           = NULL;
static int32_t       g_sdl_hires_w             = 0;
static int32_t       g_sdl_hires_h             = 0;
static uint32_t      g_sdl_up_hires_seq        = 0;
static bool          g_sdl_up_hires_gray       = false;
static SDL_Texture  *g_sdl_hires_ov_tex        = NULL;
static uint32_t      g_sdl_hires_ov_argb[GUIMO_SCREEN_W * GUIMO_SCREEN_H];
static SDL_Texture  *g_sdl_hires_font_tex      = NULL;
static uint32_t      g_sdl_up_hires_font_id    = 0;
static SDL_Texture  *g_sdl_sbg_tex             = NULL;
static uint32_t      g_sdl_up_sbg_id           = 0;
static bool          g_sdl_up_sbg_gray         = false;
static uint32_t      g_sdl_up_sbg_voyage_sig   = 0;
static SDL_Texture  *g_sdl_tile_tex[GUIMO_HIRES_TILE_MAX_BANKS] = {NULL};
static uint32_t      g_sdl_up_tile_id[GUIMO_HIRES_TILE_MAX_BANKS] = {0};
static int32_t       g_sdl_tile_tw[GUIMO_HIRES_TILE_MAX_BANKS] = {0};
static int32_t       g_sdl_tile_th[GUIMO_HIRES_TILE_MAX_BANKS] = {0};
static int32_t       g_sdl_tile_div[GUIMO_HIRES_TILE_MAX_BANKS] = {0};
static bool          g_sdl_up_tiles_gray       = false;
static uint32_t      g_sdl_up_tiles_voyage_sig = 0;
static SDL_Texture  *g_sdl_trunk_tex           = NULL;
static uint32_t      g_sdl_up_trunk_id         = 0;
static int32_t       g_sdl_trunk_tw            = 0;
static int32_t       g_sdl_trunk_th            = 0;
static int32_t       g_sdl_trunk_div           = 0;
static bool          g_sdl_up_trunk_gray       = false;
static uint32_t      g_sdl_up_trunk_voyage_sig = 0;
static SDL_Texture  *g_sdl_tile_hud_tex        = NULL;
static int32_t       g_sdl_tile_hud_w          = 0;
static int32_t       g_sdl_tile_hud_h          = 0;
static SDL_Texture  *g_sdl_vga_hud_tex         = NULL;
static uint32_t      g_sdl_vga_hud_argb[GUIMO_SCREEN_W * GUIMO_SCREEN_H];

/* --hi-res true-color stage tileset banks (.BK0..BK{N} replacement, 2 layers + HUD overlay) */
typedef struct GuimoHiresTileDraw {
    int16_t sx;
    int16_t sy;
    uint8_t bank;
    uint8_t col;
    uint8_t row;
    uint8_t pad;
} GuimoHiresTileDraw;

static uint16_t           g_htile_slot_to_orig[GUIMO_HIRES_TILE_MAX_BANKS][256];
static bool               g_htiles_loaded       = false;
static int32_t            g_htiles_num_banks    = 0;
static const uint8_t     *g_htiles_bank_rgba[GUIMO_HIRES_TILE_MAX_BANKS] = {NULL};
static int32_t            g_htiles_bank_w[GUIMO_HIRES_TILE_MAX_BANKS]    = {0};
static int32_t            g_htiles_bank_h[GUIMO_HIRES_TILE_MAX_BANKS]    = {0};
static uint32_t           g_htiles_bank_id[GUIMO_HIRES_TILE_MAX_BANKS]   = {0};
static const uint8_t     *g_htiles_trunk_rgba   = NULL;
static int32_t            g_htiles_trunk_w      = 0;
static int32_t            g_htiles_trunk_h      = 0;
static uint32_t           g_htiles_trunk_id     = 0;
static uint8_t            g_htiles_trunk_rule[2400];
static int32_t            g_htiles_base_banks     = 0;
static bool               g_htiles_surface_lava48 = false;
static uint32_t           g_htiles_lava_seq       = 0;
static int32_t            g_htiles_lava_last_k    = -1;
static int32_t            g_htiles_lava_subtick   = 0;
static GuimoHiresTileDraw g_htiles_list[2][GUIMO_HIRES_TILES_MAX];
static int32_t            g_htiles_cnt[2]       = {0, 0};
static int32_t            g_htiles_vw           = GUIMO_SCREEN_W;
static int32_t            g_htiles_vh           = GUIMO_SCREEN_H;
static int32_t            g_htiles_clip_x       = 0;
static int32_t            g_htiles_clip_y       = 4;
static int32_t            g_htiles_clip_w       = GUIMO_VIEW_W;
static int32_t            g_htiles_clip_h       = GUIMO_VIEW_H;
static uint32_t           g_game_htiles_seq     = 0;

static bool               g_shared_htiles_on    = false;
static int32_t            g_shared_htiles_num_banks = 0;
static const uint8_t     *g_shared_htiles_bank_rgba[GUIMO_HIRES_TILE_MAX_BANKS] = {NULL};
static int32_t            g_shared_htiles_bank_w[GUIMO_HIRES_TILE_MAX_BANKS]    = {0};
static int32_t            g_shared_htiles_bank_h[GUIMO_HIRES_TILE_MAX_BANKS]    = {0};
static uint32_t           g_shared_htiles_bank_id[GUIMO_HIRES_TILE_MAX_BANKS]   = {0};
static const uint8_t     *g_shared_htiles_trunk_rgba = NULL;
static int32_t            g_shared_htiles_trunk_w    = 0;
static int32_t            g_shared_htiles_trunk_h    = 0;
static uint32_t           g_shared_htiles_trunk_id   = 0;
static GuimoHiresTileDraw g_shared_htiles_list[2][GUIMO_HIRES_TILES_MAX];
static int32_t            g_shared_htiles_cnt[2] = {0, 0};
static int32_t            g_shared_htiles_vw     = GUIMO_SCREEN_W;
static int32_t            g_shared_htiles_vh     = GUIMO_SCREEN_H;
static int32_t            g_shared_htiles_clip_x = 0;
static int32_t            g_shared_htiles_clip_y = 4;
static int32_t            g_shared_htiles_clip_w = GUIMO_VIEW_W;
static int32_t            g_shared_htiles_clip_h = GUIMO_VIEW_H;
static uint32_t           g_shared_htiles_seq    = 0;

static bool               g_pres_htiles_on      = false;
static int32_t            g_pres_htiles_num_banks = 0;
static const uint8_t     *g_pres_htiles_bank_rgba[GUIMO_HIRES_TILE_MAX_BANKS] = {NULL};
static int32_t            g_pres_htiles_bank_w[GUIMO_HIRES_TILE_MAX_BANKS]    = {0};
static int32_t            g_pres_htiles_bank_h[GUIMO_HIRES_TILE_MAX_BANKS]    = {0};
static uint32_t           g_pres_htiles_bank_id[GUIMO_HIRES_TILE_MAX_BANKS]   = {0};
static const uint8_t     *g_pres_htiles_trunk_rgba = NULL;
static int32_t            g_pres_htiles_trunk_w    = 0;
static int32_t            g_pres_htiles_trunk_h    = 0;
static uint32_t           g_pres_htiles_trunk_id   = 0;
static GuimoHiresTileDraw g_pres_htiles_list[2][GUIMO_HIRES_TILES_MAX];
static int32_t            g_pres_htiles_cnt[2]   = {0, 0};
static int32_t            g_pres_htiles_vw       = GUIMO_SCREEN_W;
static int32_t            g_pres_htiles_vh       = GUIMO_SCREEN_H;
static int32_t            g_pres_htiles_clip_x   = 0;
static int32_t            g_pres_htiles_clip_y   = 4;
static int32_t            g_pres_htiles_clip_w   = GUIMO_VIEW_W;
static int32_t            g_pres_htiles_clip_h   = GUIMO_VIEW_H;
static uint32_t           g_pres_htiles_seq      = 0;

/* Separate HUD sprite overlay layer (drawn above Layer 1 foreground tiles) */
static bool               g_htiles_hud_writing   = false;
static uint8_t           *g_tile_hud_buf[3]      = {NULL, NULL, NULL};
static int                g_tile_hud_game_idx    = 0;
static int                g_tile_hud_shared_idx  = 1;
static int                g_tile_hud_pres_idx    = 2;
static bool               g_tile_hud_active      = false;
static bool               g_tile_hud_dirty       = false;
static int32_t            g_tile_hud_w           = 0;
static int32_t            g_tile_hud_h           = 0;
static bool               g_shared_tile_hud_active = false;
static int32_t            g_shared_tile_hud_w    = 0;
static int32_t            g_shared_tile_hud_h    = 0;
static uint32_t           g_shared_tile_hud_seq  = 0;
static bool               g_pres_tile_hud_active = false;
static int32_t            g_pres_tile_hud_w      = 0;
static int32_t            g_pres_tile_hud_h      = 0;
static uint32_t           g_pres_tile_hud_seq    = 0;
static uint8_t            g_vga_hud_buf[GUIMO_SCREEN_W * GUIMO_SCREEN_H];
static bool               g_vga_hud_active       = false;
static uint32_t           g_game_vga_hud_seq     = 0;
static uint8_t            g_shared_vga_hud_buf[GUIMO_SCREEN_W * GUIMO_SCREEN_H];
static bool               g_shared_vga_hud_active = false;
static uint32_t           g_shared_vga_hud_seq   = 0;
static uint8_t            g_pres_vga_hud_buf[GUIMO_SCREEN_W * GUIMO_SCREEN_H];
static bool               g_pres_vga_hud_active  = false;
static uint32_t           g_pres_vga_hud_seq     = 0;

/* --hi-res true-color stage parallax background (.WAL replacement) */
static bool           g_sbg_loaded             = false;
static bool           g_sbg_frame_on           = false;
static const uint8_t *g_sbg_rgba               = NULL;
static int32_t        g_sbg_w                  = 0;
static int32_t        g_sbg_h                  = 0;
static uint32_t       g_sbg_asset_id           = 0;
static float          g_sbg_u0 = 0.0f, g_sbg_v0 = 0.0f, g_sbg_u1 = 1.0f, g_sbg_v1 = 1.0f;
static float          g_sbg_vx0 = 0.0f, g_sbg_vy0 = 0.0f, g_sbg_vx1 = 1.0f, g_sbg_vy1 = 1.0f;
static uint32_t       g_game_sbg_seq           = 0;
static uint32_t       g_game_sbg_pos_seq       = 0;
static bool           g_shared_sbg_on          = false;
static const uint8_t *g_shared_sbg_rgba        = NULL;
static int32_t        g_shared_sbg_w           = 0;
static int32_t        g_shared_sbg_h           = 0;
static uint32_t       g_shared_sbg_asset_id    = 0;
static float          g_shared_sbg_u0 = 0.0f, g_shared_sbg_v0 = 0.0f, g_shared_sbg_u1 = 1.0f, g_shared_sbg_v1 = 1.0f;
static float          g_shared_sbg_vx0 = 0.0f, g_shared_sbg_vy0 = 0.0f, g_shared_sbg_vx1 = 1.0f, g_shared_sbg_vy1 = 1.0f;
static uint32_t       g_shared_sbg_seq         = 0;
static uint32_t       g_shared_sbg_pos_seq     = 0;
static bool           g_pres_sbg_on            = false;
static const uint8_t *g_pres_sbg_rgba          = NULL;
static int32_t        g_pres_sbg_w             = 0;
static int32_t        g_pres_sbg_h             = 0;
static uint32_t       g_pres_sbg_asset_id      = 0;
static float          g_pres_sbg_u0 = 0.0f, g_pres_sbg_v0 = 0.0f, g_pres_sbg_u1 = 1.0f, g_pres_sbg_v1 = 1.0f;
static float          g_pres_sbg_vx0 = 0.0f, g_pres_sbg_vy0 = 0.0f, g_pres_sbg_vx1 = 1.0f, g_pres_sbg_vy1 = 1.0f;
static uint32_t       g_pres_sbg_seq           = 0;
static uint32_t       g_pres_sbg_pos_seq       = 0;

/* --hi-res VOYAGE.RGB (confusing mushroom) live 16x16x16 3D RGB LUT (256x16 RGBA8) */
#define GUIMO_VOYAGE_LUT_N     16
#define GUIMO_VOYAGE_LUT_PTS   (GUIMO_VOYAGE_LUT_N * GUIMO_VOYAGE_LUT_N * GUIMO_VOYAGE_LUT_N)
#define GUIMO_VOYAGE_LUT_BYTES (256u * 16u * 4u)
static int32_t        g_voyage_refcount        = 0;
static bool           g_voyage_active          = false;
static bool           g_voyage_lut_valid       = false;
static uint32_t       g_voyage_seq             = 0;
static uint32_t       g_voyage_lut_pal_seq     = 0;
static uint32_t       g_voyage_lut_sig         = 0;
static uint8_t        g_voyage_base_rgb[256][3];
static uint8_t        g_voyage_tbl_idx[GUIMO_VOYAGE_LUT_PTS][4];
static float          g_voyage_tbl_w[GUIMO_VOYAGE_LUT_PTS][4];
static uint8_t        g_voyage_lut_rgba[GUIMO_VOYAGE_LUT_BYTES];
static bool           g_shared_voyage_active   = false;
static uint32_t       g_shared_voyage_seq      = 0;
static uint32_t       g_shared_voyage_sig      = 0;
static uint8_t        g_shared_voyage_lut[GUIMO_VOYAGE_LUT_BYTES];
static bool           g_pres_voyage_active     = false;
static uint32_t       g_pres_voyage_seq        = 0;
static uint32_t       g_pres_voyage_sig        = 0;
static uint8_t        g_pres_voyage_lut[GUIMO_VOYAGE_LUT_BYTES];

/* --hi-res true-color JACKFONT overlay draw-list (2048x768, 16x6 cells of 128x128) */
#define GUIMO_HIRES_TEXT_MAX 1024
typedef struct GuimoHiresGlyph {
    int16_t x;
    int16_t y;
    uint8_t ch;
    uint8_t w;
    uint8_t h;
    uint8_t pad;
} GuimoHiresGlyph;

static GuimoHiresGlyph g_htxt_glyphs[GUIMO_HIRES_TEXT_MAX];
static int32_t         g_htxt_count        = 0;
static int32_t         g_htxt_vw           = GUIMO_SCREEN_W;
static int32_t         g_htxt_vh           = GUIMO_SCREEN_H;
static bool            g_htxt_pending      = false;
static uint32_t        g_game_htxt_seq     = 0;
static GuimoHiresGlyph g_shared_htxt_glyphs[GUIMO_HIRES_TEXT_MAX];
static int32_t         g_shared_htxt_count = 0;
static int32_t         g_shared_htxt_vw    = GUIMO_SCREEN_W;
static int32_t         g_shared_htxt_vh    = GUIMO_SCREEN_H;
static uint32_t        g_shared_htxt_seq   = 0;
static GuimoHiresGlyph g_pres_htxt_glyphs[GUIMO_HIRES_TEXT_MAX];
static int32_t         g_pres_htxt_count   = 0;
static int32_t         g_pres_htxt_vw      = GUIMO_SCREEN_W;
static int32_t         g_pres_htxt_vh      = GUIMO_SCREEN_H;
static uint32_t        g_pres_htxt_seq     = 0;
static const uint8_t  *g_hires_font_rgba   = NULL;
static int32_t         g_hires_font_w      = 0;
static int32_t         g_hires_font_h      = 0;
static uint32_t        g_hires_font_id     = 0;
static bool            g_hires_font_checked = false;

/* Immutable cache for gamma-correct linear-light Mitchell-Netravali
 * downscaled hi-res textures (keyed by stable asset_id + target size so
 * switching menu/select items hits 100% cache with zero copy & zero resample). */
#define GUIMO_HIRES_DS_CACHE_CAP 64
typedef struct GuimoHiresDsEntry {
    uint32_t       asset_id;
    int32_t        src_w;
    int32_t        src_h;
    int32_t        dst_w;
    int32_t        dst_h;
    uint8_t       *rgba;
} GuimoHiresDsEntry;
static GuimoHiresDsEntry g_hires_ds_cache[GUIMO_HIRES_DS_CACHE_CAP];
static int               g_hires_ds_cache_len = 0;
static uint16_t          g_srgb_to_lin_q12[256];
static uint8_t           g_lin_to_srgb[4096];
static bool              g_srgb_lut_ready = false;

static uint8_t       g_vram[GUIMO_SCREEN_W * GUIMO_SCREEN_H];
static uint32_t      g_argb[GUIMO_SCREEN_W * GUIMO_SCREEN_H];
static uint32_t      g_palette_argb[256];
static uint32_t      g_game_pal_seq     = 1;
static uint32_t      g_game_vram_seq    = 1;
static uint8_t       g_dac_index   = 0;
static uint8_t       g_dac_comp    = 0;
static uint8_t       g_dac_rgb[3]  = {0, 0, 0};
static uint8_t       g_vsync_phase = 0;
static uint8_t       g_last_scancode = 0;
static uint64_t      g_fake_ticks  = 0;
static uint64_t      g_last_present_ms = 0;
static uint64_t      g_vga_next_us     = 0;
static uint64_t      g_view_next_us    = 0;
static int32_t       g_win_w           = 0;
static int32_t       g_win_h           = 0;
static int32_t       g_saved_win_w     = GUIMO_SCREEN_W;
static int32_t       g_saved_win_h     = GUIMO_SCREEN_H;
static int32_t       g_init_scale      = 1;
static bool          g_win_resizable   = false;
static bool          g_smooth          = false;
static bool          g_no_vsync        = false;
static bool          g_fps_overlay     = false;
static bool          g_invincible      = false;
static bool          g_weapons         = false;
static bool          g_instant_clear   = false;
static bool          g_speed_explicit  = false;
static double        g_speed           = 1.0;
static int           g_smooth_vdiv     = 1;
static GuimoDisplayMode g_disp_mode    = GUIMO_DISP_WINDOWED;
static bool          g_swallow_enter_up = false;
static void (*g_quit_unwind_fn)(int status) = NULL;

/* --overscan dynamic stage viewport (zero-copy triple-buffered) + stretched Tab minimap */
#define GUIMO_OV_MAX_W 2560
#define GUIMO_OV_MAX_H 1440

static bool          g_overscan_flag   = false;
static bool          g_ov_frame_active = false;
static bool          g_ov_menu_pending = false;
static bool          g_ov_suspended    = false;
static bool          g_ov_game_dirty   = false;
static int32_t       g_ov_w            = 0;
static int32_t       g_ov_h            = 0;
static int32_t       g_ov_min_h        = GUIMO_VIEW_H;
static int32_t       g_ov_x0           = 0;
static int32_t       g_ov_y0           = 0;
static GuimoDirtyRect g_ov_dirty       = {false, 0, 0, 0, 0};
static uint8_t      *g_ov_buf[3]       = {NULL, NULL, NULL};
static int           g_ov_game_idx     = 0;
static int           g_ov_shared_idx   = 1;
static int           g_ov_pres_idx     = 2;
static uint32_t     *g_ov_argb         = NULL;
static SDL_Texture  *g_ov_tex          = NULL;
static int32_t       g_ov_tex_w        = 0;
static int32_t       g_ov_tex_h        = 0;

static bool          g_shared_ov_active = false;
static int32_t       g_shared_ov_w      = 0;
static int32_t       g_shared_ov_h      = 0;
static int32_t       g_shared_ov_min_h  = GUIMO_VIEW_H;
static GuimoDirtyRect g_shared_ov_dirty = {false, 0, 0, 0, 0};
static uint32_t      g_shared_ov_seq    = 0;
static uint32_t      g_shared_vram_seq  = 0;
static uint32_t      g_shared_pal_seq   = 0;
static uint32_t      g_shared_mm_seq    = 0;
static int32_t       g_shared_out_w     = 1366;
static int32_t       g_shared_out_h     = 768;
static GuimoDisplayMode g_shared_disp_mode = GUIMO_DISP_WINDOWED;

static bool          g_pres_ov_active   = false;
static int32_t       g_pres_ov_w        = 0;
static int32_t       g_pres_ov_h        = 0;
static int32_t       g_pres_ov_min_h    = GUIMO_VIEW_H;
static GuimoDirtyRect g_pres_ov_dirty   = {false, 0, 0, 0, 0};
static uint32_t      g_pres_ov_seq      = 0;
static uint32_t      g_pres_vram_seq    = 0;
static uint32_t      g_pres_pal_seq     = 0;
static uint32_t      g_pres_mm_seq      = 0;

static bool          g_ov_minimap_active        = false;
static bool          g_shared_ov_minimap_active = false;
static bool          g_pres_ov_minimap_active   = false;
static uint8_t       g_ov_minimap_pix[GUIMO_VIEW_W * GUIMO_VIEW_H];
static uint8_t       g_ov_minimap_mask[GUIMO_VIEW_W * GUIMO_VIEW_H];
static uint8_t       g_shared_ov_minimap_pix[GUIMO_VIEW_W * GUIMO_VIEW_H];
static uint8_t       g_shared_ov_minimap_mask[GUIMO_VIEW_W * GUIMO_VIEW_H];
static uint8_t       g_pres_ov_minimap_pix[GUIMO_VIEW_W * GUIMO_VIEW_H];
static uint8_t       g_pres_ov_minimap_mask[GUIMO_VIEW_W * GUIMO_VIEW_H];
static uint32_t      g_minimap_argb[GUIMO_VIEW_W * GUIMO_VIEW_H];
static SDL_Texture  *g_minimap_tex              = NULL;

/* Decoupled presentation state: main thread drives steady hardware VSync +
 * SDL_PollEvent; game thread runs engine at exact 70.086 Hz / 62.5 Hz. */
typedef struct GuimoKeyMsg {
    uint8_t sc;
    uint8_t down;
} GuimoKeyMsg;

static SDL_mutex    *g_pres_mtx        = NULL;
static SDL_cond     *g_vsync_cond      = NULL;
static SDL_cond     *g_frame_cond      = NULL;
static uint32_t      g_vsync_seq       = 0;
static int32_t       g_refresh_hz      = 60;
int32_t              guimo_interp_draw_only = 0;
static volatile bool g_decoupled       = false;
static volatile bool g_game_done       = false;
static bool          g_shared_quit     = false;
static volatile bool g_game_vsync_locked = false;
static uint32_t      g_hud_game_frames = 0;

/* Compact built-in 5x7 FPS/cadence HUD overlay (active only with --fps-overlay). */
#define GUIMO_HUD_W 288
#define GUIMO_HUD_H 12
static uint32_t      g_hud_rgba[GUIMO_HUD_W * GUIMO_HUD_H];
static uint32_t      g_hud_argb[GUIMO_HUD_W * GUIMO_HUD_H];
static SDL_Texture  *g_sdl_hud_tex     = NULL;
static bool          g_hud_dirty       = false;
static uint64_t      g_hud_win_t0_us   = 0;
static uint64_t      g_hud_last_p_us   = 0;
static uint32_t      g_hud_p_frames    = 0;
static uint32_t      g_hud_g_last      = 0;
static uint32_t      g_hud_dup_cnt     = 0;
static uint32_t      g_hud_skip_cnt    = 0;
static uint32_t      g_hud_max_dt_us   = 0;
static uint32_t      g_hud_last_seq    = 0;
static bool          g_hud_seq_init    = false;
static uint8_t       g_shared_vram[GUIMO_SCREEN_W * GUIMO_SCREEN_H];
static uint32_t      g_shared_pal[256];
static uint8_t       g_pres_vram[GUIMO_SCREEN_W * GUIMO_SCREEN_H];
static uint32_t      g_pres_pal[256];
static GuimoKeyMsg   g_key_q[256];
static uint32_t      g_key_head        = 0;
static uint32_t      g_key_tail        = 0;
static uint8_t       g_ascii_q[256];
static uint32_t      g_ascii_head      = 0;
static uint32_t      g_ascii_tail      = 0;
static SDL_AudioDeviceID g_audio_dev = 0;
static GuimoAudioFillFn  g_audio_cb  = NULL;
static void             *g_audio_ud  = NULL;

/* Valley-port style deterministic script & frame/DAC dump harness */
typedef struct GuimoScriptEvent {
    uint32_t start_frame;
    uint32_t dur_polls;
    uint32_t polls_held;
    uint8_t  scancode;
    uint8_t  state; /* 0=pending, 1=pressed, 2=released */
} GuimoScriptEvent;

static GuimoScriptEvent g_script[64];
static int              g_script_len = 0;
static uint32_t         g_frame_count = 0;
static uint32_t         g_max_frames  = 0;
static uint32_t         g_dump_every  = 1;
static const char      *g_dump_dir    = NULL;
static FILE            *g_trace_fp    = NULL;

/* Lightweight in-memory frame pacing profiler (active only if GUIMO_PERF_LOG is set). */
typedef struct GuimoPerfSample {
    uint64_t t_us;
    uint32_t dt_us;
    uint32_t work_us;
    uint32_t wait_us;
    int32_t  extra1; /* P: dseq, G: steps */
    int32_t  extra2; /* P: w*10000+h, G: elapsed_ms */
    uint8_t  type;   /* 'P'=presenter, 'G'=game */
    uint8_t  kind;   /* P: is_ov, G: 0=320x200 1=320x192 */
} GuimoPerfSample;

#define GUIMO_PERF_CAP 8192
static const char     *g_perf_path        = NULL;
static GuimoPerfSample g_perf_buf[GUIMO_PERF_CAP];
static uint32_t        g_perf_len         = 0;
static SDL_mutex      *g_perf_mtx         = NULL;
static uint64_t        g_perf_p_last_us   = 0;
static uint64_t        g_perf_g_last_us   = 0;
static uint64_t        g_perf_g_wake_us   = 0;
static uint32_t        g_perf_p_last_seq  = 0;
static int32_t         g_perf_stage_steps = 0;
static int32_t         g_perf_stage_elap  = 0;
static bool            g_perf_dumped      = false;

/* true from the first stage step until the next menu frame (pad mapping) */
static volatile bool g_in_stage = false;

void guimo_hal_note_stage_step(int32_t steps, int32_t elapsed_ms)
{
    g_in_stage = true;
    g_perf_stage_steps = steps;
    g_perf_stage_elap  = elapsed_ms;
}

static void hal_perf_push(uint8_t type, uint8_t kind, uint64_t t_us,
                          uint32_t dt_us, uint32_t work_us, uint32_t wait_us,
                          int32_t e1, int32_t e2)
{
    if (!g_perf_path)
        return;
    if (g_perf_mtx)
        SDL_LockMutex(g_perf_mtx);
    if (g_perf_len < GUIMO_PERF_CAP) {
        GuimoPerfSample *s = &g_perf_buf[g_perf_len++];
        s->t_us    = t_us;
        s->dt_us   = dt_us;
        s->work_us = work_us;
        s->wait_us = wait_us;
        s->extra1  = e1;
        s->extra2  = e2;
        s->type    = type;
        s->kind    = kind;
    }
    if (g_perf_mtx)
        SDL_UnlockMutex(g_perf_mtx);
}

static void hal_perf_dump(void)
{
    if (!g_perf_path || g_perf_dumped)
        return;
    g_perf_dumped = true;
    FILE *fp = fopen(g_perf_path, "w");
    if (!fp)
        return;
    fprintf(fp, "type,kind,t_us,dt_us,work_us,wait_us,extra1,extra2\n");
    for (uint32_t i = 0; i < g_perf_len; i++) {
        const GuimoPerfSample *s = &g_perf_buf[i];
        fprintf(fp, "%c,%u,%llu,%u,%u,%u,%d,%d\n",
                (char)s->type, (unsigned)s->kind,
                (unsigned long long)s->t_us,
                s->dt_us, s->work_us, s->wait_us,
                s->extra1, s->extra2);
    }
    fclose(fp);
}

static uint8_t sdl_to_at_scancode(SDL_Scancode sc)
{
    switch (sc) {
    case SDL_SCANCODE_ESCAPE:    return 0x01;
    case SDL_SCANCODE_1:         return 0x02;
    case SDL_SCANCODE_2:         return 0x03;
    case SDL_SCANCODE_3:         return 0x04;
    case SDL_SCANCODE_4:         return 0x05;
    case SDL_SCANCODE_5:         return 0x06;
    case SDL_SCANCODE_6:         return 0x07;
    case SDL_SCANCODE_7:         return 0x08;
    case SDL_SCANCODE_8:         return 0x09;
    case SDL_SCANCODE_9:         return 0x0A;
    case SDL_SCANCODE_0:         return 0x0B;
    case SDL_SCANCODE_BACKSPACE: return 0x0E;
    case SDL_SCANCODE_TAB:       return 0x0F;
    case SDL_SCANCODE_Q:         return 0x10;
    case SDL_SCANCODE_W:         return 0x11;
    case SDL_SCANCODE_E:         return 0x12;
    case SDL_SCANCODE_R:         return 0x13;
    case SDL_SCANCODE_T:         return 0x14;
    case SDL_SCANCODE_Y:         return 0x15;
    case SDL_SCANCODE_U:         return 0x16;
    case SDL_SCANCODE_I:         return 0x17;
    case SDL_SCANCODE_O:         return 0x18;
    case SDL_SCANCODE_P:         return 0x19;
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:  return 0x1C;
    case SDL_SCANCODE_LCTRL:
    case SDL_SCANCODE_RCTRL:     return 0x1D;
    case SDL_SCANCODE_A:         return 0x1E;
    case SDL_SCANCODE_S:         return 0x1F;
    case SDL_SCANCODE_D:         return 0x20;
    case SDL_SCANCODE_F:         return 0x21;
    case SDL_SCANCODE_G:         return 0x22;
    case SDL_SCANCODE_H:         return 0x23;
    case SDL_SCANCODE_J:         return 0x24;
    case SDL_SCANCODE_K:         return 0x25;
    case SDL_SCANCODE_L:         return 0x26;
    case SDL_SCANCODE_LSHIFT:    return 0x2A;
    case SDL_SCANCODE_Z:         return 0x2C;
    case SDL_SCANCODE_X:         return 0x2D;
    case SDL_SCANCODE_C:         return 0x2E;
    case SDL_SCANCODE_V:         return 0x2F;
    case SDL_SCANCODE_B:         return 0x30;
    case SDL_SCANCODE_N:         return 0x31;
    case SDL_SCANCODE_M:         return 0x32;
    case SDL_SCANCODE_RSHIFT:    return 0x36;
    case SDL_SCANCODE_LALT:
    case SDL_SCANCODE_RALT:      return 0x38;
    case SDL_SCANCODE_SPACE:     return 0x39;
    case SDL_SCANCODE_F1:        return 0x3B;
    case SDL_SCANCODE_F2:        return 0x3C;
    case SDL_SCANCODE_F3:        return 0x3D;
    case SDL_SCANCODE_F4:        return 0x3E;
    case SDL_SCANCODE_F5:        return 0x3F;
    case SDL_SCANCODE_F6:        return 0x40;
    case SDL_SCANCODE_F7:        return 0x41;
    case SDL_SCANCODE_F8:        return 0x42;
    case SDL_SCANCODE_F9:        return 0x43;
    case SDL_SCANCODE_F10:       return 0x44;
    case SDL_SCANCODE_UP:        return 0x48;
    case SDL_SCANCODE_LEFT:      return 0x4B;
    case SDL_SCANCODE_RIGHT:     return 0x4D;
    case SDL_SCANCODE_DOWN:      return 0x50;
    default:                     return 0x00;
    }
}

extern uint8_t g_85134[];
extern uint8_t g_851b4[];

static uint8_t at_scancode_to_ascii(uint8_t sc)
{
    switch (sc) {
    case 0x01: return 0x1Bu; /* Esc */
    case 0x02: return '1';  case 0x03: return '2';  case 0x04: return '3';
    case 0x05: return '4';  case 0x06: return '5';  case 0x07: return '6';
    case 0x08: return '7';  case 0x09: return '8';  case 0x0A: return '9';
    case 0x0B: return '0';
    case 0x0E: return 0x08u; /* Backspace */
    case 0x0F: return 0x09u; /* Tab */
    case 0x10: return 'q';  case 0x11: return 'w';  case 0x12: return 'e';
    case 0x13: return 'r';  case 0x14: return 't';  case 0x15: return 'y';
    case 0x16: return 'u';  case 0x17: return 'i';  case 0x18: return 'o';
    case 0x19: return 'p';
    case 0x1C: return 0x0Du; /* Enter */
    case 0x1E: return 'a';  case 0x1F: return 's';  case 0x20: return 'd';
    case 0x21: return 'f';  case 0x22: return 'g';  case 0x23: return 'h';
    case 0x24: return 'j';  case 0x25: return 'k';  case 0x26: return 'l';
    case 0x2C: return 'z';  case 0x2D: return 'x';  case 0x2E: return 'c';
    case 0x2F: return 'v';  case 0x30: return 'b';  case 0x31: return 'n';
    case 0x32: return 'm';
    case 0x39: return ' ';
    default:   return 0u;
    }
}

static void hal_ascii_push_unlocked(uint8_t ch)
{
    if (ch == 0u)
        return;
    uint32_t next = (g_ascii_tail + 1u) & 255u;
    if (next != g_ascii_head) {
        g_ascii_q[g_ascii_tail] = ch;
        g_ascii_tail = next;
    }
}

static void hal_ascii_push(uint8_t ch)
{
    if (ch == 0u)
        return;
    if (g_decoupled && g_pres_mtx)
        SDL_LockMutex(g_pres_mtx);
    hal_ascii_push_unlocked(ch);
    if (g_decoupled && g_pres_mtx)
        SDL_UnlockMutex(g_pres_mtx);
}

static void hal_ascii_push_sdl_event(const SDL_Event *ev)
{
    if (!ev)
        return;
    if (ev->type == SDL_TEXTINPUT) {
        if (g_decoupled && g_pres_mtx)
            SDL_LockMutex(g_pres_mtx);
        for (int i = 0; ev->text.text[i] != '\0'; i++) {
            uint8_t ch = (uint8_t)ev->text.text[i];
            if (ch >= 0x20u && ch <= 0x7Eu)
                hal_ascii_push_unlocked(ch);
        }
        if (g_decoupled && g_pres_mtx)
            SDL_UnlockMutex(g_pres_mtx);
        return;
    }
    if (ev->type == SDL_KEYDOWN) {
        SDL_Scancode sc = ev->key.keysym.scancode;
        uint8_t ch = 0u;
        if (sc == SDL_SCANCODE_BACKSPACE) {
            ch = 0x08u;
        } else if ((sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER) && !ev->key.repeat) {
            ch = 0x0Du;
        } else if (sc == SDL_SCANCODE_ESCAPE && !ev->key.repeat) {
            ch = 0x1Bu;
        } else if (sc == SDL_SCANCODE_TAB && !ev->key.repeat) {
            ch = 0x09u;
        } else if (!SDL_IsTextInputActive()) {
            SDL_Keycode sym = ev->key.keysym.sym;
            if (sym >= 0x20 && sym <= 0x7E) {
                ch = (uint8_t)sym;
                bool shift = (ev->key.keysym.mod & KMOD_SHIFT) != 0;
                bool caps  = (ev->key.keysym.mod & KMOD_CAPS) != 0;
                if (ch >= 'a' && ch <= 'z' && (shift ^ caps))
                    ch = (uint8_t)(ch - ('a' - 'A'));
            }
        }
        if (ch)
            hal_ascii_push(ch);
    }
}

void guimo_hal_push_scancode(uint8_t scancode)
{
    g_last_scancode = scancode;
}

void guimo_hal_ascii_flush(void)
{
    if (g_decoupled && g_pres_mtx)
        SDL_LockMutex(g_pres_mtx);
    g_ascii_head = 0;
    g_ascii_tail = 0;
    if (g_decoupled && g_pres_mtx)
        SDL_UnlockMutex(g_pres_mtx);
}

static int16_t clamp_i16(int32_t v)
{
    if (v > 32767)
        return 32767;
    if (v < -32768)
        return -32768;
    return (int16_t)v;
}

void guimo_hal_mix_stereo_i16(int16_t *out_interleaved, int32_t frames,
                              const int32_t *left, const int32_t *right,
                              const int32_t *sfx)
{
    if (!out_interleaved || frames <= 0)
        return;
    for (int32_t i = 0; i < frames; i++) {
        int32_t l = (left ? left[i] : 0) + (sfx ? sfx[i] : 0);
        int32_t r = (right ? right[i] : 0) + (sfx ? sfx[i] : 0);
        out_interleaved[i * 2 + 0] = clamp_i16(l * 64);
        out_interleaved[i * 2 + 1] = clamp_i16(r * 64);
    }
}

void guimo_hal_audio_set_callback(GuimoAudioFillFn fn, void *userdata)
{
    if (g_audio_dev != 0)
        SDL_LockAudioDevice(g_audio_dev);
    g_audio_cb = fn;
    g_audio_ud = userdata;
    if (g_audio_dev != 0)
        SDL_UnlockAudioDevice(g_audio_dev);
}

static void sdl_audio_cb(void *userdata, Uint8 *stream, int len)
{
    (void)userdata;
    if (!stream || len <= 0)
        return;
    memset(stream, 0, (size_t)len);
    if (g_audio_cb) {
        int32_t frames = len / (int)(sizeof(int16_t) * 2);
        g_audio_cb((int16_t *)(void *)stream, frames, g_audio_ud);
    }
}

bool guimo_hal_audio_init(int32_t sample_rate)
{
    if (g_headless)
        return true;
    if (g_audio_dev != 0)
        return true;
    SDL_AudioSpec want;
    memset(&want, 0, sizeof(want));
    want.freq = (sample_rate > 0) ? sample_rate : 22050;
    want.format = AUDIO_S16LSB;
    want.channels = 2;
    want.samples = 512;
    want.callback = sdl_audio_cb;
    g_audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (g_audio_dev == 0)
        return false;
    SDL_PauseAudioDevice(g_audio_dev, 0);
    return true;
}

void guimo_hal_audio_shutdown(void)
{
    if (g_audio_dev != 0) {
        SDL_CloseAudioDevice(g_audio_dev);
        g_audio_dev = 0;
    }
}

static uint32_t dac6_to_argb(uint8_t r6, uint8_t g6, uint8_t b6)
{
    uint32_t r = ((uint32_t)(r6 & 63u) << 2) | ((uint32_t)(r6 & 63u) >> 4);
    uint32_t g = ((uint32_t)(g6 & 63u) << 2) | ((uint32_t)(g6 & 63u) >> 4);
    uint32_t b = ((uint32_t)(b6 & 63u) << 2) | ((uint32_t)(b6 & 63u) >> 4);
    return 0xFF000000u | (r << 16) | (g << 8) | b;
}

static void init_default_palette(void)
{
    for (int i = 0; i < 256; i++) {
        uint8_t v = (uint8_t)(i >> 2);
        g_palette_argb[i] = dac6_to_argb(v, v, v);
    }
}

static void init_harness(void)
{
    g_script_len = 0;
    g_frame_count = 0;
    g_max_frames = 0;
    g_dump_every = 1;
    g_dump_dir = getenv("GUIMO_DUMP_DIR");
    g_perf_path = getenv("GUIMO_PERF_LOG");
    if (g_perf_path && !*g_perf_path)
        g_perf_path = NULL;
    g_perf_len = 0;
    g_perf_dumped = false;
    g_perf_p_last_us = 0;
    g_perf_g_last_us = 0;
    g_perf_g_wake_us = 0;
    g_perf_p_last_seq = 0;
    if (g_perf_path)
        atexit(hal_perf_dump);
    const char *mf = getenv("GUIMO_MAX_FRAMES");
    if (mf && *mf)
        g_max_frames = (uint32_t)strtoul(mf, NULL, 0);
    const char *de = getenv("GUIMO_DUMP_EVERY");
    if (de && *de) {
        uint32_t v = (uint32_t)strtoul(de, NULL, 0);
        if (v > 0)
            g_dump_every = v;
    }
    const char *sc = getenv("GUIMO_SCRIPT");
    if (sc && *sc) {
        const char *p = sc;
        while (*p && g_script_len < 64) {
            unsigned int f = 0, code = 0, dur = 1;
            int n = sscanf(p, "%u:%x:%u", &f, &code, &dur);
            if (n >= 2) {
                g_script[g_script_len].start_frame = f;
                g_script[g_script_len].dur_polls = (dur > 0) ? dur : 2;
                g_script[g_script_len].polls_held = 0;
                g_script[g_script_len].scancode = (uint8_t)(code & 0x7fu);
                g_script[g_script_len].state = 0;
                g_script_len++;
            }
            const char *comma = strchr(p, ',');
            if (!comma)
                break;
            p = comma + 1;
        }
    }
    if (g_dump_dir && *g_dump_dir) {
        char path[512];
        snprintf(path, sizeof(path), "%s/trace.log", g_dump_dir);
        g_trace_fp = fopen(path, "w");
    }
}

static void harness_apply_script(void)
{
    if (g_script_len == 0)
        return;
    for (int i = 0; i < g_script_len; i++) {
        GuimoScriptEvent *ev = &g_script[i];
        if (ev->state == 0 && g_frame_count >= ev->start_frame) {
            ev->state = 1;
            ev->polls_held = 0;
            g_85134[ev->scancode] = 1u;
            g_851b4[ev->scancode] = 1u;
            guimo_rec_record_key(ev->scancode, 1u);
            hal_ascii_push(at_scancode_to_ascii(ev->scancode));
        } else if (ev->state == 1) {
            ev->polls_held++;
            if (ev->polls_held >= ev->dur_polls) {
                ev->state = 2;
                g_85134[ev->scancode] = 0u;
                g_851b4[ev->scancode] = 0u;
                guimo_rec_record_key(ev->scancode, 0u);
            }
        }
    }
}

static void hal_stage_pal_fade_gray(const uint32_t *pal, bool voyage_on,
                                    float *out_fade, bool *out_gray)
{
    uint8_t r104 = pal ? (uint8_t)((pal[104] >> 16) & 0xFFu) : 7u;
    uint8_t g104 = pal ? (uint8_t)((pal[104] >> 8) & 0xFFu) : 155u;
    uint8_t b104 = pal ? (uint8_t)(pal[104] & 0xFFu) : 0u;
    bool gray = false;
    float fade = 1.0f;
    if (voyage_on && pal) {
        uint8_t r40  = (uint8_t)((pal[40]  >> 16) & 0xFFu);
        uint8_t g40  = (uint8_t)((pal[40]  >> 8)  & 0xFFu);
        uint8_t b40  = (uint8_t)( pal[40]         & 0xFFu);
        uint8_t r128 = (uint8_t)((pal[128] >> 16) & 0xFFu);
        uint8_t g128 = (uint8_t)((pal[128] >> 8)  & 0xFFu);
        uint8_t b128 = (uint8_t)( pal[128]        & 0xFFu);
        uint8_t r16  = (uint8_t)((pal[16]  >> 16) & 0xFFu);
        gray = (r104 == g104 && g104 == b104 &&
                r40  == g40  && g40  == b40  &&
                r128 == g128 && g128 == b128 &&
                (r16 > 0u || g104 > 0u || r40 > 0u));
        fade = gray ? ((float)r16 / 196.0f) : ((float)r16 / 236.0f);
    } else {
        gray = (r104 == g104 && g104 == b104 && g104 > 0u);
        fade = gray ? ((float)g104 / 108.0f) : ((float)g104 / 143.0f);
    }
    if (fade < 0.0f) fade = 0.0f;
    if (fade > 1.0f) fade = 1.0f;
    if (out_fade) *out_fade = fade;
    if (out_gray) *out_gray = gray;
}

static void hal_voyage_build_table(const uint8_t saved_pal768[768])
{
    for (int i = 0; i < 256; i++) {
        uint32_t c = dac6_to_argb((uint8_t)(saved_pal768[i * 3 + 0] >> 2),
                                  (uint8_t)(saved_pal768[i * 3 + 1] >> 2),
                                  (uint8_t)(saved_pal768[i * 3 + 2] >> 2));
        g_voyage_base_rgb[i][0] = (uint8_t)((c >> 16) & 0xFFu);
        g_voyage_base_rgb[i][1] = (uint8_t)((c >> 8)  & 0xFFu);
        g_voyage_base_rgb[i][2] = (uint8_t)( c        & 0xFFu);
    }

    /* Deduplicate palette entries preferring main stage ramps (16..239) over
     * EGA/debug indices (1..15, 240..255), while keeping index 0 = black. */
    uint8_t uniq_idx[256];
    int uniq_cnt = 0;
    uint8_t order[256];
    int oi = 0;
    order[oi++] = 0u;
    for (int i = 16; i < 240; i++) order[oi++] = (uint8_t)i;
    for (int i = 1;  i < 16;  i++) order[oi++] = (uint8_t)i;
    for (int i = 240; i < 256; i++) order[oi++] = (uint8_t)i;

    for (int k = 0; k < 256; k++) {
        uint8_t idx = order[k];
        uint8_t r = g_voyage_base_rgb[idx][0];
        uint8_t g = g_voyage_base_rgb[idx][1];
        uint8_t b = g_voyage_base_rgb[idx][2];
        bool dup = false;
        for (int j = 0; j < uniq_cnt; j++) {
            uint8_t ui = uniq_idx[j];
            if (g_voyage_base_rgb[ui][0] == r &&
                g_voyage_base_rgb[ui][1] == g &&
                g_voyage_base_rgb[ui][2] == b) {
                dup = true;
                break;
            }
        }
        if (!dup)
            uniq_idx[uniq_cnt++] = idx;
    }

    /* Precompute top-4 inverse-distance weights for every 16x16x16 grid point. */
    const float sig2 = 18.0f * 18.0f;
    for (int bi = 0; bi < GUIMO_VOYAGE_LUT_N; bi++) {
        int b = bi * 17;
        for (int gi = 0; gi < GUIMO_VOYAGE_LUT_N; gi++) {
            int g = gi * 17;
            for (int ri = 0; ri < GUIMO_VOYAGE_LUT_N; ri++) {
                int r = ri * 17;
                int best_d2[4] = { 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF };
                uint8_t best_idx[4] = { 0u, 0u, 0u, 0u };
                for (int u = 0; u < uniq_cnt; u++) {
                    uint8_t idx = uniq_idx[u];
                    int dr = r - (int)g_voyage_base_rgb[idx][0];
                    int dg = g - (int)g_voyage_base_rgb[idx][1];
                    int db = b - (int)g_voyage_base_rgb[idx][2];
                    int d2 = dr * dr + dg * dg + db * db;
                    if (d2 < best_d2[3]) {
                        int pos = 3;
                        while (pos > 0 && d2 < best_d2[pos - 1]) {
                            best_d2[pos]  = best_d2[pos - 1];
                            best_idx[pos] = best_idx[pos - 1];
                            pos--;
                        }
                        best_d2[pos]  = d2;
                        best_idx[pos] = idx;
                    }
                }
                int p = (bi * GUIMO_VOYAGE_LUT_N + gi) * GUIMO_VOYAGE_LUT_N + ri;
                float wsum = 0.0f;
                for (int k = 0; k < 4; k++) {
                    g_voyage_tbl_idx[p][k] = best_idx[k];
                    float w = 1.0f / ((float)best_d2[k] + sig2);
                    g_voyage_tbl_w[p][k] = w;
                    wsum += w;
                }
                float inv_w = (wsum > 0.0f) ? (1.0f / wsum) : 0.25f;
                for (int k = 0; k < 4; k++)
                    g_voyage_tbl_w[p][k] *= inv_w;

                /* Initialize identity LUT entry until first live palette eval. */
                uint8_t *dst = g_voyage_lut_rgba + ((size_t)gi * 256u + (size_t)(bi * 16 + ri)) * 4u;
                dst[0] = (uint8_t)r;
                dst[1] = (uint8_t)g;
                dst[2] = (uint8_t)b;
                dst[3] = 255u;
            }
        }
    }
    g_voyage_lut_valid = true;
}

static uint32_t hal_voyage_compute_sig(const uint32_t *pal)
{
    static const uint8_t probes[7] = { 16u, 40u, 96u, 104u, 128u, 144u, 208u };
    uint32_t h = 2166136261u;
    for (int i = 0; i < 7; i++) {
        uint32_t c = pal[probes[i]];
        uint32_t q = (((c >> 20) & 0xFu) << 8) |
                     (((c >> 12) & 0xFu) << 4) |
                     (((c >> 4)  & 0xFu));
        h ^= q;
        h *= 16777619u;
    }
    return h | 1u;
}

static void hal_voyage_refresh_lut_game(void)
{
    if (!g_voyage_active || !g_voyage_lut_valid)
        return;
    if (g_voyage_lut_pal_seq == g_game_pal_seq)
        return;

    float fade = 1.0f;
    bool gray = false;
    hal_stage_pal_fade_gray(g_palette_argb, true, &fade, &gray);
    g_voyage_lut_pal_seq = g_game_pal_seq;
    if (gray || fade < 0.98f)
        return;

    float delta[256][3];
    for (int i = 0; i < 256; i++) {
        uint32_t c = g_palette_argb[i];
        delta[i][0] = (float)((int)((c >> 16) & 0xFFu) - (int)g_voyage_base_rgb[i][0]);
        delta[i][1] = (float)((int)((c >> 8)  & 0xFFu) - (int)g_voyage_base_rgb[i][1]);
        delta[i][2] = (float)((int)( c        & 0xFFu) - (int)g_voyage_base_rgb[i][2]);
    }

    for (int bi = 0; bi < GUIMO_VOYAGE_LUT_N; bi++) {
        int b0 = bi * 17;
        for (int gi = 0; gi < GUIMO_VOYAGE_LUT_N; gi++) {
            int g0 = gi * 17;
            uint8_t *row = g_voyage_lut_rgba + ((size_t)gi * 256u + (size_t)(bi * 16)) * 4u;
            for (int ri = 0; ri < GUIMO_VOYAGE_LUT_N; ri++) {
                int p = (bi * GUIMO_VOYAGE_LUT_N + gi) * GUIMO_VOYAGE_LUT_N + ri;
                const uint8_t *idx = g_voyage_tbl_idx[p];
                const float *w = g_voyage_tbl_w[p];
                float dr = w[0] * delta[idx[0]][0] + w[1] * delta[idx[1]][0] +
                           w[2] * delta[idx[2]][0] + w[3] * delta[idx[3]][0];
                float dg = w[0] * delta[idx[0]][1] + w[1] * delta[idx[1]][1] +
                           w[2] * delta[idx[2]][1] + w[3] * delta[idx[3]][1];
                float db = w[0] * delta[idx[0]][2] + w[1] * delta[idx[1]][2] +
                           w[2] * delta[idx[2]][2] + w[3] * delta[idx[3]][2];
                int rr = ri * 17 + (int)(dr >= 0.0f ? (dr + 0.5f) : (dr - 0.5f));
                int gg = g0      + (int)(dg >= 0.0f ? (dg + 0.5f) : (dg - 0.5f));
                int bb = b0      + (int)(db >= 0.0f ? (db + 0.5f) : (db - 0.5f));
                if (rr < 0) rr = 0; else if (rr > 255) rr = 255;
                if (gg < 0) gg = 0; else if (gg > 255) gg = 255;
                if (bb < 0) bb = 0; else if (bb > 255) bb = 255;
                row[ri * 4 + 0] = (uint8_t)rr;
                row[ri * 4 + 1] = (uint8_t)gg;
                row[ri * 4 + 2] = (uint8_t)bb;
                row[ri * 4 + 3] = 255u;
            }
        }
    }
    g_voyage_lut_sig = hal_voyage_compute_sig(g_palette_argb);
    g_voyage_seq++;
}

static inline void hal_voyage_apply_rgb(const uint8_t *lut,
                                        uint8_t r, uint8_t g, uint8_t b,
                                        float *out_r, float *out_g, float *out_b)
{
    float fr = (float)r * (15.0f / 255.0f);
    float fg = (float)g * (15.0f / 255.0f);
    float fb = (float)b * (15.0f / 255.0f);
    int r0 = (int)fr; if (r0 > 15) r0 = 15;
    int g0 = (int)fg; if (g0 > 15) g0 = 15;
    int b0 = (int)fb; if (b0 > 15) b0 = 15;
    int r1 = (r0 < 15) ? (r0 + 1) : 15;
    int g1 = (g0 < 15) ? (g0 + 1) : 15;
    int b1 = (b0 < 15) ? (b0 + 1) : 15;
    float dr = fr - (float)r0;
    float dg = fg - (float)g0;
    float db = fb - (float)b0;

    const uint8_t *c000 = lut + ((size_t)g0 * 256u + (size_t)(b0 * 16 + r0)) * 4u;
    const uint8_t *c100 = lut + ((size_t)g0 * 256u + (size_t)(b0 * 16 + r1)) * 4u;
    const uint8_t *c010 = lut + ((size_t)g1 * 256u + (size_t)(b0 * 16 + r0)) * 4u;
    const uint8_t *c110 = lut + ((size_t)g1 * 256u + (size_t)(b0 * 16 + r1)) * 4u;
    const uint8_t *c001 = lut + ((size_t)g0 * 256u + (size_t)(b1 * 16 + r0)) * 4u;
    const uint8_t *c101 = lut + ((size_t)g0 * 256u + (size_t)(b1 * 16 + r1)) * 4u;
    const uint8_t *c011 = lut + ((size_t)g1 * 256u + (size_t)(b1 * 16 + r0)) * 4u;
    const uint8_t *c111 = lut + ((size_t)g1 * 256u + (size_t)(b1 * 16 + r1)) * 4u;

    float res[3];
    for (int ch = 0; ch < 3; ch++) {
        float c00 = (float)c000[ch] + ((float)c100[ch] - (float)c000[ch]) * dr;
        float c10 = (float)c010[ch] + ((float)c110[ch] - (float)c010[ch]) * dr;
        float c01 = (float)c001[ch] + ((float)c101[ch] - (float)c001[ch]) * dr;
        float c11 = (float)c011[ch] + ((float)c111[ch] - (float)c011[ch]) * dr;
        float c0  = c00 + (c10 - c00) * dg;
        float c1  = c01 + (c11 - c01) * dg;
        res[ch]   = c0  + (c1  - c0)  * db;
    }
    *out_r = res[0];
    *out_g = res[1];
    *out_b = res[2];
}

static void hal_voyage_apply_rgba_inplace(uint8_t *rgba, size_t npix,
                                          const uint8_t *lut, bool gray)
{
    if (!rgba || !lut)
        return;
    for (size_t i = 0; i < npix; i++) {
        uint8_t *p = rgba + i * 4u;
        if (p[3] == 0u)
            continue;
        float sr = 0.0f, sg = 0.0f, sb = 0.0f;
        hal_voyage_apply_rgb(lut, p[0], p[1], p[2], &sr, &sg, &sb);
        if (gray) {
            float lum = sr * 0.21f + sg * 0.72f + sb * 0.07f;
            uint8_t l = (uint8_t)(lum + 0.5f);
            p[0] = l; p[1] = l; p[2] = l;
        } else {
            p[0] = (uint8_t)(sr + 0.5f);
            p[1] = (uint8_t)(sg + 0.5f);
            p[2] = (uint8_t)(sb + 0.5f);
        }
    }
}

static void hal_voyage_force_reset(void)
{
    if (!g_voyage_active && g_voyage_refcount == 0)
        return;
    g_voyage_refcount = 0;
    g_voyage_active = false;
    g_voyage_lut_valid = false;
    g_voyage_lut_pal_seq = 0;
    g_voyage_lut_sig = 0;
    g_voyage_seq++;
    if (g_decoupled && g_pres_mtx) {
        SDL_LockMutex(g_pres_mtx);
        g_shared_voyage_active = false;
        g_shared_voyage_sig = 0;
        g_shared_voyage_seq = g_voyage_seq;
        if (g_frame_cond)
            SDL_CondSignal(g_frame_cond);
        SDL_UnlockMutex(g_pres_mtx);
    }
}

static void harness_blend_tile_layer_rgb(uint8_t *rgb, int32_t w, int32_t h,
                                         int layer, float fade, bool gray,
                                         const uint8_t *voyage_lut)
{
    if (!g_htiles_loaded || g_htiles_num_banks <= 0 || layer < 0 || layer > 1)
        return;
    int32_t cnt = g_htiles_cnt[layer];
    for (int32_t i = 0; i < cnt && i < GUIMO_HIRES_TILES_MAX; i++) {
        const GuimoHiresTileDraw *td = &g_htiles_list[layer][i];
        const uint8_t *bsrc = NULL;
        int32_t bw = 0, bh = 0, cols = 20, rows = 12;
        if (td->bank == GUIMO_HIRES_TILE_TRUNK_BANK) {
            bsrc = g_htiles_trunk_rgba;
            bw   = g_htiles_trunk_w;
            bh   = g_htiles_trunk_h;
            cols = GUIMO_HIRES_TRUNK_COLS;
            rows = GUIMO_HIRES_TRUNK_ROWS;
        } else {
            int b = (int)td->bank;
            if (b < 0 || b >= g_htiles_num_banks)
                continue;
            bsrc = g_htiles_bank_rgba[b];
            bw   = g_htiles_bank_w[b];
            bh   = g_htiles_bank_h[b];
        }
        if (!bsrc || bw <= 0 || bh <= 0 || (bw % cols) != 0 || (bh % rows) != 0)
            continue;
        int32_t tw = bw / cols;
        int32_t th = bh / rows;
        int32_t tx0 = (int32_t)td->col * tw;
        int32_t ty0 = (int32_t)td->row * th;
        int32_t sx0 = (int32_t)td->sx;
        int32_t sy0 = (int32_t)td->sy;
        for (int32_t dy = 0; dy < 16; dy++) {
            int32_t py = sy0 + dy;
            if (py < 0 || py >= h)
                continue;
            int32_t sy = ty0 + (dy * th) / 16;
            const uint8_t *srow = bsrc + ((size_t)sy * (size_t)bw + (size_t)tx0) * 4u;
            uint8_t *drow = rgb + (size_t)py * (size_t)w * 3u;
            for (int32_t dx = 0; dx < 16; dx++) {
                int32_t px = sx0 + dx;
                if (px < 0 || px >= w)
                    continue;
                int32_t sx = (dx * tw) / 16;
                const uint8_t *sp = srow + (size_t)sx * 4u;
                uint32_t a = sp[3];
                if (a == 0u)
                    continue;
                float sr = (float)sp[0], sg = (float)sp[1], sb = (float)sp[2];
                if (voyage_lut)
                    hal_voyage_apply_rgb(voyage_lut, sp[0], sp[1], sp[2], &sr, &sg, &sb);
                if (gray) {
                    float lum = sr * 0.21f + sg * 0.72f + sb * 0.07f;
                    sr = sg = sb = lum;
                }
                sr *= fade; sg *= fade; sb *= fade;
                uint8_t *dp = drow + (size_t)px * 3u;
                if (a == 255u) {
                    dp[0] = (uint8_t)(sr + 0.5f);
                    dp[1] = (uint8_t)(sg + 0.5f);
                    dp[2] = (uint8_t)(sb + 0.5f);
                } else {
                    uint32_t ia = 255u - a;
                    dp[0] = (uint8_t)(((uint32_t)(sr + 0.5f) * a + (uint32_t)dp[0] * ia) / 255u);
                    dp[1] = (uint8_t)(((uint32_t)(sg + 0.5f) * a + (uint32_t)dp[1] * ia) / 255u);
                    dp[2] = (uint8_t)(((uint32_t)(sb + 0.5f) * a + (uint32_t)dp[2] * ia) / 255u);
                }
            }
        }
    }
}

static void harness_dump_frame(const char *tag)
{
    g_frame_count++;
    if (!guimo_rec_is_recording())
        harness_apply_script();

    uint32_t crc = 0;
    bool have_crc = false;
    if (guimo_rec_is_recording() || guimo_rec_is_replaying()) {
        crc = guimo_hal_frame_crc32();
        have_crc = true;
        if (guimo_rec_on_frame(g_frame_count, crc)) {
            uint32_t fc = 0, cm = 0, rm = 0;
            guimo_rec_get_stats(&fc, &cm, &rm);
            if (g_trace_fp) {
                fclose(g_trace_fp);
                g_trace_fp = NULL;
            }
            if (g_decoupled && g_quit_unwind_fn) {
                g_quit_req = true;
                g_quit_unwind_fn((cm == 0 && rm == 0) ? 0 : 2);
            }
            guimo_rec_stop();
            exit((cm == 0 && rm == 0) ? 0 : 2);
        }
    }

    if (g_dump_dir && *g_dump_dir && (g_frame_count % g_dump_every == 0 || g_frame_count <= 5)) {
        char path[512];
        snprintf(path, sizeof(path), "%s/frame_%05u.ppm", g_dump_dir, g_frame_count);
        FILE *fp = fopen(path, "wb");
        if (fp) {
            if (g_ov_frame_active && g_ov_buf[g_ov_game_idx] && g_ov_w > 0 && g_ov_h > 0) {
                fprintf(fp, "P6\n%d %d\n255\n", g_ov_w, g_ov_h);
                const uint8_t *ov_src = g_ov_buf[g_ov_game_idx];
                bool dump_hires_stage = ((g_sbg_loaded && g_sbg_frame_on && g_sbg_rgba != NULL) ||
                                         (g_htiles_loaded && g_htiles_num_banks > 0));
                if (dump_hires_stage) {
                    uint8_t *comp = (uint8_t *)calloc((size_t)g_ov_w * (size_t)g_ov_h, 3u);
                    if (comp) {
                        hal_voyage_refresh_lut_game();
                        const uint8_t *vlut = (g_voyage_active && g_voyage_lut_valid) ? g_voyage_lut_rgba : NULL;
                        float fade = 1.0f;
                        bool gray = false;
                        hal_stage_pal_fade_gray(g_palette_argb, vlut != NULL, &fade, &gray);
                        if (g_sbg_loaded && g_sbg_frame_on && g_sbg_rgba && g_sbg_w > 0 && g_sbg_h > 0) {
                            int x0 = (int)(g_sbg_vx0 * (float)g_ov_w + 0.5f);
                            int y0 = (int)(g_sbg_vy0 * (float)g_ov_h + 0.5f);
                            int x1 = (int)(g_sbg_vx1 * (float)g_ov_w + 0.5f);
                            int y1 = (int)(g_sbg_vy1 * (float)g_ov_h + 0.5f);
                            if (x0 < 0) x0 = 0;
                            if (y0 < 0) y0 = 0;
                            if (x1 > g_ov_w) x1 = g_ov_w;
                            if (y1 > g_ov_h) y1 = g_ov_h;
                            int bw = x1 - x0, bh = y1 - y0;
                            if (bw > 0 && bh > 0) {
                                for (int y = y0; y < y1; y++) {
                                    float fv = g_sbg_v0 + (g_sbg_v1 - g_sbg_v0) * ((float)(y - y0) / (float)bh);
                                    int sy = (int)(fv * (float)g_sbg_h);
                                    if (sy < 0) sy = 0; else if (sy >= g_sbg_h) sy = g_sbg_h - 1;
                                    const uint8_t *srow = g_sbg_rgba + (size_t)sy * (size_t)g_sbg_w * 4u;
                                    uint8_t *drow = comp + (size_t)y * (size_t)g_ov_w * 3u;
                                    for (int x = x0; x < x1; x++) {
                                        float fu = g_sbg_u0 + (g_sbg_u1 - g_sbg_u0) * ((float)(x - x0) / (float)bw);
                                        int sx = (int)(fu * (float)g_sbg_w);
                                        if (sx < 0) sx = 0; else if (sx >= g_sbg_w) sx = g_sbg_w - 1;
                                        const uint8_t *sp = srow + (size_t)sx * 4u;
                                        float sr = (float)sp[0], sg = (float)sp[1], sb = (float)sp[2];
                                        if (vlut)
                                            hal_voyage_apply_rgb(vlut, sp[0], sp[1], sp[2], &sr, &sg, &sb);
                                        if (gray) {
                                            float lum = sr * 0.21f + sg * 0.72f + sb * 0.07f;
                                            sr = sg = sb = lum;
                                        }
                                        drow[x * 3 + 0] = (uint8_t)(sr * fade + 0.5f);
                                        drow[x * 3 + 1] = (uint8_t)(sg * fade + 0.5f);
                                        drow[x * 3 + 2] = (uint8_t)(sb * fade + 0.5f);
                                    }
                                }
                            }
                        }
                        harness_blend_tile_layer_rgb(comp, g_ov_w, g_ov_h, 0, fade, gray, vlut);
                        for (int y = 0; y < g_ov_h; y++) {
                            const uint8_t *src = ov_src + (size_t)y * (size_t)g_ov_w;
                            uint8_t *dst = comp + (size_t)y * (size_t)g_ov_w * 3u;
                            for (int x = 0; x < g_ov_w; x++) {
                                uint8_t idx = src[x];
                                if (idx != 0u) {
                                    uint32_t c = g_palette_argb[idx];
                                    dst[x * 3 + 0] = (uint8_t)((c >> 16) & 0xFFu);
                                    dst[x * 3 + 1] = (uint8_t)((c >> 8) & 0xFFu);
                                    dst[x * 3 + 2] = (uint8_t)(c & 0xFFu);
                                }
                            }
                        }
                        harness_blend_tile_layer_rgb(comp, g_ov_w, g_ov_h, 1, fade, gray, vlut);
                        fwrite(comp, 1, (size_t)g_ov_w * (size_t)g_ov_h * 3u, fp);
                        free(comp);
                    }
                } else {
                    uint8_t row[GUIMO_OV_MAX_W * 3];
                    for (int y = 0; y < g_ov_h; y++) {
                        const uint8_t *src = ov_src + y * g_ov_w;
                        for (int x = 0; x < g_ov_w; x++) {
                            uint32_t c = g_palette_argb[src[x]];
                            row[x * 3 + 0] = (uint8_t)((c >> 16) & 0xFFu);
                            row[x * 3 + 1] = (uint8_t)((c >> 8) & 0xFFu);
                            row[x * 3 + 2] = (uint8_t)(c & 0xFFu);
                        }
                        fwrite(row, 1, (size_t)g_ov_w * 3u, fp);
                    }
                }
            } else {
                fprintf(fp, "P6\n%d %d\n255\n", GUIMO_SCREEN_W, GUIMO_SCREEN_H);
                uint8_t rgb[GUIMO_SCREEN_W * 3];
                for (int y = 0; y < GUIMO_SCREEN_H; y++) {
                    for (int x = 0; x < GUIMO_SCREEN_W; x++) {
                        uint32_t c = g_palette_argb[g_vram[y * GUIMO_SCREEN_W + x]];
                        rgb[x * 3 + 0] = (uint8_t)((c >> 16) & 0xFFu);
                        rgb[x * 3 + 1] = (uint8_t)((c >> 8) & 0xFFu);
                        rgb[x * 3 + 2] = (uint8_t)(c & 0xFFu);
                    }
                    fwrite(rgb, 1, sizeof(rgb), fp);
                }
            }
            fclose(fp);
        }
        if (g_trace_fp) {
            if (!have_crc)
                crc = guimo_hal_frame_crc32();
            fprintf(g_trace_fp, "frame=%u tag=%s crc=0x%08x\n",
                    g_frame_count, tag, crc);
            fflush(g_trace_fp);
        }
    }

    if (g_max_frames > 0 && g_frame_count >= g_max_frames) {
        if (g_trace_fp) {
            fclose(g_trace_fp);
            g_trace_fp = NULL;
        }
        hal_perf_dump();
        exit(0);
    }
}

static uint64_t hal_now_us(void)
{
    uint64_t freq = (uint64_t)SDL_GetPerformanceFrequency();
    uint64_t cnt  = (uint64_t)SDL_GetPerformanceCounter();
    if (freq == 0)
        return (uint64_t)SDL_GetTicks64() * 1000ULL;
    uint64_t sec = cnt / freq;
    uint64_t rem = cnt % freq;
    return sec * 1000000ULL + (rem * 1000000ULL) / freq;
}

static bool hal_has_video(void)
{
    return !g_headless && (g_use_gl || (g_renderer != NULL && g_texture != NULL));
}

static void hal_get_output_size(int *out_w, int *out_h)
{
    int w = 0, h = 0;
    if (g_use_gl && g_window)
        SDL_GL_GetDrawableSize(g_window, &w, &h);
    else if (g_renderer)
        SDL_GetRendererOutputSize(g_renderer, &w, &h);
    if ((w <= 0 || h <= 0) && g_window)
        SDL_GetWindowSize(g_window, &w, &h);
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
}

static bool hal_gl_load_fn(void *dst, const char *name)
{
    void *p = SDL_GL_GetProcAddress(name);
    if (!p)
        return false;
    memcpy(dst, &p, sizeof(p));
    return true;
}

static void hal_check_quit_unwind(void)
{
    if (!g_decoupled || !g_pres_mtx)
        return;
    SDL_LockMutex(g_pres_mtx);
    bool q = g_shared_quit;
    SDL_UnlockMutex(g_pres_mtx);
    if (q) {
        g_quit_req = true;
        guimo_rec_record_quit();
        if (g_quit_unwind_fn)
            g_quit_unwind_fn(0);
    }
}

/* 5x7 uppercase/digit bitmap rows (5 bits wide, MSB=left) for --fps-overlay */
static void hud_glyph_5x7(char ch, uint8_t rows[7])
{
    static const uint8_t d0[7] = {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E};
    static const uint8_t d1[7] = {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E};
    static const uint8_t d2[7] = {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F};
    static const uint8_t d3[7] = {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E};
    static const uint8_t d4[7] = {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02};
    static const uint8_t d5[7] = {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E};
    static const uint8_t d6[7] = {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E};
    static const uint8_t d7[7] = {0x1F,0x01,0x02,0x04,0x08,0x08,0x08};
    static const uint8_t d8[7] = {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E};
    static const uint8_t d9[7] = {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C};
    static const uint8_t lC[7] = {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E};
    static const uint8_t lD[7] = {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C};
    static const uint8_t lF[7] = {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10};
    static const uint8_t lG[7] = {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F};
    static const uint8_t lK[7] = {0x11,0x12,0x14,0x18,0x14,0x12,0x11};
    static const uint8_t lL[7] = {0x10,0x10,0x10,0x10,0x10,0x10,0x1F};
    static const uint8_t lM[7] = {0x11,0x1B,0x15,0x15,0x11,0x11,0x11};
    static const uint8_t lN[7] = {0x11,0x19,0x15,0x13,0x11,0x11,0x11};
    static const uint8_t lO[7] = {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E};
    static const uint8_t lP[7] = {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10};
    static const uint8_t lR[7] = {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11};
    static const uint8_t lS[7] = {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E};
    static const uint8_t lV[7] = {0x11,0x11,0x11,0x11,0x11,0x0A,0x04};
    static const uint8_t lY[7] = {0x11,0x11,0x0A,0x04,0x04,0x04,0x04};
    static const uint8_t sDot[7] = {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C};
    static const uint8_t sCol[7] = {0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00};
    static const uint8_t sPct[7] = {0x18,0x19,0x02,0x04,0x08,0x13,0x03};
    static const uint8_t sSl[7]  = {0x01,0x02,0x02,0x04,0x08,0x08,0x10};
    static const uint8_t sMin[7] = {0x00,0x00,0x00,0x1F,0x00,0x00,0x00};
    const uint8_t *src = NULL;
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
    switch (ch) {
    case '0': src = d0; break; case '1': src = d1; break;
    case '2': src = d2; break; case '3': src = d3; break;
    case '4': src = d4; break; case '5': src = d5; break;
    case '6': src = d6; break; case '7': src = d7; break;
    case '8': src = d8; break; case '9': src = d9; break;
    case 'C': src = lC; break; case 'D': src = lD; break;
    case 'F': src = lF; break; case 'G': src = lG; break;
    case 'K': src = lK; break; case 'L': src = lL; break;
    case 'M': src = lM; break; case 'N': src = lN; break;
    case 'O': src = lO; break; case 'P': src = lP; break;
    case 'R': src = lR; break; case 'S': src = lS; break;
    case 'V': src = lV; break; case 'Y': src = lY; break;
    case '.': src = sDot; break; case ':': src = sCol; break;
    case '%': src = sPct; break; case '/': src = sSl; break;
    case '-': src = sMin; break;
    default: break;
    }
    if (src)
        memcpy(rows, src, 7);
    else
        memset(rows, 0, 7);
}

static void hal_hud_render_text(const char *txt, uint32_t fg_rgba, uint32_t fg_argb)
{
    const uint32_t bg_rgba = 0xC8000000u;
    const uint32_t bg_argb = 0xC8000000u;
    for (int i = 0; i < GUIMO_HUD_W * GUIMO_HUD_H; i++) {
        g_hud_rgba[i] = bg_rgba;
        g_hud_argb[i] = bg_argb;
    }
    int cx = 4;
    for (const char *p = txt; *p && cx + 6 <= GUIMO_HUD_W; p++) {
        uint8_t rows[7];
        hud_glyph_5x7(*p, rows);
        for (int ry = 0; ry < 7; ry++) {
            uint8_t bits = rows[ry];
            int py = 2 + ry;
            for (int rx = 0; rx < 5; rx++) {
                if (bits & (0x10u >> rx)) {
                    int idx = py * GUIMO_HUD_W + (cx + rx);
                    g_hud_rgba[idx] = fg_rgba;
                    g_hud_argb[idx] = fg_argb;
                }
            }
        }
        cx += 6;
    }
    g_hud_dirty = true;
}

static void hal_hud_note_present(uint64_t now_us, uint32_t cur_seq)
{
    if (!g_fps_overlay)
        return;
    if (g_hud_win_t0_us == 0) {
        g_hud_win_t0_us = now_us;
        g_hud_last_p_us = now_us;
        g_hud_last_seq  = cur_seq;
        g_hud_seq_init  = true;
        g_hud_g_last    = g_hud_game_frames;
        hal_hud_render_text("P:--- G:--- --.-MS D:0% S:0%", 0xFF60FF60u, 0xFF60FF60u);
        return;
    }
    if (now_us >= g_hud_last_p_us) {
        uint32_t dt = (uint32_t)(now_us - g_hud_last_p_us);
        if (dt > g_hud_max_dt_us)
            g_hud_max_dt_us = dt;
    }
    g_hud_last_p_us = now_us;
    g_hud_p_frames++;
    if (g_hud_seq_init) {
        int32_t dseq = (int32_t)(cur_seq - g_hud_last_seq);
        if (dseq == 0)
            g_hud_dup_cnt++;
        else if (dseq >= 2)
            g_hud_skip_cnt++;
    }
    g_hud_last_seq = cur_seq;
    g_hud_seq_init = true;

    uint64_t span_us = (now_us >= g_hud_win_t0_us) ? (now_us - g_hud_win_t0_us) : 0;
    if (span_us >= 500000ULL && g_hud_p_frames > 0) {
        double sec = (double)span_us / 1000000.0;
        double p_hz = (double)g_hud_p_frames / sec;
        uint32_t g_now = g_hud_game_frames;
        double g_hz = (double)(g_now - g_hud_g_last) / sec;
        double max_ms = (double)g_hud_max_dt_us / 1000.0;
        unsigned dup_pct  = (unsigned)((100ULL * g_hud_dup_cnt  + g_hud_p_frames / 2) / g_hud_p_frames);
        unsigned skip_pct = (unsigned)((100ULL * g_hud_skip_cnt + g_hud_p_frames / 2) / g_hud_p_frames);
        const char *tag = g_no_vsync ? "NOVSYNC" : (g_game_vsync_locked ? "LOCK" : "VSYNC");
        char buf[64];
        snprintf(buf, sizeof(buf), "P:%4.1f G:%4.1f %4.1fMS D:%u%% S:%u%% %s",
                 p_hz, g_hz, max_ms, dup_pct, skip_pct, tag);
        uint32_t fg_rgba = 0xFF60FF60u; /* green (ABGR) */
        uint32_t fg_argb = 0xFF60FF60u; /* green (ARGB) */
        if (dup_pct + skip_pct >= 10u) {
            fg_rgba = 0xFF5088FFu; /* orange-red (ABGR) */
            fg_argb = 0xFFFF8850u; /* orange-red (ARGB) */
        } else if (dup_pct + skip_pct > 0u) {
            fg_rgba = 0xFF50F0FFu; /* yellow (ABGR) */
            fg_argb = 0xFFFFF050u; /* yellow (ARGB) */
        }
        hal_hud_render_text(buf, fg_rgba, fg_argb);

        g_hud_win_t0_us = now_us;
        g_hud_p_frames  = 0;
        g_hud_g_last    = g_now;
        g_hud_dup_cnt   = 0;
        g_hud_skip_cnt  = 0;
        g_hud_max_dt_us = 0;
    }
}

static void hal_gl_shutdown(void)
{
    if (g_gl_ctx) {
        if (g_gl_vram_tex) { g_gl.DeleteTextures(1, &g_gl_vram_tex); g_gl_vram_tex = 0; }
        if (g_gl_ov_tex[0] || g_gl_ov_tex[1]) {
            g_gl.DeleteTextures(2, g_gl_ov_tex);
            g_gl_ov_tex[0] = g_gl_ov_tex[1] = 0;
        }
        if (g_gl_pal_tex) { g_gl.DeleteTextures(1, &g_gl_pal_tex); g_gl_pal_tex = 0; }
        if (g_gl_mm_tex)    { g_gl.DeleteTextures(1, &g_gl_mm_tex);    g_gl_mm_tex    = 0; }
        if (g_gl_hud_tex)   { g_gl.DeleteTextures(1, &g_gl_hud_tex);   g_gl_hud_tex   = 0; }
        if (g_gl_hires_tex) { g_gl.DeleteTextures(1, &g_gl_hires_tex); g_gl_hires_tex = 0; }
        if (g_gl_hires_font_tex) { g_gl.DeleteTextures(1, &g_gl_hires_font_tex); g_gl_hires_font_tex = 0; g_gl_up_hires_font_id = 0; }
        if (g_gl_sbg_tex) { g_gl.DeleteTextures(1, &g_gl_sbg_tex); g_gl_sbg_tex = 0; g_gl_up_sbg_id = 0; }
        if (g_gl_voyage_lut_tex) {
            g_gl.DeleteTextures(1, &g_gl_voyage_lut_tex);
            g_gl_voyage_lut_tex = 0;
            g_gl_up_voyage_seq = 0;
        }
        for (int b = 0; b < GUIMO_HIRES_TILE_MAX_BANKS; b++) {
            if (g_gl_tile_tex[b]) {
                g_gl.DeleteTextures(1, &g_gl_tile_tex[b]);
                g_gl_tile_tex[b] = 0;
            }
            g_gl_up_tile_id[b] = 0;
            g_gl_tile_tw[b] = 0;
            g_gl_tile_th[b] = 0;
            g_gl_tile_div[b] = 0;
        }
        if (g_gl_trunk_tex) {
            g_gl.DeleteTextures(1, &g_gl_trunk_tex);
            g_gl_trunk_tex = 0;
            g_gl_up_trunk_id = 0;
            g_gl_trunk_tw = g_gl_trunk_th = 0;
            g_gl_trunk_div = 0;
        }
        if (g_gl_tile_hud_tex) {
            g_gl.DeleteTextures(1, &g_gl_tile_hud_tex);
            g_gl_tile_hud_tex = 0;
            g_gl_tile_hud_w = g_gl_tile_hud_h = 0;
            g_gl_up_tile_hud_seq = 0;
            g_gl_up_tile_hud_hash = 0;
            g_gl_tile_hud_hash_valid = false;
        }
        if (g_gl_vga_hud_tex) {
            g_gl.DeleteTextures(1, &g_gl_vga_hud_tex);
            g_gl_vga_hud_tex = 0;
            g_gl_up_vga_hud_seq = 0;
        }
        if (g_gl_prog)      { g_gl.DeleteProgram(g_gl_prog);           g_gl_prog      = 0; }
        if (g_gl_vs)        { g_gl.DeleteShader(g_gl_vs);              g_gl_vs        = 0; }
        if (g_gl_fs)        { g_gl.DeleteShader(g_gl_fs);              g_gl_fs        = 0; }
        SDL_GL_DeleteContext(g_gl_ctx);
        g_gl_ctx = NULL;
    }
    g_use_gl = false;
    g_gl_ov_w = 0;
    g_gl_ov_h = 0;
    g_gl_ov_slot = 0;
    g_gl_ov_valid[0] = g_gl_ov_valid[1] = false;
    g_gl_hires_w = 0;
    g_gl_hires_h = 0;
    g_gl_up_ov_seq = 0;
    g_gl_up_vram_seq = 0;
    g_gl_up_pal_seq = 0;
    g_gl_up_mm_seq = 0;
    g_gl_up_hires_seq = 0;
}

static bool hal_env_enabled(const char *name)
{
    const char *v = getenv(name);
    return (v != NULL && v[0] != '\0' && strcmp(v, "0") != 0);
}

static bool hal_gl_init(SDL_Window *win)
{
    if (hal_env_enabled("GUIMO_NO_GL"))
        return false;
    memset(&g_gl, 0, sizeof(g_gl));
    g_gl_ctx = SDL_GL_CreateContext(win);
    if (!g_gl_ctx)
        return false;

    bool ok = true;
    ok &= hal_gl_load_fn(&g_gl.Viewport,               "glViewport");
    ok &= hal_gl_load_fn(&g_gl.ClearColor,             "glClearColor");
    ok &= hal_gl_load_fn(&g_gl.Clear,                  "glClear");
    ok &= hal_gl_load_fn(&g_gl.Enable,                 "glEnable");
    ok &= hal_gl_load_fn(&g_gl.Disable,                "glDisable");
    ok &= hal_gl_load_fn(&g_gl.BlendFunc,              "glBlendFunc");
    ok &= hal_gl_load_fn(&g_gl.PixelStorei,            "glPixelStorei");
    ok &= hal_gl_load_fn(&g_gl.GenTextures,            "glGenTextures");
    ok &= hal_gl_load_fn(&g_gl.DeleteTextures,         "glDeleteTextures");
    ok &= hal_gl_load_fn(&g_gl.BindTexture,            "glBindTexture");
    ok &= hal_gl_load_fn(&g_gl.TexParameteri,          "glTexParameteri");
    ok &= hal_gl_load_fn(&g_gl.TexImage2D,             "glTexImage2D");
    ok &= hal_gl_load_fn(&g_gl.TexSubImage2D,          "glTexSubImage2D");
    ok &= hal_gl_load_fn(&g_gl.ActiveTexture,          "glActiveTexture");
    ok &= hal_gl_load_fn(&g_gl.DrawArrays,             "glDrawArrays");
    ok &= hal_gl_load_fn(&g_gl.CreateShader,           "glCreateShader");
    ok &= hal_gl_load_fn(&g_gl.ShaderSource,           "glShaderSource");
    ok &= hal_gl_load_fn(&g_gl.CompileShader,          "glCompileShader");
    ok &= hal_gl_load_fn(&g_gl.GetShaderiv,            "glGetShaderiv");
    ok &= hal_gl_load_fn(&g_gl.DeleteShader,           "glDeleteShader");
    ok &= hal_gl_load_fn(&g_gl.CreateProgram,          "glCreateProgram");
    ok &= hal_gl_load_fn(&g_gl.AttachShader,           "glAttachShader");
    ok &= hal_gl_load_fn(&g_gl.BindAttribLocation,     "glBindAttribLocation");
    ok &= hal_gl_load_fn(&g_gl.LinkProgram,            "glLinkProgram");
    ok &= hal_gl_load_fn(&g_gl.GetProgramiv,           "glGetProgramiv");
    ok &= hal_gl_load_fn(&g_gl.UseProgram,             "glUseProgram");
    ok &= hal_gl_load_fn(&g_gl.DeleteProgram,          "glDeleteProgram");
    ok &= hal_gl_load_fn(&g_gl.GetUniformLocation,     "glGetUniformLocation");
    ok &= hal_gl_load_fn(&g_gl.Uniform1i,              "glUniform1i");
    ok &= hal_gl_load_fn(&g_gl.Uniform1f,              "glUniform1f");
    ok &= hal_gl_load_fn(&g_gl.EnableVertexAttribArray,"glEnableVertexAttribArray");
    ok &= hal_gl_load_fn(&g_gl.VertexAttribPointer,    "glVertexAttribPointer");
    if (!ok) {
        hal_gl_shutdown();
        return false;
    }

    const char *vs_src =
        "#version 120\n"
        "attribute vec2 a_pos;\n"
        "attribute vec2 a_uv;\n"
        "varying vec2 v_uv;\n"
        "void main() {\n"
        "    v_uv = a_uv;\n"
        "    gl_Position = vec4(a_pos, 0.0, 1.0);\n"
        "}\n";
    const char *fs_src =
        "#version 120\n"
        "uniform sampler2D u_idx;\n"
        "uniform sampler2D u_pal;\n"
        "uniform sampler2D u_lut;\n"
        "uniform float u_key0;\n"
        "uniform float u_gain;\n"
        "uniform float u_voyage;\n"
        "varying vec2 v_uv;\n"
        "void main() {\n"
        "    if (u_key0 > 1.5) {\n"
        "        vec4 c = texture2D(u_idx, v_uv);\n"
        "        float mode = u_key0;\n"
        "        bool gray = (mode > 3.5);\n"
        "        if (gray) mode -= 2.0;\n"
        "        if (mode > 2.5 && max(c.r, max(c.g, c.b)) < 0.025) discard;\n"
        "        vec3 rgb = c.rgb;\n"
        "        if (u_voyage > 0.5) {\n"
        "            float bs = clamp(rgb.b, 0.0, 1.0) * 15.0;\n"
        "            float b0 = floor(bs);\n"
        "            float b1 = min(b0 + 1.0, 15.0);\n"
        "            float u_in = (clamp(rgb.r, 0.0, 1.0) * 15.0 + 0.5) / 256.0;\n"
        "            float v_in = (clamp(rgb.g, 0.0, 1.0) * 15.0 + 0.5) / 16.0;\n"
        "            vec3 l0 = texture2D(u_lut, vec2(b0 / 16.0 + u_in, v_in)).rgb;\n"
        "            vec3 l1 = texture2D(u_lut, vec2(b1 / 16.0 + u_in, v_in)).rgb;\n"
        "            rgb = mix(l0, l1, bs - b0);\n"
        "        }\n"
        "        if (gray) rgb = vec3(dot(rgb, vec3(0.21, 0.72, 0.07)));\n"
        "        gl_FragColor = vec4(rgb * u_gain, c.a);\n"
        "        return;\n"
        "    }\n"
        "    float idx = texture2D(u_idx, v_uv).r;\n"
        "    if (u_key0 > 0.5 && idx < (0.5 / 255.0)) discard;\n"
        "    vec4 p = texture2D(u_pal, vec2(idx * (255.0 / 256.0) + (0.5 / 256.0), 0.5));\n"
        "    gl_FragColor = vec4(p.rgb, u_gain);\n"
        "}\n";

    g_gl_vs = g_gl.CreateShader(GL_VERTEX_SHADER);
    g_gl.ShaderSource(g_gl_vs, 1, &vs_src, NULL);
    g_gl.CompileShader(g_gl_vs);
    GLint st = 0;
    g_gl.GetShaderiv(g_gl_vs, GL_COMPILE_STATUS, &st);
    if (!st) {
        hal_gl_shutdown();
        return false;
    }

    g_gl_fs = g_gl.CreateShader(GL_FRAGMENT_SHADER);
    g_gl.ShaderSource(g_gl_fs, 1, &fs_src, NULL);
    g_gl.CompileShader(g_gl_fs);
    st = 0;
    g_gl.GetShaderiv(g_gl_fs, GL_COMPILE_STATUS, &st);
    if (!st) {
        hal_gl_shutdown();
        return false;
    }

    g_gl_prog = g_gl.CreateProgram();
    g_gl.AttachShader(g_gl_prog, g_gl_vs);
    g_gl.AttachShader(g_gl_prog, g_gl_fs);
    g_gl.BindAttribLocation(g_gl_prog, 0, "a_pos");
    g_gl.BindAttribLocation(g_gl_prog, 1, "a_uv");
    g_gl.LinkProgram(g_gl_prog);
    st = 0;
    g_gl.GetProgramiv(g_gl_prog, GL_LINK_STATUS, &st);
    if (!st) {
        hal_gl_shutdown();
        return false;
    }

    g_gl.UseProgram(g_gl_prog);
    g_gl.Uniform1i(g_gl.GetUniformLocation(g_gl_prog, "u_idx"), 0);
    g_gl.Uniform1i(g_gl.GetUniformLocation(g_gl_prog, "u_pal"), 1);
    g_gl.Uniform1i(g_gl.GetUniformLocation(g_gl_prog, "u_lut"), 2);
    g_gl_u_key0   = g_gl.GetUniformLocation(g_gl_prog, "u_key0");
    g_gl_u_gain   = g_gl.GetUniformLocation(g_gl_prog, "u_gain");
    g_gl_u_voyage = g_gl.GetUniformLocation(g_gl_prog, "u_voyage");
    g_gl.Uniform1f(g_gl_u_gain, 1.0f);
    g_gl.Uniform1f(g_gl_u_voyage, 0.0f);

    g_gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    g_gl.GenTextures(1, &g_gl_vram_tex);
    g_gl.GenTextures(2, g_gl_ov_tex);
    g_gl.GenTextures(1, &g_gl_pal_tex);
    g_gl.GenTextures(1, &g_gl_mm_tex);
    g_gl.GenTextures(1, &g_gl_hud_tex);
    g_gl.GenTextures(1, &g_gl_hires_tex);
    g_gl.GenTextures(1, &g_gl_hires_font_tex);
    g_gl.GenTextures(1, &g_gl_sbg_tex);
    g_gl.GenTextures(1, &g_gl_voyage_lut_tex);
    g_gl.GenTextures(GUIMO_HIRES_TILE_MAX_BANKS, g_gl_tile_tex);
    g_gl.GenTextures(1, &g_gl_trunk_tex);
    g_gl.GenTextures(1, &g_gl_tile_hud_tex);
    g_gl.GenTextures(1, &g_gl_vga_hud_tex);

    g_gl.ActiveTexture(GL_TEXTURE0);
    g_gl.BindTexture(GL_TEXTURE_2D, g_gl_vram_tex);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_R8, GUIMO_SCREEN_W, GUIMO_SCREEN_H, 0,
                    GL_RED, GL_UNSIGNED_BYTE, NULL);

    for (int k = 0; k < 2; k++) {
        g_gl.ActiveTexture(GL_TEXTURE0);
        g_gl.BindTexture(GL_TEXTURE_2D, g_gl_ov_tex[k]);
        g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    g_gl.ActiveTexture(GL_TEXTURE0);
    g_gl.BindTexture(GL_TEXTURE_2D, g_gl_mm_tex);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_R8, GUIMO_VIEW_W, GUIMO_VIEW_H, 0,
                    GL_RED, GL_UNSIGNED_BYTE, NULL);

    g_gl.ActiveTexture(GL_TEXTURE0);
    g_gl.BindTexture(GL_TEXTURE_2D, g_gl_hud_tex);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, GUIMO_HUD_W, GUIMO_HUD_H, 0,
                    GL_RGBA, GL_UNSIGNED_BYTE, NULL);

    g_gl.ActiveTexture(GL_TEXTURE0);
    g_gl.BindTexture(GL_TEXTURE_2D, g_gl_hires_tex);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    g_gl.ActiveTexture(GL_TEXTURE0);
    g_gl.BindTexture(GL_TEXTURE_2D, g_gl_tile_hud_tex);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    g_gl.ActiveTexture(GL_TEXTURE0);
    g_gl.BindTexture(GL_TEXTURE_2D, g_gl_vga_hud_tex);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_R8, GUIMO_SCREEN_W, GUIMO_SCREEN_H, 0,
                    GL_RED, GL_UNSIGNED_BYTE, NULL);

    g_gl.ActiveTexture(GL_TEXTURE1);
    g_gl.BindTexture(GL_TEXTURE_2D, g_gl_pal_tex);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 256, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

    g_gl.ActiveTexture(GL_TEXTURE2);
    g_gl.BindTexture(GL_TEXTURE_2D, g_gl_voyage_lut_tex);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 256, 16, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    g_gl_up_voyage_seq = 0;

    g_gl.ActiveTexture(GL_TEXTURE0);

    SDL_GL_SetSwapInterval(g_no_vsync ? 0 : 1);
    g_gl_ov_w = 0;
    g_gl_ov_h = 0;
    g_gl_ov_slot = 0;
    g_gl_ov_valid[0] = g_gl_ov_valid[1] = false;
    g_gl_hires_w = 0;
    g_gl_hires_h = 0;
    g_gl_up_ov_seq = 0;
    g_gl_up_vram_seq = 0;
    g_gl_up_pal_seq = 0;
    g_gl_up_mm_seq = 0;
    g_gl_up_hires_seq = 0;
    g_use_gl = true;
    return true;
}

static void publish_to_presenter_locked(void)
{
    if (g_game_pal_seq != g_shared_pal_seq) {
        memcpy(g_shared_pal, g_palette_argb, sizeof(g_palette_argb));
        g_shared_pal_seq = g_game_pal_seq;
    }
    g_shared_voyage_active = (g_voyage_active && g_voyage_lut_valid);
    if (g_voyage_seq != g_shared_voyage_seq) {
        if (g_shared_voyage_active) {
            memcpy(g_shared_voyage_lut, g_voyage_lut_rgba, sizeof(g_shared_voyage_lut));
            g_shared_voyage_sig = g_voyage_lut_sig;
        } else {
            g_shared_voyage_sig = 0u;
        }
        g_shared_voyage_seq = g_voyage_seq;
    }
    if (g_ov_frame_active && g_ov_buf[g_ov_game_idx] && g_ov_w > 0 && g_ov_h > 0) {
        g_shared_ov_active = true;
        if (g_ov_game_dirty) {
            /* Zero-copy buffer index swap: 0 bytes copied under lock! */
            int tmp = g_ov_game_idx;
            g_ov_game_idx = g_ov_shared_idx;
            g_ov_shared_idx = tmp;
            g_shared_ov_w = g_ov_w;
            g_shared_ov_h = g_ov_h;
            g_shared_ov_min_h = g_ov_min_h;
            g_shared_ov_dirty = g_ov_dirty;
            g_shared_ov_seq++;
            g_ov_game_dirty = false;
        }
        g_shared_ov_minimap_active = g_ov_minimap_active;
        if (g_ov_minimap_active) {
            memcpy(g_shared_ov_minimap_pix, g_ov_minimap_pix, sizeof(g_ov_minimap_pix));
            memcpy(g_shared_ov_minimap_mask, g_ov_minimap_mask, sizeof(g_ov_minimap_mask));
            g_shared_mm_seq++;
        }
    } else {
        g_shared_ov_active = false;
        g_shared_ov_minimap_active = false;
    }
    if ((!g_shared_ov_active || (g_hires_active && g_hires_is_sprite && g_hires_ov_alpha > 0.0f)) &&
        g_game_vram_seq != g_shared_vram_seq) {
        memcpy(g_shared_vram, g_vram, sizeof(g_vram));
        g_shared_vram_seq = g_game_vram_seq;
    }
    g_shared_hires_active    = g_hires_active;
    g_shared_hires_fade      = g_hires_fade;
    g_shared_hires_fit       = g_hires_fit;
    g_shared_hires_fill_h    = g_hires_fill_h;
    g_shared_hires_is_sprite = g_hires_is_sprite;
    g_shared_hires_virt_w    = g_hires_virt_w;
    g_shared_hires_virt_h    = g_hires_virt_h;
    g_shared_hires_spr_x     = g_hires_spr_x;
    g_shared_hires_spr_y     = g_hires_spr_y;
    g_shared_hires_spr_w     = g_hires_spr_w;
    g_shared_hires_spr_h     = g_hires_spr_h;
    g_shared_hires_ov_alpha  = g_hires_ov_alpha;
    g_shared_hires_ov_screen = g_hires_ov_screen;
    g_shared_hires_ov_x      = g_hires_ov_x;
    g_shared_hires_ov_y      = g_hires_ov_y;
    g_shared_hires_underlay_ov = g_hires_underlay_ov;
    g_shared_hires_overlay_ov  = g_hires_overlay_ov;
    g_shared_hires_grayscale   = g_hires_grayscale;
    g_shared_hires_pos_seq   = g_game_hires_pos_seq;
    if (g_hires_active && g_hires_rgba && g_game_hires_seq != g_shared_hires_seq) {
        /* Zero-copy handoff: g_hires_cache entries remain immutable until shutdown. */
        g_shared_hires_rgba     = g_hires_rgba;
        g_shared_hires_asset_id = g_hires_asset_id;
        g_shared_hires_w        = g_hires_w;
        g_shared_hires_h        = g_hires_h;
        g_shared_hires_seq      = g_game_hires_seq;
    }
    if (g_game_htxt_seq != g_shared_htxt_seq) {
        g_shared_htxt_count = g_htxt_count;
        g_shared_htxt_vw    = g_htxt_vw;
        g_shared_htxt_vh    = g_htxt_vh;
        if (g_htxt_count > 0)
            memcpy(g_shared_htxt_glyphs, g_htxt_glyphs, (size_t)g_htxt_count * sizeof(GuimoHiresGlyph));
        g_shared_htxt_seq   = g_game_htxt_seq;
    }
    g_shared_sbg_on = (g_sbg_loaded && g_sbg_frame_on && g_sbg_rgba != NULL);
    g_shared_sbg_u0  = g_sbg_u0;  g_shared_sbg_v0  = g_sbg_v0;
    g_shared_sbg_u1  = g_sbg_u1;  g_shared_sbg_v1  = g_sbg_v1;
    g_shared_sbg_vx0 = g_sbg_vx0; g_shared_sbg_vy0 = g_sbg_vy0;
    g_shared_sbg_vx1 = g_sbg_vx1; g_shared_sbg_vy1 = g_sbg_vy1;
    g_shared_sbg_pos_seq = g_game_sbg_pos_seq;
    if (g_shared_sbg_on && g_game_sbg_seq != g_shared_sbg_seq) {
        g_shared_sbg_rgba     = g_sbg_rgba;
        g_shared_sbg_w        = g_sbg_w;
        g_shared_sbg_h        = g_sbg_h;
        g_shared_sbg_asset_id = g_sbg_asset_id;
        g_shared_sbg_seq      = g_game_sbg_seq;
    }
    g_shared_htiles_on = (g_htiles_loaded && g_htiles_num_banks > 0);
    if (g_shared_htiles_on && g_game_htiles_seq != g_shared_htiles_seq) {
        g_shared_htiles_num_banks = g_htiles_num_banks;
        for (int b = 0; b < g_htiles_num_banks; b++) {
            g_shared_htiles_bank_rgba[b] = g_htiles_bank_rgba[b];
            g_shared_htiles_bank_w[b]    = g_htiles_bank_w[b];
            g_shared_htiles_bank_h[b]    = g_htiles_bank_h[b];
            g_shared_htiles_bank_id[b]   = g_htiles_bank_id[b];
        }
        g_shared_htiles_trunk_rgba = g_htiles_trunk_rgba;
        g_shared_htiles_trunk_w    = g_htiles_trunk_w;
        g_shared_htiles_trunk_h    = g_htiles_trunk_h;
        g_shared_htiles_trunk_id   = g_htiles_trunk_id;
        g_shared_htiles_vw     = g_htiles_vw;
        g_shared_htiles_vh     = g_htiles_vh;
        g_shared_htiles_clip_x = g_htiles_clip_x;
        g_shared_htiles_clip_y = g_htiles_clip_y;
        g_shared_htiles_clip_w = g_htiles_clip_w;
        g_shared_htiles_clip_h = g_htiles_clip_h;
        for (int L = 0; L < 2; L++) {
            g_shared_htiles_cnt[L] = g_htiles_cnt[L];
            if (g_htiles_cnt[L] > 0) {
                memcpy(g_shared_htiles_list[L], g_htiles_list[L],
                       (size_t)g_htiles_cnt[L] * sizeof(GuimoHiresTileDraw));
            }
        }
        g_shared_htiles_seq = g_game_htiles_seq;
    }
    if (g_shared_htiles_on && g_tile_hud_active && g_tile_hud_buf[g_tile_hud_game_idx] &&
        g_tile_hud_w > 0 && g_tile_hud_h > 0) {
        g_shared_tile_hud_active = true;
        if (g_tile_hud_dirty) {
            int tmp = g_tile_hud_game_idx;
            g_tile_hud_game_idx = g_tile_hud_shared_idx;
            g_tile_hud_shared_idx = tmp;
            g_shared_tile_hud_w = g_tile_hud_w;
            g_shared_tile_hud_h = g_tile_hud_h;
            g_shared_tile_hud_seq++;
            g_tile_hud_dirty = false;
        }
    } else {
        g_shared_tile_hud_active = false;
    }
    if (g_shared_htiles_on && g_vga_hud_active) {
        g_shared_vga_hud_active = true;
        if (g_game_vga_hud_seq != g_shared_vga_hud_seq) {
            memcpy(g_shared_vga_hud_buf, g_vga_hud_buf, sizeof(g_vga_hud_buf));
            g_shared_vga_hud_seq = g_game_vga_hud_seq;
        }
    } else {
        g_shared_vga_hud_active = false;
    }
    if (g_frame_cond)
        SDL_CondSignal(g_frame_cond);
}

static void publish_to_presenter(void)
{
    if (!g_pres_mtx)
        return;
    hal_voyage_refresh_lut_game();
    SDL_LockMutex(g_pres_mtx);
    publish_to_presenter_locked();
    SDL_UnlockMutex(g_pres_mtx);
}

/* Pick integer VSync divisor (1..6) for --smooth that keeps effective refresh
 * within [50..76] Hz and closest to authentic 62.5 Hz (1:1 on 60/75 Hz, 1:2 on
 * 120/144 Hz, 1:3 on 180 Hz, 1:4 on 240 Hz). Returns 0 if no divisor fits. */
static int hal_compute_smooth_vdiv(int32_t refresh_hz)
{
    if (refresh_hz < 48)
        return 0;
    int best_div = 0;
    double best_err = 1e9;
    for (int div = 1; div <= 6; div++) {
        double hz = (double)refresh_hz / (double)div;
        if (hz >= 50.0 && hz <= 76.0) {
            double err = hz - 62.5;
            if (err < 0.0) err = -err;
            if (err < best_err) {
                best_err = err;
                best_div = div;
            }
        }
    }
    return best_div;
}

/* Return VSync divisor (1..4) when display refresh is within +-2.5% of an integer
 * multiple of target_hz (e.g. 60 Hz on 60/120/180/240 Hz, or 75 Hz on 75/150 Hz).
 * Returns 0 when free-running microsecond deadline pacing should be used instead. */
static int hal_vsync_lock_divisor(double target_hz)
{
    if (!g_decoupled || g_no_vsync || !g_vsync_cond || !g_pres_mtx || !hal_has_video())
        return 0;
    if (g_refresh_hz < 30 || target_hz <= 1.0)
        return 0;
    double ratio = (double)g_refresh_hz / target_hz;
    int div = (int)(ratio + 0.5);
    if (div < 1 || div > 4)
        return 0;
    double expected = (double)g_refresh_hz / (double)div;
    double rel_err = (expected - target_hz) / target_hz;
    if (rel_err < 0.0) rel_err = -rel_err;
    return (rel_err <= 0.025) ? div : 0;
}

/* Atomic publish + hardware VSync wait: publishing and sampling g_vsync_seq inside
 * the same critical section makes presenter-vs-game races mathematically impossible. */
static void publish_and_wait_vsync(int div)
{
    if (div < 1) div = 1;
    hal_voyage_refresh_lut_game();
    g_game_vsync_locked = true;
    SDL_LockMutex(g_pres_mtx);
    publish_to_presenter_locked();
    uint32_t target = g_vsync_seq + (uint32_t)div;
    uint32_t max_wait_ms = (uint32_t)(div * 25 + 15);
    while ((int32_t)(g_vsync_seq - target) < 0 && !g_game_done && !g_shared_quit) {
        if (SDL_CondWaitTimeout(g_vsync_cond, g_pres_mtx, max_wait_ms) != 0)
            break;
    }
    bool q = g_shared_quit;
    SDL_UnlockMutex(g_pres_mtx);
    if (q)
        hal_check_quit_unwind();
}

static void hal_sleep_to_deadline(uint64_t *next_us, uint64_t period_us)
{
    uint64_t now = hal_now_us();
    /* Tight re-anchor after >1 frame lag avoids rebound short-frame [0,2] stutters. */
    if (*next_us == 0 || now > *next_us + period_us)
        *next_us = now;
    *next_us += period_us;
    if (now >= *next_us)
        return;
    uint64_t rem = *next_us - now;
    if (rem > 250ULL) {
        uint64_t sleep_us = rem - 200ULL;
        struct timespec ts;
        ts.tv_sec  = (time_t)(sleep_us / 1000000ULL);
        ts.tv_nsec = (long)((sleep_us % 1000000ULL) * 1000ULL);
        nanosleep(&ts, NULL);
    }
    while (hal_now_us() < *next_us) {
        if (g_decoupled && g_shared_quit)
            break;
        /* <=200 us tail spin avoids starving presenter/audio on dual-core CPUs */
    }
}

void guimo_hal_compute_display_rect(GuimoDisplayMode mode,
                                    int32_t out_w, int32_t out_h,
                                    int32_t saved_w, int32_t saved_h,
                                    int32_t *out_x, int32_t *out_y,
                                    int32_t *out_rect_w, int32_t *out_rect_h)
{
    if (out_w < 1) out_w = GUIMO_SCREEN_W;
    if (out_h < 1) out_h = GUIMO_SCREEN_H;

    int32_t w = out_w;
    int32_t h = out_h;

    if (mode == GUIMO_DISP_FS_KEEP_SCALE) {
        int32_t sw = (saved_w > 0) ? saved_w : GUIMO_SCREEN_W;
        int32_t sh = (saved_h > 0) ? saved_h : GUIMO_SCREEN_H;
        /* Preserve the exact rendered 320:200 size from windowed mode. */
        w = sw;
        h = (int32_t)(((int64_t)sw * GUIMO_SCREEN_H) / GUIMO_SCREEN_W);
        if (h > sh) {
            h = sh;
            w = (int32_t)(((int64_t)sh * GUIMO_SCREEN_W) / GUIMO_SCREEN_H);
        }
        /* Clamp proportionally only if the saved window exceeded the display. */
        if (w > out_w) {
            w = out_w;
            h = (int32_t)(((int64_t)out_w * GUIMO_SCREEN_H) / GUIMO_SCREEN_W);
        }
        if (h > out_h) {
            h = out_h;
            w = (int32_t)(((int64_t)out_h * GUIMO_SCREEN_W) / GUIMO_SCREEN_H);
        }
    } else if (mode == GUIMO_DISP_FS_INT_SCALE) {
        /* Largest integer multiplier k >= 1 that fits completely on screen. */
        int32_t kx = out_w / GUIMO_SCREEN_W;
        int32_t ky = out_h / GUIMO_SCREEN_H;
        int32_t k  = (kx < ky) ? kx : ky;
        if (k < 1)
            k = 1;
        w = GUIMO_SCREEN_W * k;
        h = GUIMO_SCREEN_H * k;
    } else {
        /* GUIMO_DISP_FS_FIT_SCALE (and GUIMO_DISP_WINDOWED): max aspect-preserving fit. */
        w = out_w;
        h = (int32_t)(((int64_t)out_w * GUIMO_SCREEN_H) / GUIMO_SCREEN_W);
        if (h > out_h) {
            h = out_h;
            w = (int32_t)(((int64_t)out_h * GUIMO_SCREEN_W) / GUIMO_SCREEN_H);
        }
    }

    if (w < 1) w = 1;
    if (h < 1) h = 1;

    if (out_x)      *out_x      = (out_w - w) / 2;
    if (out_y)      *out_y      = (out_h - h) / 2;
    if (out_rect_w) *out_rect_w = w;
    if (out_rect_h) *out_rect_h = h;
}

static void compute_overscan_viewport_minh(GuimoDisplayMode mode,
                                           int32_t out_w, int32_t out_h,
                                           int32_t init_scale,
                                           int32_t min_h,
                                           int32_t *out_ov_w, int32_t *out_ov_h,
                                           int32_t *out_dst_x, int32_t *out_dst_y,
                                           int32_t *out_dst_w, int32_t *out_dst_h)
{
    if (min_h < GUIMO_VIEW_H) min_h = GUIMO_VIEW_H;
    if (out_w < GUIMO_SCREEN_W) out_w = GUIMO_SCREEN_W;
    if (out_h < min_h)          out_h = min_h;
    int32_t s = (init_scale >= 1) ? init_scale : 1;

    int32_t ov_w = GUIMO_SCREEN_W;
    int32_t ov_h = min_h;
    int32_t dst_x = 0, dst_y = 0, dst_w = out_w, dst_h = out_h;

    if (mode == GUIMO_DISP_FS_KEEP_SCALE || mode == GUIMO_DISP_WINDOWED) {
        ov_w = (out_w + s - 1) / s;
        ov_h = (out_h + s - 1) / s;
        if (ov_w < GUIMO_SCREEN_W) ov_w = GUIMO_SCREEN_W;
        if (ov_h < min_h)          ov_h = min_h;
        if (ov_w > GUIMO_OV_MAX_W) ov_w = GUIMO_OV_MAX_W;
        if (ov_h > GUIMO_OV_MAX_H) ov_h = GUIMO_OV_MAX_H;
        if (mode == GUIMO_DISP_WINDOWED && (out_w < GUIMO_SCREEN_W * s || out_h < min_h * s)) {
            dst_x = 0; dst_y = 0; dst_w = out_w; dst_h = out_h;
        } else {
            dst_w = ov_w * s;
            dst_h = ov_h * s;
            dst_x = (out_w - dst_w) / 2;
            dst_y = (out_h - dst_h) / 2;
        }
    } else if (mode == GUIMO_DISP_FS_INT_SCALE) {
        int32_t kx = out_w / GUIMO_SCREEN_W;
        int32_t ky = out_h / GUIMO_SCREEN_H;
        int32_t k  = (kx < ky) ? kx : ky;
        if (k < 1) k = 1;
        ov_w = (out_w + k - 1) / k;
        ov_h = (out_h + k - 1) / k;
        if (ov_w < GUIMO_SCREEN_W) ov_w = GUIMO_SCREEN_W;
        if (ov_h < min_h)          ov_h = min_h;
        if (ov_w > GUIMO_OV_MAX_W) ov_w = GUIMO_OV_MAX_W;
        if (ov_h > GUIMO_OV_MAX_H) ov_h = GUIMO_OV_MAX_H;
        dst_w = ov_w * k;
        dst_h = ov_h * k;
        dst_x = (out_w - dst_w) / 2;
        dst_y = (out_h - dst_h) / 2;
    } else {
        /* GUIMO_DISP_FS_FIT_SCALE: non-pixel-perfect widescreen fit filling all edges */
        ov_h = min_h;
        ov_w = (int32_t)(((int64_t)out_w * min_h + (out_h / 2)) / out_h);
        if (ov_w < GUIMO_SCREEN_W) {
            ov_w = GUIMO_SCREEN_W;
            ov_h = (int32_t)(((int64_t)out_h * GUIMO_SCREEN_W + (out_w / 2)) / out_w);
            if (ov_h < min_h) ov_h = min_h;
        }
        if (ov_w > GUIMO_OV_MAX_W) ov_w = GUIMO_OV_MAX_W;
        if (ov_h > GUIMO_OV_MAX_H) ov_h = GUIMO_OV_MAX_H;
        dst_x = 0; dst_y = 0; dst_w = out_w; dst_h = out_h;
    }

    if (out_ov_w)  *out_ov_w  = ov_w;
    if (out_ov_h)  *out_ov_h  = ov_h;
    if (out_dst_x) *out_dst_x = dst_x;
    if (out_dst_y) *out_dst_y = dst_y;
    if (out_dst_w) *out_dst_w = dst_w;
    if (out_dst_h) *out_dst_h = dst_h;
}

void guimo_hal_compute_overscan_viewport(GuimoDisplayMode mode,
                                         int32_t out_w, int32_t out_h,
                                         int32_t init_scale,
                                         int32_t *out_ov_w, int32_t *out_ov_h,
                                         int32_t *out_dst_x, int32_t *out_dst_y,
                                         int32_t *out_dst_w, int32_t *out_dst_h)
{
    compute_overscan_viewport_minh(mode, out_w, out_h, init_scale, GUIMO_VIEW_H,
                                   out_ov_w, out_ov_h,
                                   out_dst_x, out_dst_y, out_dst_w, out_dst_h);
}

void guimo_hal_set_overscan(bool enabled)
{
    g_overscan_flag = enabled;
}

bool guimo_hal_is_overscan(void)
{
    return g_overscan_flag;
}

void guimo_hal_overscan_set_suspend(bool suspend)
{
    g_ov_suspended = suspend;
}

bool guimo_hal_overscan_active(void)
{
    return g_overscan_flag && g_ov_frame_active && !g_ov_suspended &&
           g_ov_buf[g_ov_game_idx] != NULL && g_ov_w > 0 && g_ov_h > 0;
}

bool guimo_hal_overscan_get_target(uint8_t **out_buf, int32_t *out_w, int32_t *out_h,
                                   int32_t *out_x0, int32_t *out_y0)
{
    if (!guimo_hal_overscan_active())
        return false;
    if (g_htiles_hud_writing && g_tile_hud_buf[g_tile_hud_game_idx]) {
        g_tile_hud_active = true;
        g_tile_hud_dirty = true;
        g_tile_hud_w = g_ov_w;
        g_tile_hud_h = g_ov_h;
        if (out_buf) *out_buf = g_tile_hud_buf[g_tile_hud_game_idx];
        if (out_w)   *out_w   = g_ov_w;
        if (out_h)   *out_h   = g_ov_h;
        if (out_x0)  *out_x0  = g_ov_x0;
        if (out_y0)  *out_y0  = g_ov_y0;
        return true;
    }
    g_ov_game_dirty = true;
    if (out_buf) *out_buf = g_ov_buf[g_ov_game_idx];
    if (out_w)   *out_w   = g_ov_w;
    if (out_h)   *out_h   = g_ov_h;
    if (out_x0)  *out_x0  = g_ov_x0;
    if (out_y0)  *out_y0  = g_ov_y0;
    return true;
}

void guimo_hal_overscan_get_size(int32_t *out_w, int32_t *out_h)
{
    int32_t w = (g_ov_w > 0) ? g_ov_w : GUIMO_SCREEN_W;
    int32_t h = (g_ov_h > 0) ? g_ov_h : GUIMO_VIEW_H;
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
}

void guimo_hal_overscan_begin_frame(int32_t map_w_tiles, int32_t map_h_tiles,
                                    int32_t cam_x, int32_t cam_y)
{
    if (!g_overscan_flag || !g_ov_buf[g_ov_game_idx]) {
        g_ov_frame_active = false;
        return;
    }

    int32_t out_w = g_shared_out_w;
    int32_t out_h = g_shared_out_h;
    GuimoDisplayMode mode = g_disp_mode;
    if (g_decoupled && g_pres_mtx) {
        SDL_LockMutex(g_pres_mtx);
        out_w = g_shared_out_w;
        out_h = g_shared_out_h;
        mode  = g_shared_disp_mode;
        SDL_UnlockMutex(g_pres_mtx);
    } else if (!g_headless && hal_has_video()) {
        int rw = 0, rh = 0;
        hal_get_output_size(&rw, &rh);
        if (rw > 0 && rh > 0) {
            out_w = (int32_t)rw;
            out_h = (int32_t)rh;
        }
    }

    int32_t ov_w = GUIMO_SCREEN_W, ov_h = GUIMO_VIEW_H;
    guimo_hal_compute_overscan_viewport(mode, out_w, out_h, g_init_scale,
                                        &ov_w, &ov_h, NULL, NULL, NULL, NULL);

    int32_t cx = cam_x + (GUIMO_SCREEN_W / 2);
    int32_t cy = cam_y + (GUIMO_VIEW_H / 2);
    int32_t map_px_w = map_w_tiles * 16;
    int32_t map_px_h = map_h_tiles * 16;

    int32_t x0 = cx - (ov_w / 2);
    int32_t y0 = cy - (ov_h / 2);
    if (map_px_w <= ov_w) {
        x0 = (map_px_w - ov_w) / 2;
    } else {
        if (x0 < 0) x0 = 0;
        if (x0 > map_px_w - ov_w) x0 = map_px_w - ov_w;
    }
    if (map_px_h <= ov_h) {
        y0 = (map_px_h - ov_h) / 2;
    } else {
        if (y0 < 0) y0 = 0;
        if (y0 > map_px_h - ov_h) y0 = map_px_h - ov_h;
    }

    g_ov_w = ov_w;
    g_ov_h = ov_h;
    g_ov_min_h = GUIMO_VIEW_H;
    g_ov_x0 = x0;
    g_ov_y0 = y0;
    g_ov_dirty.has_rect = false;
    g_ov_frame_active = true;
    g_ov_menu_pending = false;
    g_ov_suspended = false;
    g_ov_game_dirty = true;
    g_ov_minimap_active = false;
    /* Skip full-buffer memset: t_06aac (detail 1/2) or g_64ac (detail 0) overwrites all pixels. */
}

bool guimo_hal_overscan_begin_menu_frame(uint8_t **out_buf, int32_t *out_w, int32_t *out_h)
{
    if (!g_overscan_flag || !g_ov_buf[g_ov_game_idx] ||
        guimo_rec_is_recording() || guimo_rec_is_replaying()) {
        g_ov_menu_pending = false;
        return false;
    }

    int32_t out_w_px = g_shared_out_w;
    int32_t out_h_px = g_shared_out_h;
    GuimoDisplayMode mode = g_disp_mode;
    if (g_decoupled && g_pres_mtx) {
        SDL_LockMutex(g_pres_mtx);
        out_w_px = g_shared_out_w;
        out_h_px = g_shared_out_h;
        mode     = g_shared_disp_mode;
        SDL_UnlockMutex(g_pres_mtx);
    } else if (!g_headless && hal_has_video()) {
        int rw = 0, rh = 0;
        hal_get_output_size(&rw, &rh);
        if (rw > 0 && rh > 0) {
            out_w_px = (int32_t)rw;
            out_h_px = (int32_t)rh;
        }
    }

    int32_t ov_w = GUIMO_SCREEN_W, ov_h = GUIMO_SCREEN_H;
    compute_overscan_viewport_minh(mode, out_w_px, out_h_px, g_init_scale, GUIMO_SCREEN_H,
                                   &ov_w, &ov_h, NULL, NULL, NULL, NULL);

    g_ov_w = ov_w;
    g_ov_h = ov_h;
    g_ov_min_h = GUIMO_SCREEN_H;
    g_ov_x0 = 0;
    g_ov_y0 = 0;
    g_ov_dirty.has_rect = false;
    g_ov_frame_active = true;
    g_ov_menu_pending = true;
    g_ov_suspended = false;
    g_ov_game_dirty = true;
    g_ov_minimap_active = false;

    if (out_buf) *out_buf = g_ov_buf[g_ov_game_idx];
    if (out_w)   *out_w   = ov_w;
    if (out_h)   *out_h   = ov_h;
    return true;
}

void guimo_hal_overscan_set_dirty_rect(int32_t x, int32_t y, int32_t w, int32_t h)
{
    if (w <= 0 || h <= 0) {
        g_ov_dirty.has_rect = true;
        g_ov_dirty.x = 0;
        g_ov_dirty.y = 0;
        g_ov_dirty.w = 0;
        g_ov_dirty.h = 0;
        return;
    }
    int32_t x0 = (x < 0) ? 0 : x;
    int32_t y0 = (y < 0) ? 0 : y;
    int32_t x1 = (x + w > g_ov_w) ? g_ov_w : (x + w);
    int32_t y1 = (y + h > g_ov_h) ? g_ov_h : (y + h);
    g_ov_dirty.has_rect = true;
    if (x0 >= x1 || y0 >= y1) {
        g_ov_dirty.x = 0; g_ov_dirty.y = 0; g_ov_dirty.w = 0; g_ov_dirty.h = 0;
    } else {
        g_ov_dirty.x = x0;
        g_ov_dirty.y = y0;
        g_ov_dirty.w = x1 - x0;
        g_ov_dirty.h = y1 - y0;
    }
}

void guimo_hal_overscan_capture_minimap(const uint8_t *src, int32_t stride)
{
    if (!src || stride < GUIMO_VIEW_W)
        return;
    bool any = false;
    for (int y = 0; y < GUIMO_VIEW_H; y++) {
        const uint8_t *srow = src + y * stride;
        uint8_t *prow = g_ov_minimap_pix + y * GUIMO_VIEW_W;
        uint8_t *mrow = g_ov_minimap_mask + y * GUIMO_VIEW_W;
        for (int x = 0; x < GUIMO_VIEW_W; x++) {
            uint8_t px = srow[x];
            prow[x] = px;
            mrow[x] = (px != 0) ? 1u : 0u;
            if (px != 0)
                any = true;
        }
    }
    g_ov_minimap_active = any;
}

/* Acquire GL backbuffer & clear BEFORE latching shared game frame.
 * On Mesa DRI3 with SwapInterval(1), glClear() triggers dri3_get_buffer() and
 * blocks until the previous VSync completes — doing this BEFORE latching
 * eliminates 1 full frame of latency and guarantees g_vsync_cond wakes cleanly. */
static uint64_t hal_gl_begin_frame(int *out_w, int *out_h)
{
    int ow = 0, oh = 0;
    hal_get_output_size(&ow, &oh);
    if (out_w) *out_w = ow;
    if (out_h) *out_h = oh;
    if (!g_use_gl || ow <= 0 || oh <= 0)
        return 0;
    uint64_t t0 = g_perf_path ? hal_now_us() : 0;
    g_gl.Viewport(0, 0, ow, oh);
    g_gl.ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    g_gl.Clear(GL_COLOR_BUFFER_BIT);
    return g_perf_path ? (hal_now_us() - t0) : 0;
}

static void hal_compute_hires_rect(int32_t out_w, int32_t out_h,
                                   int32_t hr_w, int32_t hr_h,
                                   float fit_fraction, bool fill_h, SDL_Rect *dst)
{
    if (out_w < 1) out_w = 1;
    if (out_h < 1) out_h = 1;
    if (hr_w < 1) hr_w = GUIMO_SCREEN_W;
    if (hr_h < 1) hr_h = GUIMO_SCREEN_H;
    if (fit_fraction < 0.1f) fit_fraction = 0.1f;
    if (fit_fraction > 1.0f) fit_fraction = 1.0f;

    /* Scale strictly against monitor/drawable resolution (independent of --scale). */
    int32_t w, h;
    if (fill_h) {
        /* Fill screen horizontally edge-to-edge (aspect-preserved, centered vertically). */
        w = out_w;
        h = (int32_t)(((int64_t)out_w * hr_h + hr_w / 2) / hr_w);
    } else {
        int32_t box_w = (int32_t)((double)out_w * (double)fit_fraction + 0.5);
        int32_t box_h = (int32_t)((double)out_h * (double)fit_fraction + 0.5);
        if (box_w < 1) box_w = 1;
        if (box_h < 1) box_h = 1;
        w = box_w;
        h = (int32_t)(((int64_t)box_w * hr_h + hr_w / 2) / hr_w);
        if (h > box_h) {
            h = box_h;
            w = (int32_t)(((int64_t)box_h * hr_w + hr_h / 2) / hr_h);
        }
    }
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    dst->x = (out_w - w) / 2;
    dst->y = (out_h - h) / 2;
    dst->w = w;
    dst->h = h;
}

/* Compute clipped screen destination rect + normalized UV crop for a positioned
 * hi-res sprite (e.g. Stage Select sliding orbs/arrows). Scales strictly against
 * monitor/drawable resolution (independent of --scale) so overscan matches 2x
 * scale proportions (~384 logical px tall -> exact 2x on 768p) while preserving
 * the hi-res asset's native aspect ratio without distortion. Returns false when
 * completely off-screen. */
static bool hal_compute_hires_sprite_clip(int32_t out_w, int32_t out_h,
                                          int32_t hr_w, int32_t hr_h,
                                          int32_t virt_w, int32_t virt_h,
                                          int32_t spr_x, int32_t spr_y,
                                          int32_t spr_w, int32_t spr_h,
                                          SDL_Rect *out_dst,
                                          float *out_u0, float *out_v0,
                                          float *out_u1, float *out_v1)
{
    if (out_w < 1 || out_h < 1 || hr_w < 1 || hr_h < 1 ||
        virt_w < 1 || virt_h < 1 || spr_w < 1 || spr_h < 1)
        return false;

    int32_t fx = 0, fy = 0, fw = out_w, fh = out_h;
    if (!g_overscan_flag) {
        guimo_hal_compute_display_rect(g_disp_mode, out_w, out_h,
                                       g_saved_win_w, g_saved_win_h,
                                       &fx, &fy, &fw, &fh);
    }

    double sx = (double)fw / (double)virt_w;
    double sy = (double)fh / (double)virt_h;
    double cx = (double)fx + ((double)spr_x + (double)spr_w * 0.5) * sx;
    double cy = (double)fy + ((double)spr_y + (double)spr_h * 0.5) * sy;
    double rh = (double)spr_h * sy;
    double rw = rh * ((double)hr_w / (double)hr_h);
    if (rw < 1.0) rw = 1.0;
    if (rh < 1.0) rh = 1.0;

    double rx0 = cx - rw * 0.5;
    double ry0 = cy - rh * 0.5;
    double rx1 = rx0 + rw;
    double ry1 = ry0 + rh;

    double clip_x0 = (double)fx;
    double clip_y0 = (double)fy;
    double clip_x1 = (double)(fx + fw);
    double clip_y1 = (double)(fy + fh);
    if (clip_x0 < 0.0) clip_x0 = 0.0;
    if (clip_y0 < 0.0) clip_y0 = 0.0;
    if (clip_x1 > (double)out_w) clip_x1 = (double)out_w;
    if (clip_y1 > (double)out_h) clip_y1 = (double)out_h;

    double dx0 = (rx0 > clip_x0) ? rx0 : clip_x0;
    double dy0 = (ry0 > clip_y0) ? ry0 : clip_y0;
    double dx1 = (rx1 < clip_x1) ? rx1 : clip_x1;
    double dy1 = (ry1 < clip_y1) ? ry1 : clip_y1;
    if (dx0 >= dx1 || dy0 >= dy1)
        return false;

    int32_t ix0 = (int32_t)(dx0 + 0.5);
    int32_t iy0 = (int32_t)(dy0 + 0.5);
    int32_t ix1 = (int32_t)(dx1 + 0.5);
    int32_t iy1 = (int32_t)(dy1 + 0.5);
    if (ix0 < 0) ix0 = 0;
    if (iy0 < 0) iy0 = 0;
    if (ix1 > out_w) ix1 = out_w;
    if (iy1 > out_h) iy1 = out_h;
    if (ix0 >= ix1 || iy0 >= iy1)
        return false;

    float u0 = (float)(((double)ix0 - rx0) / rw);
    float u1 = (float)(((double)ix1 - rx0) / rw);
    float v0 = (float)(((double)iy0 - ry0) / rh);
    float v1 = (float)(((double)iy1 - ry0) / rh);
    if (u0 < 0.0f) u0 = 0.0f;
    if (u1 > 1.0f) u1 = 1.0f;
    if (v0 < 0.0f) v0 = 0.0f;
    if (v1 > 1.0f) v1 = 1.0f;

    out_dst->x = ix0;
    out_dst->y = iy0;
    out_dst->w = ix1 - ix0;
    out_dst->h = iy1 - iy0;
    if (out_u0) *out_u0 = u0;
    if (out_v0) *out_v0 = v0;
    if (out_u1) *out_u1 = u1;
    if (out_v1) *out_v1 = v1;
    return true;
}

static void hal_srgb_lut_init(void)
{
    if (g_srgb_lut_ready)
        return;
    for (int i = 0; i < 256; i++) {
        float s = (float)i / 255.0f;
        float l = (s <= 0.04045f)
                      ? (s / 12.92f)
                      : powf((s + 0.055f) / 1.055f, 2.4f);
        int v = (int)(l * 4095.0f + 0.5f);
        if (v < 0) v = 0;
        if (v > 4095) v = 4095;
        g_srgb_to_lin_q12[i] = (uint16_t)v;
    }
    for (int i = 0; i < 4096; i++) {
        float l = (float)i / 4095.0f;
        float s = (l <= 0.0031308f)
                      ? (l * 12.92f)
                      : (1.055f * powf(l, 1.0f / 2.4f) - 0.055f);
        int v = (int)(s * 255.0f + 0.5f);
        if (v < 0) v = 0;
        if (v > 255) v = 255;
        g_lin_to_srgb[i] = (uint8_t)v;
    }
    g_srgb_lut_ready = true;
}

static inline float hal_mitchell_weight(float x)
{
    /* Mitchell-Netravali cubic filter (B = 1/3, C = 1/3): crisp, alias-free,
     * minimal ringing on cartoon outlines and high-contrast 3D edges. */
    float ax = (x < 0.0f) ? -x : x;
    if (ax < 1.0f) {
        return ((7.0f / 6.0f) * ax - 2.0f) * ax * ax + (8.0f / 9.0f);
    }
    if (ax < 2.0f) {
        return (((-7.0f / 18.0f) * ax + 2.0f) * ax - (10.0f / 3.0f)) * ax + (16.0f / 9.0f);
    }
    return 0.0f;
}

static int32_t hal_mitchell_build_q14_taps(float center, float sup, float inv_scale,
                                           int32_t src_len,
                                           float *wf_scratch,
                                           int32_t *out_w, int32_t *out_start)
{
    int32_t i0 = (int32_t)floorf(center - sup);
    int32_t i1 = (int32_t)ceilf(center + sup);
    if (i0 < 0) i0 = 0;
    if (i1 >= src_len) i1 = src_len - 1;
    int32_t nt = i1 - i0 + 1;
    float wsum = 0.0f;
    for (int32_t k = 0; k < nt; k++) {
        float w = hal_mitchell_weight(((float)(i0 + k) - center) * inv_scale);
        wf_scratch[k] = w;
        wsum += w;
    }
    float inv_wsum = (wsum > 1e-6f) ? (1.0f / wsum) : 1.0f;
    int32_t qsum = 0;
    int32_t best_k = 0;
    int32_t best_q = -2147483647;
    for (int32_t k = 0; k < nt; k++) {
        int32_t q = (int32_t)floorf(wf_scratch[k] * inv_wsum * 16384.0f + 0.5f);
        out_w[k] = q;
        qsum += q;
        if (q > best_q) {
            best_q = q;
            best_k = k;
        }
    }
    out_w[best_k] += (16384 - qsum);

    int32_t lead = 0;
    while (lead + 1 < nt && out_w[lead] == 0)
        lead++;
    while (nt - lead > 1 && out_w[nt - 1] == 0)
        nt--;
    if (lead > 0) {
        int32_t rem = nt - lead;
        memmove(out_w, out_w + lead, (size_t)rem * sizeof(int32_t));
        i0 += lead;
        nt = rem;
    }
    *out_start = i0;
    return nt;
}

static uint8_t *hal_hires_resample_mitchell(const uint8_t *src,
                                            int32_t sw, int32_t sh,
                                            int32_t dw, int32_t dh)
{
    if (!src || sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0)
        return NULL;
    hal_srgb_lut_init();

    float ratio_x = (float)sw / (float)dw;
    float scale_x = (ratio_x > 1.0f) ? ratio_x : 1.0f;
    float sup_x   = 2.0f * scale_x;
    int32_t max_tx = (int32_t)ceilf(sup_x * 2.0f) + 4;

    float ratio_y = (float)sh / (float)dh;
    float scale_y = (ratio_y > 1.0f) ? ratio_y : 1.0f;
    float sup_y   = 2.0f * scale_y;
    int32_t max_ty = (int32_t)ceilf(sup_y * 2.0f) + 4;
    int32_t max_t  = (max_tx > max_ty) ? max_tx : max_ty;

    int16_t *tmp = (int16_t *)malloc((size_t)sh * (size_t)dw * 3u * sizeof(int16_t));
    uint8_t *out = (uint8_t *)malloc((size_t)dw * (size_t)dh * 4u);
    int32_t *hx0 = (int32_t *)malloc((size_t)dw * sizeof(int32_t));
    int32_t *hnt = (int32_t *)malloc((size_t)dw * sizeof(int32_t));
    int32_t *hw  = (int32_t *)malloc((size_t)dw * (size_t)max_tx * sizeof(int32_t));
    int32_t *wy  = (int32_t *)malloc((size_t)max_ty * sizeof(int32_t));
    float   *wf  = (float *)malloc((size_t)max_t * sizeof(float));
    int32_t *acc = (int32_t *)malloc((size_t)dw * 3u * sizeof(int32_t));
    if (!tmp || !out || !hx0 || !hnt || !hw || !wy || !wf || !acc) {
        free(tmp); free(out); free(hx0); free(hnt); free(hw); free(wy); free(wf); free(acc);
        return NULL;
    }

    /* Precompute horizontal Q14 Mitchell-Netravali taps once. */
    float inv_sx = 1.0f / scale_x;
    for (int32_t dx = 0; dx < dw; dx++) {
        float center = ((float)dx + 0.5f) * ratio_x - 0.5f;
        int32_t *wrow = hw + (size_t)dx * (size_t)max_tx;
        hnt[dx] = hal_mitchell_build_q14_taps(center, sup_x, inv_sx, sw, wf, wrow, &hx0[dx]);
    }

    /* Pass 1 (row-major integer Q14): Horizontal sw -> dw for each source row. */
    for (int32_t sy = 0; sy < sh; sy++) {
        const uint8_t *srow_base = src + (size_t)sy * (size_t)sw * 4u;
        int16_t *drow = tmp + (size_t)sy * (size_t)dw * 3u;
        for (int32_t dx = 0; dx < dw; dx++) {
            const uint8_t *sp = srow_base + (size_t)hx0[dx] * 4u;
            const int32_t *wrow = hw + (size_t)dx * (size_t)max_tx;
            int32_t nt = hnt[dx];
            int32_t r = 8192, g = 8192, b = 8192;
            for (int32_t k = 0; k < nt; k++) {
                int32_t w = wrow[k];
                r += w * (int32_t)g_srgb_to_lin_q12[sp[0]];
                g += w * (int32_t)g_srgb_to_lin_q12[sp[1]];
                b += w * (int32_t)g_srgb_to_lin_q12[sp[2]];
                sp += 4;
            }
            drow[dx * 3 + 0] = (int16_t)(r >> 14);
            drow[dx * 3 + 1] = (int16_t)(g >> 14);
            drow[dx * 3 + 2] = (int16_t)(b >> 14);
        }
    }

    /* Pass 2 (row-major integer Q14): Vertical sh -> dh. */
    float inv_sy = 1.0f / scale_y;
    int32_t dw3 = dw * 3;
    for (int32_t dy = 0; dy < dh; dy++) {
        float center = ((float)dy + 0.5f) * ratio_y - 0.5f;
        int32_t y0 = 0;
        int32_t nt = hal_mitchell_build_q14_taps(center, sup_y, inv_sy, sh, wf, wy, &y0);

        {
            int32_t w0 = wy[0];
            const int16_t *srow0 = tmp + (size_t)y0 * (size_t)dw3;
            for (int32_t i = 0; i < dw3; i++)
                acc[i] = w0 * (int32_t)srow0[i] + 8192;
        }
        for (int32_t k = 1; k < nt; k++) {
            int32_t w = wy[k];
            const int16_t *srow = tmp + (size_t)(y0 + k) * (size_t)dw3;
            for (int32_t i = 0; i < dw3; i++)
                acc[i] += w * (int32_t)srow[i];
        }

        uint8_t *orow = out + (size_t)dy * (size_t)dw * 4u;
        for (int32_t dx = 0; dx < dw; dx++) {
            int32_t r = acc[dx * 3 + 0] >> 14;
            int32_t g = acc[dx * 3 + 1] >> 14;
            int32_t b = acc[dx * 3 + 2] >> 14;
            if (r < 0) r = 0; else if (r > 4095) r = 4095;
            if (g < 0) g = 0; else if (g > 4095) g = 4095;
            if (b < 0) b = 0; else if (b > 4095) b = 4095;
            orow[dx * 4 + 0] = g_lin_to_srgb[r];
            orow[dx * 4 + 1] = g_lin_to_srgb[g];
            orow[dx * 4 + 2] = g_lin_to_srgb[b];
            orow[dx * 4 + 3] = 255u;
        }
    }

    free(acc);
    free(wf);
    free(wy);
    free(hw);
    free(hnt);
    free(hx0);
    free(tmp);
    return out;
}

static void hal_hires_prepare_upload_mode(const uint8_t *src,
                                          int32_t sw, int32_t sh,
                                          uint32_t asset_id,
                                          int32_t out_w, int32_t out_h,
                                          GuimoDisplayMode disp_mode,
                                          int32_t saved_w, int32_t saved_h,
                                          bool is_sprite,
                                          float fit_fraction, bool fill_h,
                                          int32_t virt_h, int32_t spr_h,
                                          const uint8_t **out_rgba,
                                          int32_t *out_w_px, int32_t *out_h_px)
{
    *out_rgba = src;
    *out_w_px = sw;
    *out_h_px = sh;
    if (!src || sw <= 0 || sh <= 0 || out_w <= 0 || out_h <= 0 || asset_id == 0)
        return;

    int32_t tw = sw, th = sh;
    if (is_sprite) {
        if (virt_h <= 0 || spr_h <= 0)
            return;
        int32_t fx = 0, fy = 0, fw = out_w, fh = out_h;
        if (!g_overscan_flag) {
            guimo_hal_compute_display_rect(disp_mode, out_w, out_h,
                                           saved_w, saved_h,
                                           &fx, &fy, &fw, &fh);
        }
        double rh = (double)spr_h * ((double)fh / (double)virt_h);
        double rw = rh * ((double)sw / (double)sh);
        tw = (int32_t)(rw + 0.5);
        th = (int32_t)(rh + 0.5);
    } else {
        SDL_Rect r;
        hal_compute_hires_rect(out_w, out_h, sw, sh, fit_fraction, fill_h, &r);
        tw = r.w;
        th = r.h;
    }
    if (tw < 1) tw = 1;
    if (th < 1) th = 1;
    /* Only resample on minification (keep native pixels untouched at >= 1x). */
    if (tw >= sw && th >= sh)
        return;
    if (tw > sw) tw = sw;
    if (th > sh) th = sh;

    if (g_hires_mtx)
        SDL_LockMutex(g_hires_mtx);
    for (int i = 0; i < g_hires_ds_cache_len; i++) {
        const GuimoHiresDsEntry *e = &g_hires_ds_cache[i];
        if (e->asset_id == asset_id && e->src_w == sw && e->src_h == sh &&
            e->dst_w == tw && e->dst_h == th && e->rgba) {
            *out_rgba = e->rgba;
            *out_w_px = e->dst_w;
            *out_h_px = e->dst_h;
            if (g_hires_mtx)
                SDL_UnlockMutex(g_hires_mtx);
            return;
        }
    }
    if (g_hires_mtx)
        SDL_UnlockMutex(g_hires_mtx);

    uint8_t *ds = hal_hires_resample_mitchell(src, sw, sh, tw, th);
    if (!ds)
        return;

    if (g_hires_mtx)
        SDL_LockMutex(g_hires_mtx);
    for (int i = 0; i < g_hires_ds_cache_len; i++) {
        const GuimoHiresDsEntry *e = &g_hires_ds_cache[i];
        if (e->asset_id == asset_id && e->src_w == sw && e->src_h == sh &&
            e->dst_w == tw && e->dst_h == th && e->rgba) {
            *out_rgba = e->rgba;
            *out_w_px = e->dst_w;
            *out_h_px = e->dst_h;
            if (g_hires_mtx)
                SDL_UnlockMutex(g_hires_mtx);
            free(ds);
            return;
        }
    }
    if (g_hires_ds_cache_len < GUIMO_HIRES_DS_CACHE_CAP) {
        int slot = g_hires_ds_cache_len++;
        g_hires_ds_cache[slot].asset_id = asset_id;
        g_hires_ds_cache[slot].src_w    = sw;
        g_hires_ds_cache[slot].src_h    = sh;
        g_hires_ds_cache[slot].dst_w    = tw;
        g_hires_ds_cache[slot].dst_h    = th;
        g_hires_ds_cache[slot].rgba     = ds;
        *out_rgba = ds;
        *out_w_px = tw;
        *out_h_px = th;
        if (g_hires_mtx)
            SDL_UnlockMutex(g_hires_mtx);
        return;
    }
    if (g_hires_mtx)
        SDL_UnlockMutex(g_hires_mtx);
    /* Cache full (64 entries): fall back safely to full-res src rather than freeing in-use buffers. */
    free(ds);
}

static void hal_hires_prepare_upload(const uint8_t *src,
                                     int32_t sw, int32_t sh,
                                     uint32_t asset_id,
                                     int32_t out_w, int32_t out_h,
                                     bool is_sprite,
                                     float fit_fraction, bool fill_h,
                                     int32_t virt_h, int32_t spr_h,
                                     const uint8_t **out_rgba,
                                     int32_t *out_w_px, int32_t *out_h_px)
{
    hal_hires_prepare_upload_mode(src, sw, sh, asset_id, out_w, out_h,
                                  g_disp_mode, g_saved_win_w, g_saved_win_h,
                                  is_sprite, fit_fraction, fill_h,
                                  virt_h, spr_h, out_rgba, out_w_px, out_h_px);
}

/* Pick an exact power-of-two tile downscale divisor (1, 2, or 4) matched to
 * actual on-screen tile pixel size so we avoid 4x-16x VRAM & texture-cache waste
 * (and unmipped minification aliasing) on --overscan --scale 1/2 while keeping
 * full 4x (64x64) sharpness when tiles render >36 px tall on screen. */
static int32_t hal_choose_tile_div(int32_t src_tw, int32_t screen_tile_px)
{
    if (screen_tile_px <= 20 && src_tw >= 64 && (src_tw % 4) == 0)
        return 4;
    if (screen_tile_px <= 36 && src_tw >= 32 && (src_tw % 2) == 0)
        return 2;
    return 1;
}

static int32_t hal_estimate_stage_tile_px(void)
{
    int32_t out_h = g_shared_out_h;
    if (out_h <= 0) {
        int rw = 0, rh = 0;
        hal_get_output_size(&rw, &rh);
        out_h = (rh > 0) ? (int32_t)rh : g_win_h;
    }
    if (out_h <= 0)
        return 32;
    if (g_overscan_flag) {
        int s = (g_init_scale >= 1) ? g_init_scale : 1;
        return 16 * s;
    }
    return (16 * out_h) / GUIMO_SCREEN_H;
}

static inline void hal_box_sample_px(const uint8_t *src, int32_t w,
                                     int32_t x0, int32_t y0, int32_t div,
                                     bool grayscale, uint8_t out_px[4])
{
    uint32_t sr = 0, sg = 0, sb = 0, sa = 0;
    for (int32_t oy = 0; oy < div; oy++) {
        const uint8_t *row = src + ((size_t)(y0 + oy) * (size_t)w + (size_t)x0) * 4u;
        for (int32_t ox = 0; ox < div; ox++) {
            uint32_t a = row[ox * 4 + 3];
            if (a != 0u) {
                sr += (uint32_t)row[ox * 4 + 0] * a;
                sg += (uint32_t)row[ox * 4 + 1] * a;
                sb += (uint32_t)row[ox * 4 + 2] * a;
                sa += a;
            }
        }
    }
    uint32_t area = (uint32_t)(div * div);
    uint8_t a_out = (uint8_t)((sa + (area >> 1)) / area);
    if (sa == 0u || a_out == 0u) {
        out_px[0] = 0; out_px[1] = 0; out_px[2] = 0; out_px[3] = 0;
        return;
    }
    uint32_t r = (sr + (sa >> 1)) / sa;
    uint32_t g = (sg + (sa >> 1)) / sa;
    uint32_t b = (sb + (sa >> 1)) / sa;
    if (r > 255u) r = 255u;
    if (g > 255u) g = 255u;
    if (b > 255u) b = 255u;
    if (grayscale) {
        uint8_t lum = (uint8_t)((r * 21u + g * 72u + b * 7u) / 100u);
        out_px[0] = lum; out_px[1] = lum; out_px[2] = lum; out_px[3] = a_out;
    } else {
        out_px[0] = (uint8_t)r; out_px[1] = (uint8_t)g; out_px[2] = (uint8_t)b; out_px[3] = a_out;
    }
}

/* Build a 2px edge-clamped per-tile guttered RGBA atlas for a 20x12 tile bank
 * with optional power-of-two premultiplied-alpha box downsampling (div = 1, 2, 4)
 * so GL_LINEAR / SDL_ScaleModeLinear never bleeds pixels across adjacent tiles. */
static uint8_t *hal_build_guttered_tile_atlas(const uint8_t *src, int32_t w, int32_t h,
                                              int32_t div, bool grayscale,
                                              int32_t *out_aw, int32_t *out_ah,
                                              int32_t *out_tw, int32_t *out_th)
{
    if (!src || w <= 0 || h <= 0 || (w % 20) != 0 || (h % 12) != 0)
        return NULL;
    int32_t src_tw = w / 20;
    int32_t src_th = h / 12;
    if (div != 2 && div != 4)
        div = 1;
    if ((src_tw % div) != 0 || (src_th % div) != 0)
        div = 1;
    int32_t tw = src_tw / div;
    int32_t th = src_th / div;
    int32_t cw = tw + 4;
    int32_t ch = th + 4;
    int32_t aw = 20 * cw;
    int32_t ah = 12 * ch;
    uint8_t *dst = (uint8_t *)malloc((size_t)aw * (size_t)ah * 4u);
    if (!dst)
        return NULL;

    size_t aw_bytes = (size_t)aw * 4u;
    size_t cw_bytes = (size_t)cw * 4u;
    size_t tw_bytes = (size_t)tw * 4u;

    for (int32_t tr = 0; tr < 12; tr++) {
        for (int32_t tc = 0; tc < 20; tc++) {
            int32_t src_x0 = tc * src_tw;
            int32_t src_y0 = tr * src_th;
            int32_t dst_x0 = tc * cw;
            int32_t dst_y0 = tr * ch;

            /* Fill interior rows [2 .. 2+th-1] with 2px left/right clamp. */
            for (int32_t y = 0; y < th; y++) {
                uint8_t *drow = dst + (size_t)(dst_y0 + 2 + y) * aw_bytes + (size_t)dst_x0 * 4u;
                uint8_t *din  = drow + 8;
                if (div == 1 && !grayscale) {
                    const uint8_t *srow = src + ((size_t)(src_y0 + y) * (size_t)w + (size_t)src_x0) * 4u;
                    memcpy(din, srow, tw_bytes);
                } else if (div == 1) {
                    const uint8_t *srow = src + ((size_t)(src_y0 + y) * (size_t)w + (size_t)src_x0) * 4u;
                    for (int32_t x = 0; x < tw; x++) {
                        const uint8_t *sp = srow + (size_t)x * 4u;
                        uint8_t lum = (uint8_t)((sp[0] * 21u + sp[1] * 72u + sp[2] * 7u) / 100u);
                        din[x * 4 + 0] = lum;
                        din[x * 4 + 1] = lum;
                        din[x * 4 + 2] = lum;
                        din[x * 4 + 3] = sp[3];
                    }
                } else {
                    for (int32_t x = 0; x < tw; x++) {
                        hal_box_sample_px(src, w, src_x0 + x * div, src_y0 + y * div,
                                          div, grayscale, din + (size_t)x * 4u);
                    }
                }
                /* 2px horizontal edge clamp */
                memcpy(drow + 0, din, 4u);
                memcpy(drow + 4, din, 4u);
                const uint8_t *last_px = din + (size_t)(tw - 1) * 4u;
                memcpy(din + tw_bytes + 0, last_px, 4u);
                memcpy(din + tw_bytes + 4, last_px, 4u);
            }
            /* 2px vertical edge clamp */
            const uint8_t *top_row = dst + (size_t)(dst_y0 + 2) * aw_bytes + (size_t)dst_x0 * 4u;
            const uint8_t *bot_row = dst + (size_t)(dst_y0 + 2 + th - 1) * aw_bytes + (size_t)dst_x0 * 4u;
            memcpy(dst + (size_t)(dst_y0 + 0) * aw_bytes + (size_t)dst_x0 * 4u, top_row, cw_bytes);
            memcpy(dst + (size_t)(dst_y0 + 1) * aw_bytes + (size_t)dst_x0 * 4u, top_row, cw_bytes);
            memcpy(dst + (size_t)(dst_y0 + 2 + th) * aw_bytes + (size_t)dst_x0 * 4u, bot_row, cw_bytes);
            memcpy(dst + (size_t)(dst_y0 + 3 + th) * aw_bytes + (size_t)dst_x0 * 4u, bot_row, cw_bytes);
        }
    }
    if (out_aw) *out_aw = aw;
    if (out_ah) *out_ah = ah;
    if (out_tw) *out_tw = tw;
    if (out_th) *out_th = th;
    return dst;
}

/* Build a 2px seamlessly neighbor-sampled per-tile guttered RGBA atlas for a
 * 3x8 world-space tall trunk strip: vertical gutters wrap toroidally across all
 * 8 rows, and horizontal gutters sample seamlessly across Left|Center|Right. */
static uint8_t *hal_build_guttered_trunk_atlas(const uint8_t *src, int32_t w, int32_t h,
                                               int32_t div, bool grayscale,
                                               int32_t *out_aw, int32_t *out_ah,
                                               int32_t *out_tw, int32_t *out_th)
{
    if (!src || w <= 0 || h <= 0 ||
        (w % GUIMO_HIRES_TRUNK_COLS) != 0 || (h % GUIMO_HIRES_TRUNK_ROWS) != 0)
        return NULL;
    int32_t src_tw = w / GUIMO_HIRES_TRUNK_COLS;
    int32_t src_th = h / GUIMO_HIRES_TRUNK_ROWS;
    if (div != 2 && div != 4)
        div = 1;
    if ((src_tw % div) != 0 || (src_th % div) != 0)
        div = 1;
    int32_t tw = src_tw / div;
    int32_t th = src_th / div;
    int32_t sw = w / div;
    int32_t sh = h / div;

    /* Downsample the continuous 3x8 strip first when div > 1 so wrap gutters match seamlessly. */
    uint8_t *scaled = NULL;
    const uint8_t *base = src;
    if (div > 1) {
        scaled = (uint8_t *)malloc((size_t)sw * (size_t)sh * 4u);
        if (!scaled)
            return NULL;
        for (int32_t y = 0; y < sh; y++) {
            for (int32_t x = 0; x < sw; x++) {
                hal_box_sample_px(src, w, x * div, y * div, div, grayscale,
                                  scaled + ((size_t)y * (size_t)sw + (size_t)x) * 4u);
            }
        }
        base = scaled;
        grayscale = false;
    }

    int32_t cw = tw + 4;
    int32_t ch = th + 4;
    int32_t aw = GUIMO_HIRES_TRUNK_COLS * cw;
    int32_t ah = GUIMO_HIRES_TRUNK_ROWS * ch;
    uint8_t *dst = (uint8_t *)malloc((size_t)aw * (size_t)ah * 4u);
    if (!dst) {
        free(scaled);
        return NULL;
    }

    for (int32_t tr = 0; tr < GUIMO_HIRES_TRUNK_ROWS; tr++) {
        for (int32_t tc = 0; tc < GUIMO_HIRES_TRUNK_COLS; tc++) {
            int32_t src_x0 = tc * tw;
            int32_t src_y0 = tr * th;
            int32_t dst_x0 = tc * cw;
            int32_t dst_y0 = tr * ch;
            for (int32_t dy = 0; dy < ch; dy++) {
                int32_t sy = (src_y0 + dy - 2) % sh;
                if (sy < 0) sy += sh;
                const uint8_t *srow = base + (size_t)sy * (size_t)sw * 4u;
                uint8_t *drow = dst + ((size_t)(dst_y0 + dy) * (size_t)aw + (size_t)dst_x0) * 4u;
                for (int32_t dx = 0; dx < cw; dx++) {
                    int32_t sx = src_x0 + dx - 2;
                    if (sx < 0) sx = 0;
                    else if (sx >= sw) sx = sw - 1;
                    const uint8_t *sp = srow + (size_t)sx * 4u;
                    uint8_t *dp = drow + (size_t)dx * 4u;
                    if (grayscale) {
                        uint8_t lum = (uint8_t)((sp[0] * 21u + sp[1] * 72u + sp[2] * 7u) / 100u);
                        dp[0] = lum; dp[1] = lum; dp[2] = lum; dp[3] = sp[3];
                    } else {
                        memcpy(dp, sp, 4u);
                    }
                }
            }
        }
    }
    free(scaled);
    if (out_aw) *out_aw = aw;
    if (out_ah) *out_ah = ah;
    if (out_tw) *out_tw = tw;
    if (out_th) *out_th = th;
    return dst;
}

/* Staggered GPU upload of pre-built stage BG + tile atlases during "loading" fade-out
 * frames so Stage Frame 1 hits 0ms upload latency on slow iGPUs (e.g. Bay Trail). */
static void hal_gl_preupload_stage_step(int max_uploads)
{
    if (!SDL_AtomicGet(&g_stage_preupload_pending) || !g_hires_mtx || max_uploads <= 0)
        return;

    int uploaded = 0;
    bool any_left = false;
    g_gl.ActiveTexture(GL_TEXTURE0);

    SDL_LockMutex(g_hires_mtx);
    /* 1. Stage parallax BG */
    if (g_sbg_stage_rgba && g_sbg_stage_id != 0 && g_gl_sbg_tex != 0 &&
        g_gl_up_sbg_id != g_sbg_stage_id) {
        if (uploaded < max_uploads) {
            uint8_t *copy = NULL;
            int32_t sw = g_sbg_stage_w, sh = g_sbg_stage_h;
            uint32_t sid = g_sbg_stage_id;
            size_t sz = (size_t)sw * (size_t)sh * 4u;
            copy = (uint8_t *)malloc(sz);
            if (copy)
                memcpy(copy, g_sbg_stage_rgba, sz);
            SDL_UnlockMutex(g_hires_mtx);
            if (copy) {
                g_gl.BindTexture(GL_TEXTURE_2D, g_gl_sbg_tex);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, sw, sh, 0,
                                GL_RGBA, GL_UNSIGNED_BYTE, copy);
                free(copy);
                g_gl_up_sbg_id = sid;
                uploaded++;
            }
            SDL_LockMutex(g_hires_mtx);
        } else {
            any_left = true;
        }
    }

    /* 2. Pre-built trunk atlas */
    if (g_htiles_stage_trunk_gut && g_htiles_stage_trunk_id != 0 && g_gl_trunk_tex != 0) {
        if (uploaded < max_uploads) {
            uint8_t *gut = g_htiles_stage_trunk_gut;
            int32_t aw = g_htiles_stage_trunk_gut_aw, ah = g_htiles_stage_trunk_gut_ah;
            int32_t tw = g_htiles_stage_trunk_gut_tw, th = g_htiles_stage_trunk_gut_th;
            int32_t dv = g_htiles_stage_trunk_gut_div;
            uint32_t tid = g_htiles_stage_trunk_id;
            g_htiles_stage_trunk_gut = NULL;
            SDL_UnlockMutex(g_hires_mtx);

            g_gl.BindTexture(GL_TEXTURE_2D, g_gl_trunk_tex);
            g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, aw, ah, 0,
                            GL_RGBA, GL_UNSIGNED_BYTE, gut);
            free(gut);
            g_gl_up_trunk_id = tid;
            g_gl_trunk_tw = tw;
            g_gl_trunk_th = th;
            g_gl_trunk_div = dv;
            uploaded++;
            SDL_LockMutex(g_hires_mtx);
        } else {
            any_left = true;
        }
    }

    /* 3. Pre-built tile bank atlases */
    for (int b = 0; b < g_htiles_stage_num_banks && b < GUIMO_HIRES_TILE_MAX_BANKS; b++) {
        if (g_htiles_stage_gut[b] && g_htiles_stage_id[b] != 0 && g_gl_tile_tex[b] != 0) {
            if (uploaded < max_uploads) {
                uint8_t *gut = g_htiles_stage_gut[b];
                int32_t aw = g_htiles_stage_gut_aw[b], ah = g_htiles_stage_gut_ah[b];
                int32_t tw = g_htiles_stage_gut_tw[b], th = g_htiles_stage_gut_th[b];
                int32_t dv = g_htiles_stage_gut_div[b];
                uint32_t bid = g_htiles_stage_id[b];
                g_htiles_stage_gut[b] = NULL;
                SDL_UnlockMutex(g_hires_mtx);

                g_gl.BindTexture(GL_TEXTURE_2D, g_gl_tile_tex[b]);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, aw, ah, 0,
                                GL_RGBA, GL_UNSIGNED_BYTE, gut);
                free(gut);
                g_gl_up_tile_id[b] = bid;
                g_gl_tile_tw[b] = tw;
                g_gl_tile_th[b] = th;
                g_gl_tile_div[b] = dv;
                uploaded++;
                SDL_LockMutex(g_hires_mtx);
            } else {
                any_left = true;
            }
        }
    }
    if (!any_left)
        SDL_AtomicSet(&g_stage_preupload_pending, 0);
    SDL_UnlockMutex(g_hires_mtx);
}

static void hal_gl_render_tile_layer(int layer, const SDL_Rect *dst, int out_h, const uint32_t *pal)
{
    int32_t nb = g_decoupled ? g_pres_htiles_num_banks : g_htiles_num_banks;
    int32_t cnt = g_decoupled ? g_pres_htiles_cnt[layer] : g_htiles_cnt[layer];
    if (nb <= 0 || cnt <= 0 || !dst || dst->w <= 0 || dst->h <= 0)
        return;
    const GuimoHiresTileDraw *list = g_decoupled ? g_pres_htiles_list[layer] : g_htiles_list[layer];
    int32_t vw = g_decoupled ? g_pres_htiles_vw : g_htiles_vw;
    int32_t vh = g_decoupled ? g_pres_htiles_vh : g_htiles_vh;
    int32_t cx = g_decoupled ? g_pres_htiles_clip_x : g_htiles_clip_x;
    int32_t cy = g_decoupled ? g_pres_htiles_clip_y : g_htiles_clip_y;
    int32_t cw_clip = g_decoupled ? g_pres_htiles_clip_w : g_htiles_clip_w;
    int32_t ch_clip = g_decoupled ? g_pres_htiles_clip_h : g_htiles_clip_h;
    if (vw <= 0 || vh <= 0 || cw_clip <= 0 || ch_clip <= 0)
        return;

    int32_t screen_tile_px = (16 * dst->h + vh / 2) / vh;

    /* Ensure all active tile bank textures are uploaded at adaptive resolution. */
    g_gl.ActiveTexture(GL_TEXTURE0);
    for (int b = 0; b < nb && b < GUIMO_HIRES_TILE_MAX_BANKS; b++) {
        uint32_t bid = g_decoupled ? g_pres_htiles_bank_id[b] : g_htiles_bank_id[b];
        if (bid == 0 || g_gl_tile_tex[b] == 0)
            continue;
        int32_t bw = g_decoupled ? g_pres_htiles_bank_w[b] : g_htiles_bank_w[b];
        int32_t want_div = hal_choose_tile_div(bw / 20, screen_tile_px);
        if (g_gl_up_tile_id[b] != bid || g_gl_tile_div[b] != want_div) {
            uint8_t *gut = NULL;
            int32_t aw = 0, ah = 0, tw = 0, th = 0;
            if (g_hires_mtx) SDL_LockMutex(g_hires_mtx);
            if (g_htiles_stage_id[b] == bid && g_htiles_stage_gut[b] && g_htiles_stage_gut_div[b] == want_div) {
                gut = g_htiles_stage_gut[b];
                aw = g_htiles_stage_gut_aw[b]; ah = g_htiles_stage_gut_ah[b];
                tw = g_htiles_stage_gut_tw[b]; th = g_htiles_stage_gut_th[b];
                g_htiles_stage_gut[b] = NULL;
            } else if (g_htiles_stage_id[b] == bid && g_htiles_stage_rgba[b]) {
                gut = hal_build_guttered_tile_atlas(g_htiles_stage_rgba[b],
                                                    g_htiles_stage_w[b], g_htiles_stage_h[b],
                                                    want_div, false, &aw, &ah, &tw, &th);
            }
            if (g_hires_mtx) SDL_UnlockMutex(g_hires_mtx);
            if (gut) {
                g_gl.BindTexture(GL_TEXTURE_2D, g_gl_tile_tex[b]);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, aw, ah, 0,
                                GL_RGBA, GL_UNSIGNED_BYTE, gut);
                free(gut);
                g_gl_up_tile_id[b] = bid;
                g_gl_tile_tw[b] = tw;
                g_gl_tile_th[b] = th;
                g_gl_tile_div[b] = want_div;
            }
        }
    }
    uint32_t trunk_id = g_decoupled ? g_pres_htiles_trunk_id : g_htiles_trunk_id;
    if (trunk_id != 0 && g_gl_trunk_tex != 0) {
        int32_t tw_src = g_decoupled ? g_pres_htiles_trunk_w : g_htiles_trunk_w;
        int32_t want_div = hal_choose_tile_div(tw_src / GUIMO_HIRES_TRUNK_COLS, screen_tile_px);
        if (g_gl_up_trunk_id != trunk_id || g_gl_trunk_div != want_div) {
            uint8_t *gut = NULL;
            int32_t aw = 0, ah = 0, tw = 0, th = 0;
            if (g_hires_mtx) SDL_LockMutex(g_hires_mtx);
            if (g_htiles_stage_trunk_id == trunk_id && g_htiles_stage_trunk_gut &&
                g_htiles_stage_trunk_gut_div == want_div) {
                gut = g_htiles_stage_trunk_gut;
                aw = g_htiles_stage_trunk_gut_aw; ah = g_htiles_stage_trunk_gut_ah;
                tw = g_htiles_stage_trunk_gut_tw; th = g_htiles_stage_trunk_gut_th;
                g_htiles_stage_trunk_gut = NULL;
            } else if (g_htiles_stage_trunk_id == trunk_id && g_htiles_stage_trunk_rgba) {
                gut = hal_build_guttered_trunk_atlas(g_htiles_stage_trunk_rgba,
                                                     g_htiles_stage_trunk_w, g_htiles_stage_trunk_h,
                                                     want_div, false, &aw, &ah, &tw, &th);
            }
            if (g_hires_mtx) SDL_UnlockMutex(g_hires_mtx);
            if (gut) {
                g_gl.BindTexture(GL_TEXTURE_2D, g_gl_trunk_tex);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, aw, ah, 0,
                                GL_RGBA, GL_UNSIGNED_BYTE, gut);
                free(gut);
                g_gl_up_trunk_id = trunk_id;
                g_gl_trunk_tw = tw;
                g_gl_trunk_th = th;
                g_gl_trunk_div = want_div;
            }
        }
    }

    int vx = dst->x + (int)((float)cx / (float)vw * (float)dst->w + 0.5f);
    int vy = dst->y + (int)((float)cy / (float)vh * (float)dst->h + 0.5f);
    int vwidth = (int)((float)cw_clip / (float)vw * (float)dst->w + 0.5f);
    int vheight = (int)((float)ch_clip / (float)vh * (float)dst->h + 0.5f);
    if (vwidth <= 0 || vheight <= 0)
        return;

    bool voyage_on = g_decoupled ? g_pres_voyage_active : (g_voyage_active && g_voyage_lut_valid);
    float fade = 1.0f;
    bool gray = false;
    hal_stage_pal_fade_gray(pal, voyage_on, &fade, &gray);

    g_gl.Viewport(vx, out_h - vy - vheight, vwidth, vheight);
    g_gl.Enable(GL_BLEND);
    g_gl.BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    g_gl.Uniform1f(g_gl_u_gain, fade);
    g_gl.Uniform1f(g_gl_u_key0, gray ? 4.0f : 2.0f);
    g_gl.Uniform1f(g_gl_u_voyage, voyage_on ? 1.0f : 0.0f);

    /* Single-pass bucketed vertex emission: bucket 0 = trunk, buckets 1..nb = banks 0..nb-1. */
    static float s_tile_verts[GUIMO_HIRES_TILES_MAX * 6 * 4];
    int n_buckets = nb + 1;
    if (n_buckets > GUIMO_HIRES_TILE_MAX_BANKS + 1)
        n_buckets = GUIMO_HIRES_TILE_MAX_BANKS + 1;
    int b_cnt[GUIMO_HIRES_TILE_MAX_BANKS + 1];
    int b_off[GUIMO_HIRES_TILE_MAX_BANKS + 1];
    int b_cur[GUIMO_HIRES_TILE_MAX_BANKS + 1];
    memset(b_cnt, 0, (size_t)n_buckets * sizeof(int));

    int limit = (cnt < GUIMO_HIRES_TILES_MAX) ? cnt : GUIMO_HIRES_TILES_MAX;
    for (int i = 0; i < limit; i++) {
        uint8_t bk = list[i].bank;
        if (bk == GUIMO_HIRES_TILE_TRUNK_BANK) {
            if (trunk_id != 0 && g_gl_up_trunk_id != 0 && g_gl_trunk_tw > 0 && g_gl_trunk_th > 0)
                b_cnt[0]++;
        } else if ((int)bk < nb && g_gl_up_tile_id[bk] != 0 && g_gl_tile_tw[bk] > 0 && g_gl_tile_th[bk] > 0) {
            b_cnt[(int)bk + 1]++;
        }
    }
    int total_tiles = 0;
    for (int k = 0; k < n_buckets; k++) {
        b_off[k] = total_tiles;
        b_cur[k] = total_tiles;
        total_tiles += b_cnt[k];
    }
    if (total_tiles == 0) {
        g_gl.Uniform1f(g_gl_u_voyage, 0.0f);
        g_gl.Disable(GL_BLEND);
        return;
    }

    float inv_cw = 2.0f / (float)cw_clip;
    float inv_ch = 2.0f / (float)ch_clip;
    float inv_aw[GUIMO_HIRES_TILE_MAX_BANKS + 1];
    float inv_ah[GUIMO_HIRES_TILE_MAX_BANKS + 1];
    int32_t btw[GUIMO_HIRES_TILE_MAX_BANKS + 1];
    int32_t bth[GUIMO_HIRES_TILE_MAX_BANKS + 1];
    btw[0] = g_gl_trunk_tw;
    bth[0] = g_gl_trunk_th;
    inv_aw[0] = (g_gl_trunk_tw > 0) ? (1.0f / (float)(GUIMO_HIRES_TRUNK_COLS * (g_gl_trunk_tw + 4))) : 0.0f;
    inv_ah[0] = (g_gl_trunk_th > 0) ? (1.0f / (float)(GUIMO_HIRES_TRUNK_ROWS * (g_gl_trunk_th + 4))) : 0.0f;
    for (int b = 0; b < nb && b < GUIMO_HIRES_TILE_MAX_BANKS; b++) {
        btw[b + 1] = g_gl_tile_tw[b];
        bth[b + 1] = g_gl_tile_th[b];
        inv_aw[b + 1] = (g_gl_tile_tw[b] > 0) ? (1.0f / (float)(20 * (g_gl_tile_tw[b] + 4))) : 0.0f;
        inv_ah[b + 1] = (g_gl_tile_th[b] > 0) ? (1.0f / (float)(12 * (g_gl_tile_th[b] + 4))) : 0.0f;
    }

    for (int i = 0; i < limit; i++) {
        uint8_t bk = list[i].bank;
        int k;
        if (bk == GUIMO_HIRES_TILE_TRUNK_BANK) {
            if (b_cnt[0] == 0) continue;
            k = 0;
        } else if ((int)bk < nb && b_cnt[(int)bk + 1] > 0) {
            k = (int)bk + 1;
        } else {
            continue;
        }
        int slot = b_cur[k]++;
        float tx0 = (float)((int)list[i].sx - cx);
        float ty0 = (float)((int)list[i].sy - cy);
        float x0 = tx0 * inv_cw - 1.0f;
        float x1 = (tx0 + 16.0f) * inv_cw - 1.0f;
        float y0 = 1.0f - ty0 * inv_ch;
        float y1 = 1.0f - (ty0 + 16.0f) * inv_ch;
        int32_t tw = btw[k], th = bth[k];
        int32_t cell_w = tw + 4, cell_h = th + 4;
        int tc = (int)list[i].col;
        int tr = (int)list[i].row;
        float u0 = (float)(tc * cell_w + 2) * inv_aw[k];
        float u1 = (float)(tc * cell_w + 2 + tw) * inv_aw[k];
        float v0 = (float)(tr * cell_h + 2) * inv_ah[k];
        float v1 = (float)(tr * cell_h + 2 + th) * inv_ah[k];
        float *vp = s_tile_verts + slot * 24;
        vp[0]  = x0; vp[1]  = y1; vp[2]  = u0; vp[3]  = v1;
        vp[4]  = x1; vp[5]  = y1; vp[6]  = u1; vp[7]  = v1;
        vp[8]  = x0; vp[9]  = y0; vp[10] = u0; vp[11] = v0;
        vp[12] = x1; vp[13] = y1; vp[14] = u1; vp[15] = v1;
        vp[16] = x1; vp[17] = y0; vp[18] = u1; vp[19] = v0;
        vp[20] = x0; vp[21] = y0; vp[22] = u0; vp[23] = v0;
    }

    g_gl.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, s_tile_verts);
    g_gl.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, s_tile_verts + 2);
    for (int k = 0; k < n_buckets; k++) {
        if (b_cnt[k] <= 0)
            continue;
        GLuint tex = (k == 0) ? g_gl_trunk_tex : g_gl_tile_tex[k - 1];
        g_gl.BindTexture(GL_TEXTURE_2D, tex);
        g_gl.DrawArrays(GL_TRIANGLES, b_off[k] * 6, b_cnt[k] * 6);
    }
    g_gl.Uniform1f(g_gl_u_voyage, 0.0f);
    g_gl.Disable(GL_BLEND);
}

/* HUD sprites in t_491d0 only touch 3 compact corner rectangles (top-left weapon+ammo,
 * bottom-left life eyes, bottom-right fallback score). Restricting clear/hash/upload
 * to these corners avoids a 1.05 MB per-frame memset + full-screen GL upload at 1x. */
static void hal_tile_hud_get_corners(int32_t w, int32_t h, SDL_Rect out_r[3], int *out_n)
{
    int n = 0;
    int32_t lw = (w < 120) ? w : 120;
    int32_t th = (h < 96)  ? h : 96;
    if (lw > 0 && th > 0) {
        out_r[n].x = 0; out_r[n].y = 0; out_r[n].w = lw; out_r[n].h = th;
        n++;
    }
    int32_t bh = (h < 72) ? h : 72;
    int32_t by = h - bh;
    if (by < th) { by = th; bh = h - by; }
    if (lw > 0 && bh > 0) {
        out_r[n].x = 0; out_r[n].y = by; out_r[n].w = lw; out_r[n].h = bh;
        n++;
    }
    int32_t rw = (w < 200) ? w : 200;
    int32_t rx = w - rw;
    if (rx < lw) { rx = lw; rw = w - rx; }
    if (rw > 0 && bh > 0) {
        out_r[n].x = rx; out_r[n].y = by; out_r[n].w = rw; out_r[n].h = bh;
        n++;
    }
    *out_n = n;
}

static void hal_tile_hud_clear_corners(uint8_t *buf, int32_t w, int32_t h)
{
    SDL_Rect rc[3];
    int n = 0;
    hal_tile_hud_get_corners(w, h, rc, &n);
    for (int i = 0; i < n; i++) {
        for (int32_t r = 0; r < rc[i].h; r++) {
            memset(buf + (size_t)(rc[i].y + r) * (size_t)w + (size_t)rc[i].x,
                   0, (size_t)rc[i].w);
        }
    }
}

static uint64_t hal_tile_hud_hash_corners(const uint8_t *buf, int32_t w, int32_t h)
{
    SDL_Rect rc[3];
    int n = 0;
    hal_tile_hud_get_corners(w, h, rc, &n);
    uint64_t hval = 14695981039346656037ULL;
    for (int i = 0; i < n; i++) {
        for (int32_t r = 0; r < rc[i].h; r++) {
            const uint8_t *row = buf + (size_t)(rc[i].y + r) * (size_t)w + (size_t)rc[i].x;
            int32_t x = 0;
            for (; x + 4 <= rc[i].w; x += 4) {
                uint32_t v;
                memcpy(&v, row + x, 4u);
                hval ^= (uint64_t)v;
                hval *= 1099511628211ULL;
            }
            for (; x < rc[i].w; x++) {
                hval ^= (uint64_t)row[x];
                hval *= 1099511628211ULL;
            }
        }
    }
    return hval;
}

static void hal_gl_render_tile_hud(bool use_ov, const SDL_Rect *dst, int out_h, const float *quad_verts)
{
    if (!dst || dst->w <= 0 || dst->h <= 0)
        return;
    g_gl.ActiveTexture(GL_TEXTURE0);
    if (use_ov) {
        bool h_on = g_decoupled ? g_pres_tile_hud_active : g_tile_hud_active;
        int32_t hw = g_decoupled ? g_pres_tile_hud_w : g_tile_hud_w;
        int32_t hh = g_decoupled ? g_pres_tile_hud_h : g_tile_hud_h;
        const uint8_t *hsrc = g_decoupled ? g_tile_hud_buf[g_tile_hud_pres_idx] : g_tile_hud_buf[g_tile_hud_game_idx];
        if (!h_on || !hsrc || hw <= 0 || hh <= 0 || g_gl_tile_hud_tex == 0)
            return;
        g_gl.BindTexture(GL_TEXTURE_2D, g_gl_tile_hud_tex);
        bool resized = (g_gl_tile_hud_w != hw || g_gl_tile_hud_h != hh);
        if (resized) {
            g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_R8, hw, hh, 0, GL_RED, GL_UNSIGNED_BYTE, hsrc);
            g_gl_tile_hud_w = hw;
            g_gl_tile_hud_h = hh;
            g_gl_up_tile_hud_seq = g_pres_tile_hud_seq;
            g_gl_up_tile_hud_hash = hal_tile_hud_hash_corners(hsrc, hw, hh);
            g_gl_tile_hud_hash_valid = true;
        } else if (!g_decoupled || g_pres_tile_hud_seq != g_gl_up_tile_hud_seq) {
            uint64_t cur_hash = hal_tile_hud_hash_corners(hsrc, hw, hh);
            if (!g_gl_tile_hud_hash_valid || cur_hash != g_gl_up_tile_hud_hash) {
                SDL_Rect rc[3];
                int n = 0;
                hal_tile_hud_get_corners(hw, hh, rc, &n);
                g_gl.PixelStorei(GL_UNPACK_ROW_LENGTH, hw);
                for (int i = 0; i < n; i++) {
                    g_gl.TexSubImage2D(GL_TEXTURE_2D, 0, rc[i].x, rc[i].y, rc[i].w, rc[i].h,
                                       GL_RED, GL_UNSIGNED_BYTE,
                                       hsrc + (size_t)rc[i].y * (size_t)hw + (size_t)rc[i].x);
                }
                g_gl.PixelStorei(GL_UNPACK_ROW_LENGTH, 0);
                g_gl_up_tile_hud_hash = cur_hash;
                g_gl_tile_hud_hash_valid = true;
            }
            g_gl_up_tile_hud_seq = g_pres_tile_hud_seq;
        }
    } else {
        bool v_on = g_decoupled ? g_pres_vga_hud_active : g_vga_hud_active;
        const uint8_t *vsrc = g_decoupled ? g_pres_vga_hud_buf : g_vga_hud_buf;
        if (!v_on || g_gl_vga_hud_tex == 0)
            return;
        g_gl.BindTexture(GL_TEXTURE_2D, g_gl_vga_hud_tex);
        if (!g_decoupled || g_pres_vga_hud_seq != g_gl_up_vga_hud_seq) {
            g_gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GUIMO_SCREEN_W, GUIMO_SCREEN_H,
                               GL_RED, GL_UNSIGNED_BYTE, vsrc);
            g_gl_up_vga_hud_seq = g_pres_vga_hud_seq;
        }
    }
    g_gl.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, quad_verts);
    g_gl.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, quad_verts + 2);
    g_gl.Enable(GL_BLEND);
    g_gl.BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    g_gl.Viewport(dst->x, out_h - dst->y - dst->h, dst->w, dst->h);
    g_gl.Uniform1f(g_gl_u_gain, 1.0f);
    g_gl.Uniform1f(g_gl_u_key0, 1.0f);
    g_gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    g_gl.Disable(GL_BLEND);
}

static void hal_render_present_gl(bool already_cleared, uint64_t pre_wait_us)
{
    uint64_t t_entry = g_perf_path ? hal_now_us() : 0;
    static const float quad_verts[16] = {
        -1.0f, -1.0f,  0.0f, 1.0f,
         1.0f, -1.0f,  1.0f, 1.0f,
        -1.0f,  1.0f,  0.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 0.0f
    };

    int out_w = 0, out_h = 0;
    hal_get_output_size(&out_w, &out_h);
    if (out_w <= 0 || out_h <= 0)
        return;

    const uint32_t *pal = g_decoupled ? g_pres_pal : g_palette_argb;
    uint32_t pal_seq = g_decoupled ? g_pres_pal_seq : g_game_pal_seq;
    if (pal_seq != g_gl_up_pal_seq || g_gl_up_pal_seq == 0) {
        uint32_t pal_rgba[256];
        for (int i = 0; i < 256; i++) {
            uint32_t c = pal[i];
            uint32_t r = (c >> 16) & 0xFFu;
            uint32_t g = (c >> 8)  & 0xFFu;
            uint32_t b = c         & 0xFFu;
            pal_rgba[i] = 0xFF000000u | (b << 16) | (g << 8) | r;
        }
        g_gl.ActiveTexture(GL_TEXTURE1);
        g_gl.BindTexture(GL_TEXTURE_2D, g_gl_pal_tex);
        g_gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 1, GL_RGBA, GL_UNSIGNED_BYTE, pal_rgba);
        g_gl.ActiveTexture(GL_TEXTURE0);
        g_gl_up_pal_seq = pal_seq ? pal_seq : 1u;
    }

    bool voyage_on = g_decoupled ? g_pres_voyage_active : (g_voyage_active && g_voyage_lut_valid);
    uint32_t voyage_seq = g_decoupled ? g_pres_voyage_seq : g_voyage_seq;
    const uint8_t *voyage_lut = g_decoupled ? g_pres_voyage_lut : g_voyage_lut_rgba;
    if (voyage_on && g_gl_voyage_lut_tex != 0 && (voyage_seq != g_gl_up_voyage_seq || g_gl_up_voyage_seq == 0)) {
        g_gl.ActiveTexture(GL_TEXTURE2);
        g_gl.BindTexture(GL_TEXTURE_2D, g_gl_voyage_lut_tex);
        g_gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 16, GL_RGBA, GL_UNSIGNED_BYTE, voyage_lut);
        g_gl.ActiveTexture(GL_TEXTURE0);
        g_gl_up_voyage_seq = voyage_seq ? voyage_seq : 1u;
    }

    bool hires_active    = g_decoupled ? g_pres_hires_active    : g_hires_active;
    float hires_fade     = g_decoupled ? g_pres_hires_fade      : g_hires_fade;
    float hires_fit      = g_decoupled ? g_pres_hires_fit       : g_hires_fit;
    bool hires_fill_h    = g_decoupled ? g_pres_hires_fill_h    : g_hires_fill_h;
    bool hires_is_sprite = g_decoupled ? g_pres_hires_is_sprite : g_hires_is_sprite;
    int32_t hires_virt_w = g_decoupled ? g_pres_hires_virt_w    : g_hires_virt_w;
    int32_t hires_virt_h = g_decoupled ? g_pres_hires_virt_h    : g_hires_virt_h;
    int32_t hires_spr_x  = g_decoupled ? g_pres_hires_spr_x     : g_hires_spr_x;
    int32_t hires_spr_y  = g_decoupled ? g_pres_hires_spr_y     : g_hires_spr_y;
    int32_t hires_spr_w  = g_decoupled ? g_pres_hires_spr_w     : g_hires_spr_w;
    int32_t hires_spr_h  = g_decoupled ? g_pres_hires_spr_h     : g_hires_spr_h;
    float hires_ov_alpha = g_decoupled ? g_pres_hires_ov_alpha  : g_hires_ov_alpha;
    bool hires_ov_screen = g_decoupled ? g_pres_hires_ov_screen : g_hires_ov_screen;
    int32_t hires_ov_x   = g_decoupled ? g_pres_hires_ov_x      : g_hires_ov_x;
    int32_t hires_ov_y   = g_decoupled ? g_pres_hires_ov_y      : g_hires_ov_y;
    bool hires_underlay  = g_decoupled ? g_pres_hires_underlay_ov : g_hires_underlay_ov;
    bool hires_overlay   = g_decoupled ? g_pres_hires_overlay_ov  : g_hires_overlay_ov;
    bool hires_gray      = g_decoupled ? g_pres_hires_grayscale   : g_hires_grayscale;
    int32_t hires_w      = g_decoupled ? g_pres_hires_w         : g_hires_w;
    int32_t hires_h      = g_decoupled ? g_pres_hires_h         : g_hires_h;
    const uint8_t *hires_src = g_decoupled ? g_pres_hires_rgba : g_hires_rgba;
    uint32_t hires_id    = g_decoupled ? g_pres_hires_asset_id : g_hires_asset_id;
    uint32_t hires_seq   = g_decoupled ? g_pres_hires_seq       : g_game_hires_seq;
    bool use_hires = (hires_active && hires_src != NULL && hires_w > 0 && hires_h > 0 && g_gl_hires_tex != 0);

    bool ov_active = g_decoupled ? g_pres_ov_active : g_ov_frame_active;
    int32_t ov_w   = g_decoupled ? g_pres_ov_w : g_ov_w;
    int32_t ov_h   = g_decoupled ? g_pres_ov_h : g_ov_h;
    const uint8_t *ov_src = g_decoupled ? g_ov_buf[g_ov_pres_idx] : g_ov_buf[g_ov_game_idx];

    int32_t src_w = GUIMO_SCREEN_W;
    int32_t src_h = GUIMO_SCREEN_H;
    const uint8_t *src_pix = g_decoupled ? g_pres_vram : g_vram;
    bool use_ov = ((!use_hires || (hires_is_sprite && hires_underlay)) &&
                   ov_active && ov_src && ov_w > 0 && ov_h > 0);
    g_gl.ActiveTexture(GL_TEXTURE0);
    if (use_hires && hires_is_sprite && hires_underlay) {
        if (use_ov) {
            int32_t uw = ov_w, uh = ov_h;
            bool resized = (g_gl_ov_w != uw || g_gl_ov_h != uh);
            if (resized) {
                for (int k = 0; k < 2; k++) {
                    g_gl.BindTexture(GL_TEXTURE_2D, g_gl_ov_tex[k]);
                    g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_R8, uw, uh, 0,
                                    GL_RED, GL_UNSIGNED_BYTE, NULL);
                    g_gl_ov_valid[k] = false;
                    g_gl_ov_prev[k].has_rect = false;
                    g_gl_ov_prev[k].x = 0; g_gl_ov_prev[k].y = 0;
                    g_gl_ov_prev[k].w = uw; g_gl_ov_prev[k].h = uh;
                }
                g_gl_ov_w = uw;
                g_gl_ov_h = uh;
                g_gl_ov_slot = 0;
            }
            if (resized || !g_decoupled || (g_pres_ov_seq != g_gl_up_ov_seq)) {
                g_gl_ov_slot ^= 1;
                g_gl.BindTexture(GL_TEXTURE_2D, g_gl_ov_tex[g_gl_ov_slot]);
                g_gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, uw, uh,
                                   GL_RED, GL_UNSIGNED_BYTE, ov_src);
                g_gl_ov_valid[g_gl_ov_slot] = true;
                g_gl_ov_prev[g_gl_ov_slot].has_rect = false;
                g_gl_ov_prev[g_gl_ov_slot].x = 0;
                g_gl_ov_prev[g_gl_ov_slot].y = 0;
                g_gl_ov_prev[g_gl_ov_slot].w = uw;
                g_gl_ov_prev[g_gl_ov_slot].h = uh;
                g_gl_up_ov_seq = g_pres_ov_seq;
            } else {
                g_gl.BindTexture(GL_TEXTURE_2D, g_gl_ov_tex[g_gl_ov_slot]);
            }
        } else {
            g_gl.BindTexture(GL_TEXTURE_2D, g_gl_vram_tex);
            if (!g_decoupled || g_pres_vram_seq != g_gl_up_vram_seq) {
                g_gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GUIMO_SCREEN_W, GUIMO_SCREEN_H,
                                   GL_RED, GL_UNSIGNED_BYTE, src_pix);
                g_gl_up_vram_seq = g_pres_vram_seq;
            }
        }
        if (!already_cleared) {
            g_gl.Viewport(0, 0, out_w, out_h);
            g_gl.ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            g_gl.Clear(GL_COLOR_BUFFER_BIT);
            already_cleared = true;
        }
        g_gl.Disable(GL_BLEND);
        g_gl.UseProgram(g_gl_prog);
        g_gl.EnableVertexAttribArray(0);
        g_gl.EnableVertexAttribArray(1);
        g_gl.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, quad_verts);
        g_gl.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, quad_verts + 2);
        SDL_Rect udst;
        if (use_ov) {
            int32_t exp_w = 0, exp_h = 0;
            int32_t ov_min_h = g_decoupled ? g_pres_ov_min_h : g_ov_min_h;
            compute_overscan_viewport_minh(g_disp_mode, (int32_t)out_w, (int32_t)out_h,
                                           g_init_scale, ov_min_h, &exp_w, &exp_h,
                                           &udst.x, &udst.y, &udst.w, &udst.h);
            if (exp_w != ov_w || exp_h != ov_h) {
                udst.x = 0; udst.y = 0; udst.w = out_w; udst.h = out_h;
            }
        } else {
            guimo_hal_compute_display_rect(g_disp_mode, (int32_t)out_w, (int32_t)out_h,
                                           g_saved_win_w, g_saved_win_h,
                                           &udst.x, &udst.y, &udst.w, &udst.h);
        }
        g_gl.Viewport(udst.x, out_h - udst.y - udst.h, udst.w, udst.h);
        g_gl.Uniform1f(g_gl_u_gain, 1.0f);
        g_gl.Uniform1f(g_gl_u_key0, 0.0f);
        g_gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
    if (use_hires) {
        if (!(hires_is_sprite && (hires_underlay || hires_overlay))) {
            g_gl_ov_valid[0] = false;
            g_gl_ov_valid[1] = false;
        }
        const uint8_t *up_rgba = hires_src;
        int32_t up_w = hires_w, up_h = hires_h;
        hal_hires_prepare_upload(hires_src, hires_w, hires_h, hires_id,
                                 (int32_t)out_w, (int32_t)out_h,
                                 hires_is_sprite, hires_fit, hires_fill_h,
                                 hires_virt_h, hires_spr_h,
                                 &up_rgba, &up_w, &up_h);
        src_w = up_w;
        src_h = up_h;
        g_gl.BindTexture(GL_TEXTURE_2D, g_gl_hires_tex);
        if (g_gl_hires_w != up_w || g_gl_hires_h != up_h) {
            g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, up_w, up_h, 0,
                            GL_RGBA, GL_UNSIGNED_BYTE, up_rgba);
            g_gl_hires_w = up_w;
            g_gl_hires_h = up_h;
            g_gl_up_hires_seq = hires_seq;
        } else if (!g_decoupled || hires_seq != g_gl_up_hires_seq) {
            g_gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, up_w, up_h,
                               GL_RGBA, GL_UNSIGNED_BYTE, up_rgba);
            g_gl_up_hires_seq = hires_seq;
        }
    } else if (use_ov) {
        src_w = ov_w;
        src_h = ov_h;
        src_pix = ov_src;
        bool resized = (g_gl_ov_w != src_w || g_gl_ov_h != src_h);
        if (resized) {
            for (int k = 0; k < 2; k++) {
                g_gl.BindTexture(GL_TEXTURE_2D, g_gl_ov_tex[k]);
                g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_R8, src_w, src_h, 0,
                                GL_RED, GL_UNSIGNED_BYTE, NULL);
                g_gl_ov_valid[k] = false;
                g_gl_ov_prev[k].has_rect = false;
                g_gl_ov_prev[k].x = 0; g_gl_ov_prev[k].y = 0;
                g_gl_ov_prev[k].w = src_w; g_gl_ov_prev[k].h = src_h;
            }
            g_gl_ov_w = src_w;
            g_gl_ov_h = src_h;
            g_gl_ov_slot = 0;
        }
        bool need_upload = resized || !g_decoupled || (g_pres_ov_seq != g_gl_up_ov_seq);
        if (need_upload) {
            g_gl_ov_slot ^= 1;
            int slot = g_gl_ov_slot;
            g_gl.BindTexture(GL_TEXTURE_2D, g_gl_ov_tex[slot]);
            GuimoDirtyRect cur = g_decoupled ? g_pres_ov_dirty : g_ov_dirty;
            if (cur.has_rect && g_gl_ov_valid[slot] && g_gl_ov_prev[slot].has_rect) {
                GuimoDirtyRect prev = g_gl_ov_prev[slot];
                int32_t ux0 = src_w, uy0 = src_h, ux1 = 0, uy1 = 0;
                if (cur.w > 0 && cur.h > 0) {
                    if (cur.x < ux0) ux0 = cur.x;
                    if (cur.y < uy0) uy0 = cur.y;
                    if (cur.x + cur.w > ux1) ux1 = cur.x + cur.w;
                    if (cur.y + cur.h > uy1) uy1 = cur.y + cur.h;
                }
                if (prev.w > 0 && prev.h > 0) {
                    if (prev.x < ux0) ux0 = prev.x;
                    if (prev.y < uy0) uy0 = prev.y;
                    if (prev.x + prev.w > ux1) ux1 = prev.x + prev.w;
                    if (prev.y + prev.h > uy1) uy1 = prev.y + prev.h;
                }
                if (ux0 < 0) ux0 = 0;
                if (uy0 < 0) uy0 = 0;
                if (ux1 > src_w) ux1 = src_w;
                if (uy1 > src_h) uy1 = src_h;
                if (ux0 < ux1 && uy0 < uy1) {
                    g_gl.PixelStorei(GL_UNPACK_ROW_LENGTH, src_w);
                    g_gl.TexSubImage2D(GL_TEXTURE_2D, 0, ux0, uy0, ux1 - ux0, uy1 - uy0,
                                       GL_RED, GL_UNSIGNED_BYTE,
                                       src_pix + (size_t)uy0 * (size_t)src_w + (size_t)ux0);
                    g_gl.PixelStorei(GL_UNPACK_ROW_LENGTH, 0);
                }
                g_gl_ov_prev[slot] = cur;
            } else {
                g_gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, src_w, src_h,
                                   GL_RED, GL_UNSIGNED_BYTE, src_pix);
                g_gl_ov_valid[slot] = true;
                if (cur.has_rect) {
                    g_gl_ov_prev[slot] = cur;
                } else {
                    g_gl_ov_prev[slot].has_rect = false;
                    g_gl_ov_prev[slot].x = 0; g_gl_ov_prev[slot].y = 0;
                    g_gl_ov_prev[slot].w = src_w; g_gl_ov_prev[slot].h = src_h;
                }
            }
            g_gl_up_ov_seq = g_pres_ov_seq;
        } else {
            g_gl.BindTexture(GL_TEXTURE_2D, g_gl_ov_tex[g_gl_ov_slot]);
        }
    } else {
        /* Leaving overscan (e.g. Jack logo or 320x200 screen): invalidate ping-pong GL
         * overscan textures so the next overscan screen always uploads a clean full frame. */
        g_gl_ov_valid[0] = false;
        g_gl_ov_valid[1] = false;
        g_gl.BindTexture(GL_TEXTURE_2D, g_gl_vram_tex);
        if (!g_decoupled || g_pres_vram_seq != g_gl_up_vram_seq) {
            g_gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GUIMO_SCREEN_W, GUIMO_SCREEN_H,
                               GL_RED, GL_UNSIGNED_BYTE, src_pix);
            g_gl_up_vram_seq = g_pres_vram_seq;
        }
    }

    if (!already_cleared) {
        g_gl.Viewport(0, 0, out_w, out_h);
        g_gl.ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        g_gl.Clear(GL_COLOR_BUFFER_BIT);
    }
    g_gl.Disable(GL_BLEND);

    g_gl.UseProgram(g_gl_prog);
    g_gl.EnableVertexAttribArray(0);
    g_gl.EnableVertexAttribArray(1);
    g_gl.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, quad_verts);
    g_gl.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, quad_verts + 2);

    SDL_Rect dst;
    bool draw_main_quad = true;
    float dyn_verts[16];
    if (use_hires) {
        if (hires_is_sprite) {
            float u0 = 0.0f, v0 = 0.0f, u1 = 1.0f, v1 = 1.0f;
            if (hal_compute_hires_sprite_clip((int32_t)out_w, (int32_t)out_h,
                                              hires_w, hires_h,
                                              hires_virt_w, hires_virt_h,
                                              hires_spr_x, hires_spr_y,
                                              hires_spr_w, hires_spr_h,
                                              &dst, &u0, &v0, &u1, &v1)) {
                dyn_verts[0]  = -1.0f; dyn_verts[1]  = -1.0f; dyn_verts[2]  = u0; dyn_verts[3]  = v1;
                dyn_verts[4]  =  1.0f; dyn_verts[5]  = -1.0f; dyn_verts[6]  = u1; dyn_verts[7]  = v1;
                dyn_verts[8]  = -1.0f; dyn_verts[9]  =  1.0f; dyn_verts[10] = u0; dyn_verts[11] = v0;
                dyn_verts[12] =  1.0f; dyn_verts[13] =  1.0f; dyn_verts[14] = u1; dyn_verts[15] = v0;
                g_gl.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, dyn_verts);
                g_gl.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, dyn_verts + 2);
            } else {
                draw_main_quad = false;
            }
        } else {
            hal_compute_hires_rect((int32_t)out_w, (int32_t)out_h, hires_w, hires_h, hires_fit, hires_fill_h, &dst);
        }
    } else if (use_ov) {
        int32_t exp_w = 0, exp_h = 0;
        int32_t ov_min_h = g_decoupled ? g_pres_ov_min_h : g_ov_min_h;
        compute_overscan_viewport_minh(g_disp_mode, (int32_t)out_w, (int32_t)out_h,
                                       g_init_scale, ov_min_h, &exp_w, &exp_h,
                                       &dst.x, &dst.y, &dst.w, &dst.h);
        if (exp_w != src_w || exp_h != src_h) {
            dst.x = 0; dst.y = 0; dst.w = out_w; dst.h = out_h;
        }
    } else {
        guimo_hal_compute_display_rect(g_disp_mode, (int32_t)out_w, (int32_t)out_h,
                                       g_saved_win_w, g_saved_win_h,
                                       &dst.x, &dst.y, &dst.w, &dst.h);
    }

    if (draw_main_quad) {
        if (use_hires) {
            g_gl.Viewport(dst.x, out_h - dst.y - dst.h, dst.w, dst.h);
            float k0 = (hires_is_sprite && hires_underlay) ? 3.0f : 2.0f;
            if (hires_gray)
                k0 += 2.0f;
            g_gl.Uniform1f(g_gl_u_gain, hires_fade);
            g_gl.Uniform1f(g_gl_u_key0, k0);
            g_gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
            /* Stagger-upload 1 preloaded stage texture per loading/fade frame
             * so Stage Frame 1 has zero upload stall without bunching uploads. */
            hal_gl_preupload_stage_step(1);
        } else {
            bool sbg_on = g_decoupled ? g_pres_sbg_on : (g_sbg_loaded && g_sbg_frame_on && g_sbg_rgba != NULL);
            const uint8_t *sbg_src = g_decoupled ? g_pres_sbg_rgba : g_sbg_rgba;
            int32_t sbg_w = g_decoupled ? g_pres_sbg_w : g_sbg_w;
            int32_t sbg_h = g_decoupled ? g_pres_sbg_h : g_sbg_h;
            uint32_t sbg_id = g_decoupled ? g_pres_sbg_asset_id : g_sbg_asset_id;
            bool use_sbg = (sbg_on && sbg_src != NULL && sbg_w > 0 && sbg_h > 0 && g_gl_sbg_tex != 0);
            bool use_tiles = g_decoupled ? (g_pres_htiles_on && g_pres_htiles_num_banks > 0)
                                         : (g_htiles_loaded && g_htiles_num_banks > 0);
            if (use_sbg || use_tiles) {
                if (use_sbg) {
                    float u0  = g_decoupled ? g_pres_sbg_u0  : g_sbg_u0;
                    float v0  = g_decoupled ? g_pres_sbg_v0  : g_sbg_v0;
                    float u1  = g_decoupled ? g_pres_sbg_u1  : g_sbg_u1;
                    float v1  = g_decoupled ? g_pres_sbg_v1  : g_sbg_v1;
                    float vx0 = g_decoupled ? g_pres_sbg_vx0 : g_sbg_vx0;
                    float vy0 = g_decoupled ? g_pres_sbg_vy0 : g_sbg_vy0;
                    float vx1 = g_decoupled ? g_pres_sbg_vx1 : g_sbg_vx1;
                    float vy1 = g_decoupled ? g_pres_sbg_vy1 : g_sbg_vy1;
                    g_gl.ActiveTexture(GL_TEXTURE0);
                    g_gl.BindTexture(GL_TEXTURE_2D, g_gl_sbg_tex);
                    if (g_gl_up_sbg_id != sbg_id) {
                        uint8_t *sbg_copy = NULL;
                        int32_t up_w = sbg_w, up_h = sbg_h;
                        if (g_hires_mtx) SDL_LockMutex(g_hires_mtx);
                        if (g_sbg_stage_rgba && g_sbg_stage_id == sbg_id &&
                            g_sbg_stage_w > 0 && g_sbg_stage_h > 0) {
                            up_w = g_sbg_stage_w;
                            up_h = g_sbg_stage_h;
                            size_t sz = (size_t)up_w * (size_t)up_h * 4u;
                            sbg_copy = (uint8_t *)malloc(sz);
                            if (sbg_copy)
                                memcpy(sbg_copy, g_sbg_stage_rgba, sz);
                        }
                        if (g_hires_mtx) SDL_UnlockMutex(g_hires_mtx);
                        if (sbg_copy) {
                            g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                            g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                            g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                            g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                            g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, up_w, up_h, 0,
                                            GL_RGBA, GL_UNSIGNED_BYTE, sbg_copy);
                            free(sbg_copy);
                            g_gl_up_sbg_id = sbg_id;
                        }
                    }
                    int bx = dst.x + (int)(vx0 * (float)dst.w + 0.5f);
                    int by = dst.y + (int)(vy0 * (float)dst.h + 0.5f);
                    int bw = (int)((vx1 - vx0) * (float)dst.w + 0.5f);
                    int bh = (int)((vy1 - vy0) * (float)dst.h + 0.5f);
                    if (bw > 0 && bh > 0) {
                        float bg_fade = 1.0f;
                        bool bg_gray = false;
                        hal_stage_pal_fade_gray(pal, voyage_on, &bg_fade, &bg_gray);
                        dyn_verts[0]  = -1.0f; dyn_verts[1]  = -1.0f; dyn_verts[2]  = u0; dyn_verts[3]  = v1;
                        dyn_verts[4]  =  1.0f; dyn_verts[5]  = -1.0f; dyn_verts[6]  = u1; dyn_verts[7]  = v1;
                        dyn_verts[8]  = -1.0f; dyn_verts[9]  =  1.0f; dyn_verts[10] = u0; dyn_verts[11] = v0;
                        dyn_verts[12] =  1.0f; dyn_verts[13] =  1.0f; dyn_verts[14] = u1; dyn_verts[15] = v0;
                        g_gl.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, dyn_verts);
                        g_gl.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, dyn_verts + 2);
                        g_gl.Viewport(bx, out_h - by - bh, bw, bh);
                        g_gl.Uniform1f(g_gl_u_gain, bg_fade);
                        g_gl.Uniform1f(g_gl_u_key0, bg_gray ? 4.0f : 2.0f);
                        g_gl.Uniform1f(g_gl_u_voyage, voyage_on ? 1.0f : 0.0f);
                        g_gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
                        g_gl.Uniform1f(g_gl_u_voyage, 0.0f);
                        g_gl.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, quad_verts);
                        g_gl.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, quad_verts + 2);
                    }
                }
                if (use_tiles) {
                    /* Layer 1: background tiles behind actors (g_626c(..., 0)) */
                    hal_gl_render_tile_layer(0, &dst, out_h, pal);
                    g_gl.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, quad_verts);
                    g_gl.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, quad_verts + 2);
                }
                /* Layer 2: indexed actors/projectiles/weather (index 0 keyed transparent) */
                g_gl.ActiveTexture(GL_TEXTURE0);
                g_gl.BindTexture(GL_TEXTURE_2D, use_ov ? g_gl_ov_tex[g_gl_ov_slot] : g_gl_vram_tex);
                g_gl.Enable(GL_BLEND);
                g_gl.BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                g_gl.Viewport(dst.x, out_h - dst.y - dst.h, dst.w, dst.h);
                g_gl.Uniform1f(g_gl_u_gain, 1.0f);
                g_gl.Uniform1f(g_gl_u_key0, 1.0f);
                g_gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
                g_gl.Disable(GL_BLEND);
                if (use_tiles) {
                    /* Layer 3: foreground tiles in front of actors (g_626c(..., 2)) */
                    hal_gl_render_tile_layer(1, &dst, out_h, pal);
                    /* Layer 4: HUD sprites (weapon/ammo/eyes) above foreground tiles */
                    hal_gl_render_tile_hud(use_ov, &dst, out_h, quad_verts);
                    g_gl.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, quad_verts);
                    g_gl.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, quad_verts + 2);
                }
            } else {
                g_gl.Viewport(dst.x, out_h - dst.y - dst.h, dst.w, dst.h);
                g_gl.Uniform1f(g_gl_u_gain, 1.0f);
                g_gl.Uniform1f(g_gl_u_key0, 0.0f);
                g_gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
                hal_gl_preupload_stage_step(1);
            }
        }
    }
    if (use_hires && hires_is_sprite) {
        if (hires_ov_alpha > 0.0f && g_gl_vram_tex != 0) {
            g_gl.ActiveTexture(GL_TEXTURE0);
            g_gl.BindTexture(GL_TEXTURE_2D, g_gl_vram_tex);
            if (!g_decoupled || g_pres_vram_seq != g_gl_up_vram_seq) {
                g_gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GUIMO_SCREEN_W, GUIMO_SCREEN_H,
                                   GL_RED, GL_UNSIGNED_BYTE, src_pix);
                g_gl_up_vram_seq = g_pres_vram_seq;
            }
            SDL_Rect ov_dst;
            float ou0 = 0.0f, ov0 = 0.0f, ou1 = 1.0f, ov1 = 1.0f;
            if (hal_compute_hires_sprite_clip((int32_t)out_w, (int32_t)out_h,
                                              GUIMO_SCREEN_W, GUIMO_SCREEN_H,
                                              hires_virt_w, hires_virt_h,
                                              hires_ov_x, hires_ov_y,
                                              GUIMO_SCREEN_W, GUIMO_SCREEN_H,
                                              &ov_dst, &ou0, &ov0, &ou1, &ov1)) {
                dyn_verts[0]  = -1.0f; dyn_verts[1]  = -1.0f; dyn_verts[2]  = ou0; dyn_verts[3]  = ov1;
                dyn_verts[4]  =  1.0f; dyn_verts[5]  = -1.0f; dyn_verts[6]  = ou1; dyn_verts[7]  = ov1;
                dyn_verts[8]  = -1.0f; dyn_verts[9]  =  1.0f; dyn_verts[10] = ou0; dyn_verts[11] = ov0;
                dyn_verts[12] =  1.0f; dyn_verts[13] =  1.0f; dyn_verts[14] = ou1; dyn_verts[15] = ov0;
                g_gl.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, dyn_verts);
                g_gl.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, dyn_verts + 2);
                g_gl.Enable(GL_BLEND);
                if (hires_ov_screen)
                    g_gl.BlendFunc(GL_ONE, GL_ONE_MINUS_SRC_COLOR);
                else
                    g_gl.BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                g_gl.Viewport(ov_dst.x, out_h - ov_dst.y - ov_dst.h, ov_dst.w, ov_dst.h);
                g_gl.Uniform1f(g_gl_u_gain, hires_ov_screen ? 1.0f : hires_ov_alpha);
                g_gl.Uniform1f(g_gl_u_key0, 1.0f);
                g_gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
                g_gl.Disable(GL_BLEND);
            }
        }
        g_gl.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, quad_verts);
        g_gl.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, quad_verts + 2);
        if (hires_overlay && ov_active && ov_src && ov_w > 0 && ov_h > 0) {
            int32_t uw = ov_w, uh = ov_h;
            bool resized = (g_gl_ov_w != uw || g_gl_ov_h != uh);
            if (resized) {
                for (int k = 0; k < 2; k++) {
                    g_gl.BindTexture(GL_TEXTURE_2D, g_gl_ov_tex[k]);
                    g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_R8, uw, uh, 0,
                                    GL_RED, GL_UNSIGNED_BYTE, NULL);
                    g_gl_ov_valid[k] = false;
                    g_gl_ov_prev[k].has_rect = false;
                    g_gl_ov_prev[k].x = 0; g_gl_ov_prev[k].y = 0;
                    g_gl_ov_prev[k].w = uw; g_gl_ov_prev[k].h = uh;
                }
                g_gl_ov_w = uw;
                g_gl_ov_h = uh;
                g_gl_ov_slot = 0;
            }
            g_gl.ActiveTexture(GL_TEXTURE0);
            if (resized || !g_decoupled || (g_pres_ov_seq != g_gl_up_ov_seq)) {
                g_gl_ov_slot ^= 1;
                g_gl.BindTexture(GL_TEXTURE_2D, g_gl_ov_tex[g_gl_ov_slot]);
                g_gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, uw, uh,
                                   GL_RED, GL_UNSIGNED_BYTE, ov_src);
                g_gl_ov_valid[g_gl_ov_slot] = true;
                g_gl_ov_prev[g_gl_ov_slot].has_rect = false;
                g_gl_ov_prev[g_gl_ov_slot].x = 0;
                g_gl_ov_prev[g_gl_ov_slot].y = 0;
                g_gl_ov_prev[g_gl_ov_slot].w = uw;
                g_gl_ov_prev[g_gl_ov_slot].h = uh;
                g_gl_up_ov_seq = g_pres_ov_seq;
            } else {
                g_gl.BindTexture(GL_TEXTURE_2D, g_gl_ov_tex[g_gl_ov_slot]);
            }
            SDL_Rect odst;
            int32_t exp_w = 0, exp_h = 0;
            int32_t ov_min_h = g_decoupled ? g_pres_ov_min_h : g_ov_min_h;
            compute_overscan_viewport_minh(g_disp_mode, (int32_t)out_w, (int32_t)out_h,
                                           g_init_scale, ov_min_h, &exp_w, &exp_h,
                                           &odst.x, &odst.y, &odst.w, &odst.h);
            if (exp_w != uw || exp_h != uh) {
                odst.x = 0; odst.y = 0; odst.w = out_w; odst.h = out_h;
            }
            g_gl.Enable(GL_BLEND);
            g_gl.BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            g_gl.Viewport(odst.x, out_h - odst.y - odst.h, odst.w, odst.h);
            g_gl.Uniform1f(g_gl_u_gain, 1.0f);
            g_gl.Uniform1f(g_gl_u_key0, 1.0f);
            g_gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
            g_gl.Disable(GL_BLEND);
        }
    }

    if (use_ov) {
        bool mm_active = g_decoupled ? g_pres_ov_minimap_active : g_ov_minimap_active;
        if (mm_active) {
            const uint8_t *mm_pix = g_decoupled ? g_pres_ov_minimap_pix : g_ov_minimap_pix;
            g_gl.BindTexture(GL_TEXTURE_2D, g_gl_mm_tex);
            if (!g_decoupled || g_pres_mm_seq != g_gl_up_mm_seq) {
                g_gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GUIMO_VIEW_W, GUIMO_VIEW_H,
                                   GL_RED, GL_UNSIGNED_BYTE, mm_pix);
                g_gl_up_mm_seq = g_pres_mm_seq;
            }
            int32_t fx = 0, fy = 0, fw = out_w, fh = out_h;
            guimo_hal_compute_display_rect(GUIMO_DISP_FS_FIT_SCALE,
                                           (int32_t)out_w, (int32_t)out_h,
                                           g_saved_win_w, g_saved_win_h,
                                           &fx, &fy, &fw, &fh);
            int mm_x = fx;
            int mm_y = fy + (4 * fh) / GUIMO_SCREEN_H;
            int mm_w = fw;
            int mm_h = (GUIMO_VIEW_H * fh) / GUIMO_SCREEN_H;
            g_gl.Viewport(mm_x, out_h - mm_y - mm_h, mm_w, mm_h);
            g_gl.Uniform1f(g_gl_u_key0, 1.0f);
            g_gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        }
    }

    {
        int32_t htxt_cnt = g_decoupled ? g_pres_htxt_count : g_htxt_count;
        const GuimoHiresGlyph *htxt_g = g_decoupled ? g_pres_htxt_glyphs : g_htxt_glyphs;
        int32_t htxt_vw = g_decoupled ? g_pres_htxt_vw : g_htxt_vw;
        int32_t htxt_vh = g_decoupled ? g_pres_htxt_vh : g_htxt_vh;
        if (htxt_cnt > 0 && htxt_vw > 0 && htxt_vh > 0 &&
            g_hires_font_rgba && g_hires_font_w > 0 && g_hires_font_h > 0 && g_gl_hires_font_tex != 0) {
            g_gl.ActiveTexture(GL_TEXTURE0);
            g_gl.BindTexture(GL_TEXTURE_2D, g_gl_hires_font_tex);
            if (g_gl_up_hires_font_id != g_hires_font_id) {
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                g_gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                g_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, g_hires_font_w, g_hires_font_h, 0,
                                GL_RGBA, GL_UNSIGNED_BYTE, g_hires_font_rgba);
                g_gl_up_hires_font_id = g_hires_font_id;
            }
            SDL_Rect tdst;
            if (ov_active || (g_overscan_flag && htxt_vw != GUIMO_SCREEN_W)) {
                int32_t exp_w = 0, exp_h = 0;
                int32_t ov_min_h = g_decoupled ? g_pres_ov_min_h : g_ov_min_h;
                compute_overscan_viewport_minh(g_disp_mode, (int32_t)out_w, (int32_t)out_h,
                                               g_init_scale, ov_min_h, &exp_w, &exp_h,
                                               &tdst.x, &tdst.y, &tdst.w, &tdst.h);
                if (exp_w != htxt_vw || exp_h != htxt_vh) {
                    tdst.x = 0; tdst.y = 0; tdst.w = out_w; tdst.h = out_h;
                }
            } else {
                guimo_hal_compute_display_rect(g_disp_mode, (int32_t)out_w, (int32_t)out_h,
                                               g_saved_win_w, g_saved_win_h,
                                               &tdst.x, &tdst.y, &tdst.w, &tdst.h);
            }
            float text_fade = 1.0f;
            bool text_gray = (use_hires && hires_gray);
            if (use_hires) {
                text_fade = hires_fade;
            } else {
                const uint32_t *tpal = g_decoupled ? g_pres_pal : g_palette_argb;
                uint8_t r104 = (uint8_t)((tpal[104] >> 16) & 0xFFu);
                uint8_t g104 = (uint8_t)((tpal[104] >> 8) & 0xFFu);
                uint8_t b104 = (uint8_t)(tpal[104] & 0xFFu);
                if (r104 == g104 && g104 == b104 && g104 > 0) {
                    text_gray = true;
                    text_fade = (float)g104 / 113.0f;
                } else {
                    text_fade = (float)g104 / 155.0f;
                }
                if (text_fade > 1.0f) text_fade = 1.0f;
            }
            static float htxt_verts[GUIMO_HIRES_TEXT_MAX * 6 * 4];
            int nverts = 0;
            float inv_vw = 2.0f / (float)htxt_vw;
            float inv_vh = 2.0f / (float)htxt_vh;
            float inv_fw = 1.0f / (float)g_hires_font_w;
            float inv_fh = 1.0f / (float)g_hires_font_h;
            for (int gi = 0; gi < htxt_cnt && gi < GUIMO_HIRES_TEXT_MAX; gi++) {
                uint8_t ch = htxt_g[gi].ch;
                if (ch < 33 || ch > 126)
                    continue;
                int ac = (int)(ch - 32) % 16;
                int ar = (int)(ch - 32) / 16;
                float gw = (float)htxt_g[gi].w;
                float gh = (float)htxt_g[gi].h;
                float x0 = ((float)htxt_g[gi].x - 0.5f) * inv_vw - 1.0f;
                float x1 = ((float)htxt_g[gi].x + gw + 0.5f) * inv_vw - 1.0f;
                float y0 = 1.0f - ((float)htxt_g[gi].y - 0.5f) * inv_vh;
                float y1 = 1.0f - ((float)htxt_g[gi].y + gh + 0.5f) * inv_vh;
                float u0 = (float)(ac * 128 + 2) * inv_fw;
                float u1 = (float)(ac * 128 + 6 + (int)htxt_g[gi].w * 4) * inv_fw;
                float v0 = (float)(ar * 128 + 6) * inv_fh;
                float v1 = (float)(ar * 128 + 10 + (int)htxt_g[gi].h * 4) * inv_fh;
                float *vp = htxt_verts + nverts * 4;
                vp[0]  = x0; vp[1]  = y1; vp[2]  = u0; vp[3]  = v1;
                vp[4]  = x1; vp[5]  = y1; vp[6]  = u1; vp[7]  = v1;
                vp[8]  = x0; vp[9]  = y0; vp[10] = u0; vp[11] = v0;
                vp[12] = x1; vp[13] = y1; vp[14] = u1; vp[15] = v1;
                vp[16] = x1; vp[17] = y0; vp[18] = u1; vp[19] = v0;
                vp[20] = x0; vp[21] = y0; vp[22] = u0; vp[23] = v0;
                nverts += 6;
            }
            if (nverts > 0) {
                g_gl.UseProgram(g_gl_prog);
                g_gl.EnableVertexAttribArray(0);
                g_gl.EnableVertexAttribArray(1);
                g_gl.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, htxt_verts);
                g_gl.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, htxt_verts + 2);
                g_gl.Enable(GL_BLEND);
                g_gl.BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                g_gl.Viewport(tdst.x, out_h - tdst.y - tdst.h, tdst.w, tdst.h);
                g_gl.Uniform1f(g_gl_u_gain, text_fade);
                g_gl.Uniform1f(g_gl_u_key0, text_gray ? 4.0f : 2.0f);
                g_gl.DrawArrays(GL_TRIANGLES, 0, nverts);
                g_gl.Disable(GL_BLEND);
                g_gl.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, quad_verts);
                g_gl.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, quad_verts + 2);
            }
        }
    }

    if (g_fps_overlay && g_gl_hud_tex) {
        if (g_hud_dirty) {
            g_gl.ActiveTexture(GL_TEXTURE0);
            g_gl.BindTexture(GL_TEXTURE_2D, g_gl_hud_tex);
            g_gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GUIMO_HUD_W, GUIMO_HUD_H,
                               GL_RGBA, GL_UNSIGNED_BYTE, g_hud_rgba);
            g_hud_dirty = false;
        } else {
            g_gl.ActiveTexture(GL_TEXTURE0);
            g_gl.BindTexture(GL_TEXTURE_2D, g_gl_hud_tex);
        }
        int hud_scale = (out_w >= 640) ? 2 : 1;
        int hw = GUIMO_HUD_W * hud_scale;
        int hh = GUIMO_HUD_H * hud_scale;
        if (hw > out_w - 8) hw = out_w - 8;
        if (hw > 0 && hh > 0) {
            g_gl.Enable(GL_BLEND);
            g_gl.BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            g_gl.Viewport(4, out_h - 4 - hh, hw, hh);
            g_gl.Uniform1f(g_gl_u_gain, 1.0f);
            g_gl.Uniform1f(g_gl_u_key0, 2.0f);
            g_gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
            g_gl.Disable(GL_BLEND);
        }
    }

    uint64_t t_pre_swap = g_perf_path ? hal_now_us() : 0;
    SDL_GL_SwapWindow(g_window);
    g_last_present_ms = (uint64_t)SDL_GetTicks64();
    uint32_t cur_seq = use_hires ? (g_pres_hires_seq + g_pres_hires_pos_seq + g_pres_pal_seq + g_pres_htxt_seq +
                                    (hires_ov_alpha > 0.0f ? g_pres_vram_seq : 0u) +
                                    ((hires_underlay || hires_overlay) ? (ov_active ? g_pres_ov_seq : g_pres_vram_seq) : 0u))
                                 : ((use_ov ? g_pres_ov_seq : g_pres_vram_seq) + g_pres_htxt_seq + g_pres_sbg_pos_seq + g_pres_htiles_seq);
    if (g_fps_overlay || g_perf_path) {
        uint64_t t_done = hal_now_us();
        if (g_fps_overlay)
            hal_hud_note_present(t_done, cur_seq);
        if (g_perf_path) {
            uint32_t dt = (g_perf_p_last_us > 0 && t_done >= g_perf_p_last_us)
                              ? (uint32_t)(t_done - g_perf_p_last_us) : 0u;
            g_perf_p_last_us = t_done;
            int32_t dseq = (int32_t)(cur_seq - g_perf_p_last_seq);
            g_perf_p_last_seq = cur_seq;
            hal_perf_push('P', use_ov ? 1u : 0u, t_done, dt,
                          (uint32_t)(t_pre_swap - t_entry),
                          (uint32_t)(pre_wait_us + (t_done - t_pre_swap)),
                          dseq, src_w * 10000 + src_h);
        }
    }
}

static bool hal_render_sdl_stage_bg(const SDL_Rect *dst, const uint32_t *pal)
{
    bool sbg_on = g_decoupled ? g_pres_sbg_on : (g_sbg_loaded && g_sbg_frame_on && g_sbg_rgba != NULL);
    const uint8_t *sbg_src = g_decoupled ? g_pres_sbg_rgba : g_sbg_rgba;
    int32_t sbg_w = g_decoupled ? g_pres_sbg_w : g_sbg_w;
    int32_t sbg_h = g_decoupled ? g_pres_sbg_h : g_sbg_h;
    uint32_t sbg_id = g_decoupled ? g_pres_sbg_asset_id : g_sbg_asset_id;
    if (!sbg_on || !sbg_src || sbg_w <= 0 || sbg_h <= 0 || !g_renderer || !dst)
        return false;

    bool voyage_on = g_decoupled ? g_pres_voyage_active : (g_voyage_active && g_voyage_lut_valid);
    uint32_t voyage_sig = voyage_on ? (g_decoupled ? g_pres_voyage_sig : g_voyage_lut_sig) : 0u;
    const uint8_t *voyage_lut = voyage_on ? (g_decoupled ? g_pres_voyage_lut : g_voyage_lut_rgba) : NULL;
    float bg_fade = 1.0f;
    bool bg_gray = false;
    hal_stage_pal_fade_gray(pal, voyage_on, &bg_fade, &bg_gray);

    if (!g_sdl_sbg_tex || g_sdl_up_sbg_id != sbg_id ||
        g_sdl_up_sbg_gray != bg_gray || g_sdl_up_sbg_voyage_sig != voyage_sig) {
        uint8_t *sbg_copy = NULL;
        int32_t up_w = sbg_w, up_h = sbg_h;
        if (g_hires_mtx) SDL_LockMutex(g_hires_mtx);
        if (g_sbg_stage_rgba && g_sbg_stage_id == sbg_id &&
            g_sbg_stage_w > 0 && g_sbg_stage_h > 0) {
            up_w = g_sbg_stage_w;
            up_h = g_sbg_stage_h;
            size_t npix = (size_t)up_w * (size_t)up_h;
            sbg_copy = (uint8_t *)malloc(npix * 4u);
            if (sbg_copy) {
                memcpy(sbg_copy, g_sbg_stage_rgba, npix * 4u);
                if (voyage_lut) {
                    hal_voyage_apply_rgba_inplace(sbg_copy, npix, voyage_lut, bg_gray);
                } else if (bg_gray) {
                    for (size_t i = 0; i < npix; i++) {
                        uint8_t *sp = sbg_copy + i * 4u;
                        uint8_t lum = (uint8_t)((sp[0] * 21u + sp[1] * 72u + sp[2] * 7u) / 100u);
                        sp[0] = lum;
                        sp[1] = lum;
                        sp[2] = lum;
                        sp[3] = 255u;
                    }
                }
            }
        }
        if (g_hires_mtx) SDL_UnlockMutex(g_hires_mtx);
        if (!sbg_copy)
            return false;
        if (!g_sdl_sbg_tex || g_sdl_up_sbg_id != sbg_id) {
            if (g_sdl_sbg_tex)
                SDL_DestroyTexture(g_sdl_sbg_tex);
            g_sdl_sbg_tex = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ABGR8888,
                                              SDL_TEXTUREACCESS_STATIC, up_w, up_h);
            if (!g_sdl_sbg_tex) {
                free(sbg_copy);
                return false;
            }
            SDL_SetTextureBlendMode(g_sdl_sbg_tex, SDL_BLENDMODE_NONE);
            SDL_SetTextureScaleMode(g_sdl_sbg_tex, SDL_ScaleModeLinear);
        }
        SDL_UpdateTexture(g_sdl_sbg_tex, NULL, sbg_copy, up_w * 4);
        free(sbg_copy);
        g_sdl_up_sbg_id = sbg_id;
        g_sdl_up_sbg_gray = bg_gray;
        g_sdl_up_sbg_voyage_sig = voyage_sig;
    }

    int cm = (int)(bg_fade * 255.0f + 0.5f);
    if (cm < 0) cm = 0;
    if (cm > 255) cm = 255;
    SDL_SetTextureColorMod(g_sdl_sbg_tex, (Uint8)cm, (Uint8)cm, (Uint8)cm);

    float u0  = g_decoupled ? g_pres_sbg_u0  : g_sbg_u0;
    float v0  = g_decoupled ? g_pres_sbg_v0  : g_sbg_v0;
    float u1  = g_decoupled ? g_pres_sbg_u1  : g_sbg_u1;
    float v1  = g_decoupled ? g_pres_sbg_v1  : g_sbg_v1;
    float vx0 = g_decoupled ? g_pres_sbg_vx0 : g_sbg_vx0;
    float vy0 = g_decoupled ? g_pres_sbg_vy0 : g_sbg_vy0;
    float vx1 = g_decoupled ? g_pres_sbg_vx1 : g_sbg_vx1;
    float vy1 = g_decoupled ? g_pres_sbg_vy1 : g_sbg_vy1;

    SDL_Rect sr;
    sr.x = (int)(u0 * (float)sbg_w + 0.5f);
    sr.y = (int)(v0 * (float)sbg_h + 0.5f);
    sr.w = (int)((u1 - u0) * (float)sbg_w + 0.5f);
    sr.h = (int)((v1 - v0) * (float)sbg_h + 0.5f);
    if (sr.x < 0) sr.x = 0;
    if (sr.y < 0) sr.y = 0;
    if (sr.x + sr.w > sbg_w) sr.w = sbg_w - sr.x;
    if (sr.y + sr.h > sbg_h) sr.h = sbg_h - sr.y;

    SDL_Rect dr;
    dr.x = dst->x + (int)(vx0 * (float)dst->w + 0.5f);
    dr.y = dst->y + (int)(vy0 * (float)dst->h + 0.5f);
    dr.w = (int)((vx1 - vx0) * (float)dst->w + 0.5f);
    dr.h = (int)((vy1 - vy0) * (float)dst->h + 0.5f);
    if (sr.w > 0 && sr.h > 0 && dr.w > 0 && dr.h > 0)
        SDL_RenderCopy(g_renderer, g_sdl_sbg_tex, &sr, &dr);
    return true;
}

static bool hal_render_sdl_tile_layer(int layer, const SDL_Rect *dst, const uint32_t *pal)
{
    bool on = g_decoupled ? g_pres_htiles_on : g_htiles_loaded;
    int32_t nb = g_decoupled ? g_pres_htiles_num_banks : g_htiles_num_banks;
    if (!on || nb <= 0 || !g_renderer || !dst || dst->w <= 0 || dst->h <= 0)
        return false;
    int32_t cnt = g_decoupled ? g_pres_htiles_cnt[layer] : g_htiles_cnt[layer];
    if (cnt <= 0)
        return true;

    const GuimoHiresTileDraw *list = g_decoupled ? g_pres_htiles_list[layer] : g_htiles_list[layer];
    int32_t vw = g_decoupled ? g_pres_htiles_vw : g_htiles_vw;
    int32_t vh = g_decoupled ? g_pres_htiles_vh : g_htiles_vh;
    int32_t cx = g_decoupled ? g_pres_htiles_clip_x : g_htiles_clip_x;
    int32_t cy = g_decoupled ? g_pres_htiles_clip_y : g_htiles_clip_y;
    int32_t cw_clip = g_decoupled ? g_pres_htiles_clip_w : g_htiles_clip_w;
    int32_t ch_clip = g_decoupled ? g_pres_htiles_clip_h : g_htiles_clip_h;
    if (vw <= 0 || vh <= 0 || cw_clip <= 0 || ch_clip <= 0)
        return true;

    bool voyage_on = g_decoupled ? g_pres_voyage_active : (g_voyage_active && g_voyage_lut_valid);
    uint32_t voyage_sig = voyage_on ? (g_decoupled ? g_pres_voyage_sig : g_voyage_lut_sig) : 0u;
    const uint8_t *voyage_lut = voyage_on ? (g_decoupled ? g_pres_voyage_lut : g_voyage_lut_rgba) : NULL;
    float fade = 1.0f;
    bool gray = false;
    hal_stage_pal_fade_gray(pal, voyage_on, &fade, &gray);
    int cm = (int)(fade * 255.0f + 0.5f);
    if (cm < 0) cm = 0;
    if (cm > 255) cm = 255;

    int32_t screen_tile_px = (16 * dst->h + vh / 2) / vh;
    for (int b = 0; b < nb && b < GUIMO_HIRES_TILE_MAX_BANKS; b++) {
        uint32_t bid = g_decoupled ? g_pres_htiles_bank_id[b] : g_htiles_bank_id[b];
        if (bid == 0)
            continue;
        int32_t bw = g_decoupled ? g_pres_htiles_bank_w[b] : g_htiles_bank_w[b];
        int32_t want_div = hal_choose_tile_div(bw / 20, screen_tile_px);
        if (!g_sdl_tile_tex[b] || g_sdl_up_tile_id[b] != bid ||
            g_sdl_tile_div[b] != want_div || g_sdl_up_tiles_gray != gray ||
            g_sdl_up_tiles_voyage_sig != voyage_sig) {
            uint8_t *gut = NULL;
            int32_t aw = 0, ah = 0, tw = 0, th = 0;
            if (g_hires_mtx) SDL_LockMutex(g_hires_mtx);
            if (!gray && !voyage_lut && g_htiles_stage_id[b] == bid && g_htiles_stage_gut[b] &&
                g_htiles_stage_gut_div[b] == want_div) {
                gut = g_htiles_stage_gut[b];
                aw = g_htiles_stage_gut_aw[b]; ah = g_htiles_stage_gut_ah[b];
                tw = g_htiles_stage_gut_tw[b]; th = g_htiles_stage_gut_th[b];
                g_htiles_stage_gut[b] = NULL;
            } else if (g_htiles_stage_id[b] == bid && g_htiles_stage_rgba[b]) {
                gut = hal_build_guttered_tile_atlas(g_htiles_stage_rgba[b],
                                                    g_htiles_stage_w[b], g_htiles_stage_h[b],
                                                    want_div, voyage_lut ? false : gray,
                                                    &aw, &ah, &tw, &th);
            }
            if (g_hires_mtx) SDL_UnlockMutex(g_hires_mtx);
            if (gut) {
                if (voyage_lut)
                    hal_voyage_apply_rgba_inplace(gut, (size_t)aw * (size_t)ah, voyage_lut, gray);
                if (!g_sdl_tile_tex[b] || g_sdl_up_tile_id[b] != bid || g_sdl_tile_div[b] != want_div) {
                    if (g_sdl_tile_tex[b])
                        SDL_DestroyTexture(g_sdl_tile_tex[b]);
                    g_sdl_tile_tex[b] = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ABGR8888,
                                                          SDL_TEXTUREACCESS_STATIC, aw, ah);
                    if (g_sdl_tile_tex[b]) {
                        SDL_SetTextureBlendMode(g_sdl_tile_tex[b], SDL_BLENDMODE_BLEND);
                        SDL_SetTextureScaleMode(g_sdl_tile_tex[b], SDL_ScaleModeLinear);
                    }
                }
                if (g_sdl_tile_tex[b]) {
                    SDL_UpdateTexture(g_sdl_tile_tex[b], NULL, gut, aw * 4);
                    g_sdl_up_tile_id[b] = bid;
                    g_sdl_tile_tw[b] = tw;
                    g_sdl_tile_th[b] = th;
                    g_sdl_tile_div[b] = want_div;
                }
                free(gut);
            }
        }
        if (g_sdl_tile_tex[b])
            SDL_SetTextureColorMod(g_sdl_tile_tex[b], (Uint8)cm, (Uint8)cm, (Uint8)cm);
    }
    g_sdl_up_tiles_gray = gray;
    g_sdl_up_tiles_voyage_sig = voyage_sig;

    uint32_t trunk_id = g_decoupled ? g_pres_htiles_trunk_id : g_htiles_trunk_id;
    if (trunk_id != 0) {
        int32_t tw_src = g_decoupled ? g_pres_htiles_trunk_w : g_htiles_trunk_w;
        int32_t want_div = hal_choose_tile_div(tw_src / GUIMO_HIRES_TRUNK_COLS, screen_tile_px);
        if (!g_sdl_trunk_tex || g_sdl_up_trunk_id != trunk_id ||
            g_sdl_trunk_div != want_div || g_sdl_up_trunk_gray != gray ||
            g_sdl_up_trunk_voyage_sig != voyage_sig) {
            uint8_t *gut = NULL;
            int32_t aw = 0, ah = 0, tw = 0, th = 0;
            if (g_hires_mtx) SDL_LockMutex(g_hires_mtx);
            if (!gray && !voyage_lut && g_htiles_stage_trunk_id == trunk_id && g_htiles_stage_trunk_gut &&
                g_htiles_stage_trunk_gut_div == want_div) {
                gut = g_htiles_stage_trunk_gut;
                aw = g_htiles_stage_trunk_gut_aw; ah = g_htiles_stage_trunk_gut_ah;
                tw = g_htiles_stage_trunk_gut_tw; th = g_htiles_stage_trunk_gut_th;
                g_htiles_stage_trunk_gut = NULL;
            } else if (g_htiles_stage_trunk_id == trunk_id && g_htiles_stage_trunk_rgba) {
                gut = hal_build_guttered_trunk_atlas(g_htiles_stage_trunk_rgba,
                                                     g_htiles_stage_trunk_w, g_htiles_stage_trunk_h,
                                                     want_div, voyage_lut ? false : gray,
                                                     &aw, &ah, &tw, &th);
            }
            if (g_hires_mtx) SDL_UnlockMutex(g_hires_mtx);
            if (gut) {
                if (voyage_lut)
                    hal_voyage_apply_rgba_inplace(gut, (size_t)aw * (size_t)ah, voyage_lut, gray);
                if (!g_sdl_trunk_tex || g_sdl_up_trunk_id != trunk_id || g_sdl_trunk_div != want_div) {
                    if (g_sdl_trunk_tex)
                        SDL_DestroyTexture(g_sdl_trunk_tex);
                    g_sdl_trunk_tex = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ABGR8888,
                                                        SDL_TEXTUREACCESS_STATIC, aw, ah);
                    if (g_sdl_trunk_tex) {
                        SDL_SetTextureBlendMode(g_sdl_trunk_tex, SDL_BLENDMODE_BLEND);
                        SDL_SetTextureScaleMode(g_sdl_trunk_tex, SDL_ScaleModeLinear);
                    }
                }
                if (g_sdl_trunk_tex) {
                    SDL_UpdateTexture(g_sdl_trunk_tex, NULL, gut, aw * 4);
                    g_sdl_up_trunk_id = trunk_id;
                    g_sdl_trunk_tw = tw;
                    g_sdl_trunk_th = th;
                    g_sdl_trunk_div = want_div;
                    g_sdl_up_trunk_gray = gray;
                    g_sdl_up_trunk_voyage_sig = voyage_sig;
                }
                free(gut);
            }
        }
        if (g_sdl_trunk_tex)
            SDL_SetTextureColorMod(g_sdl_trunk_tex, (Uint8)cm, (Uint8)cm, (Uint8)cm);
    }

    SDL_Rect clip_r;
    clip_r.x = dst->x + (int)((double)cx * (double)dst->w / (double)vw + 0.5);
    clip_r.y = dst->y + (int)((double)cy * (double)dst->h / (double)vh + 0.5);
    clip_r.w = (int)((double)cw_clip * (double)dst->w / (double)vw + 0.5);
    clip_r.h = (int)((double)ch_clip * (double)dst->h / (double)vh + 0.5);
    if (clip_r.w <= 0 || clip_r.h <= 0)
        return true;

    SDL_RenderSetClipRect(g_renderer, &clip_r);
    double sx_scale = (double)dst->w / (double)vw;
    double sy_scale = (double)dst->h / (double)vh;
    for (int i = 0; i < cnt && i < GUIMO_HIRES_TILES_MAX; i++) {
        SDL_Texture *tex = NULL;
        int32_t tw = 0, th = 0;
        if (list[i].bank == GUIMO_HIRES_TILE_TRUNK_BANK) {
            tex = g_sdl_trunk_tex;
            tw  = g_sdl_trunk_tw;
            th  = g_sdl_trunk_th;
        } else {
            int b = (int)list[i].bank;
            if (b < 0 || b >= nb)
                continue;
            tex = g_sdl_tile_tex[b];
            tw  = g_sdl_tile_tw[b];
            th  = g_sdl_tile_th[b];
        }
        if (!tex || tw <= 0 || th <= 0)
            continue;
        SDL_Rect sr;
        sr.x = (int)list[i].col * (tw + 4) + 2;
        sr.y = (int)list[i].row * (th + 4) + 2;
        sr.w = tw;
        sr.h = th;
        int x0 = dst->x + (int)floor((double)list[i].sx * sx_scale + 0.5);
        int y0 = dst->y + (int)floor((double)list[i].sy * sy_scale + 0.5);
        int x1 = dst->x + (int)floor((double)(list[i].sx + 16) * sx_scale + 0.5);
        int y1 = dst->y + (int)floor((double)(list[i].sy + 16) * sy_scale + 0.5);
        SDL_Rect dr = { x0, y0, x1 - x0, y1 - y0 };
        if (dr.w > 0 && dr.h > 0)
            SDL_RenderCopy(g_renderer, tex, &sr, &dr);
    }
    SDL_RenderSetClipRect(g_renderer, NULL);
    return true;
}

static void hal_render_sdl_tile_hud(bool use_ov, const SDL_Rect *dst, const uint32_t *pal)
{
    if (!g_renderer || !dst || !pal || dst->w <= 0 || dst->h <= 0)
        return;
    if (use_ov) {
        bool h_on = g_decoupled ? g_pres_tile_hud_active : g_tile_hud_active;
        int32_t hw = g_decoupled ? g_pres_tile_hud_w : g_tile_hud_w;
        int32_t hh = g_decoupled ? g_pres_tile_hud_h : g_tile_hud_h;
        const uint8_t *hsrc = g_decoupled ? g_tile_hud_buf[g_tile_hud_pres_idx] : g_tile_hud_buf[g_tile_hud_game_idx];
        if (!h_on || !hsrc || !g_ov_argb || hw <= 0 || hh <= 0)
            return;
        if (!g_sdl_tile_hud_tex || g_sdl_tile_hud_w != hw || g_sdl_tile_hud_h != hh) {
            if (g_sdl_tile_hud_tex)
                SDL_DestroyTexture(g_sdl_tile_hud_tex);
            g_sdl_tile_hud_tex = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ARGB8888,
                                                   SDL_TEXTUREACCESS_STREAMING, hw, hh);
            g_sdl_tile_hud_w = g_sdl_tile_hud_tex ? hw : 0;
            g_sdl_tile_hud_h = g_sdl_tile_hud_tex ? hh : 0;
            if (g_sdl_tile_hud_tex)
                SDL_SetTextureBlendMode(g_sdl_tile_hud_tex, SDL_BLENDMODE_BLEND);
        }
        if (g_sdl_tile_hud_tex) {
            size_t cnt = (size_t)hw * (size_t)hh;
            for (size_t i = 0; i < cnt; i++) {
                uint8_t idx = hsrc[i];
                g_ov_argb[i] = idx ? (pal[idx] | 0xFF000000u) : 0u;
            }
            SDL_UpdateTexture(g_sdl_tile_hud_tex, NULL, g_ov_argb, hw * (int)sizeof(uint32_t));
            SDL_RenderCopy(g_renderer, g_sdl_tile_hud_tex, NULL, dst);
        }
    } else {
        bool v_on = g_decoupled ? g_pres_vga_hud_active : g_vga_hud_active;
        const uint8_t *vsrc = g_decoupled ? g_pres_vga_hud_buf : g_vga_hud_buf;
        if (!v_on)
            return;
        if (!g_sdl_vga_hud_tex) {
            g_sdl_vga_hud_tex = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ARGB8888,
                                                  SDL_TEXTUREACCESS_STREAMING,
                                                  GUIMO_SCREEN_W, GUIMO_SCREEN_H);
            if (g_sdl_vga_hud_tex)
                SDL_SetTextureBlendMode(g_sdl_vga_hud_tex, SDL_BLENDMODE_BLEND);
        }
        if (g_sdl_vga_hud_tex) {
            for (int i = 0; i < GUIMO_SCREEN_W * GUIMO_SCREEN_H; i++) {
                uint8_t idx = vsrc[i];
                g_sdl_vga_hud_argb[i] = idx ? (pal[idx] | 0xFF000000u) : 0u;
            }
            SDL_UpdateTexture(g_sdl_vga_hud_tex, NULL, g_sdl_vga_hud_argb,
                              GUIMO_SCREEN_W * (int)sizeof(uint32_t));
            SDL_RenderCopy(g_renderer, g_sdl_vga_hud_tex, NULL, dst);
        }
    }
}

static void hal_render_sdl_hires_text(int out_w, int out_h, bool use_hires_fade,
                                      float hires_fade, bool ov_active, const uint32_t *pal)
{
    int32_t htxt_cnt = g_decoupled ? g_pres_htxt_count : g_htxt_count;
    const GuimoHiresGlyph *htxt_g = g_decoupled ? g_pres_htxt_glyphs : g_htxt_glyphs;
    int32_t htxt_vw = g_decoupled ? g_pres_htxt_vw : g_htxt_vw;
    int32_t htxt_vh = g_decoupled ? g_pres_htxt_vh : g_htxt_vh;
    if (htxt_cnt <= 0 || htxt_vw <= 0 || htxt_vh <= 0 ||
        !g_hires_font_rgba || g_hires_font_w <= 0 || g_hires_font_h <= 0 || !g_renderer)
        return;

    if (!g_sdl_hires_font_tex || g_sdl_up_hires_font_id != g_hires_font_id) {
        if (g_sdl_hires_font_tex)
            SDL_DestroyTexture(g_sdl_hires_font_tex);
        g_sdl_hires_font_tex = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ABGR8888,
                                                 SDL_TEXTUREACCESS_STATIC,
                                                 g_hires_font_w, g_hires_font_h);
        if (!g_sdl_hires_font_tex)
            return;
        SDL_SetTextureBlendMode(g_sdl_hires_font_tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(g_sdl_hires_font_tex, SDL_ScaleModeLinear);
        SDL_UpdateTexture(g_sdl_hires_font_tex, NULL, g_hires_font_rgba, g_hires_font_w * 4);
        g_sdl_up_hires_font_id = g_hires_font_id;
    }

    float text_fade = 1.0f;
    if (use_hires_fade) {
        text_fade = hires_fade;
    } else if (pal) {
        uint8_t r104 = (uint8_t)((pal[104] >> 16) & 0xFFu);
        uint8_t g104 = (uint8_t)((pal[104] >> 8) & 0xFFu);
        uint8_t b104 = (uint8_t)(pal[104] & 0xFFu);
        if (r104 == g104 && g104 == b104 && g104 > 0)
            text_fade = (float)g104 / 113.0f;
        else
            text_fade = (float)g104 / 155.0f;
        if (text_fade > 1.0f) text_fade = 1.0f;
    }
    int cm = (int)(text_fade * 255.0f + 0.5f);
    if (cm < 0) cm = 0;
    if (cm > 255) cm = 255;
    SDL_SetTextureColorMod(g_sdl_hires_font_tex, (Uint8)cm, (Uint8)cm, (Uint8)cm);

    SDL_RenderSetLogicalSize(g_renderer, 0, 0);
    SDL_Rect tdst;
    if (ov_active || (g_overscan_flag && htxt_vw != GUIMO_SCREEN_W)) {
        int32_t exp_w = 0, exp_h = 0;
        int32_t ov_min_h = g_decoupled ? g_pres_ov_min_h : g_ov_min_h;
        compute_overscan_viewport_minh(g_disp_mode, (int32_t)out_w, (int32_t)out_h,
                                       g_init_scale, ov_min_h, &exp_w, &exp_h,
                                       &tdst.x, &tdst.y, &tdst.w, &tdst.h);
        if (exp_w != htxt_vw || exp_h != htxt_vh) {
            tdst.x = 0; tdst.y = 0; tdst.w = out_w; tdst.h = out_h;
        }
    } else {
        guimo_hal_compute_display_rect(g_disp_mode, (int32_t)out_w, (int32_t)out_h,
                                       g_saved_win_w, g_saved_win_h,
                                       &tdst.x, &tdst.y, &tdst.w, &tdst.h);
    }
    double sx = (double)tdst.w / (double)htxt_vw;
    double sy = (double)tdst.h / (double)htxt_vh;
    SDL_RenderSetClipRect(g_renderer, &tdst);
    for (int gi = 0; gi < htxt_cnt && gi < GUIMO_HIRES_TEXT_MAX; gi++) {
        uint8_t ch = htxt_g[gi].ch;
        if (ch < 33 || ch > 126)
            continue;
        int ac = (int)(ch - 32) % 16;
        int ar = (int)(ch - 32) / 16;
        SDL_Rect sr;
        sr.x = ac * 128 + 2;
        sr.y = ar * 128 + 6;
        sr.w = (int)htxt_g[gi].w * 4 + 4;
        sr.h = (int)htxt_g[gi].h * 4 + 4;
        SDL_Rect dr;
        dr.x = tdst.x + (int)(((double)htxt_g[gi].x - 0.5) * sx + 0.5);
        dr.y = tdst.y + (int)(((double)htxt_g[gi].y - 0.5) * sy + 0.5);
        dr.w = (int)(((double)htxt_g[gi].w + 1.0) * sx + 0.5);
        dr.h = (int)(((double)htxt_g[gi].h + 1.0) * sy + 0.5);
        if (dr.w > 0 && dr.h > 0)
            SDL_RenderCopy(g_renderer, g_sdl_hires_font_tex, &sr, &dr);
    }
    SDL_RenderSetClipRect(g_renderer, NULL);
}

static void hal_render_sdl_hud(int out_w, int out_h)
{
    if (!g_fps_overlay || !g_renderer || out_w <= 0 || out_h <= 0)
        return;
    if (!g_sdl_hud_tex) {
        g_sdl_hud_tex = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ARGB8888,
                                          SDL_TEXTUREACCESS_STREAMING,
                                          GUIMO_HUD_W, GUIMO_HUD_H);
        if (g_sdl_hud_tex)
            SDL_SetTextureBlendMode(g_sdl_hud_tex, SDL_BLENDMODE_BLEND);
    }
    if (!g_sdl_hud_tex)
        return;
    if (g_hud_dirty) {
        SDL_UpdateTexture(g_sdl_hud_tex, NULL, g_hud_argb, GUIMO_HUD_W * (int)sizeof(uint32_t));
        g_hud_dirty = false;
    }
    int hud_scale = (out_w >= 640) ? 2 : 1;
    SDL_Rect r = { 4, 4, GUIMO_HUD_W * hud_scale, GUIMO_HUD_H * hud_scale };
    if (r.w > out_w - 8) r.w = out_w - 8;
    SDL_RenderSetLogicalSize(g_renderer, 0, 0);
    SDL_RenderCopy(g_renderer, g_sdl_hud_tex, NULL, &r);
}

static void hal_render_present_argb_ex(bool already_cleared, uint64_t pre_wait_us)
{
    if (g_use_gl) {
        hal_render_present_gl(already_cleared, pre_wait_us);
        return;
    }
    if (!g_texture || !g_renderer)
        return;

    bool hires_active    = g_decoupled ? g_pres_hires_active    : g_hires_active;
    float hires_fade     = g_decoupled ? g_pres_hires_fade      : g_hires_fade;
    float hires_fit      = g_decoupled ? g_pres_hires_fit       : g_hires_fit;
    bool hires_fill_h    = g_decoupled ? g_pres_hires_fill_h    : g_hires_fill_h;
    bool hires_is_sprite = g_decoupled ? g_pres_hires_is_sprite : g_hires_is_sprite;
    int32_t hires_virt_w = g_decoupled ? g_pres_hires_virt_w    : g_hires_virt_w;
    int32_t hires_virt_h = g_decoupled ? g_pres_hires_virt_h    : g_hires_virt_h;
    int32_t hires_spr_x  = g_decoupled ? g_pres_hires_spr_x     : g_hires_spr_x;
    int32_t hires_spr_y  = g_decoupled ? g_pres_hires_spr_y     : g_hires_spr_y;
    int32_t hires_spr_w  = g_decoupled ? g_pres_hires_spr_w     : g_hires_spr_w;
    int32_t hires_spr_h  = g_decoupled ? g_pres_hires_spr_h     : g_hires_spr_h;
    float hires_ov_alpha = g_decoupled ? g_pres_hires_ov_alpha  : g_hires_ov_alpha;
    bool hires_ov_screen = g_decoupled ? g_pres_hires_ov_screen : g_hires_ov_screen;
    int32_t hires_ov_x   = g_decoupled ? g_pres_hires_ov_x      : g_hires_ov_x;
    int32_t hires_ov_y   = g_decoupled ? g_pres_hires_ov_y      : g_hires_ov_y;
    bool hires_underlay  = g_decoupled ? g_pres_hires_underlay_ov : g_hires_underlay_ov;
    bool hires_overlay   = g_decoupled ? g_pres_hires_overlay_ov  : g_hires_overlay_ov;
    bool hires_gray      = g_decoupled ? g_pres_hires_grayscale   : g_hires_grayscale;
    int32_t hires_w      = g_decoupled ? g_pres_hires_w         : g_hires_w;
    int32_t hires_h      = g_decoupled ? g_pres_hires_h         : g_hires_h;
    const uint8_t *hires_src = g_decoupled ? g_pres_hires_rgba : g_hires_rgba;
    uint32_t hires_id    = g_decoupled ? g_pres_hires_asset_id : g_hires_asset_id;
    uint32_t hires_seq   = g_decoupled ? g_pres_hires_seq       : g_game_hires_seq;
    if (hires_active && hires_src && hires_w > 0 && hires_h > 0) {
        int out_w = 0, out_h = 0;
        SDL_GetRendererOutputSize(g_renderer, &out_w, &out_h);
        if (out_w <= 0 || out_h <= 0)
            SDL_GetWindowSize(g_window, &out_w, &out_h);
        SDL_RenderSetLogicalSize(g_renderer, 0, 0);
        const uint8_t *up_rgba = hires_src;
        int32_t up_w = hires_w, up_h = hires_h;
        hal_hires_prepare_upload(hires_src, hires_w, hires_h, hires_id,
                                 (int32_t)out_w, (int32_t)out_h,
                                 hires_is_sprite, hires_fit, hires_fill_h,
                                 hires_virt_h, hires_spr_h,
                                 &up_rgba, &up_w, &up_h);
        if (!g_sdl_hires_tex || g_sdl_hires_w != up_w || g_sdl_hires_h != up_h) {
            if (g_sdl_hires_tex)
                SDL_DestroyTexture(g_sdl_hires_tex);
            g_sdl_hires_tex = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ABGR8888,
                                                SDL_TEXTUREACCESS_STREAMING, up_w, up_h);
            g_sdl_hires_w = g_sdl_hires_tex ? up_w : 0;
            g_sdl_hires_h = g_sdl_hires_tex ? up_h : 0;
            g_sdl_up_hires_seq = 0;
            g_sdl_up_hires_gray = false;
            if (g_sdl_hires_tex)
                SDL_SetTextureScaleMode(g_sdl_hires_tex, SDL_ScaleModeLinear);
        }
        if (g_sdl_hires_tex) {
            if (!g_decoupled || hires_seq != g_sdl_up_hires_seq || hires_gray != g_sdl_up_hires_gray) {
                if (hires_gray) {
                    size_t npix = (size_t)up_w * (size_t)up_h;
                    uint8_t *gbuf = (uint8_t *)malloc(npix * 4u);
                    if (gbuf) {
                        for (size_t i = 0; i < npix; i++) {
                            const uint8_t *sp = up_rgba + i * 4u;
                            uint8_t lum = (uint8_t)((sp[0] * 21u + sp[1] * 72u + sp[2] * 7u) / 100u);
                            gbuf[i * 4u + 0u] = lum;
                            gbuf[i * 4u + 1u] = lum;
                            gbuf[i * 4u + 2u] = lum;
                            gbuf[i * 4u + 3u] = sp[3];
                        }
                        SDL_UpdateTexture(g_sdl_hires_tex, NULL, gbuf, up_w * 4);
                        free(gbuf);
                    } else {
                        SDL_UpdateTexture(g_sdl_hires_tex, NULL, up_rgba, up_w * 4);
                    }
                } else {
                    SDL_UpdateTexture(g_sdl_hires_tex, NULL, up_rgba, up_w * 4);
                }
                g_sdl_up_hires_seq = hires_seq;
                g_sdl_up_hires_gray = hires_gray;
            }
            int c = (int)(hires_fade * 255.0f + 0.5f);
            if (c < 0) c = 0;
            if (c > 255) c = 255;
            SDL_SetTextureColorMod(g_sdl_hires_tex, (Uint8)c, (Uint8)c, (Uint8)c);
            SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
            SDL_RenderClear(g_renderer);
            if (hires_is_sprite && hires_underlay) {
                bool ov_act = g_decoupled ? g_pres_ov_active : g_ov_frame_active;
                int32_t ovw = g_decoupled ? g_pres_ov_w : g_ov_w;
                int32_t ovh = g_decoupled ? g_pres_ov_h : g_ov_h;
                const uint8_t *ovs = g_decoupled ? g_ov_buf[g_ov_pres_idx] : g_ov_buf[g_ov_game_idx];
                const uint32_t *upal = g_decoupled ? g_pres_pal : g_palette_argb;
                if (ov_act && ovs && g_ov_argb && ovw > 0 && ovh > 0) {
                    if (!g_ov_tex || g_ov_tex_w != ovw || g_ov_tex_h != ovh) {
                        if (g_ov_tex)
                            SDL_DestroyTexture(g_ov_tex);
                        g_ov_tex = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ARGB8888,
                                                     SDL_TEXTUREACCESS_STREAMING, ovw, ovh);
                        g_ov_tex_w = g_ov_tex ? ovw : 0;
                        g_ov_tex_h = g_ov_tex ? ovh : 0;
                    }
                    if (g_ov_tex) {
                        SDL_SetTextureBlendMode(g_ov_tex, SDL_BLENDMODE_NONE);
                        size_t cnt = (size_t)ovw * (size_t)ovh;
                        for (size_t i = 0; i < cnt; i++)
                            g_ov_argb[i] = upal[ovs[i]];
                        SDL_UpdateTexture(g_ov_tex, NULL, g_ov_argb, ovw * (int)sizeof(uint32_t));
                        int32_t exp_w = 0, exp_h = 0;
                        int32_t ov_min_h = g_decoupled ? g_pres_ov_min_h : g_ov_min_h;
                        SDL_Rect udst;
                        compute_overscan_viewport_minh(g_disp_mode, (int32_t)out_w, (int32_t)out_h,
                                                       g_init_scale, ov_min_h, &exp_w, &exp_h,
                                                       &udst.x, &udst.y, &udst.w, &udst.h);
                        if (exp_w == ovw && exp_h == ovh)
                            SDL_RenderCopy(g_renderer, g_ov_tex, NULL, &udst);
                        else
                            SDL_RenderCopy(g_renderer, g_ov_tex, NULL, NULL);
                    }
                } else if (g_texture) {
                    const uint8_t *vsrc = g_decoupled ? g_pres_vram : g_vram;
                    for (int i = 0; i < GUIMO_SCREEN_W * GUIMO_SCREEN_H; i++)
                        g_argb[i] = upal[vsrc[i]];
                    SDL_UpdateTexture(g_texture, NULL, g_argb, GUIMO_SCREEN_W * (int)sizeof(uint32_t));
                    SDL_Rect udst;
                    guimo_hal_compute_display_rect(g_disp_mode, (int32_t)out_w, (int32_t)out_h,
                                                   g_saved_win_w, g_saved_win_h,
                                                   &udst.x, &udst.y, &udst.w, &udst.h);
                    SDL_RenderCopy(g_renderer, g_texture, NULL, &udst);
                }
            }
            SDL_Rect dst;
            if (hires_is_sprite) {
                float u0 = 0.0f, v0 = 0.0f, u1 = 1.0f, v1 = 1.0f;
                if (hal_compute_hires_sprite_clip((int32_t)out_w, (int32_t)out_h,
                                                  hires_w, hires_h,
                                                  hires_virt_w, hires_virt_h,
                                                  hires_spr_x, hires_spr_y,
                                                  hires_spr_w, hires_spr_h,
                                                  &dst, &u0, &v0, &u1, &v1)) {
                    SDL_Rect sr;
                    sr.x = (int)(u0 * (float)up_w + 0.5f);
                    sr.y = (int)(v0 * (float)up_h + 0.5f);
                    sr.w = (int)((u1 - u0) * (float)up_w + 0.5f);
                    sr.h = (int)((v1 - v0) * (float)up_h + 0.5f);
                    if (sr.x < 0) sr.x = 0;
                    if (sr.y < 0) sr.y = 0;
                    if (sr.x + sr.w > up_w) sr.w = up_w - sr.x;
                    if (sr.y + sr.h > up_h) sr.h = up_h - sr.y;
                    if (sr.w > 0 && sr.h > 0)
                        SDL_RenderCopy(g_renderer, g_sdl_hires_tex, &sr, &dst);
                }
                if (hires_ov_alpha > 0.0f) {
                    if (!g_sdl_hires_ov_tex) {
                        g_sdl_hires_ov_tex = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ARGB8888,
                                                               SDL_TEXTUREACCESS_STREAMING,
                                                               GUIMO_SCREEN_W, GUIMO_SCREEN_H);
                        if (g_sdl_hires_ov_tex) {
                            SDL_SetTextureBlendMode(g_sdl_hires_ov_tex, SDL_BLENDMODE_BLEND);
                            SDL_SetTextureScaleMode(g_sdl_hires_ov_tex, SDL_ScaleModeNearest);
                        }
                    }
                    if (g_sdl_hires_ov_tex) {
                        const uint8_t *vsrc = g_decoupled ? g_pres_vram : g_vram;
                        const uint32_t *vpal = g_decoupled ? g_pres_pal : g_palette_argb;
                        if (hires_ov_screen) {
                            SDL_BlendMode screen_bm = SDL_ComposeCustomBlendMode(
                                SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_COLOR, SDL_BLENDOPERATION_ADD,
                                SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD);
                            if (SDL_SetTextureBlendMode(g_sdl_hires_ov_tex, screen_bm) != 0)
                                SDL_SetTextureBlendMode(g_sdl_hires_ov_tex, SDL_BLENDMODE_ADD);
                            for (int i = 0; i < GUIMO_SCREEN_W * GUIMO_SCREEN_H; i++) {
                                uint8_t idx = vsrc[i];
                                g_sdl_hires_ov_argb[i] = idx ? (vpal[idx] | 0xFF000000u) : 0u;
                            }
                        } else {
                            SDL_SetTextureBlendMode(g_sdl_hires_ov_tex, SDL_BLENDMODE_BLEND);
                            int a = (int)(hires_ov_alpha * 255.0f + 0.5f);
                            if (a < 0) a = 0;
                            if (a > 255) a = 255;
                            uint32_t amask = ((uint32_t)a) << 24;
                            for (int i = 0; i < GUIMO_SCREEN_W * GUIMO_SCREEN_H; i++) {
                                uint8_t idx = vsrc[i];
                                g_sdl_hires_ov_argb[i] = idx ? ((vpal[idx] & 0x00FFFFFFu) | amask) : 0u;
                            }
                        }
                        SDL_UpdateTexture(g_sdl_hires_ov_tex, NULL, g_sdl_hires_ov_argb,
                                          GUIMO_SCREEN_W * (int)sizeof(uint32_t));
                        SDL_Rect ov_dst;
                        float ou0 = 0.0f, ov0 = 0.0f, ou1 = 1.0f, ov1 = 1.0f;
                        if (hal_compute_hires_sprite_clip((int32_t)out_w, (int32_t)out_h,
                                                          GUIMO_SCREEN_W, GUIMO_SCREEN_H,
                                                          hires_virt_w, hires_virt_h,
                                                          hires_ov_x, hires_ov_y,
                                                          GUIMO_SCREEN_W, GUIMO_SCREEN_H,
                                                          &ov_dst, &ou0, &ov0, &ou1, &ov1)) {
                            SDL_Rect osr;
                            osr.x = (int)(ou0 * (float)GUIMO_SCREEN_W + 0.5f);
                            osr.y = (int)(ov0 * (float)GUIMO_SCREEN_H + 0.5f);
                            osr.w = (int)((ou1 - ou0) * (float)GUIMO_SCREEN_W + 0.5f);
                            osr.h = (int)((ov1 - ov0) * (float)GUIMO_SCREEN_H + 0.5f);
                            if (osr.x < 0) osr.x = 0;
                            if (osr.y < 0) osr.y = 0;
                            if (osr.x + osr.w > GUIMO_SCREEN_W) osr.w = GUIMO_SCREEN_W - osr.x;
                            if (osr.y + osr.h > GUIMO_SCREEN_H) osr.h = GUIMO_SCREEN_H - osr.y;
                            if (osr.w > 0 && osr.h > 0)
                                SDL_RenderCopy(g_renderer, g_sdl_hires_ov_tex, &osr, &ov_dst);
                        }
                    }
                }
                if (hires_overlay) {
                    bool ov_act = g_decoupled ? g_pres_ov_active : g_ov_frame_active;
                    int32_t ovw = g_decoupled ? g_pres_ov_w : g_ov_w;
                    int32_t ovh = g_decoupled ? g_pres_ov_h : g_ov_h;
                    const uint8_t *ovs = g_decoupled ? g_ov_buf[g_ov_pres_idx] : g_ov_buf[g_ov_game_idx];
                    const uint32_t *upal = g_decoupled ? g_pres_pal : g_palette_argb;
                    if (ov_act && ovs && g_ov_argb && ovw > 0 && ovh > 0) {
                        if (!g_ov_tex || g_ov_tex_w != ovw || g_ov_tex_h != ovh) {
                            if (g_ov_tex)
                                SDL_DestroyTexture(g_ov_tex);
                            g_ov_tex = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ARGB8888,
                                                         SDL_TEXTUREACCESS_STREAMING, ovw, ovh);
                            g_ov_tex_w = g_ov_tex ? ovw : 0;
                            g_ov_tex_h = g_ov_tex ? ovh : 0;
                        }
                        if (g_ov_tex) {
                            SDL_SetTextureBlendMode(g_ov_tex, SDL_BLENDMODE_BLEND);
                            size_t cnt = (size_t)ovw * (size_t)ovh;
                            for (size_t i = 0; i < cnt; i++) {
                                uint8_t idx = ovs[i];
                                g_ov_argb[i] = idx ? (upal[idx] | 0xFF000000u) : 0u;
                            }
                            SDL_UpdateTexture(g_ov_tex, NULL, g_ov_argb, ovw * (int)sizeof(uint32_t));
                            int32_t exp_w = 0, exp_h = 0;
                            int32_t ov_min_h = g_decoupled ? g_pres_ov_min_h : g_ov_min_h;
                            SDL_Rect odst;
                            compute_overscan_viewport_minh(g_disp_mode, (int32_t)out_w, (int32_t)out_h,
                                                           g_init_scale, ov_min_h, &exp_w, &exp_h,
                                                           &odst.x, &odst.y, &odst.w, &odst.h);
                            if (exp_w == ovw && exp_h == ovh)
                                SDL_RenderCopy(g_renderer, g_ov_tex, NULL, &odst);
                            else
                                SDL_RenderCopy(g_renderer, g_ov_tex, NULL, NULL);
                            SDL_SetTextureBlendMode(g_ov_tex, SDL_BLENDMODE_NONE);
                        }
                    }
                }
            } else {
                hal_compute_hires_rect((int32_t)out_w, (int32_t)out_h, hires_w, hires_h, hires_fit, hires_fill_h, &dst);
                SDL_RenderCopy(g_renderer, g_sdl_hires_tex, NULL, &dst);
            }
            hal_render_sdl_hires_text(out_w, out_h, true, hires_fade,
                                      g_decoupled ? g_pres_ov_active : g_ov_frame_active,
                                      g_decoupled ? g_pres_pal : g_palette_argb);
            hal_render_sdl_hud(out_w, out_h);
            SDL_RenderPresent(g_renderer);
            g_last_present_ms = (uint64_t)SDL_GetTicks64();
            if (g_fps_overlay)
                hal_hud_note_present(hal_now_us(), g_pres_hires_seq + g_pres_hires_pos_seq + g_pres_pal_seq);
            return;
        }
    }

    bool ov_active = g_decoupled ? g_pres_ov_active : g_ov_frame_active;
    int32_t ov_w   = g_decoupled ? g_pres_ov_w : g_ov_w;
    int32_t ov_h   = g_decoupled ? g_pres_ov_h : g_ov_h;
    const uint8_t *ov_src = g_decoupled ? g_ov_buf[g_ov_pres_idx] : g_ov_buf[g_ov_game_idx];
    const uint32_t *pal   = g_decoupled ? g_pres_pal : g_palette_argb;

    if (ov_active && ov_src && g_ov_argb && ov_w > 0 && ov_h > 0) {
        int out_w = 0, out_h = 0;
        SDL_GetRendererOutputSize(g_renderer, &out_w, &out_h);
        if (out_w <= 0 || out_h <= 0)
            SDL_GetWindowSize(g_window, &out_w, &out_h);

        /* Ensure raw physical pixel coords while drawing overscan. */
        SDL_RenderSetLogicalSize(g_renderer, 0, 0);

        if (!g_ov_tex || g_ov_tex_w != ov_w || g_ov_tex_h != ov_h) {
            if (g_ov_tex)
                SDL_DestroyTexture(g_ov_tex);
            g_ov_tex = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ARGB8888,
                                         SDL_TEXTUREACCESS_STREAMING, ov_w, ov_h);
            g_ov_tex_w = g_ov_tex ? ov_w : 0;
            g_ov_tex_h = g_ov_tex ? ov_h : 0;
        }
        if (g_ov_tex) {
            SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
            SDL_RenderClear(g_renderer);

            int32_t exp_w = 0, exp_h = 0;
            int32_t ov_min_h = g_decoupled ? g_pres_ov_min_h : g_ov_min_h;
            SDL_Rect dst;
            compute_overscan_viewport_minh(g_disp_mode, (int32_t)out_w, (int32_t)out_h,
                                           g_init_scale, ov_min_h, &exp_w, &exp_h,
                                           &dst.x, &dst.y, &dst.w, &dst.h);
            SDL_Rect fg_dst = (exp_w == ov_w && exp_h == ov_h) ? dst : (SDL_Rect){0, 0, out_w, out_h};
            bool drew_sbg = hal_render_sdl_stage_bg(&fg_dst, pal);
            bool use_tiles = hal_render_sdl_tile_layer(0, &fg_dst, pal);
            size_t count = (size_t)ov_w * (size_t)ov_h;
            if (drew_sbg || use_tiles) {
                for (size_t i = 0; i < count; i++) {
                    uint8_t idx = ov_src[i];
                    g_ov_argb[i] = idx ? (pal[idx] | 0xFF000000u) : 0u;
                }
                SDL_SetTextureBlendMode(g_ov_tex, SDL_BLENDMODE_BLEND);
            } else {
                for (size_t i = 0; i < count; i++)
                    g_ov_argb[i] = pal[ov_src[i]];
                SDL_SetTextureBlendMode(g_ov_tex, SDL_BLENDMODE_NONE);
            }
            SDL_UpdateTexture(g_ov_tex, NULL, g_ov_argb, ov_w * (int)sizeof(uint32_t));
            SDL_RenderCopy(g_renderer, g_ov_tex, NULL, &fg_dst);
            if (drew_sbg || use_tiles)
                SDL_SetTextureBlendMode(g_ov_tex, SDL_BLENDMODE_NONE);
            if (use_tiles) {
                hal_render_sdl_tile_layer(1, &fg_dst, pal);
                hal_render_sdl_tile_hud(true, &fg_dst, pal);
            }

            /* Tab minimap renders at stretched fullscreen scale on top of overscan. */
            bool mm_active = g_decoupled ? g_pres_ov_minimap_active : g_ov_minimap_active;
            if (mm_active) {
                const uint8_t *mm_pix  = g_decoupled ? g_pres_ov_minimap_pix : g_ov_minimap_pix;
                const uint8_t *mm_mask = g_decoupled ? g_pres_ov_minimap_mask : g_ov_minimap_mask;
                if (!g_minimap_tex) {
                    g_minimap_tex = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ARGB8888,
                                                      SDL_TEXTUREACCESS_STREAMING,
                                                      GUIMO_VIEW_W, GUIMO_VIEW_H);
                    if (g_minimap_tex)
                        SDL_SetTextureBlendMode(g_minimap_tex, SDL_BLENDMODE_BLEND);
                }
                if (g_minimap_tex) {
                    for (int i = 0; i < GUIMO_VIEW_W * GUIMO_VIEW_H; i++)
                        g_minimap_argb[i] = mm_mask[i] ? (pal[mm_pix[i]] | 0xFF000000u) : 0x00000000u;
                    SDL_UpdateTexture(g_minimap_tex, NULL, g_minimap_argb,
                                      GUIMO_VIEW_W * (int)sizeof(uint32_t));
                    int32_t fx = 0, fy = 0, fw = out_w, fh = out_h;
                    guimo_hal_compute_display_rect(GUIMO_DISP_FS_FIT_SCALE,
                                                   (int32_t)out_w, (int32_t)out_h,
                                                   g_saved_win_w, g_saved_win_h,
                                                   &fx, &fy, &fw, &fh);
                    SDL_Rect mm_dst;
                    mm_dst.x = fx;
                    mm_dst.y = fy + (4 * fh) / GUIMO_SCREEN_H;
                    mm_dst.w = fw;
                    mm_dst.h = (GUIMO_VIEW_H * fh) / GUIMO_SCREEN_H;
                    SDL_RenderCopy(g_renderer, g_minimap_tex, NULL, &mm_dst);
                }
            }
            hal_render_sdl_hires_text(out_w, out_h, false, 1.0f, true, pal);
            hal_render_sdl_hud(out_w, out_h);
            SDL_RenderPresent(g_renderer);
            g_last_present_ms = (uint64_t)SDL_GetTicks64();
            if (g_fps_overlay)
                hal_hud_note_present(hal_now_us(), g_pres_ov_seq);
            return;
        }
    }

    SDL_RenderSetLogicalSize(g_renderer, 0, 0);
    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
    SDL_RenderClear(g_renderer);
    int out_w = 0, out_h = 0;
    SDL_GetRendererOutputSize(g_renderer, &out_w, &out_h);
    if (out_w <= 0 || out_h <= 0)
        SDL_GetWindowSize(g_window, &out_w, &out_h);
    SDL_Rect dst;
    guimo_hal_compute_display_rect(g_disp_mode, (int32_t)out_w, (int32_t)out_h,
                                   g_saved_win_w, g_saved_win_h,
                                   &dst.x, &dst.y, &dst.w, &dst.h);
    bool drew_sbg = hal_render_sdl_stage_bg(&dst, pal);
    bool use_tiles = hal_render_sdl_tile_layer(0, &dst, pal);
    if (drew_sbg || use_tiles) {
        const uint8_t *vsrc = g_decoupled ? g_pres_vram : g_vram;
        for (int i = 0; i < GUIMO_SCREEN_W * GUIMO_SCREEN_H; i++) {
            uint8_t idx = vsrc[i];
            g_argb[i] = idx ? (pal[idx] | 0xFF000000u) : 0u;
        }
        SDL_SetTextureBlendMode(g_texture, SDL_BLENDMODE_BLEND);
    } else {
        SDL_SetTextureBlendMode(g_texture, SDL_BLENDMODE_NONE);
    }
    SDL_UpdateTexture(g_texture, NULL, g_argb, GUIMO_SCREEN_W * (int)sizeof(uint32_t));
    SDL_RenderCopy(g_renderer, g_texture, NULL, &dst);
    if (drew_sbg || use_tiles)
        SDL_SetTextureBlendMode(g_texture, SDL_BLENDMODE_NONE);
    if (use_tiles) {
        hal_render_sdl_tile_layer(1, &dst, pal);
        hal_render_sdl_tile_hud(false, &dst, pal);
    }
    hal_render_sdl_hires_text(out_w, out_h, false, 1.0f, false, pal);
    hal_render_sdl_hud(out_w, out_h);
    SDL_RenderPresent(g_renderer);
    g_last_present_ms = (uint64_t)SDL_GetTicks64();
    if (g_fps_overlay)
        hal_hud_note_present(hal_now_us(), g_pres_vram_seq);
}

static void hal_render_present_argb(void)
{
    hal_render_present_argb_ex(false, 0);
}

GuimoDisplayMode guimo_hal_get_display_mode(void)
{
    return g_disp_mode;
}

GuimoDisplayMode guimo_hal_cycle_display_mode(void)
{
    if (g_headless || !g_window || !hal_has_video())
        return g_disp_mode;

    GuimoDisplayMode next = (GuimoDisplayMode)(((int)g_disp_mode + 1) % (int)GUIMO_DISP_MODE_COUNT);

    if (g_disp_mode == GUIMO_DISP_WINDOWED && next == GUIMO_DISP_FS_KEEP_SCALE) {
        int ww = 0, wh = 0;
        SDL_GetWindowSize(g_window, &ww, &wh);
        if (ww > 0 && wh > 0) {
            g_saved_win_w = (int32_t)ww;
            g_saved_win_h = (int32_t)wh;
        }
        g_disp_mode = next;
        SDL_SetWindowFullscreen(g_window, SDL_WINDOW_FULLSCREEN_DESKTOP);
        if (g_renderer)
            SDL_RenderSetLogicalSize(g_renderer, 0, 0);
        SDL_ShowCursor(SDL_DISABLE);
    } else if (next == GUIMO_DISP_WINDOWED) {
        g_disp_mode = GUIMO_DISP_WINDOWED;
        SDL_SetWindowFullscreen(g_window, 0);
        if (g_saved_win_w > 0 && g_saved_win_h > 0) {
            SDL_SetWindowSize(g_window, g_saved_win_w, g_saved_win_h);
            g_win_w = g_saved_win_w;
            g_win_h = g_saved_win_h;
        }
        if (g_renderer)
            SDL_RenderSetLogicalSize(g_renderer, GUIMO_SCREEN_W, GUIMO_SCREEN_H);
        SDL_ShowCursor(SDL_ENABLE);
    } else {
        g_disp_mode = next;
        if (g_renderer)
            SDL_RenderSetLogicalSize(g_renderer, 0, 0);
    }

    if (!g_decoupled)
        hal_render_present_argb();

    return g_disp_mode;
}

static bool hal_handle_alt_enter(const SDL_Event *ev)
{
    if (!ev)
        return false;
    if (ev->type == SDL_KEYDOWN) {
        if ((ev->key.keysym.scancode == SDL_SCANCODE_RETURN ||
             ev->key.keysym.scancode == SDL_SCANCODE_KP_ENTER) &&
            (ev->key.keysym.mod & KMOD_ALT) != 0) {
            if (!ev->key.repeat)
                guimo_hal_cycle_display_mode();
            g_swallow_enter_up = true;
            return true;
        }
    } else if (ev->type == SDL_KEYUP) {
        if ((ev->key.keysym.scancode == SDL_SCANCODE_RETURN ||
             ev->key.keysym.scancode == SDL_SCANCODE_KP_ENTER) &&
            g_swallow_enter_up) {
            g_swallow_enter_up = false;
            return true;
        }
    }
    return false;
}

static void flush_to_sdl(void)
{
    if (!hal_has_video())
        return;
    hal_voyage_refresh_lut_game();
    if (g_decoupled) {
        publish_to_presenter();
        return;
    }
    if (!g_use_gl) {
        for (int i = 0; i < GUIMO_SCREEN_W * GUIMO_SCREEN_H; i++)
            g_argb[i] = g_palette_argb[g_vram[i]];
    }
    hal_render_present_argb();
}

void guimo_hal_set_smooth(bool enabled)
{
    g_smooth = enabled;
}

bool guimo_hal_is_smooth(void)
{
    return g_smooth;
}

void guimo_hal_set_speed(double mult)
{
    if (!(mult >= 0.25 && mult <= 4.0))
        mult = 1.0;
    g_speed = mult;
    g_speed_explicit = true;
}

double guimo_hal_get_speed(void)
{
    return g_speed;
}

uint64_t guimo_hal_get_stage_period_us(void)
{
    double spd = (g_speed >= 0.25 && g_speed <= 4.0) ? g_speed : 1.0;
    return (uint64_t)(16000.0 / spd + 0.5);
}

bool guimo_hal_is_paced_window(void)
{
    return !g_headless && !guimo_rec_is_recording() && !guimo_rec_is_replaying() && hal_has_video();
}

bool guimo_hal_use_interp(void)
{
    return guimo_hal_is_paced_window() && !g_no_vsync && g_decoupled &&
           g_vsync_cond != NULL && g_pres_mtx != NULL &&
           (g_smooth || g_speed_explicit);
}

int32_t guimo_hal_get_refresh_hz(void)
{
    return (g_refresh_hz > 0) ? g_refresh_hz : 60;
}

uint64_t guimo_hal_now_us(void)
{
    return hal_now_us();
}

void guimo_hal_set_no_vsync(bool enabled)
{
    g_no_vsync = enabled;
}

bool guimo_hal_is_no_vsync(void)
{
    return g_no_vsync;
}

void guimo_hal_set_fps_overlay(bool enabled)
{
    g_fps_overlay = enabled;
}

bool guimo_hal_is_fps_overlay(void)
{
    return g_fps_overlay;
}

void guimo_hal_set_invincible(bool enabled)
{
    g_invincible = enabled;
}

bool guimo_hal_is_invincible(void)
{
    return g_invincible;
}

void guimo_hal_set_weapons(bool enabled)
{
    g_weapons = enabled;
}

bool guimo_hal_is_weapons(void)
{
    return g_weapons;
}

void guimo_hal_set_instant_clear(bool enabled)
{
    g_instant_clear = enabled;
}

bool guimo_hal_is_instant_clear(void)
{
    return g_instant_clear;
}

void guimo_hal_set_hires(bool enabled, const char *dir)
{
    g_hires_enabled = enabled;
    if (dir && *dir)
        snprintf(g_hires_dir, sizeof(g_hires_dir), "%s", dir);
    else
        g_hires_dir[0] = '\0';
}

void guimo_hal_set_hires_fallback_dir(const char *dir)
{
    if (dir && *dir)
        snprintf(g_hires_fallback_dir, sizeof(g_hires_fallback_dir), "%s", dir);
    else
        g_hires_fallback_dir[0] = '\0';
}

bool guimo_hal_is_hires(void)
{
    return g_hires_enabled;
}

static bool hal_load_ppm_rgba(const char *path, uint8_t **out_rgba, int32_t *out_w, int32_t *out_h)
{
    FILE *fp = fopen(path, "rb");
    if (!fp)
        return false;
    char magic[3] = {0, 0, 0};
    if (fscanf(fp, "%2s", magic) != 1 || strcmp(magic, "P6") != 0) {
        fclose(fp);
        return false;
    }
    int vals[3] = {0, 0, 0};
    int vi = 0;
    while (vi < 3) {
        int ch = fgetc(fp);
        if (ch == EOF) { fclose(fp); return false; }
        if (ch == '#') {
            while ((ch = fgetc(fp)) != EOF && ch != '\n') {}
            continue;
        }
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n')
            continue;
        ungetc(ch, fp);
        if (fscanf(fp, "%d", &vals[vi]) != 1) { fclose(fp); return false; }
        vi++;
    }
    int sep = fgetc(fp);
    (void)sep;
    int w = vals[0], h = vals[1], maxv = vals[2];
    if (w <= 0 || h <= 0 || w > 8192 || h > 8192 || maxv != 255) {
        fclose(fp);
        return false;
    }
    size_t npx = (size_t)w * (size_t)h;
    uint8_t *rgb = (uint8_t *)malloc(npx * 3u);
    uint8_t *rgba = (uint8_t *)malloc(npx * 4u);
    if (!rgb || !rgba || fread(rgb, 1, npx * 3u, fp) != npx * 3u) {
        free(rgb);
        free(rgba);
        fclose(fp);
        return false;
    }
    fclose(fp);
    for (size_t i = 0; i < npx; i++) {
        rgba[i * 4u + 0u] = rgb[i * 3u + 0u];
        rgba[i * 4u + 1u] = rgb[i * 3u + 1u];
        rgba[i * 4u + 2u] = rgb[i * 3u + 2u];
        rgba[i * 4u + 3u] = 255u;
    }
    free(rgb);
    *out_rgba = rgba;
    *out_w = (int32_t)w;
    *out_h = (int32_t)h;
    return true;
}

static inline uint16_t hal_rd_u16_le(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static inline uint32_t hal_rd_u32_le(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static bool hal_load_bmp_rgba_fast(const char *path, uint8_t **out_rgba, int32_t *out_w, int32_t *out_h)
{
    FILE *fp = fopen(path, "rb");
    if (!fp)
        return false;
    uint8_t hdr[70];
    size_t n = fread(hdr, 1, sizeof(hdr), fp);
    if (n < 54 || hdr[0] != 'B' || hdr[1] != 'M') {
        fclose(fp);
        return false;
    }
    uint32_t off_bits = hal_rd_u32_le(hdr + 10);
    uint32_t dib_sz   = hal_rd_u32_le(hdr + 14);
    int32_t  w        = (int32_t)hal_rd_u32_le(hdr + 18);
    int32_t  h_raw    = (int32_t)hal_rd_u32_le(hdr + 22);
    uint16_t planes   = hal_rd_u16_le(hdr + 26);
    uint16_t bpp      = hal_rd_u16_le(hdr + 28);
    uint32_t comp     = hal_rd_u32_le(hdr + 30);
    bool top_down = (h_raw < 0);
    int32_t h = top_down ? -h_raw : h_raw;
    if (planes != 1 || w <= 0 || h <= 0 || w > 8192 || h > 8192 || off_bits < 54) {
        fclose(fp);
        return false;
    }
    bool is_bgr24 = (bpp == 24 && comp == 0);
    bool is_bgra32 = (bpp == 32 && comp == 3 && dib_sz >= 56 && n >= 70 &&
                      hal_rd_u32_le(hdr + 54) == 0x00FF0000u &&
                      hal_rd_u32_le(hdr + 58) == 0x0000FF00u &&
                      hal_rd_u32_le(hdr + 62) == 0x000000FFu &&
                      hal_rd_u32_le(hdr + 66) == 0xFF000000u);
    if (!is_bgr24 && !is_bgra32) {
        fclose(fp);
        return false;
    }
    size_t src_stride = is_bgr24 ? ((((size_t)w * 3u) + 3u) & ~3u) : ((size_t)w * 4u);
    size_t dst_stride = (size_t)w * 4u;
    if (fseek(fp, (long)off_bits, SEEK_SET) != 0) {
        fclose(fp);
        return false;
    }
    uint8_t *rgba = (uint8_t *)malloc(dst_stride * (size_t)h);
    if (!rgba) {
        fclose(fp);
        return false;
    }
    /* Read in 64-row chunks (1 buffered syscall per chunk, ~256 KB scratch max)
     * instead of allocating a second full-image copy. */
    int32_t chunk_rows = 64;
    if (chunk_rows > h) chunk_rows = h;
    uint8_t *tmp = (uint8_t *)malloc(src_stride * (size_t)chunk_rows);
    if (!tmp) {
        free(rgba);
        fclose(fp);
        return false;
    }
    int32_t y_file = 0;
    while (y_file < h) {
        int32_t take = h - y_file;
        if (take > chunk_rows) take = chunk_rows;
        size_t need = src_stride * (size_t)take;
        if (fread(tmp, 1, need, fp) != need) {
            free(tmp);
            free(rgba);
            fclose(fp);
            return false;
        }
        for (int32_t r = 0; r < take; r++) {
            int32_t dst_y = top_down ? (y_file + r) : (h - 1 - (y_file + r));
            const uint8_t *sr = tmp + (size_t)r * src_stride;
            uint8_t *dr = rgba + (size_t)dst_y * dst_stride;
            if (is_bgr24) {
                for (int32_t x = 0; x < w; x++) {
                    dr[x * 4 + 0] = sr[x * 3 + 2];
                    dr[x * 4 + 1] = sr[x * 3 + 1];
                    dr[x * 4 + 2] = sr[x * 3 + 0];
                    dr[x * 4 + 3] = 255u;
                }
            } else {
                for (int32_t x = 0; x < w; x++) {
                    dr[x * 4 + 0] = sr[x * 4 + 2];
                    dr[x * 4 + 1] = sr[x * 4 + 1];
                    dr[x * 4 + 2] = sr[x * 4 + 0];
                    dr[x * 4 + 3] = sr[x * 4 + 3];
                }
            }
        }
        y_file += take;
    }
    free(tmp);
    fclose(fp);
    *out_rgba = rgba;
    *out_w = w;
    *out_h = h;
    return true;
}

static bool hal_load_bmp_rgba(const char *path, uint8_t **out_rgba, int32_t *out_w, int32_t *out_h)
{
    if (hal_load_bmp_rgba_fast(path, out_rgba, out_w, out_h))
        return true;
    SDL_Surface *raw = SDL_LoadBMP(path);
    if (!raw)
        return false;
    SDL_Surface *conv = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_ABGR8888, 0);
    SDL_FreeSurface(raw);
    if (!conv || conv->w <= 0 || conv->h <= 0 || conv->w > 8192 || conv->h > 8192) {
        if (conv) SDL_FreeSurface(conv);
        return false;
    }
    size_t row_bytes = (size_t)conv->w * 4u;
    uint8_t *rgba = (uint8_t *)malloc(row_bytes * (size_t)conv->h);
    if (!rgba) {
        SDL_FreeSurface(conv);
        return false;
    }
    if (SDL_MUSTLOCK(conv))
        SDL_LockSurface(conv);
    for (int y = 0; y < conv->h; y++) {
        memcpy(rgba + (size_t)y * row_bytes,
               (const uint8_t *)conv->pixels + (size_t)y * (size_t)conv->pitch,
               row_bytes);
    }
    if (SDL_MUSTLOCK(conv))
        SDL_UnlockSurface(conv);
    *out_rgba = rgba;
    *out_w = (int32_t)conv->w;
    *out_h = (int32_t)conv->h;
    SDL_FreeSurface(conv);
    return true;
}

static bool hal_try_load_hires_from_dir(const char *dir, const char *name,
                                        uint8_t **out_rgba, int32_t *out_w, int32_t *out_h)
{
    if (!dir || !*dir || !name || !*name)
        return false;
    char path[2048];
    snprintf(path, sizeof(path), "%s/%s.bmp", dir, name);
    if (hal_load_bmp_rgba(path, out_rgba, out_w, out_h))
        return true;
    snprintf(path, sizeof(path), "%s/%s.ppm", dir, name);
    if (hal_load_ppm_rgba(path, out_rgba, out_w, out_h))
        return true;
    return false;
}

static bool hal_hires_cache_get(const char *asset_name,
                                const uint8_t **out_rgba, int32_t *out_w, int32_t *out_h,
                                uint32_t *out_id)
{
    if (!asset_name || !*asset_name)
        return false;
    if (g_hires_mtx)
        SDL_LockMutex(g_hires_mtx);
    for (int i = 0; i < g_hires_cache_len; i++) {
        if (strcmp(g_hires_cache[i].name, asset_name) == 0 && g_hires_cache[i].rgba) {
            *out_rgba = g_hires_cache[i].rgba;
            *out_w    = g_hires_cache[i].w;
            *out_h    = g_hires_cache[i].h;
            if (out_id) *out_id = g_hires_cache[i].id;
            if (g_hires_mtx)
                SDL_UnlockMutex(g_hires_mtx);
            return true;
        }
    }
    bool full = (g_hires_cache_len >= GUIMO_HIRES_CACHE_CAP);
    if (g_hires_mtx)
        SDL_UnlockMutex(g_hires_mtx);
    if (full)
        return false;

    uint8_t *rgba = NULL;
    int32_t w = 0, h = 0;
    bool ok = hal_try_load_hires_from_dir(g_hires_dir, asset_name, &rgba, &w, &h);
    if (!ok && g_hires_fallback_dir[0])
        ok = hal_try_load_hires_from_dir(g_hires_fallback_dir, asset_name, &rgba, &w, &h);
    if (!ok || !rgba || w <= 0 || h <= 0)
        return false;

    if (g_hires_mtx)
        SDL_LockMutex(g_hires_mtx);
    for (int i = 0; i < g_hires_cache_len; i++) {
        if (strcmp(g_hires_cache[i].name, asset_name) == 0 && g_hires_cache[i].rgba) {
            *out_rgba = g_hires_cache[i].rgba;
            *out_w    = g_hires_cache[i].w;
            *out_h    = g_hires_cache[i].h;
            if (out_id) *out_id = g_hires_cache[i].id;
            if (g_hires_mtx)
                SDL_UnlockMutex(g_hires_mtx);
            free(rgba);
            return true;
        }
    }
    if (g_hires_cache_len >= GUIMO_HIRES_CACHE_CAP) {
        if (g_hires_mtx)
            SDL_UnlockMutex(g_hires_mtx);
        free(rgba);
        return false;
    }

    int slot = g_hires_cache_len++;
    uint32_t id = g_hires_next_id++;
    if (id == 0) id = g_hires_next_id++;
    snprintf(g_hires_cache[slot].name, sizeof(g_hires_cache[slot].name), "%s", asset_name);
    g_hires_cache[slot].id   = id;
    g_hires_cache[slot].rgba = rgba;
    g_hires_cache[slot].w    = w;
    g_hires_cache[slot].h    = h;
    *out_rgba = rgba;
    *out_w    = w;
    *out_h    = h;
    if (out_id) *out_id = id;
    if (g_hires_mtx)
        SDL_UnlockMutex(g_hires_mtx);
    return true;
}

static bool hal_hires_begin_internal(const char *asset_name, float fit_fraction, bool fill_h)
{
    if (!g_hires_enabled || g_headless || !asset_name || !*asset_name)
        return false;
    const uint8_t *rgba = NULL;
    int32_t w = 0, h = 0;
    uint32_t id = 0;
    if (!hal_hires_cache_get(asset_name, &rgba, &w, &h, &id))
        return false;

    if (fit_fraction < 0.1f) fit_fraction = 0.1f;
    if (fit_fraction > 1.0f) fit_fraction = 1.0f;

    bool changed = (g_hires_asset_id != id || g_hires_rgba != rgba || g_hires_w != w || g_hires_h != h);
    g_hires_rgba = rgba;
    g_hires_asset_id = id;
    g_hires_w = w;
    g_hires_h = h;
    g_hires_active = true;
    g_hires_is_sprite = false;
    g_hires_ov_alpha = 0.0f;
    g_hires_ov_screen = false;
    g_hires_underlay_ov = false;
    g_hires_overlay_ov = false;
    g_hires_grayscale = false;
    g_hires_fade = 0.0f;
    g_hires_fit = fit_fraction;
    g_hires_fill_h = fill_h;
    if (changed || g_game_hires_seq == 0)
        g_game_hires_seq++;
    if (g_decoupled)
        publish_to_presenter();
    return true;
}

bool guimo_hal_hires_begin_screen_fit(const char *asset_name, float fit_fraction)
{
    return hal_hires_begin_internal(asset_name, fit_fraction, false);
}

bool guimo_hal_hires_begin_screen_fill_h(const char *asset_name)
{
    return hal_hires_begin_internal(asset_name, 1.0f, true);
}

bool guimo_hal_hires_begin_screen(const char *asset_name)
{
    return hal_hires_begin_internal(asset_name, 0.80f, false);
}

void guimo_hal_hires_get_sprite_canvas(int32_t *out_virt_w, int32_t *out_virt_h)
{
    int32_t vw = GUIMO_SCREEN_W;
    int32_t vh = GUIMO_SCREEN_H;
    if (g_overscan_flag) {
        int32_t ow = g_shared_out_w;
        int32_t oh = g_shared_out_h;
        if (g_decoupled && g_pres_mtx) {
            SDL_LockMutex(g_pres_mtx);
            ow = g_shared_out_w;
            oh = g_shared_out_h;
            SDL_UnlockMutex(g_pres_mtx);
        } else if (!g_headless && hal_has_video()) {
            int rw = 0, rh = 0;
            hal_get_output_size(&rw, &rh);
            if (rw > 0 && rh > 0) {
                ow = (int32_t)rw;
                oh = (int32_t)rh;
            }
        }
        if (ow < GUIMO_SCREEN_W) ow = 1366;
        if (oh < GUIMO_SCREEN_H) oh = 768;
        /* Fixed 384-px reference height matches --overscan --scale 2 on 768p
         * (exact 2.0x sprite size) and scales proportionally to any monitor
         * resolution, independent of --scale. */
        vh = 384;
        vw = (int32_t)(((int64_t)ow * vh + (oh / 2)) / oh);
        if (vw < GUIMO_SCREEN_W) vw = GUIMO_SCREEN_W;
    }
    if (out_virt_w) *out_virt_w = vw;
    if (out_virt_h) *out_virt_h = vh;
}

typedef struct GuimoHiresPrewarmArgs {
    int32_t          ow;
    int32_t          oh;
    int32_t          virt_h;
    GuimoDisplayMode disp_mode;
    int32_t          saved_w;
    int32_t          saved_h;
} GuimoHiresPrewarmArgs;

static GuimoHiresPrewarmArgs g_hires_prewarm_args;

static void hal_hires_prewarm_screen(const char *asset_name,
                                     const GuimoHiresPrewarmArgs *a,
                                     float fit_fraction, bool fill_h)
{
    const uint8_t *rgba = NULL;
    int32_t w = 0, h = 0;
    uint32_t id = 0;
    if (!hal_hires_cache_get(asset_name, &rgba, &w, &h, &id))
        return;
    const uint8_t *up_rgba = NULL;
    int32_t up_w = 0, up_h = 0;
    hal_hires_prepare_upload_mode(rgba, w, h, id, a->ow, a->oh,
                                  a->disp_mode, a->saved_w, a->saved_h,
                                  false, fit_fraction, fill_h, 0, 0,
                                  &up_rgba, &up_w, &up_h);
}

static int SDLCALL hal_hires_prewarm_thread(void *ud)
{
    const GuimoHiresPrewarmArgs *a = (const GuimoHiresPrewarmArgs *)ud;
    SDL_SetThreadPriority(SDL_THREAD_PRIORITY_LOW);

    uint64_t t0 = hal_now_us();
    int loaded = 0;
    bool stopped = false;

    /* Ordered by encounter sequence so screens appear prewarmed even if intro is skipped early. */
    static const struct { const char *name; int32_t spr_h; } k_sprites[] = {
        { "guimotit_0",  116 },
        { "guimotit_1",  116 },
        { "guimotit_2",  116 },
        { "guimotit_3",  116 },
        { "guimotit_4",  116 },
        { "guimotit_5",  116 },
        { "guimotit_6",  116 },
        { "guimotit_7",  116 },
        { "guimotit_8",  116 },
        { "guimotit_9",  116 },
        { "guimotit_10", 116 },
        { "intro",       192 },
        { "mainmenu_0", 190 },
        { "mainmenu_1", 190 },
        { "mainmenu_2", 190 },
        { "mainmenu_3", 190 },
        { "arrows",     194 },
        { "select1",    129 },
        { "select2",    129 },
        { "select3",    129 },
        { "select4",    129 },
        { "select5",    129 },
        { "load",       128 },
        { "save",       128 },
        { "final01",    195 }
    };
    for (size_t i = 0; i < sizeof(k_sprites) / sizeof(k_sprites[0]); i++) {
        if (SDL_AtomicGet(&g_hires_prewarm_stop)) {
            stopped = true;
            break;
        }
        while (SDL_AtomicGet(&g_hires_prewarm_pause) && !SDL_AtomicGet(&g_hires_prewarm_stop))
            SDL_Delay(5);
        if (SDL_AtomicGet(&g_hires_prewarm_stop)) {
            stopped = true;
            break;
        }
        const uint8_t *rgba = NULL;
        int32_t w = 0, h = 0;
        uint32_t id = 0;
        if (hal_hires_cache_get(k_sprites[i].name, &rgba, &w, &h, &id)) {
            const uint8_t *up_rgba = NULL;
            int32_t up_w = 0, up_h = 0;
            hal_hires_prepare_upload_mode(rgba, w, h, id, a->ow, a->oh,
                                          a->disp_mode, a->saved_w, a->saved_h,
                                          true, 1.0f, false, a->virt_h, k_sprites[i].spr_h,
                                          &up_rgba, &up_w, &up_h);
            loaded++;
        }
    }
    if (!stopped && !SDL_AtomicGet(&g_hires_prewarm_stop)) {
        hal_hires_prewarm_screen("loading", a, 1.0f, true);
        loaded++;
    } else {
        stopped = true;
    }
    if (!stopped && !SDL_AtomicGet(&g_hires_prewarm_stop)) {
        hal_hires_prewarm_screen("final00", a, 1.0f, true);
        loaded++;
    } else {
        stopped = true;
    }
    if (!stopped && !SDL_AtomicGet(&g_hires_prewarm_stop)) {
        const uint8_t *rgba = NULL;
        int32_t w = 0, h = 0;
        uint32_t id = 0;
        if (hal_hires_cache_get("jackfont", &rgba, &w, &h, &id))
            loaded++;
    } else {
        stopped = true;
    }

    if (hal_env_enabled("GUIMO_HAL_DIAG")) {
        double ms = (double)(hal_now_us() - t0) / 1000.0;
        int total_assets = 0, total_ds = 0;
        if (g_hires_mtx) SDL_LockMutex(g_hires_mtx);
        total_assets = g_hires_cache_len;
        total_ds = g_hires_ds_cache_len;
        if (g_hires_mtx) SDL_UnlockMutex(g_hires_mtx);
        fprintf(stderr, "guimo_hal: hires_prewarm_bg done=%d total_assets=%d ds_cached=%d out=%dx%d ms=%.1f stopped=%d\n",
                loaded, total_assets, total_ds, a->ow, a->oh, ms, stopped ? 1 : 0);
    }
    return 0;
}

static void hal_hires_prewarm_start(void)
{
    if (!g_hires_enabled || g_headless || !hal_has_video())
        return;
    if (guimo_rec_is_recording() || guimo_rec_is_replaying())
        return;

    int32_t ow = g_overscan_flag ? g_shared_out_w : g_win_w;
    int32_t oh = g_overscan_flag ? g_shared_out_h : g_win_h;
    if (ow <= 0 || oh <= 0) {
        int rw = 0, rh = 0;
        hal_get_output_size(&rw, &rh);
        ow = (rw > 0) ? (int32_t)rw : GUIMO_SCREEN_W;
        oh = (rh > 0) ? (int32_t)rh : GUIMO_SCREEN_H;
    }
    g_hires_prewarm_args.ow        = ow;
    g_hires_prewarm_args.oh        = oh;
    g_hires_prewarm_args.virt_h    = g_overscan_flag ? 384 : GUIMO_SCREEN_H;
    g_hires_prewarm_args.disp_mode = g_disp_mode;
    g_hires_prewarm_args.saved_w   = g_saved_win_w;
    g_hires_prewarm_args.saved_h   = g_saved_win_h;

    /* Prewarm the first boot logo synchronously so frame 1 renders with zero hitch,
     * then prewarm all remaining hi-res assets on a low-priority background thread. */
    uint64_t t0 = hal_now_us();
    hal_hires_prewarm_screen("jacklogo", &g_hires_prewarm_args, 1.0f, false);
    if (hal_env_enabled("GUIMO_HAL_DIAG")) {
        double ms = (double)(hal_now_us() - t0) / 1000.0;
        fprintf(stderr, "guimo_hal: hires_prewarm_sync jacklogo out=%dx%d ms=%.1f\n", ow, oh, ms);
    }

    SDL_AtomicSet(&g_hires_prewarm_stop, 0);
    g_hires_prewarm_th = SDL_CreateThread(hal_hires_prewarm_thread, "guimo_hires", &g_hires_prewarm_args);
}

void guimo_hal_hires_preload_sprite(const char *asset_name, int32_t virt_h, int32_t spr_h)
{
    if (!g_hires_enabled || g_headless || !asset_name || !*asset_name)
        return;
    if (guimo_rec_is_recording() || guimo_rec_is_replaying())
        return;
    const uint8_t *rgba = NULL;
    int32_t w = 0, h = 0;
    uint32_t id = 0;
    if (!hal_hires_cache_get(asset_name, &rgba, &w, &h, &id))
        return;
    int32_t ow = g_shared_out_w;
    int32_t oh = g_shared_out_h;
    if (g_decoupled && g_pres_mtx) {
        SDL_LockMutex(g_pres_mtx);
        ow = g_shared_out_w;
        oh = g_shared_out_h;
        SDL_UnlockMutex(g_pres_mtx);
    } else if (!g_headless && hal_has_video()) {
        int rw = 0, rh = 0;
        hal_get_output_size(&rw, &rh);
        if (rw > 0 && rh > 0) {
            ow = (int32_t)rw;
            oh = (int32_t)rh;
        }
    }
    if (ow > 0 && oh > 0 && virt_h > 0 && spr_h > 0) {
        const uint8_t *up_rgba = NULL;
        int32_t up_w = 0, up_h = 0;
        hal_hires_prepare_upload(rgba, w, h, id, ow, oh, true, 1.0f, false,
                                 virt_h, spr_h, &up_rgba, &up_w, &up_h);
    }
}

bool guimo_hal_hires_begin_sprite(const char *asset_name,
                                  int32_t virt_w, int32_t virt_h,
                                  int32_t spr_x, int32_t spr_y,
                                  int32_t spr_w, int32_t spr_h)
{
    if (!g_hires_enabled || g_headless || !asset_name || !*asset_name)
        return false;
    if (guimo_rec_is_recording() || guimo_rec_is_replaying())
        return false;
    const uint8_t *rgba = NULL;
    int32_t w = 0, h = 0;
    uint32_t id = 0;
    if (!hal_hires_cache_get(asset_name, &rgba, &w, &h, &id))
        return false;

    bool changed = (g_hires_asset_id != id || g_hires_rgba != rgba || g_hires_w != w || g_hires_h != h);
    g_hires_rgba      = rgba;
    g_hires_asset_id  = id;
    g_hires_w         = w;
    g_hires_h         = h;
    g_hires_active    = true;
    g_hires_is_sprite = true;
    g_hires_ov_alpha  = 0.0f;
    g_hires_ov_screen = false;
    g_hires_underlay_ov = false;
    g_hires_overlay_ov = false;
    g_hires_grayscale = false;
    g_hires_fade      = 1.0f;
    g_hires_virt_w    = (virt_w > 0) ? virt_w : GUIMO_SCREEN_W;
    g_hires_virt_h    = (virt_h > 0) ? virt_h : GUIMO_SCREEN_H;
    g_hires_spr_x     = spr_x;
    g_hires_spr_y     = spr_y;
    g_hires_spr_w     = spr_w;
    g_hires_spr_h     = spr_h;
    if (changed || g_game_hires_seq == 0)
        g_game_hires_seq++;
    g_game_hires_pos_seq++;
    return true;
}

void guimo_hal_hires_set_sprite_pos(int32_t virt_w, int32_t virt_h,
                                    int32_t spr_x, int32_t spr_y,
                                    int32_t spr_w, int32_t spr_h)
{
    if (!g_hires_active || !g_hires_is_sprite)
        return;
    g_hires_virt_w = (virt_w > 0) ? virt_w : GUIMO_SCREEN_W;
    g_hires_virt_h = (virt_h > 0) ? virt_h : GUIMO_SCREEN_H;
    g_hires_spr_x  = spr_x;
    g_hires_spr_y  = spr_y;
    g_hires_spr_w  = spr_w;
    g_hires_spr_h  = spr_h;
    g_game_hires_pos_seq++;
}

void guimo_hal_hires_set_overlay_vga(float alpha, int32_t vga_x, int32_t vga_y)
{
    if (!g_hires_active || !g_hires_is_sprite)
        return;
    if (alpha < 0.0f) alpha = 0.0f;
    if (alpha > 1.0f) alpha = 1.0f;
    g_hires_ov_alpha  = alpha;
    g_hires_ov_screen = false;
    g_hires_ov_x      = vga_x;
    g_hires_ov_y      = vga_y;
    g_game_hires_pos_seq++;
    if (g_decoupled && g_pres_mtx) {
        SDL_LockMutex(g_pres_mtx);
        g_shared_hires_ov_alpha  = alpha;
        g_shared_hires_ov_screen = false;
        g_shared_hires_ov_x      = vga_x;
        g_shared_hires_ov_y      = vga_y;
        g_shared_hires_pos_seq   = g_game_hires_pos_seq;
        if (g_frame_cond)
            SDL_CondSignal(g_frame_cond);
        SDL_UnlockMutex(g_pres_mtx);
    }
}

void guimo_hal_hires_set_overlay_vga_screen(float gain, int32_t vga_x, int32_t vga_y)
{
    if (!g_hires_active || !g_hires_is_sprite)
        return;
    if (gain < 0.0f) gain = 0.0f;
    if (gain > 1.0f) gain = 1.0f;
    g_hires_ov_alpha  = gain;
    g_hires_ov_screen = true;
    g_hires_ov_x      = vga_x;
    g_hires_ov_y      = vga_y;
    g_game_hires_pos_seq++;
    if (g_decoupled && g_pres_mtx) {
        SDL_LockMutex(g_pres_mtx);
        g_shared_hires_ov_alpha  = gain;
        g_shared_hires_ov_screen = true;
        g_shared_hires_ov_x      = vga_x;
        g_shared_hires_ov_y      = vga_y;
        g_shared_hires_pos_seq   = g_game_hires_pos_seq;
        if (g_frame_cond)
            SDL_CondSignal(g_frame_cond);
        SDL_UnlockMutex(g_pres_mtx);
    }
}

void guimo_hal_hires_set_underlay_overscan(bool enabled)
{
    if (!g_hires_active || !g_hires_is_sprite)
        return;
    g_hires_underlay_ov = enabled;
    g_game_hires_pos_seq++;
    if (g_decoupled && g_pres_mtx) {
        SDL_LockMutex(g_pres_mtx);
        g_shared_hires_underlay_ov = enabled;
        g_shared_hires_pos_seq = g_game_hires_pos_seq;
        if (g_frame_cond)
            SDL_CondSignal(g_frame_cond);
        SDL_UnlockMutex(g_pres_mtx);
    }
}

void guimo_hal_hires_set_overlay_overscan(bool enabled)
{
    if (!g_hires_active || !g_hires_is_sprite)
        return;
    g_hires_overlay_ov = enabled;
    g_game_hires_pos_seq++;
    if (g_decoupled && g_pres_mtx) {
        SDL_LockMutex(g_pres_mtx);
        g_shared_hires_overlay_ov = enabled;
        g_shared_hires_pos_seq = g_game_hires_pos_seq;
        if (g_frame_cond)
            SDL_CondSignal(g_frame_cond);
        SDL_UnlockMutex(g_pres_mtx);
    }
}

bool guimo_hal_hires_is_active(void)
{
    return g_hires_active;
}

void guimo_hal_hires_end_screen(void)
{
    guimo_hal_hires_stage_bg_end();
    guimo_hal_hires_tiles_end();
    if (!g_hires_active && !g_hires_rgba)
        return;
    g_hires_active = false;
    g_hires_is_sprite = false;
    g_hires_ov_alpha = 0.0f;
    g_hires_ov_screen = false;
    g_hires_underlay_ov = false;
    g_hires_overlay_ov = false;
    g_hires_grayscale = false;
    g_hires_fade = 1.0f;
    if (g_decoupled && g_pres_mtx) {
        SDL_LockMutex(g_pres_mtx);
        g_shared_hires_active = false;
        g_shared_hires_is_sprite = false;
        g_shared_hires_ov_alpha = 0.0f;
        g_shared_hires_ov_screen = false;
        g_shared_hires_underlay_ov = false;
        g_shared_hires_overlay_ov = false;
        g_shared_hires_grayscale = false;
        g_shared_hires_fade = 1.0f;
        if (g_frame_cond)
            SDL_CondSignal(g_frame_cond);
        SDL_UnlockMutex(g_pres_mtx);
    }
    g_hires_rgba = NULL;
    g_hires_w = 0;
    g_hires_h = 0;
    guimo_hal_hires_stage_bg_end();
}

void guimo_hal_hires_set_fade(float brightness)
{
    if (!g_hires_active)
        return;
    if (brightness < 0.0f) brightness = 0.0f;
    if (brightness > 1.0f) brightness = 1.0f;
    g_hires_fade = brightness;
    if (g_decoupled && g_pres_mtx) {
        SDL_LockMutex(g_pres_mtx);
        g_shared_hires_fade = brightness;
        if (g_frame_cond)
            SDL_CondSignal(g_frame_cond);
        SDL_UnlockMutex(g_pres_mtx);
    }
}

void guimo_hal_hires_set_grayscale(bool enabled)
{
    if (!g_hires_active)
        return;
    g_hires_grayscale = enabled;
    g_game_hires_pos_seq++;
    if (g_decoupled && g_pres_mtx) {
        SDL_LockMutex(g_pres_mtx);
        g_shared_hires_grayscale = enabled;
        g_shared_hires_pos_seq = g_game_hires_pos_seq;
        if (g_frame_cond)
            SDL_CondSignal(g_frame_cond);
        SDL_UnlockMutex(g_pres_mtx);
    } else {
        flush_to_sdl();
    }
}

bool guimo_hal_hires_font_available(void)
{
    if (!g_hires_enabled || g_headless)
        return false;
    if (!g_hires_font_checked) {
        g_hires_font_checked = true;
        const uint8_t *rgba = NULL;
        int32_t w = 0, h = 0;
        uint32_t id = 0;
        if (hal_hires_cache_get("jackfont", &rgba, &w, &h, &id) && w == 2048 && h == 768) {
            g_hires_font_rgba = rgba;
            g_hires_font_w    = w;
            g_hires_font_h    = h;
            g_hires_font_id   = id;
        }
    }
    return g_hires_font_rgba != NULL;
}

void guimo_hal_hires_text_begin(int32_t virt_w, int32_t virt_h)
{
    if (!guimo_hal_hires_font_available())
        return;
    int32_t vw = (virt_w > 0) ? virt_w : GUIMO_SCREEN_W;
    int32_t vh = (virt_h > 0) ? virt_h : GUIMO_SCREEN_H;
    bool changed = (g_htxt_count > 0 || g_htxt_vw != vw || g_htxt_vh != vh || g_game_htxt_seq == 0);
    g_htxt_pending = true;
    g_htxt_count   = 0;
    g_htxt_vw      = vw;
    g_htxt_vh      = vh;
    if (changed)
        g_game_htxt_seq++;
}

void guimo_hal_hires_text_glyph(uint8_t ch, int32_t x, int32_t y, int32_t orig_w, int32_t orig_h)
{
    if (!g_htxt_pending || ch < 33 || ch > 126 || orig_w <= 0 || orig_h <= 0)
        return;
    if (x + orig_w <= 0 || x >= g_htxt_vw || y + orig_h <= 0 || y >= g_htxt_vh)
        return;
    if (g_htxt_count >= GUIMO_HIRES_TEXT_MAX)
        return;
    GuimoHiresGlyph *g = &g_htxt_glyphs[g_htxt_count++];
    g->x  = (int16_t)x;
    g->y  = (int16_t)y;
    g->ch = ch;
    g->w  = (uint8_t)(orig_w > 30 ? 30 : orig_w);
    g->h  = (uint8_t)(orig_h > 28 ? 28 : orig_h);
    g->pad = 0;
    g_game_htxt_seq++;
}

static void hal_stage_free_bg_locked(void)
{
    free(g_sbg_stage_rgba);
    g_sbg_stage_rgba = NULL;
    g_sbg_stage_name[0] = '\0';
    g_sbg_stage_w = 0;
    g_sbg_stage_h = 0;
    g_sbg_stage_id = 0;
}

static void hal_stage_free_tiles_locked(void)
{
    for (int i = 0; i < GUIMO_HIRES_TILE_MAX_BANKS; i++) {
        free(g_htiles_stage_rgba[i]); g_htiles_stage_rgba[i] = NULL;
        free(g_htiles_stage_gut[i]);  g_htiles_stage_gut[i]  = NULL;
        g_htiles_stage_w[i] = g_htiles_stage_h[i] = 0;
        g_htiles_stage_id[i] = 0;
        g_htiles_stage_gut_aw[i] = g_htiles_stage_gut_ah[i] = 0;
        g_htiles_stage_gut_tw[i] = g_htiles_stage_gut_th[i] = 0;
        g_htiles_stage_gut_div[i] = 0;
    }
    free(g_htiles_stage_trunk_rgba); g_htiles_stage_trunk_rgba = NULL;
    free(g_htiles_stage_trunk_gut);  g_htiles_stage_trunk_gut  = NULL;
    g_htiles_stage_trunk_w = g_htiles_stage_trunk_h = 0;
    g_htiles_stage_trunk_id = 0;
    g_htiles_stage_trunk_gut_aw = g_htiles_stage_trunk_gut_ah = 0;
    g_htiles_stage_trunk_gut_tw = g_htiles_stage_trunk_gut_th = 0;
    g_htiles_stage_trunk_gut_div = 0;
    g_htiles_stage_prefix[0] = '\0';
    g_htiles_stage_req_banks = 0;
    g_htiles_stage_extra_banks = 0;
    g_htiles_stage_num_banks = 0;
}

static bool hal_stage_ensure_bg(const char *asset_name,
                                const uint8_t **out_rgba, int32_t *out_w, int32_t *out_h,
                                uint32_t *out_id)
{
    if (!asset_name || !*asset_name)
        return false;
    if (g_hires_mtx) SDL_LockMutex(g_hires_mtx);
    if (g_sbg_stage_rgba && strcmp(g_sbg_stage_name, asset_name) == 0) {
        *out_rgba = g_sbg_stage_rgba;
        *out_w    = g_sbg_stage_w;
        *out_h    = g_sbg_stage_h;
        *out_id   = g_sbg_stage_id;
        if (g_hires_mtx) SDL_UnlockMutex(g_hires_mtx);
        return true;
    }
    if (g_hires_mtx) SDL_UnlockMutex(g_hires_mtx);

    uint8_t *rgba = NULL;
    int32_t w = 0, h = 0;
    bool ok = hal_try_load_hires_from_dir(g_hires_dir, asset_name, &rgba, &w, &h);
    if (!ok && g_hires_fallback_dir[0])
        ok = hal_try_load_hires_from_dir(g_hires_fallback_dir, asset_name, &rgba, &w, &h);
    if (!ok || !rgba || w <= 0 || h <= 0)
        return false;

    if (g_hires_mtx) SDL_LockMutex(g_hires_mtx);
    hal_stage_free_bg_locked();
    snprintf(g_sbg_stage_name, sizeof(g_sbg_stage_name), "%s", asset_name);
    g_sbg_stage_rgba = rgba;
    g_sbg_stage_w    = w;
    g_sbg_stage_h    = h;
    g_sbg_stage_id   = g_hires_next_id++;
    if (g_hires_next_id == 0) g_hires_next_id = 1;
    *out_rgba = g_sbg_stage_rgba;
    *out_w    = g_sbg_stage_w;
    *out_h    = g_sbg_stage_h;
    *out_id   = g_sbg_stage_id;
    if (g_hires_mtx) SDL_UnlockMutex(g_hires_mtx);
    return true;
}

static bool hal_stage_ensure_tiles(const char *stage_prefix, int32_t num_banks, bool build_gutters)
{
    if (!stage_prefix || !*stage_prefix || num_banks <= 0 || num_banks > GUIMO_HIRES_TILE_MAX_BANKS)
        return false;

    bool hit = false;
    if (g_hires_mtx) SDL_LockMutex(g_hires_mtx);
    if (g_htiles_stage_req_banks == num_banks &&
        g_htiles_stage_num_banks >= num_banks &&
        strcmp(g_htiles_stage_prefix, stage_prefix) == 0) {
        hit = true;
        for (int32_t b = 0; b < g_htiles_stage_num_banks; b++) {
            if (!g_htiles_stage_rgba[b]) { hit = false; break; }
        }
    }
    if (g_hires_mtx) SDL_UnlockMutex(g_hires_mtx);
    if (hit)
        return true;

    uint8_t *rgbas[GUIMO_HIRES_TILE_MAX_BANKS] = {NULL};
    int32_t ws[GUIMO_HIRES_TILE_MAX_BANKS] = {0};
    int32_t hs[GUIMO_HIRES_TILE_MAX_BANKS] = {0};
    for (int32_t b = 0; b < num_banks; b++) {
        char name[96];
        snprintf(name, sizeof(name), "%s_bk%d", stage_prefix, (int)b);
        bool ok = hal_try_load_hires_from_dir(g_hires_dir, name, &rgbas[b], &ws[b], &hs[b]);
        if (!ok && g_hires_fallback_dir[0])
            ok = hal_try_load_hires_from_dir(g_hires_fallback_dir, name, &rgbas[b], &ws[b], &hs[b]);
        if (!ok || !rgbas[b] || ws[b] <= 0 || hs[b] <= 0 || (ws[b] % 20) != 0 || (hs[b] % 12) != 0) {
            for (int32_t k = 0; k <= b; k++)
                free(rgbas[k]);
            return false;
        }
    }

    /* Optional precomputed 48-frame smooth lava banks for Stage 1 SURFACE (zero runtime morph cost). */
    int32_t extra_banks = 0;
    if (strcmp(stage_prefix, "tiles_surface") == 0 && num_banks + 2 <= GUIMO_HIRES_TILE_MAX_BANKS) {
        bool lava_ok = true;
        for (int32_t e = 0; e < 2; e++) {
            char lname[96];
            int32_t idx = num_banks + e;
            snprintf(lname, sizeof(lname), "%s_lava%d", stage_prefix, (int)e);
            bool ok = hal_try_load_hires_from_dir(g_hires_dir, lname, &rgbas[idx], &ws[idx], &hs[idx]);
            if (!ok && g_hires_fallback_dir[0])
                ok = hal_try_load_hires_from_dir(g_hires_fallback_dir, lname, &rgbas[idx], &ws[idx], &hs[idx]);
            if (!ok || !rgbas[idx] || ws[idx] <= 0 || hs[idx] <= 0 || (ws[idx] % 20) != 0 || (hs[idx] % 12) != 0) {
                lava_ok = false;
                break;
            }
        }
        if (lava_ok) {
            extra_banks = 2;
        } else {
            for (int32_t e = 0; e < 2; e++) {
                int32_t idx = num_banks + e;
                free(rgbas[idx]);
                rgbas[idx] = NULL;
                ws[idx] = hs[idx] = 0;
            }
        }
    }
    int32_t total_banks = num_banks + extra_banks;

    uint8_t *trgba = NULL;
    int32_t tw = 0, th = 0;
    {
        char tname[96];
        snprintf(tname, sizeof(tname), "%s_trunk", stage_prefix);
        bool ok = hal_try_load_hires_from_dir(g_hires_dir, tname, &trgba, &tw, &th);
        if (!ok && g_hires_fallback_dir[0])
            ok = hal_try_load_hires_from_dir(g_hires_fallback_dir, tname, &trgba, &tw, &th);
        if (!ok || !trgba || tw <= 0 || th <= 0 ||
            (tw % GUIMO_HIRES_TRUNK_COLS) != 0 || (th % GUIMO_HIRES_TRUNK_ROWS) != 0) {
            free(trgba);
            trgba = NULL; tw = th = 0;
        }
    }

    uint8_t *guts[GUIMO_HIRES_TILE_MAX_BANKS] = {NULL};
    int32_t gaw[GUIMO_HIRES_TILE_MAX_BANKS] = {0}, gah[GUIMO_HIRES_TILE_MAX_BANKS] = {0};
    int32_t gtw[GUIMO_HIRES_TILE_MAX_BANKS] = {0}, gth[GUIMO_HIRES_TILE_MAX_BANKS] = {0};
    int32_t gdiv[GUIMO_HIRES_TILE_MAX_BANKS] = {0};
    uint8_t *tgut = NULL;
    int32_t tgaw = 0, tgah = 0, tgtw = 0, tgth = 0, tgdiv = 0;
    if (build_gutters) {
        int32_t est_px = hal_estimate_stage_tile_px();
        for (int32_t b = 0; b < total_banks; b++) {
            int32_t dv = hal_choose_tile_div(ws[b] / 20, est_px);
            guts[b] = hal_build_guttered_tile_atlas(rgbas[b], ws[b], hs[b], dv, false,
                                                    &gaw[b], &gah[b], &gtw[b], &gth[b]);
            gdiv[b] = dv;
        }
        if (trgba) {
            int32_t dv = hal_choose_tile_div(tw / GUIMO_HIRES_TRUNK_COLS, est_px);
            tgut = hal_build_guttered_trunk_atlas(trgba, tw, th, dv, false,
                                                  &tgaw, &tgah, &tgtw, &tgth);
            tgdiv = dv;
        }
    }

    if (g_hires_mtx) SDL_LockMutex(g_hires_mtx);
    hal_stage_free_tiles_locked();
    snprintf(g_htiles_stage_prefix, sizeof(g_htiles_stage_prefix), "%s", stage_prefix);
    g_htiles_stage_req_banks   = num_banks;
    g_htiles_stage_extra_banks = extra_banks;
    g_htiles_stage_num_banks   = total_banks;
    for (int32_t b = 0; b < total_banks; b++) {
        g_htiles_stage_rgba[b]    = rgbas[b];
        g_htiles_stage_w[b]       = ws[b];
        g_htiles_stage_h[b]       = hs[b];
        g_htiles_stage_id[b]      = g_hires_next_id++;
        if (g_hires_next_id == 0) g_hires_next_id = 1;
        g_htiles_stage_gut[b]     = guts[b];
        g_htiles_stage_gut_aw[b]  = gaw[b];
        g_htiles_stage_gut_ah[b]  = gah[b];
        g_htiles_stage_gut_tw[b]  = gtw[b];
        g_htiles_stage_gut_th[b]  = gth[b];
        g_htiles_stage_gut_div[b] = gdiv[b];
    }
    if (trgba) {
        g_htiles_stage_trunk_rgba    = trgba;
        g_htiles_stage_trunk_w       = tw;
        g_htiles_stage_trunk_h       = th;
        g_htiles_stage_trunk_id      = g_hires_next_id++;
        if (g_hires_next_id == 0) g_hires_next_id = 1;
        g_htiles_stage_trunk_gut     = tgut;
        g_htiles_stage_trunk_gut_aw  = tgaw;
        g_htiles_stage_trunk_gut_ah  = tgah;
        g_htiles_stage_trunk_gut_tw  = tgtw;
        g_htiles_stage_trunk_gut_th  = tgth;
        g_htiles_stage_trunk_gut_div = tgdiv;
    }
    if (g_hires_mtx) SDL_UnlockMutex(g_hires_mtx);
    return true;
}

void guimo_hal_hires_stage_preload(const char *bg_name, const char *tile_prefix, int32_t num_banks)
{
    if (!g_hires_enabled || g_headless)
        return;
    if (guimo_rec_is_recording() || guimo_rec_is_replaying())
        return;
    uint64_t t0 = hal_env_enabled("GUIMO_HAL_DIAG") ? hal_now_us() : 0;
    SDL_AtomicSet(&g_hires_prewarm_pause, 1);

    bool any_loaded = false;
    if (bg_name && *bg_name) {
        const uint8_t *rgba = NULL;
        int32_t w = 0, h = 0;
        uint32_t id = 0;
        if (hal_stage_ensure_bg(bg_name, &rgba, &w, &h, &id))
            any_loaded = true;
    }
    if (tile_prefix && *tile_prefix && num_banks > 0) {
        if (hal_stage_ensure_tiles(tile_prefix, num_banks, true))
            any_loaded = true;
    }
    if (any_loaded)
        SDL_AtomicSet(&g_stage_preupload_pending, 1);

    SDL_AtomicSet(&g_hires_prewarm_pause, 0);
    if (t0) {
        fprintf(stderr, "guimo_hal: hires_stage_preload bg=%s tiles=%s(%d) est_tile_px=%d ms=%.1f\n",
                bg_name ? bg_name : "-", tile_prefix ? tile_prefix : "-",
                (int)num_banks, (int)hal_estimate_stage_tile_px(),
                (double)(hal_now_us() - t0) / 1000.0);
    }
}

bool guimo_hal_hires_stage_bg_begin(const char *asset_name)
{
    guimo_hal_hires_stage_bg_end();
    if (!g_hires_enabled || g_headless || !asset_name || !*asset_name)
        return false;
    if (guimo_rec_is_recording() || guimo_rec_is_replaying())
        return false;
    const uint8_t *rgba = NULL;
    int32_t w = 0, h = 0;
    uint32_t id = 0;
    if (!hal_stage_ensure_bg(asset_name, &rgba, &w, &h, &id) || !rgba || w <= 0 || h <= 0)
        return false;
    g_sbg_loaded   = true;
    g_sbg_frame_on = false;
    g_sbg_rgba     = rgba;
    g_sbg_w        = w;
    g_sbg_h        = h;
    g_sbg_asset_id = id;
    g_sbg_u0 = 0.0f; g_sbg_v0 = 0.0f; g_sbg_u1 = 1.0f; g_sbg_v1 = 1.0f;
    g_sbg_vx0 = 0.0f; g_sbg_vy0 = 0.0f; g_sbg_vx1 = 1.0f; g_sbg_vy1 = 1.0f;
    g_game_sbg_seq++;
    g_game_sbg_pos_seq++;
    return true;
}

bool guimo_hal_hires_stage_bg_active(void)
{
    return g_sbg_loaded && g_hires_enabled && !g_headless && g_sbg_rgba != NULL &&
           !guimo_rec_is_recording() && !guimo_rec_is_replaying();
}

void guimo_hal_hires_stage_bg_set_view(float u0, float v0, float u1, float v1,
                                       float vx0, float vy0, float vx1, float vy1)
{
    if (!g_sbg_loaded)
        return;
    g_sbg_frame_on = true;
    g_sbg_u0  = u0;  g_sbg_v0  = v0;  g_sbg_u1  = u1;  g_sbg_v1  = v1;
    g_sbg_vx0 = vx0; g_sbg_vy0 = vy0; g_sbg_vx1 = vx1; g_sbg_vy1 = vy1;
    g_game_sbg_pos_seq++;
}

void guimo_hal_hires_stage_bg_disable_frame(void)
{
    if (g_sbg_frame_on) {
        g_sbg_frame_on = false;
        g_game_sbg_pos_seq++;
    }
}

void guimo_hal_hires_stage_bg_end(void)
{
    hal_voyage_force_reset();
    if (!g_sbg_loaded && !g_sbg_frame_on && !g_sbg_rgba)
        return;
    g_sbg_loaded   = false;
    g_sbg_frame_on = false;
    g_sbg_rgba     = NULL;
    g_sbg_w        = 0;
    g_sbg_h        = 0;
    g_game_sbg_pos_seq++;
    if (g_decoupled && g_pres_mtx) {
        SDL_LockMutex(g_pres_mtx);
        g_shared_sbg_on = false;
        g_shared_sbg_pos_seq = g_game_sbg_pos_seq;
        if (g_frame_cond)
            SDL_CondSignal(g_frame_cond);
        SDL_UnlockMutex(g_pres_mtx);
    }
}

void guimo_hal_hires_tiles_reset_map(void)
{
    memset(g_htile_slot_to_orig, 0xFF, sizeof(g_htile_slot_to_orig));
}

void guimo_hal_hires_tiles_record_slot(int32_t bank, int32_t slot, uint16_t orig_tile)
{
    if (bank < 0 || bank >= GUIMO_HIRES_TILE_MAX_BANKS || slot < 0 || slot >= 256)
        return;
    g_htile_slot_to_orig[bank][slot] = orig_tile;
}

bool guimo_hal_hires_tiles_begin(const char *stage_prefix, int32_t num_banks)
{
    guimo_hal_hires_tiles_end();
    if (!g_hires_enabled || g_headless || !stage_prefix || !*stage_prefix ||
        num_banks <= 0 || num_banks > GUIMO_HIRES_TILE_MAX_BANKS)
        return false;
    if (guimo_rec_is_recording() || guimo_rec_is_replaying())
        return false;

    if (!hal_stage_ensure_tiles(stage_prefix, num_banks, false))
        return false;

    /* Lazily allocate overscan HUD triple buffer if --overscan is enabled. */
    if (g_overscan_flag && !g_tile_hud_buf[0]) {
        size_t sz = (size_t)GUIMO_OV_MAX_W * (size_t)GUIMO_OV_MAX_H;
        g_tile_hud_buf[0] = (uint8_t *)calloc(sz, 1u);
        g_tile_hud_buf[1] = (uint8_t *)calloc(sz, 1u);
        g_tile_hud_buf[2] = (uint8_t *)calloc(sz, 1u);
    }

    if (g_hires_mtx) SDL_LockMutex(g_hires_mtx);
    int32_t total_banks = g_htiles_stage_num_banks;
    int32_t extra_banks = g_htiles_stage_extra_banks;
    g_htiles_loaded    = true;
    g_htiles_num_banks = total_banks;
    for (int32_t b = 0; b < total_banks; b++) {
        g_htiles_bank_rgba[b] = g_htiles_stage_rgba[b];
        g_htiles_bank_w[b]    = g_htiles_stage_w[b];
        g_htiles_bank_h[b]    = g_htiles_stage_h[b];
        g_htiles_bank_id[b]   = g_htiles_stage_id[b];
    }

    /* Optional world-space seamless tall trunk strip (<stage_prefix>_trunk.bmp, 3x8 tiles). */
    g_htiles_trunk_rgba = g_htiles_stage_trunk_rgba;
    g_htiles_trunk_w    = g_htiles_stage_trunk_w;
    g_htiles_trunk_h    = g_htiles_stage_trunk_h;
    g_htiles_trunk_id   = g_htiles_stage_trunk_id;
    if (g_hires_mtx) SDL_UnlockMutex(g_hires_mtx);
    g_htiles_base_banks     = num_banks;
    g_htiles_surface_lava48 = (strcmp(stage_prefix, "tiles_surface") == 0 &&
                               extra_banks == 2 && total_banks >= num_banks + 2);
    g_htiles_lava_seq       = 0;
    g_htiles_lava_last_k    = -1;
    g_htiles_lava_subtick   = 0;
    memset(g_htiles_trunk_rule, 0, sizeof(g_htiles_trunk_rule));
    if (g_htiles_trunk_rgba && g_htiles_trunk_id != 0) {
        if (strcmp(stage_prefix, "tiles_forest") == 0) {
                /* Forest Village trunk tile rules: (col+1) for plain trunk,
                 * 0x80|(col+1) for trunk + transparent feature overlay. */
                #define SET_FOREST_TRUNK(bk, tx, ty, col, ov) \
                    g_htiles_trunk_rule[(bk) * 240 + (ty) * 20 + (tx)] = \
                        (uint8_t)(((col) + 1) | ((ov) ? 0x80u : 0u))
                /* Plain trunk tiles (zero difference from BK2(0..2,1..2)) */
                SET_FOREST_TRUNK(2,  0,  1, 0, 0); SET_FOREST_TRUNK(2,  1,  1, 1, 0); SET_FOREST_TRUNK(2,  2,  1, 2, 0);
                SET_FOREST_TRUNK(2,  0,  2, 0, 0); SET_FOREST_TRUNK(2,  1,  2, 1, 0); SET_FOREST_TRUNK(2,  2,  2, 2, 0);
                SET_FOREST_TRUNK(2,  3,  1, 0, 0); SET_FOREST_TRUNK(2,  3,  2, 0, 0);
                SET_FOREST_TRUNK(2,  5,  3, 2, 0); SET_FOREST_TRUNK(2,  5,  4, 2, 0);
                SET_FOREST_TRUNK(2,  5, 11, 1, 0);
                /* Right protruding branch stub */
                SET_FOREST_TRUNK(2,  4,  1, 1, 1); SET_FOREST_TRUNK(2,  5,  1, 2, 1);
                SET_FOREST_TRUNK(2,  4,  2, 1, 1); SET_FOREST_TRUNK(2,  5,  2, 2, 1);
                /* Left protruding branch stub */
                SET_FOREST_TRUNK(2,  3,  3, 0, 1); SET_FOREST_TRUNK(2,  4,  3, 1, 1);
                SET_FOREST_TRUNK(2,  3,  4, 0, 1); SET_FOREST_TRUNK(2,  4,  4, 1, 1);
                /* Side-branch gnarled flares */
                SET_FOREST_TRUNK(2,  7,  2, 0, 1); SET_FOREST_TRUNK(2,  7,  3, 0, 1);
                SET_FOREST_TRUNK(2,  9,  2, 2, 1); SET_FOREST_TRUNK(2,  9,  3, 2, 1);
                /* Under-log / under-roof drop shadows */
                SET_FOREST_TRUNK(2,  3,  5, 0, 1); SET_FOREST_TRUNK(2,  4,  5, 1, 1); SET_FOREST_TRUNK(2,  5,  5, 2, 1);
                SET_FOREST_TRUNK(2,  6,  6, 0, 1); SET_FOREST_TRUNK(2,  7,  6, 1, 1); SET_FOREST_TRUNK(2,  8,  6, 2, 1);
                /* Oval knothole + animated blinking-eye frames */
                SET_FOREST_TRUNK(2,  0,  9, 0, 1); SET_FOREST_TRUNK(2,  1,  9, 1, 1); SET_FOREST_TRUNK(2,  2,  9, 2, 1);
                SET_FOREST_TRUNK(2,  0, 10, 0, 1); SET_FOREST_TRUNK(2,  1, 10, 1, 1); SET_FOREST_TRUNK(2,  2, 10, 2, 1);
                SET_FOREST_TRUNK(2,  3,  7, 1, 1); SET_FOREST_TRUNK(2,  4,  7, 1, 1); SET_FOREST_TRUNK(2,  5,  7, 1, 1);
                /* Straw crowns & treehouse mid-roof trunks */
                SET_FOREST_TRUNK(2,  6,  7, 0, 1); SET_FOREST_TRUNK(2,  7,  7, 1, 1); SET_FOREST_TRUNK(2,  8,  7, 2, 1);
                SET_FOREST_TRUNK(1, 14,  0, 0, 1); SET_FOREST_TRUNK(1, 15,  0, 1, 1); SET_FOREST_TRUNK(1, 16,  0, 2, 1);
                SET_FOREST_TRUNK(1, 14,  4, 0, 1); SET_FOREST_TRUNK(1, 15,  4, 1, 1); SET_FOREST_TRUNK(1, 16,  4, 2, 1);
                /* Bottom horizontal log-bridge junctions */
                SET_FOREST_TRUNK(2,  4, 11, 0, 1); SET_FOREST_TRUNK(2,  6, 11, 2, 1);
                /* Giant canopy tree trunk bases (BK3, BK4, BK5) feathered onto world-space trunk */
                SET_FOREST_TRUNK(3,  7,  8, 0, 1); SET_FOREST_TRUNK(3,  8,  8, 1, 1); SET_FOREST_TRUNK(3,  9,  8, 2, 1);
                SET_FOREST_TRUNK(4,  8,  9, 0, 1); SET_FOREST_TRUNK(4,  9,  9, 1, 1); SET_FOREST_TRUNK(4, 10,  9, 2, 1);
                SET_FOREST_TRUNK(5,  5,  4, 0, 1); SET_FOREST_TRUNK(5,  6,  4, 1, 1); SET_FOREST_TRUNK(5,  7,  4, 2, 1);
                #undef SET_FOREST_TRUNK
            }
    }

    g_htiles_cnt[0] = 0;
    g_htiles_cnt[1] = 0;
    g_htiles_hud_writing = false;
    g_tile_hud_active = false;
    g_tile_hud_dirty = false;
    g_vga_hud_active = false;
    g_game_htiles_seq++;
    return true;
}

bool guimo_hal_hires_tiles_active(void)
{
    return g_htiles_loaded && g_hires_enabled && !g_headless && g_htiles_num_banks > 0 &&
           !guimo_rec_is_recording() && !guimo_rec_is_replaying();
}

void guimo_hal_hires_tiles_clear_frame(int32_t virt_w, int32_t virt_h,
                                       int32_t clip_x, int32_t clip_y,
                                       int32_t clip_w, int32_t clip_h)
{
    if (!g_htiles_loaded)
        return;
    g_htiles_vw     = (virt_w > 0) ? virt_w : GUIMO_SCREEN_W;
    g_htiles_vh     = (virt_h > 0) ? virt_h : GUIMO_SCREEN_H;
    g_htiles_clip_x = clip_x;
    g_htiles_clip_y = clip_y;
    g_htiles_clip_w = (clip_w > 0) ? clip_w : g_htiles_vw;
    g_htiles_clip_h = (clip_h > 0) ? clip_h : g_htiles_vh;
    g_htiles_cnt[0] = 0;
    g_htiles_cnt[1] = 0;
    g_htiles_hud_writing = false;
    g_tile_hud_active = false;
    g_vga_hud_active = false;
    g_game_htiles_seq++;
}

void guimo_hal_hires_tiles_push_slot(int32_t layer, int32_t bank, int32_t slot,
                                     int32_t sx, int32_t sy, int32_t wx, int32_t wy)
{
    if (!g_htiles_loaded || (layer != 0 && layer != 1))
        return;
    if (bank < 0 || bank >= g_htiles_num_banks || slot < 0 || slot >= 256)
        return;
    uint16_t orig = g_htile_slot_to_orig[bank][slot];
    if (orig == 0xFFFFu)
        return;
    if (g_htiles_trunk_id != 0 && orig < 2400u) {
        uint8_t rule = g_htiles_trunk_rule[orig];
        if (rule != 0u) {
            int32_t tcol = (int32_t)(rule & 0x0Fu) - 1;
            int32_t tree_x = wx - tcol;
            int32_t trow = (int32_t)((uint32_t)(wy + tree_x * 5) & 7u);
            if (g_htiles_cnt[layer] < GUIMO_HIRES_TILES_MAX) {
                GuimoHiresTileDraw *tt = &g_htiles_list[layer][g_htiles_cnt[layer]++];
                tt->sx   = (int16_t)sx;
                tt->sy   = (int16_t)sy;
                tt->bank = (uint8_t)GUIMO_HIRES_TILE_TRUNK_BANK;
                tt->col  = (uint8_t)tcol;
                tt->row  = (uint8_t)trow;
                tt->pad  = 0;
            }
            if ((rule & 0x80u) == 0u)
                return;
        }
    }
    int32_t ob = (int32_t)(orig / 240u);
    int32_t rem = (int32_t)(orig % 240u);
    int32_t orow = rem / 20;
    int32_t ocol = rem % 20;
    if (g_htiles_surface_lava48 && ob == 3 && ocol < 12 &&
        (orow == 0 || orow == 1 || orow == 4)) {
        /* Phase-locked 48-frame precomputed lava swap (zero runtime morphing cost):
         * SURFACE.MAA steps k=0..5 every 8 ticks; interpolate subtick 0..7 in between. */
        int32_t k = ocol >> 1;
        if (g_htiles_lava_seq != g_game_htiles_seq) {
            g_htiles_lava_seq = g_game_htiles_seq;
            if (k != g_htiles_lava_last_k) {
                g_htiles_lava_last_k  = k;
                g_htiles_lava_subtick = 0;
            } else {
                float pf = 1.0f;
                bool pg = false;
                hal_stage_pal_fade_gray(g_palette_argb, g_voyage_active, &pf, &pg);
                if (!pg && g_htiles_lava_subtick < 7)
                    g_htiles_lava_subtick++;
            }
        }
        int32_t sf = k * 8 + g_htiles_lava_subtick;
        int32_t lf = sf % 24;
        int32_t rk = (orow == 4) ? 2 : orow;
        ob   = g_htiles_base_banks + (sf / 24);
        ocol = (lf % 8) * 2 + (ocol & 1);
        orow = (lf / 8) * 3 + rk;
    }
    if (ob < 0 || ob >= g_htiles_num_banks)
        return;
    if (g_htiles_cnt[layer] >= GUIMO_HIRES_TILES_MAX)
        return;
    GuimoHiresTileDraw *td = &g_htiles_list[layer][g_htiles_cnt[layer]++];
    td->sx   = (int16_t)sx;
    td->sy   = (int16_t)sy;
    td->bank = (uint8_t)ob;
    td->col  = (uint8_t)ocol;
    td->row  = (uint8_t)orow;
    td->pad  = 0;
}

void guimo_hal_hires_tiles_begin_hud_layer(void)
{
    if (!g_htiles_loaded || !g_overscan_flag || !g_tile_hud_buf[g_tile_hud_game_idx])
        return;
    if (g_ov_w > 0 && g_ov_h > 0) {
        if (g_tile_hud_w != g_ov_w || g_tile_hud_h != g_ov_h) {
            /* Viewport dimensions changed: zero all 3 buffers cleanly once. */
            size_t sz = (size_t)g_ov_w * (size_t)g_ov_h;
            for (int k = 0; k < 3; k++) {
                if (g_tile_hud_buf[k])
                    memset(g_tile_hud_buf[k], 0, sz);
            }
            g_tile_hud_w = g_ov_w;
            g_tile_hud_h = g_ov_h;
        } else {
            /* Clear ONLY the 3 compact HUD corner boxes (~32 KB vs 1.05 MB at 1x). */
            hal_tile_hud_clear_corners(g_tile_hud_buf[g_tile_hud_game_idx], g_ov_w, g_ov_h);
        }
    }
    g_htiles_hud_writing = true;
}

void guimo_hal_hires_tiles_end_hud_layer(void)
{
    g_htiles_hud_writing = false;
}

void guimo_hal_hires_tiles_capture_vga_hud(const uint8_t *src, int32_t stride)
{
    if (!g_htiles_loaded || !src || stride < GUIMO_VIEW_W)
        return;
    memset(g_vga_hud_buf, 0, sizeof(g_vga_hud_buf));
    uint8_t *dst = g_vga_hud_buf + 4 * GUIMO_SCREEN_W;
    for (int y = 0; y < GUIMO_VIEW_H; y++)
        memcpy(dst + y * GUIMO_SCREEN_W, src + y * stride, GUIMO_VIEW_W);
    g_vga_hud_active = true;
    g_game_vga_hud_seq++;
}

void guimo_hal_hires_tiles_end(void)
{
    hal_voyage_force_reset();
    if (!g_htiles_loaded && g_htiles_num_banks == 0 && !g_tile_hud_active && !g_vga_hud_active)
        return;
    g_htiles_loaded = false;
    g_htiles_num_banks = 0;
    g_htiles_cnt[0] = 0;
    g_htiles_cnt[1] = 0;
    g_htiles_hud_writing = false;
    g_tile_hud_active = false;
    g_tile_hud_dirty = false;
    g_vga_hud_active = false;
    for (int b = 0; b < GUIMO_HIRES_TILE_MAX_BANKS; b++) {
        g_htiles_bank_rgba[b] = NULL;
        g_htiles_bank_w[b] = 0;
        g_htiles_bank_h[b] = 0;
        g_htiles_bank_id[b] = 0;
    }
    g_htiles_trunk_rgba = NULL;
    g_htiles_trunk_w    = 0;
    g_htiles_trunk_h    = 0;
    g_htiles_trunk_id   = 0;
    memset(g_htiles_trunk_rule, 0, sizeof(g_htiles_trunk_rule));
    g_htiles_base_banks     = 0;
    g_htiles_surface_lava48 = false;
    g_htiles_lava_seq       = 0;
    g_htiles_lava_last_k    = -1;
    g_htiles_lava_subtick   = 0;
    g_game_htiles_seq++;
    if (g_decoupled && g_pres_mtx) {
        SDL_LockMutex(g_pres_mtx);
        g_shared_htiles_on = false;
        g_shared_htiles_num_banks = 0;
        g_shared_htiles_trunk_rgba = NULL;
        g_shared_htiles_trunk_w    = 0;
        g_shared_htiles_trunk_h    = 0;
        g_shared_htiles_trunk_id   = 0;
        g_shared_htiles_cnt[0] = 0;
        g_shared_htiles_cnt[1] = 0;
        g_shared_htiles_seq = g_game_htiles_seq;
        g_shared_tile_hud_active = false;
        g_shared_vga_hud_active = false;
        if (g_frame_cond)
            SDL_CondSignal(g_frame_cond);
        SDL_UnlockMutex(g_pres_mtx);
    }
}

void guimo_hal_hires_voyage_begin(const uint8_t saved_pal768[768],
                                  const uint8_t voyage_pal768[768])
{
    (void)voyage_pal768;
    if (!saved_pal768)
        return;
    if (g_voyage_refcount == 0) {
        hal_voyage_build_table(saved_pal768);
        g_voyage_lut_pal_seq = 0;
        g_voyage_lut_sig = 0;
    }
    g_voyage_refcount++;
    g_voyage_active = true;
    hal_voyage_refresh_lut_game();
    g_voyage_seq++;
    if (g_decoupled && g_pres_mtx) {
        SDL_LockMutex(g_pres_mtx);
        g_shared_voyage_active = (g_voyage_active && g_voyage_lut_valid);
        memcpy(g_shared_voyage_lut, g_voyage_lut_rgba, sizeof(g_shared_voyage_lut));
        g_shared_voyage_sig = g_voyage_lut_sig;
        g_shared_voyage_seq = g_voyage_seq;
        if (g_frame_cond)
            SDL_CondSignal(g_frame_cond);
        SDL_UnlockMutex(g_pres_mtx);
    }
}

void guimo_hal_hires_voyage_end(void)
{
    if (g_voyage_refcount > 0)
        g_voyage_refcount--;
    if (g_voyage_refcount > 0)
        return;
    hal_voyage_force_reset();
}

void guimo_hal_set_quit_unwind(void (*fn)(int status))
{
    g_quit_unwind_fn = fn;
}

static void flush_to_sdl_paced(uint64_t *next_us, uint64_t period_us, bool pace_in_decoupled)
{
    if (!hal_has_video())
        return;
    hal_voyage_refresh_lut_game();

    if (g_decoupled) {
        publish_to_presenter();
        if (pace_in_decoupled)
            hal_sleep_to_deadline(next_us, period_us);
        return;
    }

    uint64_t now = hal_now_us();
    if (*next_us == 0 || now > *next_us + 100000ULL)
        *next_us = now;

    *next_us += period_us;
    if (now >= *next_us)
        return;

    flush_to_sdl();

    now = hal_now_us();
    if (now + 1000ULL < *next_us) {
        uint32_t wait_ms = (uint32_t)((*next_us - now) / 1000ULL);
        if (wait_ms > 0)
            SDL_Delay(wait_ms);
    }
}

bool guimo_hal_init(const GuimoHalConfig *cfg)
{
    if (g_initialized)
        return true;

    memset(g_vram, 0, sizeof(g_vram));
    memset(g_argb, 0, sizeof(g_argb));
    init_default_palette();
    init_harness();
    g_quit_req = false;
    g_fake_ticks = 0;
    g_last_present_ms = 0;
    g_vga_next_us = 0;
    g_view_next_us = 0;
    g_headless = (cfg == NULL) ? true : cfg->headless;
    g_init_scale = (cfg && cfg->scale > 0) ? cfg->scale : 1;
    g_ov_frame_active = false;
    g_ov_menu_pending = false;
    g_ov_suspended = false;
    g_ov_game_dirty = false;
    g_ov_min_h = GUIMO_VIEW_H;
    g_ov_minimap_active = false;
    g_shared_ov_active = false;
    g_shared_ov_min_h = GUIMO_VIEW_H;
    g_pres_ov_active = false;
    g_pres_ov_min_h = GUIMO_VIEW_H;
    g_ov_game_idx = 0;
    g_ov_shared_idx = 1;
    g_ov_pres_idx = 2;
    g_game_pal_seq = 1;
    g_game_vram_seq = 1;
    g_shared_ov_seq = g_pres_ov_seq = 0;
    g_shared_vram_seq = g_pres_vram_seq = 0;
    g_shared_pal_seq = g_pres_pal_seq = 0;
    g_shared_mm_seq = g_pres_mm_seq = 0;
    g_voyage_refcount = 0;
    g_voyage_active = false;
    g_voyage_lut_valid = false;
    g_voyage_seq = 0;
    g_voyage_lut_pal_seq = 0;
    g_voyage_lut_sig = 0;
    g_shared_voyage_active = g_pres_voyage_active = false;
    g_shared_voyage_seq = g_pres_voyage_seq = 0;
    g_shared_voyage_sig = g_pres_voyage_sig = 0;
    g_sdl_up_sbg_voyage_sig = 0;
    g_sdl_up_tiles_voyage_sig = 0;
    g_sdl_up_trunk_voyage_sig = 0;

    if (g_overscan_flag) {
        size_t sz = (size_t)GUIMO_OV_MAX_W * (size_t)GUIMO_OV_MAX_H;
        g_ov_buf[0] = (uint8_t *)calloc(sz, 1u);
        if (!g_headless) {
            g_ov_buf[1] = (uint8_t *)calloc(sz, 1u);
            g_ov_buf[2] = (uint8_t *)calloc(sz, 1u);
        }
        g_shared_out_w = 1366;
        g_shared_out_h = 768;
        const char *res_env = getenv("GUIMO_OVERSCAN_RES");
        if (res_env && *res_env) {
            int rw = 0, rh = 0;
            if (sscanf(res_env, "%dx%d", &rw, &rh) == 2 && rw >= GUIMO_SCREEN_W && rh >= GUIMO_VIEW_H) {
                g_shared_out_w = (int32_t)rw;
                g_shared_out_h = (int32_t)rh;
            }
        }
        g_disp_mode = GUIMO_DISP_FS_KEEP_SCALE;
        g_shared_disp_mode = GUIMO_DISP_FS_KEEP_SCALE;
    }

    if (!g_headless) {
        int scale = (cfg && cfg->scale > 0) ? cfg->scale : 2;
        g_init_scale = scale;
        const char *title = (cfg && cfg->title) ? cfg->title : "Guimo (Linux Port)";
        bool no_gl = hal_env_enabled("GUIMO_NO_GL");
#ifdef __vita__
        g_window = NULL;
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER) == 0)
            g_window = SDL_CreateWindow(title, 0, 0, 960, 544, SDL_WINDOW_SHOWN);
#else
        if (no_gl) {
            /* Disable SDL2's OpenGL window framebuffer acceleration and force
             * the pure software SDL_Renderer so GUIMO_NO_GL=1 never loads
             * libGL/libGLX/Mesa/DRI or creates a GL context even on X11. */
            SDL_SetHintWithPriority(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0", SDL_HINT_OVERRIDE);
            SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "software", SDL_HINT_OVERRIDE);
        }
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER) != 0) {
            fprintf(stderr, "guimo_hal: SDL_Init failed: %s\n", SDL_GetError());
            return false;
        }
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
        if (!no_gl) {
            SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
            g_window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                        GUIMO_SCREEN_W * scale, GUIMO_SCREEN_H * scale,
                                        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_OPENGL);
        }
        if (!g_window) {
            g_window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                        GUIMO_SCREEN_W * scale, GUIMO_SCREEN_H * scale,
                                        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
        }
#endif
        if (!g_window) {
            fprintf(stderr, "guimo_hal: SDL_CreateWindow failed: %s\n", SDL_GetError());
            SDL_Quit();
            return false;
        }
#ifndef __vita__
        SDL_StartTextInput();       /* would open the on-screen keyboard on the Vita */
        if (no_gl || !hal_gl_init(g_window)) {
#else
        {
#endif
            if (no_gl) {
                g_renderer = SDL_CreateRenderer(g_window, -1, SDL_RENDERER_SOFTWARE);
            } else {
                Uint32 rflags = SDL_RENDERER_ACCELERATED | (g_no_vsync ? 0u : SDL_RENDERER_PRESENTVSYNC);
                g_renderer = SDL_CreateRenderer(g_window, -1, rflags);
                if (!g_renderer)
                    g_renderer = SDL_CreateRenderer(g_window, -1, SDL_RENDERER_SOFTWARE);
            }
            if (g_renderer)
                SDL_RenderSetLogicalSize(g_renderer, GUIMO_SCREEN_W, GUIMO_SCREEN_H);
            g_texture = g_renderer ? SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ARGB8888,
                                                       SDL_TEXTUREACCESS_STREAMING,
                                                       GUIMO_SCREEN_W, GUIMO_SCREEN_H) : NULL;
            if (!g_renderer || !g_texture) {
                guimo_hal_shutdown();
                return false;
            }
            if (g_overscan_flag) {
                size_t sz = (size_t)GUIMO_OV_MAX_W * (size_t)GUIMO_OV_MAX_H;
                g_ov_argb = (uint32_t *)calloc(sz, sizeof(uint32_t));
            }
        }
        if (hal_env_enabled("GUIMO_HAL_DIAG")) {
            SDL_RendererInfo rinfo;
            const char *rname = "none";
            if (g_renderer && SDL_GetRendererInfo(g_renderer, &rinfo) == 0 && rinfo.name)
                rname = rinfo.name;
            const char *vdrv = SDL_GetCurrentVideoDriver();
            fprintf(stderr, "guimo_hal: video=%s backend=%s renderer=%s no_gl=%d gl=%d\n",
                    vdrv ? vdrv : "none",
                    g_use_gl ? "gl" : "sdl_renderer",
                    rname,
                    no_gl ? 1 : 0,
                    g_use_gl ? 1 : 0);
        }
        int ww = 0, wh = 0;
        SDL_GetWindowSize(g_window, &ww, &wh);
        g_win_w = (int32_t)ww;
        g_win_h = (int32_t)wh;
        g_saved_win_w = g_win_w;
        g_saved_win_h = g_win_h;
        g_disp_mode = GUIMO_DISP_WINDOWED;
        g_swallow_enter_up = false;
        g_win_resizable = (SDL_GetWindowFlags(g_window) & SDL_WINDOW_RESIZABLE) != 0;

        int disp_idx = SDL_GetWindowDisplayIndex(g_window);
        SDL_DisplayMode dm;
        g_refresh_hz = 60;
        if (disp_idx >= 0 && SDL_GetCurrentDisplayMode(disp_idx, &dm) == 0) {
            if (dm.refresh_rate > 0)
                g_refresh_hz = (int32_t)dm.refresh_rate;
            if (g_overscan_flag && dm.w > 0 && dm.h > 0) {
                g_shared_out_w = (int32_t)dm.w;
                g_shared_out_h = (int32_t)dm.h;
            }
        }
        g_smooth_vdiv = hal_compute_smooth_vdiv(g_refresh_hz);
        if (g_smooth && !g_speed_explicit) {
            double locked_hz = (g_smooth_vdiv > 0)
                                   ? ((double)g_refresh_hz / (double)g_smooth_vdiv)
                                   : 60.0;
            g_speed = locked_hz / 62.5;
        }
        if (g_overscan_flag) {
            g_disp_mode = GUIMO_DISP_FS_KEEP_SCALE;
            g_shared_disp_mode = GUIMO_DISP_FS_KEEP_SCALE;
            SDL_SetWindowFullscreen(g_window, SDL_WINDOW_FULLSCREEN_DESKTOP);
            if (g_renderer)
                SDL_RenderSetLogicalSize(g_renderer, 0, 0);
            SDL_ShowCursor(SDL_DISABLE);
        }
    }

    g_initialized = true;
    hal_srgb_lut_init();
    if (!g_hires_mtx)
        g_hires_mtx = SDL_CreateMutex();
    hal_hires_prewarm_start();
    return true;
}

#ifdef __vita__
/* Called from the presenter loop with g_pres_mtx held. */
static void hal_vita_key(uint8_t sc, bool down)
{
    uint32_t next = (g_key_tail + 1u) & 255u;
    if (next != g_key_head) {
        g_key_q[g_key_tail].sc = sc;
        g_key_q[g_key_tail].down = down ? 1u : 0u;
        g_key_tail = next;
    }
    if (down)
        hal_ascii_push_unlocked(at_scancode_to_ascii(sc));
}
#endif

typedef struct DecoupledWrap {
    int (*fn)(void *);
    void *ud;
    int   rc;
} DecoupledWrap;

static int SDLCALL decoupled_game_trampoline(void *arg)
{
    DecoupledWrap *w = (DecoupledWrap *)arg;
    w->rc = w->fn(w->ud);
    g_game_done = true;
    return w->rc;
}

int guimo_hal_run_decoupled(int (*game_fn)(void *userdata), void *userdata)
{
    if (!game_fn)
        return 1;
    /* Headless and non-realtime replays run single-threaded for determinism. */
    if (!hal_has_video() ||
        (guimo_rec_is_replaying() && !guimo_rec_is_realtime())) {
        return game_fn(userdata);
    }

    g_pres_mtx = SDL_CreateMutex();
    if (!g_pres_mtx)
        return game_fn(userdata);
    if (g_perf_path && !g_perf_mtx)
        g_perf_mtx = SDL_CreateMutex();
    g_vsync_cond = SDL_CreateCond();
    g_frame_cond = SDL_CreateCond();
    g_vsync_seq = 0;
    g_hud_win_t0_us = 0;
    g_hud_last_p_us = 0;
    g_hud_p_frames = 0;
    g_hud_g_last = 0;
    g_hud_game_frames = 0;
    g_hud_dup_cnt = 0;
    g_hud_skip_cnt = 0;
    g_hud_max_dt_us = 0;
    g_hud_seq_init = false;
    g_game_vsync_locked = false;

    memcpy(g_shared_vram, g_vram, sizeof(g_vram));
    memcpy(g_shared_pal, g_palette_argb, sizeof(g_palette_argb));
    g_key_head = 0;
    g_key_tail = 0;
    g_ascii_head = 0;
    g_ascii_tail = 0;
    g_shared_quit = false;
    g_game_done = false;
    g_decoupled = true;

    DecoupledWrap wrap = { game_fn, userdata, 0 };
#ifdef __vita__
    SDL_Thread *th = SDL_CreateThreadWithStackSize(decoupled_game_trampoline, "guimo_game",
                                                   2u * 1024u * 1024u, &wrap);
#else
    SDL_Thread *th = SDL_CreateThread(decoupled_game_trampoline, "guimo_game", &wrap);
#endif
    if (!th) {
        g_decoupled = false;
        if (g_frame_cond) { SDL_DestroyCond(g_frame_cond); g_frame_cond = NULL; }
        if (g_vsync_cond) { SDL_DestroyCond(g_vsync_cond); g_vsync_cond = NULL; }
        SDL_DestroyMutex(g_pres_mtx);
        g_pres_mtx = NULL;
        return game_fn(userdata);
    }

    /* Main thread: steady hardware-VSync (or immediate --no-vsync) presentation + SDL event pump. */
    uint64_t quit_req_us = 0;
    bool watchdog_abort = false;
    while (!g_game_done) {
        int clear_ow = 0, clear_oh = 0;
        uint64_t pre_wait_us = 0;
        if (g_use_gl && !g_no_vsync && quit_req_us == 0) {
            /* Acquire GL backbuffer & wait for VSync BEFORE latching shared game frame. */
            pre_wait_us = hal_gl_begin_frame(&clear_ow, &clear_oh);
        }

        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) {
                SDL_LockMutex(g_pres_mtx);
                g_shared_quit = true;
                if (g_vsync_cond) SDL_CondBroadcast(g_vsync_cond);
                if (g_frame_cond) SDL_CondBroadcast(g_frame_cond);
                SDL_UnlockMutex(g_pres_mtx);
                g_quit_req = true;
                if (quit_req_us == 0)
                    quit_req_us = hal_now_us();
            } else if (ev.type == SDL_WINDOWEVENT &&
                       (ev.window.event == SDL_WINDOWEVENT_RESIZED ||
                        ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)) {
                g_win_w = (int32_t)ev.window.data1;
                g_win_h = (int32_t)ev.window.data2;
            } else if (ev.type == SDL_TEXTINPUT) {
                hal_ascii_push_sdl_event(&ev);
            } else if (ev.type == SDL_KEYDOWN || ev.type == SDL_KEYUP) {
                if (hal_handle_alt_enter(&ev))
                    continue;
                if (ev.type == SDL_KEYDOWN)
                    hal_ascii_push_sdl_event(&ev);
                if (ev.type == SDL_KEYDOWN && ev.key.repeat)
                    continue;
                uint8_t sc = sdl_to_at_scancode(ev.key.keysym.scancode);
                if (sc) {
                    SDL_LockMutex(g_pres_mtx);
                    uint32_t next = (g_key_tail + 1u) & 255u;
                    if (next != g_key_head) {
                        g_key_q[g_key_tail].sc = sc;
                        g_key_q[g_key_tail].down = (ev.type == SDL_KEYDOWN) ? 1u : 0u;
                        g_key_tail = next;
                    }
                    SDL_UnlockMutex(g_pres_mtx);
                }
            }
        }

#ifdef __vita__
        SDL_LockMutex(g_pres_mtx);
        vita_pad_poll(g_in_stage, hal_now_us(), hal_vita_key);
        SDL_UnlockMutex(g_pres_mtx);
#endif

        if (quit_req_us != 0) {
            SDL_LockMutex(g_pres_mtx);
            if (g_vsync_cond) SDL_CondBroadcast(g_vsync_cond);
            SDL_UnlockMutex(g_pres_mtx);
            if (hal_now_us() - quit_req_us > 2000000ULL) {
                watchdog_abort = true;
                break;
            }
            SDL_Delay(2);
            continue;
        }

        int cur_ow = 0, cur_oh = 0;
        hal_get_output_size(&cur_ow, &cur_oh);

        SDL_LockMutex(g_pres_mtx);
        if (g_no_vsync && g_frame_cond) {
            /* In --no-vsync (VRR/FreeSync/benchmark), sleep cleanly until the game
             * publishes a new frame or palette, then present immediately. */
            bool has_new = (g_shared_pal_seq != g_pres_pal_seq) ||
                           (g_shared_voyage_seq != g_pres_voyage_seq) ||
                           (g_shared_htxt_seq != g_pres_htxt_seq) ||
                           (g_shared_sbg_pos_seq != g_pres_sbg_pos_seq) ||
                           (g_shared_htiles_seq != g_pres_htiles_seq) ||
                           (g_shared_hires_active != g_pres_hires_active) ||
                           (g_shared_hires_active && (g_shared_hires_seq != g_pres_hires_seq ||
                                                      g_shared_hires_pos_seq != g_pres_hires_pos_seq ||
                                                      g_shared_hires_fade != g_pres_hires_fade)) ||
                           (g_shared_ov_active != g_pres_ov_active) ||
                           (g_shared_ov_active ? (g_shared_ov_seq != g_pres_ov_seq ||
                                                  (g_shared_ov_minimap_active && g_shared_mm_seq != g_pres_mm_seq) ||
                                                  (g_shared_hires_active && g_shared_hires_is_sprite &&
                                                   g_shared_hires_ov_alpha > 0.0f && g_shared_vram_seq != g_pres_vram_seq))
                                               : (g_shared_vram_seq != g_pres_vram_seq));
            if (!has_new && !g_game_done && !g_shared_quit) {
                SDL_CondWaitTimeout(g_frame_cond, g_pres_mtx, 8u);
                has_new = (g_shared_pal_seq != g_pres_pal_seq) ||
                          (g_shared_voyage_seq != g_pres_voyage_seq) ||
                          (g_shared_htxt_seq != g_pres_htxt_seq) ||
                          (g_shared_sbg_pos_seq != g_pres_sbg_pos_seq) ||
                          (g_shared_htiles_seq != g_pres_htiles_seq) ||
                          (g_shared_hires_active != g_pres_hires_active) ||
                          (g_shared_hires_active && (g_shared_hires_seq != g_pres_hires_seq ||
                                                     g_shared_hires_pos_seq != g_pres_hires_pos_seq ||
                                                     g_shared_hires_fade != g_pres_hires_fade)) ||
                          (g_shared_ov_active != g_pres_ov_active) ||
                          (g_shared_ov_active ? (g_shared_ov_seq != g_pres_ov_seq ||
                                                 (g_shared_ov_minimap_active && g_shared_mm_seq != g_pres_mm_seq) ||
                                                 (g_shared_hires_active && g_shared_hires_is_sprite &&
                                                  g_shared_hires_ov_alpha > 0.0f && g_shared_vram_seq != g_pres_vram_seq))
                                              : (g_shared_vram_seq != g_pres_vram_seq));
            }
            if (!has_new) {
                if (cur_ow > 0 && cur_oh > 0) {
                    g_shared_out_w = (int32_t)cur_ow;
                    g_shared_out_h = (int32_t)cur_oh;
                }
                g_shared_disp_mode = g_disp_mode;
                SDL_UnlockMutex(g_pres_mtx);
                continue;
            }
        }
        if (cur_ow > 0 && cur_oh > 0) {
            g_shared_out_w = (int32_t)cur_ow;
            g_shared_out_h = (int32_t)cur_oh;
        }
        g_shared_disp_mode = g_disp_mode;
        g_pres_hires_active    = g_shared_hires_active;
        g_pres_hires_fade      = g_shared_hires_fade;
        g_pres_hires_fit       = g_shared_hires_fit;
        g_pres_hires_fill_h    = g_shared_hires_fill_h;
        g_pres_hires_is_sprite = g_shared_hires_is_sprite;
        g_pres_hires_virt_w    = g_shared_hires_virt_w;
        g_pres_hires_virt_h    = g_shared_hires_virt_h;
        g_pres_hires_spr_x     = g_shared_hires_spr_x;
        g_pres_hires_spr_y     = g_shared_hires_spr_y;
        g_pres_hires_spr_w     = g_shared_hires_spr_w;
        g_pres_hires_spr_h     = g_shared_hires_spr_h;
        g_pres_hires_ov_alpha  = g_shared_hires_ov_alpha;
        g_pres_hires_ov_screen = g_shared_hires_ov_screen;
        g_pres_hires_ov_x      = g_shared_hires_ov_x;
        g_pres_hires_ov_y      = g_shared_hires_ov_y;
        g_pres_hires_underlay_ov = g_shared_hires_underlay_ov;
        g_pres_hires_overlay_ov  = g_shared_hires_overlay_ov;
        g_pres_hires_grayscale   = g_shared_hires_grayscale;
        g_pres_hires_pos_seq   = g_shared_hires_pos_seq;
        if (g_pres_hires_active && g_shared_hires_rgba && g_shared_hires_seq != g_pres_hires_seq) {
            /* Zero-copy handoff: g_hires_cache entries remain immutable until shutdown. */
            g_pres_hires_rgba     = g_shared_hires_rgba;
            g_pres_hires_asset_id = g_shared_hires_asset_id;
            g_pres_hires_w        = g_shared_hires_w;
            g_pres_hires_h        = g_shared_hires_h;
            g_pres_hires_seq      = g_shared_hires_seq;
        }
        if (g_shared_pal_seq != g_pres_pal_seq) {
            memcpy(g_pres_pal, g_shared_pal, sizeof(g_pres_pal));
            g_pres_pal_seq = g_shared_pal_seq;
        }
        g_pres_voyage_active = g_shared_voyage_active;
        if (g_shared_voyage_seq != g_pres_voyage_seq) {
            if (g_pres_voyage_active)
                memcpy(g_pres_voyage_lut, g_shared_voyage_lut, sizeof(g_pres_voyage_lut));
            g_pres_voyage_sig = g_shared_voyage_sig;
            g_pres_voyage_seq = g_shared_voyage_seq;
        }
        g_pres_ov_active = g_shared_ov_active;
        if (g_pres_ov_active) {
            if (g_shared_ov_seq != g_pres_ov_seq) {
                /* Zero-copy triple-buffered pointer swap! */
                int tmp = g_ov_pres_idx;
                g_ov_pres_idx = g_ov_shared_idx;
                g_ov_shared_idx = tmp;
                g_pres_ov_w = g_shared_ov_w;
                g_pres_ov_h = g_shared_ov_h;
                g_pres_ov_min_h = g_shared_ov_min_h;
                g_pres_ov_dirty = g_shared_ov_dirty;
                g_pres_ov_seq = g_shared_ov_seq;
            }
            g_pres_ov_minimap_active = g_shared_ov_minimap_active;
            if (g_pres_ov_minimap_active && g_shared_mm_seq != g_pres_mm_seq) {
                memcpy(g_pres_ov_minimap_pix, g_shared_ov_minimap_pix, sizeof(g_pres_ov_minimap_pix));
                memcpy(g_pres_ov_minimap_mask, g_shared_ov_minimap_mask, sizeof(g_pres_ov_minimap_mask));
                g_pres_mm_seq = g_shared_mm_seq;
            }
        } else {
            g_pres_ov_minimap_active = false;
        }
        if ((!g_pres_ov_active || (g_pres_hires_active && g_pres_hires_is_sprite && g_pres_hires_ov_alpha > 0.0f)) &&
            g_shared_vram_seq != g_pres_vram_seq) {
            memcpy(g_pres_vram, g_shared_vram, sizeof(g_pres_vram));
            g_pres_vram_seq = g_shared_vram_seq;
        }
        if (g_shared_htxt_seq != g_pres_htxt_seq) {
            g_pres_htxt_count = g_shared_htxt_count;
            g_pres_htxt_vw    = g_shared_htxt_vw;
            g_pres_htxt_vh    = g_shared_htxt_vh;
            if (g_pres_htxt_count > 0)
                memcpy(g_pres_htxt_glyphs, g_shared_htxt_glyphs, (size_t)g_pres_htxt_count * sizeof(GuimoHiresGlyph));
            g_pres_htxt_seq   = g_shared_htxt_seq;
        }
        g_pres_sbg_on  = g_shared_sbg_on;
        g_pres_sbg_u0  = g_shared_sbg_u0;  g_pres_sbg_v0  = g_shared_sbg_v0;
        g_pres_sbg_u1  = g_shared_sbg_u1;  g_pres_sbg_v1  = g_shared_sbg_v1;
        g_pres_sbg_vx0 = g_shared_sbg_vx0; g_pres_sbg_vy0 = g_shared_sbg_vy0;
        g_pres_sbg_vx1 = g_shared_sbg_vx1; g_pres_sbg_vy1 = g_shared_sbg_vy1;
        g_pres_sbg_pos_seq = g_shared_sbg_pos_seq;
        if (g_pres_sbg_on && g_shared_sbg_rgba && g_shared_sbg_seq != g_pres_sbg_seq) {
            g_pres_sbg_rgba     = g_shared_sbg_rgba;
            g_pres_sbg_w        = g_shared_sbg_w;
            g_pres_sbg_h        = g_shared_sbg_h;
            g_pres_sbg_asset_id = g_shared_sbg_asset_id;
            g_pres_sbg_seq      = g_shared_sbg_seq;
        }
        g_pres_htiles_on = g_shared_htiles_on;
        if (g_pres_htiles_on && g_shared_htiles_seq != g_pres_htiles_seq) {
            g_pres_htiles_num_banks = g_shared_htiles_num_banks;
            for (int b = 0; b < g_pres_htiles_num_banks && b < GUIMO_HIRES_TILE_MAX_BANKS; b++) {
                g_pres_htiles_bank_rgba[b] = g_shared_htiles_bank_rgba[b];
                g_pres_htiles_bank_w[b]    = g_shared_htiles_bank_w[b];
                g_pres_htiles_bank_h[b]    = g_shared_htiles_bank_h[b];
                g_pres_htiles_bank_id[b]   = g_shared_htiles_bank_id[b];
            }
            g_pres_htiles_trunk_rgba = g_shared_htiles_trunk_rgba;
            g_pres_htiles_trunk_w    = g_shared_htiles_trunk_w;
            g_pres_htiles_trunk_h    = g_shared_htiles_trunk_h;
            g_pres_htiles_trunk_id   = g_shared_htiles_trunk_id;
            g_pres_htiles_vw     = g_shared_htiles_vw;
            g_pres_htiles_vh     = g_shared_htiles_vh;
            g_pres_htiles_clip_x = g_shared_htiles_clip_x;
            g_pres_htiles_clip_y = g_shared_htiles_clip_y;
            g_pres_htiles_clip_w = g_shared_htiles_clip_w;
            g_pres_htiles_clip_h = g_shared_htiles_clip_h;
            for (int L = 0; L < 2; L++) {
                g_pres_htiles_cnt[L] = g_shared_htiles_cnt[L];
                if (g_pres_htiles_cnt[L] > 0) {
                    memcpy(g_pres_htiles_list[L], g_shared_htiles_list[L],
                           (size_t)g_pres_htiles_cnt[L] * sizeof(GuimoHiresTileDraw));
                }
            }
            g_pres_htiles_seq = g_shared_htiles_seq;
        }
        g_pres_tile_hud_active = g_shared_tile_hud_active;
        if (g_pres_tile_hud_active && g_shared_tile_hud_seq != g_pres_tile_hud_seq) {
            int tmp = g_tile_hud_pres_idx;
            g_tile_hud_pres_idx = g_tile_hud_shared_idx;
            g_tile_hud_shared_idx = tmp;
            g_pres_tile_hud_w = g_shared_tile_hud_w;
            g_pres_tile_hud_h = g_shared_tile_hud_h;
            g_pres_tile_hud_seq = g_shared_tile_hud_seq;
        }
        g_pres_vga_hud_active = g_shared_vga_hud_active;
        if (g_pres_vga_hud_active && g_shared_vga_hud_seq != g_pres_vga_hud_seq) {
            memcpy(g_pres_vga_hud_buf, g_shared_vga_hud_buf, sizeof(g_pres_vga_hud_buf));
            g_pres_vga_hud_seq = g_shared_vga_hud_seq;
        }
        /* Atomically broadcast VSync tick AFTER latching g_shared so a VSync-locked
         * game thread wakes to compute the NEXT frame with zero race condition
         * (verified 100.0% ideal 1:1 cadence, 0% dup, 0% skip). */
        g_vsync_seq++;
        if (g_vsync_cond)
            SDL_CondBroadcast(g_vsync_cond);
        SDL_UnlockMutex(g_pres_mtx);

        if (!g_use_gl && !g_pres_ov_active) {
            for (int i = 0; i < GUIMO_SCREEN_W * GUIMO_SCREEN_H; i++)
                g_argb[i] = g_pres_pal[g_pres_vram[i]];
        }
        bool already_cleared = (g_use_gl && !g_no_vsync && clear_ow > 0 && clear_oh > 0 &&
                                cur_ow == clear_ow && cur_oh == clear_oh);
        hal_render_present_argb_ex(already_cleared, pre_wait_us);
    }

    if (watchdog_abort) {
        guimo_rec_stop();
        guimo_hal_audio_shutdown();
        hal_perf_dump();
        exit(0);
    }

    int thread_rc = 0;
    SDL_WaitThread(th, &thread_rc);
    g_decoupled = false;
    if (g_frame_cond) {
        SDL_DestroyCond(g_frame_cond);
        g_frame_cond = NULL;
    }
    if (g_vsync_cond) {
        SDL_DestroyCond(g_vsync_cond);
        g_vsync_cond = NULL;
    }
    SDL_DestroyMutex(g_pres_mtx);
    g_pres_mtx = NULL;
    return wrap.rc;
}

void guimo_hal_shutdown(void)
{
    if (g_hires_prewarm_th) {
        SDL_AtomicSet(&g_hires_prewarm_stop, 1);
        SDL_WaitThread(g_hires_prewarm_th, NULL);
        g_hires_prewarm_th = NULL;
    }
    hal_perf_dump();
    guimo_hal_audio_shutdown();
    hal_gl_shutdown();
    if (g_sdl_hud_tex)   { SDL_DestroyTexture(g_sdl_hud_tex);   g_sdl_hud_tex   = NULL; }
    if (g_sdl_hires_tex)    { SDL_DestroyTexture(g_sdl_hires_tex);    g_sdl_hires_tex    = NULL; }
    if (g_sdl_hires_ov_tex) { SDL_DestroyTexture(g_sdl_hires_ov_tex); g_sdl_hires_ov_tex = NULL; }
    if (g_sdl_hires_font_tex) { SDL_DestroyTexture(g_sdl_hires_font_tex); g_sdl_hires_font_tex = NULL; g_sdl_up_hires_font_id = 0; }
    if (g_sdl_sbg_tex) { SDL_DestroyTexture(g_sdl_sbg_tex); g_sdl_sbg_tex = NULL; g_sdl_up_sbg_id = 0; g_sdl_up_sbg_gray = false; }
    for (int b = 0; b < GUIMO_HIRES_TILE_MAX_BANKS; b++) {
        if (g_sdl_tile_tex[b]) { SDL_DestroyTexture(g_sdl_tile_tex[b]); g_sdl_tile_tex[b] = NULL; }
        g_sdl_up_tile_id[b] = 0;
        g_sdl_tile_tw[b] = 0;
        g_sdl_tile_th[b] = 0;
    }
    g_sdl_up_tiles_gray = false;
    if (g_sdl_trunk_tex) { SDL_DestroyTexture(g_sdl_trunk_tex); g_sdl_trunk_tex = NULL; }
    g_sdl_up_trunk_id = 0;
    g_sdl_trunk_tw = g_sdl_trunk_th = 0;
    g_sdl_up_trunk_gray = false;
    if (g_sdl_tile_hud_tex) { SDL_DestroyTexture(g_sdl_tile_hud_tex); g_sdl_tile_hud_tex = NULL; g_sdl_tile_hud_w = g_sdl_tile_hud_h = 0; }
    if (g_sdl_vga_hud_tex) { SDL_DestroyTexture(g_sdl_vga_hud_tex); g_sdl_vga_hud_tex = NULL; }
    g_sdl_hires_w = 0;
    g_sdl_hires_h = 0;
    g_sdl_up_hires_seq = 0;
    if (g_minimap_tex)   { SDL_DestroyTexture(g_minimap_tex);   g_minimap_tex   = NULL; }
    if (g_ov_tex)        { SDL_DestroyTexture(g_ov_tex);        g_ov_tex        = NULL; }
    if (g_perf_mtx)      { SDL_DestroyMutex(g_perf_mtx);        g_perf_mtx      = NULL; }
    g_ov_tex_w = 0;
    g_ov_tex_h = 0;
    if (g_texture)  { SDL_DestroyTexture(g_texture);   g_texture  = NULL; }
    if (g_renderer) { SDL_DestroyRenderer(g_renderer); g_renderer = NULL; }
    if (g_window)   { SDL_DestroyWindow(g_window);     g_window   = NULL; }
    for (int k = 0; k < 3; k++) {
        free(g_ov_buf[k]);
        g_ov_buf[k] = NULL;
        free(g_tile_hud_buf[k]);
        g_tile_hud_buf[k] = NULL;
    }
    g_htiles_loaded = false;
    g_htiles_num_banks = 0;
    g_htiles_cnt[0] = g_htiles_cnt[1] = 0;
    g_shared_htiles_on = false;
    g_pres_htiles_on = false;
    g_htiles_hud_writing = false;
    g_tile_hud_active = g_shared_tile_hud_active = g_pres_tile_hud_active = false;
    g_vga_hud_active = g_shared_vga_hud_active = g_pres_vga_hud_active = false;
    free(g_ov_argb);            g_ov_argb            = NULL;
    for (int i = 0; i < g_hires_cache_len; i++) {
        free(g_hires_cache[i].rgba);
        g_hires_cache[i].rgba = NULL;
        g_hires_cache[i].name[0] = '\0';
        g_hires_cache[i].w = 0;
        g_hires_cache[i].h = 0;
    }
    g_hires_cache_len = 0;
    for (int i = 0; i < g_hires_ds_cache_len; i++) {
        free(g_hires_ds_cache[i].rgba);
        g_hires_ds_cache[i].rgba = NULL;
    }
    g_hires_ds_cache_len = 0;
    hal_stage_free_bg_locked();
    hal_stage_free_tiles_locked();
    SDL_AtomicSet(&g_stage_preupload_pending, 0);
    SDL_AtomicSet(&g_hires_prewarm_pause, 0);
    for (int b = 0; b < GUIMO_HIRES_TILE_MAX_BANKS; b++)
        g_sdl_tile_div[b] = 0;
    g_sdl_trunk_div = 0;
    if (g_hires_mtx) {
        SDL_DestroyMutex(g_hires_mtx);
        g_hires_mtx = NULL;
    }
    g_hires_rgba = NULL;
    g_hires_asset_id = 0;
    g_shared_hires_rgba = NULL;
    g_shared_hires_asset_id = 0;
    g_pres_hires_rgba = NULL;
    g_pres_hires_asset_id = 0;
    g_hires_active = false;
    g_hires_is_sprite = false;
    g_hires_ov_alpha = 0.0f;
    g_hires_ov_screen = false;
    g_hires_underlay_ov = false;
    g_hires_overlay_ov = false;
    g_hires_grayscale = false;
    g_shared_hires_active = false;
    g_shared_hires_is_sprite = false;
    g_shared_hires_ov_alpha = 0.0f;
    g_shared_hires_ov_screen = false;
    g_shared_hires_underlay_ov = false;
    g_shared_hires_overlay_ov = false;
    g_shared_hires_grayscale = false;
    g_pres_hires_active = false;
    g_pres_hires_is_sprite = false;
    g_pres_hires_ov_alpha = 0.0f;
    g_pres_hires_ov_screen = false;
    g_pres_hires_underlay_ov = false;
    g_pres_hires_overlay_ov = false;
    g_pres_hires_grayscale = false;
    g_sdl_up_hires_gray = false;
    g_htxt_count = 0;
    g_htxt_pending = false;
    g_shared_htxt_count = 0;
    g_pres_htxt_count = 0;
    g_hires_font_rgba = NULL;
    g_hires_font_w = g_hires_font_h = 0;
    g_hires_font_id = 0;
    g_hires_font_checked = false;
    g_hires_w = g_hires_h = 0;
    g_shared_hires_w = g_shared_hires_h = 0;
    g_pres_hires_w = g_pres_hires_h = 0;
    g_ov_frame_active = false;
    g_ov_menu_pending = false;
    g_ov_suspended = false;
    g_ov_game_dirty = false;
    g_ov_min_h = GUIMO_VIEW_H;
    g_ov_minimap_active = false;
    g_shared_ov_active = false;
    g_shared_ov_min_h = GUIMO_VIEW_H;
    g_pres_ov_active = false;
    g_pres_ov_min_h = GUIMO_VIEW_H;
    if (!g_headless && g_initialized) {
        SDL_ShowCursor(SDL_ENABLE);
        SDL_Quit();
    }
    g_disp_mode = GUIMO_DISP_WINDOWED;
    g_swallow_enter_up = false;
    g_last_present_ms = 0;
    g_initialized = false;
}

bool guimo_hal_poll_events(void)
{
    guimo_rec_poll_begin();
    harness_apply_script();
    if (guimo_rec_is_replaying()) {
        if (!g_headless && !g_decoupled) {
            SDL_Event ev;
            while (SDL_PollEvent(&ev)) {
                if (ev.type == SDL_QUIT) {
                    g_quit_req = true;
                    guimo_rec_stop();
                    exit(0);
                } else if (ev.type == SDL_KEYDOWN || ev.type == SDL_KEYUP) {
                    hal_handle_alt_enter(&ev);
                }
            }
        }
        if (g_decoupled)
            hal_check_quit_unwind();
        if (guimo_rec_replay_poll(g_85134, g_851b4, &g_last_scancode)) {
            uint32_t fc = 0, cm = 0, rm = 0;
            guimo_rec_get_stats(&fc, &cm, &rm);
            g_quit_req = true;
            if (g_decoupled && g_quit_unwind_fn)
                g_quit_unwind_fn((cm == 0 && rm == 0) ? 0 : 2);
            guimo_rec_stop();
            exit((cm == 0 && rm == 0) ? 0 : 2);
        }
        return !g_quit_req;
    }
    if (g_headless)
        return !g_quit_req;
    if (g_decoupled) {
        SDL_LockMutex(g_pres_mtx);
        while (g_key_head != g_key_tail) {
            GuimoKeyMsg m = g_key_q[g_key_head];
            g_key_head = (g_key_head + 1u) & 255u;
            g_last_scancode = m.down ? m.sc : (uint8_t)(m.sc | 0x80u);
            g_85134[m.sc] = m.down;
            g_851b4[m.sc] = m.down;
            guimo_rec_record_key(m.sc, m.down);
        }
        bool q = g_shared_quit;
        SDL_UnlockMutex(g_pres_mtx);
        if (q)
            hal_check_quit_unwind();
        return !g_quit_req;
    }
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            g_quit_req = true;
            guimo_rec_record_quit();
            guimo_rec_stop();
            exit(0);
        } else if (ev.type == SDL_TEXTINPUT) {
            hal_ascii_push_sdl_event(&ev);
        } else if (ev.type == SDL_KEYDOWN) {
            if (hal_handle_alt_enter(&ev))
                continue;
            hal_ascii_push_sdl_event(&ev);
            uint8_t sc = sdl_to_at_scancode(ev.key.keysym.scancode);
            if (sc) {
                g_last_scancode = sc;
                g_85134[sc] = 1;
                g_851b4[sc] = 1;
                guimo_rec_record_key(sc, 1);
            }
        } else if (ev.type == SDL_KEYUP) {
            if (hal_handle_alt_enter(&ev))
                continue;
            uint8_t sc = sdl_to_at_scancode(ev.key.keysym.scancode);
            if (sc) {
                g_last_scancode = (uint8_t)(sc | 0x80u);
                g_85134[sc] = 0;
                g_851b4[sc] = 0;
                guimo_rec_record_key(sc, 0);
            }
        }
    }
    return !g_quit_req;
}

int32_t guimo_hal_ascii_kbhit(void)
{
    if (g_decoupled && g_pres_mtx) {
        SDL_LockMutex(g_pres_mtx);
        bool q = g_shared_quit;
        int32_t has = (g_ascii_head != g_ascii_tail) ? 1 : 0;
        SDL_UnlockMutex(g_pres_mtx);
        if (q)
            hal_check_quit_unwind();
        return has;
    }
    if (!g_headless && g_ascii_head == g_ascii_tail)
        guimo_hal_poll_events();
    return (g_ascii_head != g_ascii_tail) ? 1 : 0;
}

int32_t guimo_hal_ascii_getch(void)
{
    for (;;) {
        if (g_decoupled && g_pres_mtx) {
            SDL_LockMutex(g_pres_mtx);
            bool q = g_shared_quit;
            if (g_ascii_head != g_ascii_tail) {
                uint8_t ch = g_ascii_q[g_ascii_head];
                g_ascii_head = (g_ascii_head + 1u) & 255u;
                SDL_UnlockMutex(g_pres_mtx);
                return (int32_t)ch;
            }
            SDL_UnlockMutex(g_pres_mtx);
            if (q)
                hal_check_quit_unwind();
            if (g_quit_req)
                return 0;
            SDL_Delay(1);
        } else {
            if (g_ascii_head != g_ascii_tail) {
                uint8_t ch = g_ascii_q[g_ascii_head];
                g_ascii_head = (g_ascii_head + 1u) & 255u;
                return (int32_t)ch;
            }
            if (g_headless || g_quit_req)
                return 0;
            if (!guimo_hal_poll_events())
                return 0;
            SDL_Delay(1);
        }
    }
}

void guimo_hal_set_palette(const uint8_t pal768[768])
{
    if (!pal768)
        return;
    for (int i = 0; i < 256; i++)
        g_palette_argb[i] = dac6_to_argb(pal768[i * 3 + 0],
                                         pal768[i * 3 + 1],
                                         pal768[i * 3 + 2]);
    g_game_pal_seq++;
}

/* Replaces G20 0x41d0 (G20_0001.O): Mode 13h 320x200 flip (70.086 Hz default, 60 Hz in --smooth) */
void guimo_hal_present_320x200(const uint8_t *fb)
{
    g_in_stage = false;
    if (!fb)
        return;
    if (g_ov_menu_pending) {
        g_ov_menu_pending = false;
    } else {
        g_ov_frame_active = false;
    }
    if (g_htxt_pending) {
        g_htxt_pending = false;
    } else if (g_htxt_count > 0) {
        g_htxt_count = 0;
        g_game_htxt_seq++;
    }
    g_ov_minimap_active = false;
    if (!g_ov_frame_active ||
        (g_hires_active && g_hires_is_sprite && g_hires_ov_alpha > 0.0f) ||
        guimo_rec_is_recording() || guimo_rec_is_replaying()) {
        memcpy(g_vram, fb, sizeof(g_vram));
        g_game_vram_seq++;
    }
    g_hud_game_frames++;
    uint64_t t_pub = g_perf_path ? hal_now_us() : 0;
    int vdiv = 0;
    if (g_smooth && g_decoupled && !g_no_vsync && g_vsync_cond && g_pres_mtx && hal_has_video())
        vdiv = g_smooth_vdiv;
    if (vdiv > 0) {
        /* Exact integer-divisor hardware VSync lock (1:1 on 60/75 Hz, 1:2 on 120/144 Hz). */
        publish_and_wait_vsync(vdiv);
    } else {
        g_game_vsync_locked = false;
        uint64_t period_us = g_smooth
            ? (uint64_t)((g_smooth_vdiv > 0) ? (1000000.0 * (double)g_smooth_vdiv / (double)g_refresh_hz + 0.5) : 16667.0)
            : 14268ULL;
        flush_to_sdl_paced(&g_vga_next_us, period_us, true);
    }
    if (g_perf_path) {
        uint64_t t_wake = hal_now_us();
        uint32_t dt = (g_perf_g_last_us > 0 && t_pub >= g_perf_g_last_us)
                          ? (uint32_t)(t_pub - g_perf_g_last_us) : 0u;
        uint32_t work = (g_perf_g_wake_us > 0 && t_pub >= g_perf_g_wake_us)
                            ? (uint32_t)(t_pub - g_perf_g_wake_us) : 0u;
        g_perf_g_last_us = t_pub;
        g_perf_g_wake_us = t_wake;
        hal_perf_push('G', 0u, t_pub, dt, work, (uint32_t)(t_wake - t_pub), 0, 0);
    }
    harness_dump_frame("full");
    guimo_hal_poll_events();
}

void guimo_hal_present_fade(void)
{
    flush_to_sdl();
    harness_dump_frame("fade");
    guimo_hal_poll_events();
}

void guimo_hal_flush_window(void)
{
    flush_to_sdl();
}

bool guimo_hal_get_window_info(int32_t *out_w, int32_t *out_h, bool *out_resizable)
{
    if (g_headless || !g_window)
        return false;
    if (!g_decoupled) {
        int w = 0, h = 0;
        SDL_GetWindowSize(g_window, &w, &h);
        g_win_w = (int32_t)w;
        g_win_h = (int32_t)h;
        g_win_resizable = (SDL_GetWindowFlags(g_window) & SDL_WINDOW_RESIZABLE) != 0;
    }
    if (out_w)
        *out_w = g_win_w;
    if (out_h)
        *out_h = g_win_h;
    if (out_resizable)
        *out_resizable = g_win_resizable;
    return true;
}

/* Game-facing G20 0x41d0 wrapper taking GuimoG2/GuimoMap* (pixels at offset 0) */
void guimo_g20_present_320x200(const void *gfx_obj)
{
    if (!gfx_obj)
        return;
    const uint8_t *fb = *(const uint8_t *const *)gfx_obj;
    if (fb)
        guimo_hal_present_320x200(fb);
}

/* Replaces G20 0x4220 (G20_0051.O): clear 320x200 VRAM + upload 256-color DAC */
void guimo_hal_clear_and_palette(const uint8_t pal768[768])
{
    g_ov_frame_active = false;
    g_ov_menu_pending = false;
    g_ov_minimap_active = false;
    guimo_hal_hires_stage_bg_end();
    guimo_hal_hires_tiles_end();
    if (g_htxt_count > 0 || g_htxt_pending) {
        g_htxt_count = 0;
        g_htxt_pending = false;
        g_game_htxt_seq++;
    }
    memset(g_vram, 0, sizeof(g_vram));
    g_game_vram_seq++;
    guimo_hal_set_palette(pal768);
    flush_to_sdl();
    harness_dump_frame("view");
    guimo_hal_poll_events();
}

/* Game-facing G20 0x4220 wrapper taking GuimoG2* */
void guimo_g20_clear_and_palette(const void *gfx_obj)
{
    (void)gfx_obj;
    g_ov_frame_active = false;
    g_ov_menu_pending = false;
    g_ov_minimap_active = false;
    guimo_hal_hires_stage_bg_end();
    guimo_hal_hires_tiles_end();
    if (g_htxt_count > 0 || g_htxt_pending) {
        g_htxt_count = 0;
        g_htxt_pending = false;
        g_game_htxt_seq++;
    }
    memset(g_vram, 0, sizeof(g_vram));
    g_game_vram_seq++;
    flush_to_sdl();
    harness_dump_frame("view");
    guimo_hal_poll_events();
}

/* Replaces G20 0x614c (G20_00D1.O): flip 320x192 viewport at y=4 (0xA0500, 62.5 Hz default, 75 Hz = 120% in --smooth) */
void guimo_hal_present_viewport_320x192(const uint8_t *src, int32_t stride)
{
    if (!src || stride < GUIMO_VIEW_W)
        return;
    if (!g_ov_frame_active || guimo_rec_is_recording() || guimo_rec_is_replaying()) {
        uint8_t *dst = g_vram + 4 * GUIMO_SCREEN_W;
        for (int y = 0; y < GUIMO_VIEW_H; y++) {
            memcpy(dst + y * GUIMO_SCREEN_W, src + y * stride, GUIMO_VIEW_W);
        }
        g_game_vram_seq++;
    }
    /* Pace decoupled gameplay loop:
     * - When fixed-timestep render interpolation is active (--smooth or explicit
     *   --speed with VSync), lock 1:1 to monitor VSync (60/75/120/144/240 Hz)
     *   while g30_46b10 runs the exact 62.5*speed Hz accumulator + interpolation.
     * - Otherwise lock 1:N if matching a monitor divisor, or use deadline pacing. */
    g_hud_game_frames++;
    uint64_t t_pub = g_perf_path ? hal_now_us() : 0;
    uint64_t period_us = guimo_hal_get_stage_period_us();
    int vdiv = 0;
    if (guimo_hal_use_interp()) {
        vdiv = 1;
    } else if (g_smooth && !g_speed_explicit) {
        if (g_decoupled && !g_no_vsync && g_vsync_cond && g_pres_mtx && hal_has_video())
            vdiv = g_smooth_vdiv;
    } else {
        vdiv = hal_vsync_lock_divisor(1000000.0 / (double)period_us);
    }
    if (vdiv > 0) {
        publish_and_wait_vsync(vdiv);
    } else {
        g_game_vsync_locked = false;
        flush_to_sdl_paced(&g_view_next_us, period_us, true);
    }
    if (g_perf_path) {
        uint64_t t_wake = hal_now_us();
        uint32_t dt = (g_perf_g_last_us > 0 && t_pub >= g_perf_g_last_us)
                          ? (uint32_t)(t_pub - g_perf_g_last_us) : 0u;
        uint32_t work = (g_perf_g_wake_us > 0 && t_pub >= g_perf_g_wake_us)
                            ? (uint32_t)(t_pub - g_perf_g_wake_us) : 0u;
        g_perf_g_last_us = t_pub;
        g_perf_g_wake_us = t_wake;
        hal_perf_push('G', 1u, t_pub, dt, work, (uint32_t)(t_wake - t_pub),
                      g_perf_stage_steps, g_perf_stage_elap);
    }
    harness_dump_frame("view");
    guimo_hal_poll_events();
}

/* Replaces G20 0x64ac (G20_01D1.O): clear 320x192 viewport in backbuffer */
void guimo_hal_clear_viewport_320x192(uint8_t *dst, int32_t stride)
{
    if (!dst || stride < GUIMO_VIEW_W)
        return;
    for (int y = 0; y < GUIMO_VIEW_H; y++)
        memset(dst + y * stride, 0, GUIMO_VIEW_W);
}

/* Game-facing G20 0x614c wrapper taking GuimoViewport/GuimoMap* */
void guimo_g20_present_viewport_320x192(const void *map_obj)
{
    const GuimoViewport *m = (const GuimoViewport *)map_obj;
    if (!m || !m->pixels)
        return;
    int32_t stride = (m->pitch > 0) ? m->pitch : 336;
    int32_t xr = m->clip_x0 & 15;
    int32_t yr = m->clip_y0 & 15;
    guimo_hal_present_viewport_320x192(m->pixels + (size_t)yr * (size_t)stride + (size_t)xr, stride);
}

/* Game-facing G20 0x64ac wrapper taking GuimoViewport/GuimoMap* */
void guimo_g20_clear_viewport_320x192(void *map_obj)
{
    GuimoViewport *m = (GuimoViewport *)map_obj;
    if (!m || !m->pixels)
        return;
    int32_t stride = (m->pitch > 0) ? m->pitch : 336;
    int32_t xr = m->clip_x0 & 15;
    int32_t yr = m->clip_y0 & 15;
    guimo_hal_clear_viewport_320x192(m->pixels + (size_t)yr * (size_t)stride + (size_t)xr, stride);
}

/* Replaces G20 0x8fdc (G20_0151.O): copy 320x192 viewport to linear buffer */
void guimo_hal_copy_viewport_320x192(uint8_t *dst, const uint8_t *src, int32_t stride)
{
    if (!dst || !src || stride < GUIMO_VIEW_W)
        return;
    for (int y = 0; y < GUIMO_VIEW_H; y++)
        memcpy(dst + y * GUIMO_VIEW_W, src + y * stride, GUIMO_VIEW_W);
}

const uint8_t *guimo_hal_framebuffer(void)
{
    return g_vram;
}

uint32_t guimo_hal_frame_crc32(void)
{
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < sizeof(g_vram); i++) {
        crc ^= g_vram[i];
        for (int b = 0; b < 8; b++)
            crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)(-(int32_t)(crc & 1u)));
    }
    return ~crc;
}

uint64_t guimo_hal_ticks_ms(void)
{
    uint64_t live = g_headless ? g_fake_ticks : (uint64_t)SDL_GetTicks64();
    return guimo_rec_ticks_ms(live);
}

void guimo_hal_delay_ms(uint32_t ms)
{
    if (guimo_rec_is_replaying()) {
        guimo_hal_poll_events();
        if (guimo_rec_is_realtime() && !g_headless)
            SDL_Delay(ms);
        return;
    }
    if (g_headless) {
        g_fake_ticks += ms;
        if (guimo_rec_is_recording())
            guimo_hal_poll_events();
        return;
    }
    guimo_hal_poll_events();
    if (ms == 0)
        return;
    uint64_t target = hal_now_us() + (uint64_t)ms * 1000ULL;
    for (;;) {
        if (g_decoupled && g_shared_quit) {
            hal_check_quit_unwind();
            return;
        }
        uint64_t now = hal_now_us();
        if (now >= target)
            return;
        uint64_t rem = target - now;
        if (rem > 250ULL) {
            uint64_t chunk_us = rem - 200ULL;
            if (chunk_us > 10000ULL)
                chunk_us = 10000ULL;
            struct timespec ts;
            ts.tv_sec  = (time_t)(chunk_us / 1000000ULL);
            ts.tv_nsec = (long)((chunk_us % 1000000ULL) * 1000ULL);
            nanosleep(&ts, NULL);
        } else {
            while (hal_now_us() < target) {
                /* <=200 us tail spin avoids burning a full CPU core on dual-core CPUs */
            }
            return;
        }
    }
}

/* DOS I/O port boundary */
uint8_t guimo_inportb(uint16_t port)
{
    if (port == 0x3DAu) {
        g_vsync_phase ^= 0x08u;
        return g_vsync_phase;
    }
    if (port == 0x60u)
        return g_last_scancode;
    return 0;
}

void guimo_outportb(uint16_t port, uint8_t value)
{
    if (port == 0x3C8u) {
        g_dac_index = value;
        g_dac_comp = 0;
    } else if (port == 0x3C9u) {
        g_dac_rgb[g_dac_comp++] = value;
        if (g_dac_comp == 3) {
            g_palette_argb[g_dac_index++] = dac6_to_argb(g_dac_rgb[0], g_dac_rgb[1], g_dac_rgb[2]);
            g_dac_comp = 0;
            if (g_dac_index == 0) {
                g_game_pal_seq++;
                if (!g_headless) {
                    if (g_decoupled) {
                        publish_to_presenter();
                    } else {
                        uint64_t now = (uint64_t)SDL_GetTicks64();
                        if (g_last_present_ms == 0 || (now >= g_last_present_ms && (now - g_last_present_ms) >= 16u))
                            flush_to_sdl();
                    }
                }
            }
        }
    }
}

uint8_t guimo_port_in(uint16_t port) { return guimo_inportb(port); }
void    guimo_port_out(uint16_t port, uint8_t value) { guimo_outportb(port, value); }
uint8_t inportb(uint16_t port) { return guimo_inportb(port); }
void    outportb(uint16_t port, uint8_t value) { guimo_outportb(port, value); }

void     guimo_disable_interrupts(void) {}
void     guimo_enable_interrupts(void) {}
uint16_t guimo_get_code_segment(void) { return 0; }
void     guimo_mouse_reset(uint16_t *ax_out) { if (ax_out) *ax_out = 0; }
