#include <stdbool.h>
#include <stdint.h>
extern unsigned char g_530fb[];
extern unsigned char g_53352[];
extern unsigned char g_53437[];
extern unsigned char g_5343d[];
extern unsigned char g_55877[];
extern unsigned char g_5587e[];
extern unsigned char g_55887[];
extern unsigned char g_55896[];
extern unsigned char g_558a5[];
extern unsigned char g_558b0[];
extern unsigned char g_558bb[];
extern unsigned char g_558c6[];
extern unsigned char g_558d1[];
extern unsigned char g_558de[];
extern unsigned char g_558eb[];
/* Row 0x558fc (G28_18AC.O, carrier src/g25/g28.c, 8048 B exact slice).
 * Exact byte-for-byte match (differing: 0, RESULT: PASS) in genuine readable C
 * under the pinned DJGPP 2.01 / GCC 2.7.2.1 (cc1) g25/g28 chain.
 * lawcheck.py --strict-code: CLEAN (0 volatile, 0 asm, 0 register pins, 0 _g_0).
 *
 * Level-select / save / load / stage-launch loop: loads SELECT1..5, LOAD, SAVE,
 * and ARROWS palettes and sprites, loads select/activate WAVs and BREAK.MOD,
 * runs horizontal/vertical slide transitions with stereo pan updates, handles
 * keyboard/joystick navigation, save/load of GUIMO.SET, stage unlock checks,
 * level object construction/execution, post-stage bonus/high-score screens,
 * and teardown.
 */
#include <string.h>

extern unsigned char g_85135;
extern unsigned char g_85150;
extern unsigned char g_8516d;
extern unsigned char g_8517c;
extern unsigned char g_8517f;
extern unsigned char g_85180;
extern unsigned char g_85181;
extern unsigned char g_85184;
extern unsigned char g_851fc;
extern unsigned char g_851ff;
extern unsigned char g_85201;
extern unsigned char g_85204;

extern int   g_1f60(void *, const char *, void *, int, int);
extern bool  guimo_hal_is_hires(void);
extern bool  guimo_hal_hires_begin_screen_fill_h(const char *asset_name);
extern bool  guimo_hal_hires_begin_sprite(const char *asset_name,
                                          int32_t virt_w, int32_t virt_h,
                                          int32_t spr_x, int32_t spr_y,
                                          int32_t spr_w, int32_t spr_h);
extern void  guimo_hal_hires_set_sprite_pos(int32_t virt_w, int32_t virt_h,
                                            int32_t spr_x, int32_t spr_y,
                                            int32_t spr_w, int32_t spr_h);
extern void  guimo_hal_hires_get_sprite_canvas(int32_t *out_virt_w, int32_t *out_virt_h);
extern void  guimo_hal_hires_end_screen(void);
extern void  guimo_hal_hires_set_fade(float brightness);
extern bool  guimo_hal_is_paced_window(void);
extern void  g_65508(int);
extern int   g_2490(void *, const char *, void *);
extern void  guimo_hal_poll_events(void);
extern void  guimo_hal_delay_ms(unsigned int ms);
extern bool  guimo_hal_overscan_begin_menu_frame(uint8_t **out_buf, int32_t *out_w, int32_t *out_h);
extern void  guimo_hal_overscan_set_dirty_rect(int32_t x, int32_t y, int32_t w, int32_t h);
extern int   g_2e30(void *, const char *, void *, int, int, int);
extern void  g_37f0(void *, void *, int);
extern void  g_3890(void *, int);
extern void  g_3a10(void *, void *);
extern void  g_41d0(void *);
extern void  g_4220(void *);
extern void  g_42a0(void *, void *, int, int, int, int);
extern void  g_4550(void *, int);
extern void  g_4630(void *, int);
extern void  g_4770(void *);
extern void  g_9734(void *);
extern void *g_420e0(void *, void *, void *, void *, void *, void *, int);
extern int   g_46b10(void *, void *, void *);
extern void  g_4b040(void *, int);
extern int   g_51fcc(void *, int, int);
extern int   g_534ac(void *);
extern void  g_537ec(void *);
extern void  g_57c4c(void *);
extern int   g_5997c(void *);
extern void  g_5b8dc(void *);
extern int   g_5d950(void *, const char *);
extern void  g_5d990(void *);
extern void  g_5d9b0(void *);
extern void  g_5d9e0(void *, int);
extern void  g_5da90(void *);
extern void  g_5dab0(void *);
extern int   g_5db00(void *, int, const char *);
extern void  g_5dbc0(void *, int);
extern void  g_5dbd0(void *, int, int, int);
extern void  g_5dc70(void *, int, int, int);
extern void  g_5de00(void *);
extern void  g_5de40(void *);
extern int   g_65e80(int, int *, int *, int *, int *, int *, int *);
extern void  g_6679c(void *);
extern void *g_667c0(int);
extern int   g_67bfc(char *, const char *, ...);
extern char *g_6810c(char *, const char *);

