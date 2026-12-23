#include <stdint.h>
extern "C" {
extern unsigned char g_1aecc[];
extern unsigned char g_2e084[];
}
/* Combined true-entry C++ reconstruction for split row 0x3ccf8:
 *   0x3c7dc..0x3ce3c (1,632 B): t_3c7dc (true entry; vtable 0x41898)
 *     - 0x3c7dc..0x3ccf8 (1,308 B): prefix slice (src/g61/g61.c, row 0x3c7dc)
 *     - 0x3ccf8..0x3ce3c (  324 B): interior tail inside else (p->f9c != 0) arm
 *   0x3ce3c..0x3ce5c (   32 B): h_3ce3c (29 B destructor helper) + 3 B .align pad
 * Total: 1,664 B (0x3c7dc..0x3ce5c); row 0x3ccf8..0x3ce5c = .text[1308:1664] (356 B).
 */
extern "C" {
extern int g_8512c;
extern const int g_7512c[];

extern void g_9740(void *, void *, int, int, int, int);
extern void g_2c9f4(void *);
extern void g_49840(void *, void *, unsigned int, unsigned int, int);
#include "arg_order.h"
extern int g_16410(void *);
extern int g_109a0(void *);
extern int g_150c0(void *);
extern void g_9900(void *, int, void *);
extern int g_15f30(void *, int, int);
extern void g_1add0(void *, int);
}

#define RAND()  ((g_8512c <= 0x3fff) ? g_7512c[g_8512c++] : (g_8512c = 0, g_7512c[0]))

#define LI(s, o)  (*(int *)((char *)(s) + (o)))
#define UBB(s, o) (*(unsigned char *)((char *)(s) + (o)))

struct pad4_3c7dc {
    unsigned char f1f4, f1f5, f1f6, f1f7;
};

struct bank_3c7dc {
    char pad[0x1f4];
    struct pad4_3c7dc p[1];
};

struct spr_3c7dc {
    char pad00[0x14];
    void *ctx14;
    int pad18;
    struct spr_3c7dc *r1c;
    int f20;
    char pad24[0x1c];
    int x40;
    int y44;
    int f48;
    char pad4c[0x06];
    unsigned short step52;
    char pad54[0x04];
    int f58;
    char pad5c[0x04];
    struct bank_3c7dc *b60;
    int state64;
    int frame68;
    char pad6c[0x30];
    int f9c;
    int padA0;
    int fa4;
    int padA8;
    struct spr_3c7dc *ac;
    char padB0[0x04];
    int fb4;
    char padB8[0x10];
    unsigned char w_c8;
    unsigned char h_c9;
    char padCA[0x22];
    int fec;
    int ff0;
    char padF4[0xb8];
    int yoff_1ac;
    char pad1b0[0x0c];
    int vtab1bc;
    int f1c0;
    int f1c4;
    int f1c8;

    inline void get_bbox(int &x1, int &y1, int &x2, int &y2) {
        x1 = (b60->p[frame68].f1f5 << 7) + x40;
        y1 = ((b60->p[frame68].f1f6 + yoff_1ac) << 7) + y44;
        int w = w_c8;
        int r = b60->p[frame68].f1f4 + 1;
        x2 = ((w - r) << 7) + x40;
        int h = h_c9;
        int b = b60->p[frame68].f1f7 + 1;
        y2 = ((h - b) << 7) + y44;
    }
};

struct BaseObj {
    char pad[0x1bc];
    BaseObj(void *f14, int f4, int f8, int fc, int f10) {
        g_9740(this, f14, f4, f8, fc, f10);
    }
};

struct Sub : BaseObj {
    void *f1bc;
    int f1c0;
    Sub(void *f14, int f4, int f8, int fc, int f10)
        : BaseObj(f14, f4, f8, fc, f10) {
        f1bc = (void *)g_2e084;
        g_2c9f4(this);
    }
};

extern "C" int t_3c7dc(struct spr_3c7dc *p)
{
    int px1, py1, px2, py2;
    int tx1, ty1, tx2, ty2;
    int mode;
    int xb, yb;

    p->state64 = p->fa4;
    if (p->ff0 != 0)
        return 1;

    if (LI((void *)LI(p->ctx14, 0x1f5e8), 0) == 2) {
        if ((RAND() & 7) == 0) {
            g_49840(p->ctx14, new Sub(p->ctx14, LI(p, 0x4), LI(p, 0x8), LI(p, 0xc), LI(p, 0x10)),
                    (xb = ((unsigned)p->x40 >> 7) + (UBB(p, 0xc8) >> 1) - 8,
                     (unsigned)(xb + RAND() % 8) & 0xffff),
                    (yb = ((unsigned)p->y44 >> 7) + (UBB(p, 0xc9) >> 1) - 8,
                     (unsigned)(yb + RAND() % 8) & 0xffff),
                    1);
        }
    }

    p->step52 += RAND() % 32;
    { int rr = RAND() % 128;
      if (p->y44 - rr < 0) p->y44 = 0; else p->y44 -= rr; }

    if (p->fb4 == 3)
        return 0;

    if (p->fa4 == 6)
        g_16410(p);

    if (p->f1c8 == 1)
        return 1;

    if (p->f1c0 != 1) {
        if (!g_109a0(p) || p->f1c4 <= 0)
            p->fa4 = 6;
        else
            p->f1c4 -= p->step52;
    } else
        p->f1c0 = 0;

    if (g_150c0(p) == 1) {
        if (p->ac->f20 == 2)
            return 1;
        if (p->r1c == p->ac)
            return 1;
        if (p->ac->f20 == 1 && p->ac->f48 < 0)
            return 1;

        if (p->f9c == 0) {
            p->r1c->get_bbox(px1, py1, px2, py2);
            p->ac->get_bbox(tx1, ty1, tx2, ty2);
            if (((unsigned)(py1 + py2) >> 1) <= (unsigned)ty1) {
                g_9900(p, 3, p->ac);
                mode = 0;
            } else {
                g_9900(p, 1, p->ac);
                mode = 0;
            }
        } else {
            p->r1c->get_bbox(px1, py1, px2, py2);
            p->ac->get_bbox(tx1, ty1, tx2, ty2);
            if (((unsigned)(py1 + py2) >> 1) <= (unsigned)ty1) {
                g_9900(p, 2, p->ac);
                mode = 3;
            } else {
                g_9900(p, 0, p->ac);
                mode = 3;
            }
        }

        if (g_15f30(p->ac, p->f48, mode) == 1)
            p->r1c->f58 += p->f48;
        p->f1c8 = 1;
    }
    return 1;
}

extern "C" void h_3ce3c(struct spr_3c7dc *p, int arg)
{
    p->vtab1bc = (void *)g_1aecc;
    g_1add0(p, arg);
}

extern "C" void h_3ce5c_pad(void)
{
}