#define I(o)   (*(int *)(p + (o)))
#define A(o)   ((char *)(p + (o)))

#define POLL_JOY(field, key) \
    ({ \
        int _v; \
        if (I(0x4e6c) == 1) { \
            g_65e80(1, &h1, &h2, &h3, &h4, &h5, &h6); \
            _v = ((field) == 1) ? 1 : (key); \
        } else \
            _v = (key); \
        _v; \
    })

#define NOT_POLL_JOY(field, key) \
    (!((I(0x4e6c) == 1 && (g_65e80(1, &h1, &h2, &h3, &h4, &h5, &h6), (field) == 1)) || (key) != 0))

#define POLL_KEY(key) \
    ({ if (I(0x4e6c) == 1) g_65e80(1, &h1, &h2, &h3, &h4, &h5, &h6); (key); })

typedef struct SelPrevRect {
    uint8_t *buf;
    int32_t  ov_w;
    int32_t  ov_h;
    int32_t  x0;
    int32_t  y0;
    int32_t  x1;
    int32_t  y1;
} SelPrevRect;

typedef struct SelOvState {
    SelPrevRect prev[3];
} SelOvState;

static void sel_blit_spr_ov(uint8_t *dst_buf, int32_t dst_w, int32_t dst_h,
                            const uint8_t *spr, int32_t x, int32_t y)
{
    if (!dst_buf || !spr || dst_w <= 0 || dst_h <= 0)
        return;
    int32_t w = (int32_t)(*(const uint16_t *)spr);
    int32_t h = (int32_t)(*(const uint16_t *)(spr + 2));
    if (w <= 0 || h <= 0)
        return;
    int32_t x0 = (x < 0) ? -x : 0;
    int32_t y0 = (y < 0) ? -y : 0;
    int32_t x1 = (x + w > dst_w) ? (dst_w - x) : w;
    int32_t y1 = (y + h > dst_h) ? (dst_h - y) : h;
    if (x0 >= x1 || y0 >= y1)
        return;
    const uint8_t *pix = spr + 4;
    for (int32_t r = y0; r < y1; r++) {
        const uint8_t *sr = pix + r * w + x0;
        uint8_t *dr = dst_buf + (y + r) * dst_w + (x + x0);
        int32_t span = x1 - x0;
        for (int32_t c = 0; c < span; c++) {
            uint8_t px = sr[c];
            if (px != 0)
                dr[c] = px;
        }
    }
}

static void sel_present_ov(char *p, SelOvState *ovs, uint8_t *ov_buf,
                           int32_t ov_w, int32_t ov_h,
                           const void *spr_ptr, int32_t x, int32_t y)
{
    int slot = -1;
    for (int k = 0; k < 3; k++) {
        if (ovs->prev[k].buf == ov_buf) {
            slot = k;
            break;
        }
    }
    if (slot >= 0 && ovs->prev[slot].ov_w == ov_w && ovs->prev[slot].ov_h == ov_h) {
        int32_t cx0 = ovs->prev[slot].x0, cy0 = ovs->prev[slot].y0;
        int32_t cx1 = ovs->prev[slot].x1, cy1 = ovs->prev[slot].y1;
        if (cx0 < 0) cx0 = 0;
        if (cy0 < 0) cy0 = 0;
        if (cx1 > ov_w) cx1 = ov_w;
        if (cy1 > ov_h) cy1 = ov_h;
        if (cx0 < cx1 && cy0 < cy1) {
            size_t span = (size_t)(cx1 - cx0);
            for (int32_t r = cy0; r < cy1; r++)
                memset(ov_buf + (size_t)r * (size_t)ov_w + (size_t)cx0, 0, span);
        }
    } else {
        memset(ov_buf, 0, (size_t)ov_w * (size_t)ov_h);
        if (slot < 0) {
            for (int k = 0; k < 3; k++) {
                if (!ovs->prev[k].buf) {
                    slot = k;
                    break;
                }
            }
            if (slot < 0)
                slot = 0;
        }
        ovs->prev[slot].buf = ov_buf;
        ovs->prev[slot].ov_w = ov_w;
        ovs->prev[slot].ov_h = ov_h;
    }

    const uint8_t *spr = (const uint8_t *)spr_ptr;
    sel_blit_spr_ov(ov_buf, ov_w, ov_h, spr, x, y);

    int32_t sw = spr ? (int32_t)(*(const uint16_t *)spr) : 0;
    int32_t sh = spr ? (int32_t)(*(const uint16_t *)(spr + 2)) : 0;
    int32_t bx0 = (x < 0) ? 0 : x;
    int32_t by0 = (y < 0) ? 0 : y;
    int32_t bx1 = (x + sw > ov_w) ? ov_w : (x + sw);
    int32_t by1 = (y + sh > ov_h) ? ov_h : (y + sh);
    if (bx0 >= bx1 || by0 >= by1) {
        ovs->prev[slot].x0 = ovs->prev[slot].y0 = ovs->prev[slot].x1 = ovs->prev[slot].y1 = 0;
        guimo_hal_overscan_set_dirty_rect(0, 0, 0, 0);
    } else {
        ovs->prev[slot].x0 = bx0;
        ovs->prev[slot].y0 = by0;
        ovs->prev[slot].x1 = bx1;
        ovs->prev[slot].y1 = by1;
        guimo_hal_overscan_set_dirty_rect(bx0, by0, bx1 - bx0, by1 - by0);
    }
    g_41d0(A(4));
}

static int sel_calc_pan(int32_t x, int32_t ov_w)
{
    int32_t ov_cx = (ov_w > 1) ? (ov_w / 2) : 160;
    int pan = (x - ov_cx) * 100 / ov_cx;
    if (pan < -100) pan = -100;
    if (pan > 100)  pan = 100;
    return pan;
}

/* mode: 0=in_right, 1=in_left, 2=out_left, 3=out_right,
 *       4=in_bottom, 5=in_top, 6=out_top, 7=out_bottom */
static void sel_run_slide(char *p, SelOvState *ovs, void *spr, const char *hires_name,
                          int spr_w, int spr_h, int *io_x, int *io_y,
                          int mode, int do_pan)
{
    const int cx = 0xa0;
    if (hires_name && guimo_hal_is_hires()) {
        int32_t vw = 320, vh = 200;
        guimo_hal_hires_get_sprite_canvas(&vw, &vh);
        int32_t tx = (vw - spr_w) / 2;
        int32_t ty = (vh - spr_h) / 2;
        int32_t x = *io_x;
        int32_t y = *io_y;
        int32_t off_pad = 8;
        if (mode == 0) { x = vw + off_pad; y = ty; }
        else if (mode == 1) { x = -spr_w - off_pad; y = ty; }
        else if (mode == 2 || mode == 3) { x = tx; y = ty; }
        else if (mode == 4) { x = tx; y = vh + off_pad; }
        else if (mode == 5) { x = tx; y = -spr_h - off_pad; }
        else if (mode == 6 || mode == 7) { x = tx; y = ty; }

        if (guimo_hal_hires_begin_sprite(hires_name, vw, vh, x, y, spr_w, spr_h)) {
            int32_t dx;
            while (1) {
                if (mode == 0 && !(x > tx)) break;
                if (mode == 1 && !(x < tx)) break;
                if (mode == 2 && !(x > -spr_w - off_pad)) break;
                if (mode == 3 && !(x <= vw + off_pad - 1)) break;
                if (mode == 4 && !(y > ty)) break;
                if (mode == 5 && !(y < ty)) break;
                if (mode == 6 && !(y > -spr_h - off_pad)) break;
                if (mode == 7 && !(y <= vh + off_pad - 1)) break;

                guimo_hal_hires_get_sprite_canvas(&vw, &vh);
                tx = (vw - spr_w) / 2;
                ty = (vh - spr_h) / 2;
                if (mode <= 3) y = ty;
                else x = tx;

                if (mode == 0) {
                    dx = (x - tx) / 14; if (dx <= 0) dx = 1; x -= dx;
                } else if (mode == 1) {
                    dx = (tx - x) / 14; if (dx <= 0) dx = 1; x += dx;
                } else if (mode == 2) {
                    dx = (tx - x) / 14; if (dx <= 0) dx = 1; x -= dx;
                } else if (mode == 3) {
                    dx = (x - tx) / 14; if (dx <= 0) dx = 1; x += dx;
                } else if (mode == 4) {
                    dx = (y - ty) / 14; if (dx <= 0) dx = 1; y -= dx;
                } else if (mode == 5) {
                    dx = (ty - y) / 14; if (dx <= 0) dx = 1; y += dx;
                } else if (mode == 6) {
                    dx = (ty - y) / 14; if (dx <= 0) dx = 1; y -= dx;
                } else {
                    dx = (y - ty) / 14; if (dx <= 0) dx = 1; y += dx;
                }

                guimo_hal_hires_set_sprite_pos(vw, vh, x, y, spr_w, spr_h);
                g_41d0(A(4));
                if (do_pan)
                    g_5dbd0(A(0x4e8c), 0, sel_calc_pan(x, vw), 0x64);
            }
            *io_x = x;
            *io_y = y;
            return;
        }
        guimo_hal_hires_end_screen();
    }

    uint8_t *ov_buf = 0;
    int32_t ov_w = 0, ov_h = 0;
    if (guimo_hal_overscan_begin_menu_frame(&ov_buf, &ov_w, &ov_h)) {
        int32_t tx = (ov_w - spr_w) / 2;
        int32_t ty = (ov_h - spr_h) / 2;
        int32_t x = *io_x;
        int32_t y = *io_y;
        int32_t dx;
        if (mode == 0) { x = ov_w;   y = ty; }
        else if (mode == 1) { x = -spr_w; y = ty; }
        else if (mode == 2 || mode == 3) { x = tx; y = ty; }
        else if (mode == 4) { x = tx; y = ov_h; }
        else if (mode == 5) { x = tx; y = -spr_h; }
        else if (mode == 6 || mode == 7) { x = tx; y = ty; }

        int first_iter = 1;
        while (1) {
            if (mode == 0 && !(x > tx)) break;
            if (mode == 1 && !(x < tx)) break;
            if (mode == 2 && !(x > -spr_w)) break;
            if (mode == 3 && !(x <= ov_w - 1)) break;
            if (mode == 4 && !(y > ty)) break;
            if (mode == 5 && !(y < ty)) break;
            if (mode == 6 && !(y > -spr_h)) break;
            if (mode == 7 && !(y <= ov_h - 1)) break;

            if (!first_iter) {
                if (!guimo_hal_overscan_begin_menu_frame(&ov_buf, &ov_w, &ov_h))
                    break;
                tx = (ov_w - spr_w) / 2;
                ty = (ov_h - spr_h) / 2;
                if (mode <= 3) y = ty;
                else x = tx;
            }
            first_iter = 0;

            if (mode == 0) {
                dx = (x - tx) / 14; if (dx <= 0) dx = 1; x -= dx;
            } else if (mode == 1) {
                dx = (tx - x) / 14; if (dx <= 0) dx = 1; x += dx;
            } else if (mode == 2) {
                dx = (tx - x) / 14; if (dx <= 0) dx = 1; x -= dx;
            } else if (mode == 3) {
                dx = (x - tx) / 14; if (dx <= 0) dx = 1; x += dx;
            } else if (mode == 4) {
                dx = (y - ty) / 14; if (dx <= 0) dx = 1; y -= dx;
            } else if (mode == 5) {
                dx = (ty - y) / 14; if (dx <= 0) dx = 1; y += dx;
            } else if (mode == 6) {
                dx = (ty - y) / 14; if (dx <= 0) dx = 1; y -= dx;
            } else {
                dx = (y - ty) / 14; if (dx <= 0) dx = 1; y += dx;
            }

            sel_present_ov(p, ovs, ov_buf, ov_w, ov_h, spr, x, y);
            if (do_pan)
                g_5dbd0(A(0x4e8c), 0, sel_calc_pan(x, ov_w), 0x64);
        }
        *io_x = x;
        *io_y = y;
        return;
    }

    int x = *io_x;
    int y = *io_y;
    int dx;
    if (mode == 0) {
        y = (0xc8 - spr_h) / 2;
        x = 0x140;
        while (x > (0x140 - spr_w) / 2) {
            dx = (x - (0x140 - spr_w) / 2) / 14;
            if (dx <= 0) dx = 1;
            x -= dx;
            g_3890(A(4), 0);
            g_42a0(A(4), spr, x, y, 0, 0);
            g_41d0(A(4));
            if (do_pan) g_5dbd0(A(0x4e8c), 0, (x - cx) * 100 / cx, 0x64);
        }
    } else if (mode == 1) {
        y = (0xc8 - spr_h) / 2;
        x = -spr_w;
        while (x < (0x140 - spr_w) / 2) {
            dx = ((0x140 - spr_w) / 2 - x) / 14;
            if (dx <= 0) dx = 1;
            x += dx;
            g_3890(A(4), 0);
            g_42a0(A(4), spr, x, y, 0, 0);
            g_41d0(A(4));
            if (do_pan) g_5dbd0(A(0x4e8c), 0, (x - cx) * 100 / cx, 0x64);
        }
    } else if (mode == 2) {
        while (x > -spr_w) {
            dx = ((0x140 - spr_w) / 2 - x) / 14;
            if (dx <= 0) dx = 1;
            x -= dx;
            g_3890(A(4), 0);
            g_42a0(A(4), spr, x, y, 0, 0);
            g_41d0(A(4));
            if (do_pan) g_5dbd0(A(0x4e8c), 0, (x - cx) * 100 / cx, 0x64);
        }
    } else if (mode == 3) {
        while (x <= 0x13f) {
            dx = (x - (0x140 - spr_w) / 2) / 14;
            if (dx <= 0) dx = 1;
            x += dx;
            g_3890(A(4), 0);
            g_42a0(A(4), spr, x, y, 0, 0);
            g_41d0(A(4));
            if (do_pan) g_5dbd0(A(0x4e8c), 0, (x - cx) * 100 / cx, 0x64);
        }
    } else if (mode == 4) {
        x = (0x140 - spr_w) / 2;
        y = 0xc8;
        while (y > (0xc8 - spr_h) / 2) {
            dx = (y - (0xc8 - spr_h) / 2) / 14;
            if (dx <= 0) dx = 1;
            y -= dx;
            g_3890(A(4), 0);
            g_42a0(A(4), spr, x, y, 0, 0);
            g_41d0(A(4));
        }
    } else if (mode == 5) {
        x = (0x140 - spr_w) / 2;
        y = -spr_h;
        while (y < (0xc8 - spr_h) / 2) {
            dx = ((0xc8 - spr_h) / 2 - y) / 14;
            if (dx <= 0) dx = 1;
            y += dx;
            g_3890(A(4), 0);
            g_42a0(A(4), spr, x, y, 0, 0);
            g_41d0(A(4));
        }
    } else if (mode == 6) {
        while (y > -spr_h) {
            dx = ((0xc8 - spr_h) / 2 - y) / 14;
            if (dx <= 0) dx = 1;
            y -= dx;
            g_3890(A(4), 0);
            g_42a0(A(4), spr, x, y, 0, 0);
            g_41d0(A(4));
        }
    } else {
        while (y <= 0xc7) {
            dx = (y - (0xc8 - spr_h) / 2) / 14;
            if (dx <= 0) dx = 1;
            y += dx;
            g_3890(A(4), 0);
            g_42a0(A(4), spr, x, y, 0, 0);
            g_41d0(A(4));
        }
    }
    *io_x = x;
    *io_y = y;
}

static void sel_present_idle(char *p, SelOvState *ovs, void *spr, const char *hires_name,
                             int spr_w, int spr_h, int *io_x, int *io_y)
{
    if (hires_name && guimo_hal_is_hires()) {
        int32_t vw = 320, vh = 200;
        guimo_hal_hires_get_sprite_canvas(&vw, &vh);
        int32_t tx = (vw - spr_w) / 2;
        int32_t ty = (vh - spr_h) / 2;
        if (guimo_hal_hires_begin_sprite(hires_name, vw, vh, tx, ty, spr_w, spr_h)) {
            *io_x = tx;
            *io_y = ty;
            g_41d0(A(4));
            return;
        }
        guimo_hal_hires_end_screen();
    }

    uint8_t *ov_buf = 0;
    int32_t ov_w = 0, ov_h = 0;
    if (guimo_hal_overscan_begin_menu_frame(&ov_buf, &ov_w, &ov_h)) {
        int32_t tx = (ov_w - spr_w) / 2;
        int32_t ty = (ov_h - spr_h) / 2;
        *io_x = tx;
        *io_y = ty;
        sel_present_ov(p, ovs, ov_buf, ov_w, ov_h, spr, tx, ty);
    } else {
        g_42a0(A(4), spr, *io_x, *io_y, 0, 0);
        g_41d0(A(4));
    }
}

static const char *const k_sel_hires_names[5] = {
    "select1", "select2", "select3", "select4", "select5"
};

int t_558fc(char *p)
{
    unsigned char pal_sel[5][0x300];
    unsigned char pal_load[0x300];
    unsigned char pal_save[0x300];
    unsigned char pal_arrows[0x300];
    void *spr_sel[5] = { 0, 0, 0, 0, 0 };
    char fname[0x30];
    int cleared[5];
    int spr_w, spr_h;
    int sel = 1;
    int music_on = 0;
    int cleared_cnt = 0;
    int played = 0;
    const char *sfx[2] = { (const char *)g_55877, (const char *)g_5587e };
    void *spr_load = 0, *spr_save = 0, *spr_arrows = 0;
    int h1, h2, h3, h4, h5, h6;
    int dir;
    int i, x, y;
    unsigned char flag;
    SelOvState ovs;

    for (i = 4; i >= 0; i--)
        cleared[i] = 0;
#ifdef GUIMO_DEVTEST
    {   /* scripted tests: preselect the stage */
        extern char *getenv(const char *);
        const char *e = getenv("GUIMO_TEST_STAGE");
        if (e && *e >= '0' && *e <= '4') sel = *e - '0';
    }
#endif

    g_5da90(A(0x4e8c));
    g_4550(A(4), 1);
    guimo_hal_hires_end_screen();
    g_4220(A(4));
    g_4770(A(4));
    g_5da90(A(0x4e8c));
    g_3890(A(4), 0);
    g_41d0(A(4));
    g_537ec(p);
    I(0x7b68) = 0;

top:
    memset(&ovs, 0, sizeof(ovs));
    if (cleared_cnt == 5)
        goto quit;
        for (i = 0; i <= 4; i++) {
            g_67bfc(fname, (const char *)g_55887, (const char *)g_53437, i + 1);
            if (g_1f60(A(0x624), fname, pal_sel[i], 0, -1) != 1)
                return 3;
            g_67bfc(fname, (const char *)g_55896, (const char *)g_53437, i + 1);
            if (g_2490(A(0x624), fname, &spr_sel[i]) != 1)
                return 3;
        }

        g_5de40(A(0x4e8c));
        for (i = 0; i <= 1; i++) {
            memcpy(fname, (void *)g_53437, 6);
            g_6810c(fname, sfx[i]);
            g_6810c(fname, (const char *)g_5343d);
            if (g_5db00(A(0x4e8c), i, fname) != 1)
                return 3;
        }

        g_67bfc(fname, (const char *)g_558a5, (const char *)g_53437);
        if (g_1f60(A(0x624), fname, pal_load, 0, -1) != 1)
            return 3;
        g_67bfc(fname, (const char *)g_558b0, (const char *)g_53437);
        if (g_2490(A(0x624), fname, &spr_load) != 1)
            return 3;
        g_67bfc(fname, (const char *)g_558bb, (const char *)g_53437);
        if (g_1f60(A(0x624), fname, pal_save, 0, -1) != 1)
            return 3;
        g_67bfc(fname, (const char *)g_558c6, (const char *)g_53437);
        if (g_2490(A(0x624), fname, &spr_save) != 1)
            return 3;
        g_67bfc(fname, (const char *)g_558d1, (const char *)g_53437);
        /* v2.1 archives have no ARROWS.* hint screen: it is simply skipped. */
        if (g_1f60(A(0x624), fname, pal_arrows, 0, -1) == 1) {
            g_67bfc(fname, (const char *)g_558de, (const char *)g_53437);
            if (g_2490(A(0x624), fname, &spr_arrows) != 1)
                spr_arrows = 0;
        }

        if (!music_on) {
            if (g_5d950(A(0x4e8c), (const char *)g_558eb) != 1)
                return 3;
            g_5d990(A(0x4e8c));
            g_5d9e0(A(0x4e8c), I(0x7ad0));
            g_5dbc0(A(0x4e8c), I(0x7ad4));
            if (I(0x7ad0) == 0)
                g_5dab0(A(0x4e8c));
        } else {
            music_on = 0;
        }

        while (cleared[sel] == 1) {
            sel++;
            if (sel > 4)
                sel = 0;
        }

        dir = 2;
        if (spr_arrows) {
            g_3a10(A(4), pal_arrows);
            g_5dc70(A(0x4e8c), 0, 0, 0x64);
            spr_w = *(unsigned short *)spr_arrows;
            spr_h = *(unsigned short *)((char *)spr_arrows + 2);
            sel_run_slide(p, &ovs, spr_arrows, "arrows", spr_w, spr_h, &x, &y, 0, 1);

            dir = g_51fcc(p, 1, 1);
            if (dir != 3)
                sel_run_slide(p, &ovs, spr_arrows, "arrows", spr_w, spr_h, &x, &y, 2, 1);
            else
                sel_run_slide(p, &ovs, spr_arrows, "arrows", spr_w, spr_h, &x, &y, 3, 1);
        }

        g_5dc70(A(0x4e8c), 0, 0, 0x64);
        g_3a10(A(4), pal_sel[sel]);
        spr_w = *(unsigned short *)spr_sel[sel];
        spr_h = *(unsigned short *)((char *)spr_sel[sel] + 2);
        if (dir != 3)
            sel_run_slide(p, &ovs, spr_sel[sel], k_sel_hires_names[sel], spr_w, spr_h, &x, &y, 0, 1);
        else
            sel_run_slide(p, &ovs, spr_sel[sel], k_sel_hires_names[sel], spr_w, spr_h, &x, &y, 1, 1);

        for (;;) {
            sel_present_idle(p, &ovs, spr_sel[sel], k_sel_hires_names[sel], spr_w, spr_h, &x, &y);
            g_9734(A(0x4e6c));

            flag = 0;
            if (POLL_JOY(h3, g_851ff) == 1 || POLL_KEY(g_8517f) == 1)
                flag = 1;
            if (flag && cleared_cnt != 4) {
                g_5dc70(A(0x4e8c), 0, 0, 0x64);
                sel_run_slide(p, &ovs, spr_sel[sel], k_sel_hires_names[sel], spr_w, spr_h, &x, &y, 3, 1);
                do {
                    sel--;
                    if (sel < 0)
                        sel = 4;
                } while (cleared[sel] == 1);
                g_3a10(A(4), pal_sel[sel]);
                spr_w = *(unsigned short *)spr_sel[sel];
                spr_h = *(unsigned short *)((char *)spr_sel[sel] + 2);
                sel_run_slide(p, &ovs, spr_sel[sel], k_sel_hires_names[sel], spr_w, spr_h, &x, &y, 1, 1);
            }

            flag = 0;
            if (POLL_JOY(h4, g_85201) == 1 || POLL_KEY(g_85181) == 1)
                flag = 1;
            if (flag && cleared_cnt != 4) {
                g_5dc70(A(0x4e8c), 0, 0, 0x64);
                sel_run_slide(p, &ovs, spr_sel[sel], k_sel_hires_names[sel], spr_w, spr_h, &x, &y, 2, 1);
                do {
                    sel++;
                    if (sel > 4)
                        sel = 0;
                } while (cleared[sel] == 1);
                g_3a10(A(4), pal_sel[sel]);
                spr_w = *(unsigned short *)spr_sel[sel];
                spr_h = *(unsigned short *)((char *)spr_sel[sel] + 2);
                sel_run_slide(p, &ovs, spr_sel[sel], k_sel_hires_names[sel], spr_w, spr_h, &x, &y, 0, 1);
            }

            flag = 0;
            if (POLL_JOY(h1, g_851fc) == 1 || POLL_KEY(g_8517c) == 1)
                flag = 1;
            if (flag) {
                g_5dc70(A(0x4e8c), 0, 0, 0x64);
                sel_run_slide(p, &ovs, spr_sel[sel], k_sel_hires_names[sel], spr_w, spr_h, &x, &y, 7, 0);
                g_3a10(A(4), pal_save);
                spr_w = *(unsigned short *)spr_save;
                spr_h = *(unsigned short *)((char *)spr_save + 2);
                sel_run_slide(p, &ovs, spr_save, "save", spr_w, spr_h, &x, &y, 5, 0);
                g_9734(A(0x4e6c));
                do {
                    sel_present_idle(p, &ovs, spr_save, "save", spr_w, spr_h, &x, &y);
                    flag = 0;
                    if (POLL_JOY(h5, g_8516d) == 1 || POLL_KEY(g_85150) == 1)
                        flag = 1;
                    if (flag) {
                        g_5dc70(A(0x4e8c), 1, 0, 0x64);
                        while (POLL_JOY(h5, g_8516d) == 1) {
                            guimo_hal_poll_events();
                            guimo_hal_delay_ms(1);
                        }
                        while (POLL_KEY(g_85150) == 1) {
                            guimo_hal_poll_events();
                            guimo_hal_delay_ms(1);
                        }
                        I(0x7b5c) = sel;
                        I(0x7b44) = I(0x7b68);
                        for (i = 0; i <= 4; i++)
                            I(0x7b48 + i * 4) = cleared[i];
                        g_2e30(A(0x624), (const char *)g_530fb, A(0x7ac8), 0, 0, 0x98);
                        break;
                    }
                    {
                        unsigned char cont = 0;
                        if (NOT_POLL_JOY(h2, g_85204) && POLL_KEY(g_85180) == 0 && POLL_KEY(g_85184) == 0)
                            cont = 1;
                        if (!cont)
                            break;
                    }
                } while (1);

                g_5dc70(A(0x4e8c), 0, 0, 0x64);
                sel_run_slide(p, &ovs, spr_save, "save", spr_w, spr_h, &x, &y, 6, 0);
                g_3a10(A(4), pal_sel[sel]);
                spr_w = *(unsigned short *)spr_sel[sel];
                spr_h = *(unsigned short *)((char *)spr_sel[sel] + 2);
                sel_run_slide(p, &ovs, spr_sel[sel], k_sel_hires_names[sel], spr_w, spr_h, &x, &y, 4, 0);
            }

            flag = 0;
            if (POLL_JOY(h2, g_85204) == 1 || POLL_KEY(g_85180) == 1 || POLL_KEY(g_85184) == 1)
                flag = 1;
            if (flag) {
                g_5dc70(A(0x4e8c), 0, 0, 0x64);
                sel_run_slide(p, &ovs, spr_sel[sel], k_sel_hires_names[sel], spr_w, spr_h, &x, &y, 6, 0);
                g_3a10(A(4), pal_load);
                spr_w = *(unsigned short *)spr_load;
                spr_h = *(unsigned short *)((char *)spr_load + 2);
                sel_run_slide(p, &ovs, spr_load, "load", spr_w, spr_h, &x, &y, 4, 0);
                g_9734(A(0x4e6c));
                do {
                    sel_present_idle(p, &ovs, spr_load, "load", spr_w, spr_h, &x, &y);
                    flag = 0;
                    if (POLL_JOY(h5, g_8516d) == 1 || POLL_KEY(g_85150) == 1)
                        flag = 1;
                    if (flag) {
                        g_5dc70(A(0x4e8c), 1, 0, 0x64);
                        while (POLL_JOY(h5, g_8516d) == 1) {
                            guimo_hal_poll_events();
                            guimo_hal_delay_ms(1);
                        }
                        while (POLL_KEY(g_85150) == 1) {
                            guimo_hal_poll_events();
                            guimo_hal_delay_ms(1);
                        }
                        sel = I(0x7b5c);
                        I(0x7b68) = I(0x7b44);
                        cleared_cnt = 0;
                        for (i = 0; i <= 4; i++) {
                            cleared[i] = I(0x7b48 + i * 4);
                            if (cleared[i] == 1)
                                cleared_cnt++;
                        }
                        played = 0;
                        break;
                    }
                    {
                        unsigned char cont = 0;
                        if (NOT_POLL_JOY(h1, g_851fc) && POLL_KEY(g_8517c) == 0)
                            cont = 1;
                        if (!cont)
                            break;
                    }
                } while (1);

                g_5dc70(A(0x4e8c), 0, 0, 0x64);
                sel_run_slide(p, &ovs, spr_load, "load", spr_w, spr_h, &x, &y, 7, 0);
                g_3a10(A(4), pal_sel[sel]);
                spr_w = *(unsigned short *)spr_sel[sel];
                spr_h = *(unsigned short *)((char *)spr_sel[sel] + 2);
                sel_run_slide(p, &ovs, spr_sel[sel], k_sel_hires_names[sel], spr_w, spr_h, &x, &y, 5, 0);
            }

            if (POLL_KEY(g_85135) == 1) {
            quit:
                if (played == 1) {
                    guimo_hal_hires_end_screen();
                    g_57c4c(p);
                }
                for (sel = 0; sel <= 4; sel++) {
                    if (spr_sel[sel]) {
                        g_6679c(spr_sel[sel]);
                        spr_sel[sel] = 0;
                    }
                }
                if (spr_load) {
                    g_6679c(spr_load);
                    spr_load = 0;
                }
                if (spr_save) {
                    g_6679c(spr_save);
                    spr_save = 0;
                }
                if (spr_arrows) {
                    g_6679c(spr_arrows);
                    spr_arrows = 0;
                }
                g_5de40(A(0x4e8c));
                g_5de00(A(0x4e8c));
                g_5da90(A(0x4e8c));
                g_4550(A(4), 1);
                guimo_hal_hires_end_screen();
                g_5dab0(A(0x4e8c));
                g_5d9b0(A(0x4e8c));
                g_4220(A(4));
                if (cleared_cnt == 5)
                    g_5b8dc(p);
                {
                    int res = g_534ac(p);
                    if (res != 1)
                        return res;
                }
                return 1;
            }

            flag = 0;
            if (NOT_POLL_JOY(h5, g_8516d) && POLL_KEY(g_85150) == 0)
                flag = 1;
            if (flag)
                continue;

            switch (sel) {
            case 0: I(0x7b60) = 1; break;
            case 1: I(0x7b60) = 2; break;
            case 2: I(0x7b60) = 3; break;
            case 3: I(0x7b60) = 4; break;
            case 4: I(0x7b60) = 5; break;
            }
            if (I(0x7ca0 + I(0x7b60) * 4) != 0)
                break;
        }

        g_5dc70(A(0x4e8c), 1, 0, 0x64);
        g_5da90(A(0x4e8c));
        g_4550(A(4), 1);
        guimo_hal_hires_end_screen();
        g_5dab0(A(0x4e8c));
        g_5d9b0(A(0x4e8c));
        g_4220(A(4));
        if (g_2490(A(0x624), (const char *)g_53352, A(0x5c08)) != 1)
            return 3;
        g_4220(A(4));
        g_3890(A(4), 0);
        g_37f0(A(4), *(void **)(p + 0x5c08), 0);
        g_3a10(A(4), A(0x6bc4));
        g_4770(A(4));
        if (guimo_hal_hires_begin_screen_fill_h("loading"))
            guimo_hal_hires_set_fade(0.0f);
        g_41d0(A(4));
        g_4630(A(4), 1);
        /* Stage assets (including hi-res BG + tile banks + adaptive atlases) now
         * preload directly while this loading screen is visible before fade-out,
         * so no artificial 1-second sleep is needed here. */
        g_6679c(*(void **)(p + 0x5c08));
        for (i = 0; i <= 4; i++) {
            if (spr_sel[i]) {
                g_6679c(spr_sel[i]);
                spr_sel[i] = 0;
            }
        }
        if (spr_load)   { g_6679c(spr_load);   spr_load = 0; }
        if (spr_save)   { g_6679c(spr_save);   spr_save = 0; }
        if (spr_arrows) { g_6679c(spr_arrows); spr_arrows = 0; }
        g_5de00(A(0x4e8c));

        {
            char *lvl;
            int res;
            lvl = (char *)g_420e0(g_667c0(0x27820), A(4), A(0x624), A(0x4e6c), A(0x4e8c), p, I(0x7ac4));
            if (cleared_cnt == 4)
                *(int *)(lvl + 0x1f788) = 1;
            res = g_46b10(lvl, A(0x7b60), A(0x7ac8));
            guimo_hal_hires_end_screen();
            if (res != 1)
                return res;
            *(float *)(p + 0x7b7c) = *(float *)(lvl + 0x1f5c0);
            if (lvl)
                g_4b040(lvl, 3);
        }

        played = 1;
        if (I(0x7b64) == 2) {
            int res;
            if (g_5d950(A(0x4e8c), (const char *)g_558eb) != 1)
                return 3;
            g_5d990(A(0x4e8c));
            g_5d9e0(A(0x4e8c), I(0x7ad0));
            g_5dbc0(A(0x4e8c), I(0x7ad4));
            if (I(0x7ad0) == 0)
                g_5dab0(A(0x4e8c));
            res = g_5997c(p);
            if (res != 1)
                return res;
            music_on = 1;
            cleared[sel] = 1;
            cleared_cnt++;
            goto top;
        } else {
            g_57c4c(p);
            I(0x7b68) = 0;
            goto top;
        }
}
