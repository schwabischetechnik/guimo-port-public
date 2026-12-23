extern "C" {
extern void g_16410(void *);
extern int g_150c0(void *);
extern void g_9900(void *, int, void *);
extern int g_15f30(void *, int, int);
extern void g_9740(void *, void *, int, int, int, int);
extern void g_2bd74(void *);
extern void g_49840(void *, void *, unsigned short, unsigned short, int);
#include "arg_order.h"
extern void *g_667c0(int);
extern void g_2e0d4(void);
extern void g_1add0(void *, void *);
extern void g_1aecc(void);
extern int g_8512c;
extern int g_7512c[];
}

#define RAND_12C() ((g_8512c <= 0x3fff) ? g_7512c[g_8512c++] : (g_8512c = 0, g_7512c[0]))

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
        f1bc = (void *)g_2e0d4;
        g_2bd74(this);
    }
};

typedef struct {
    unsigned char x0, x1, x2, x3;
} Frame;

typedef struct {
    char pad[0x1f4];
    Frame p[1];
} B60;

typedef struct T T;
struct T {
    char pad0[0x4];
    int f4;
    int f8;
    int fc;
    int f10;
    void *f14;
    char pad18[0x4];
    T *f1c;
    int f20;
    char pad24[0x1c];
    unsigned int f40;
    unsigned int f44;
    int f48;
    char pad4c[0xc];
    int f58;
    char pad5c[0x4];
    B60 *b60;
    int f64;
    int f68;
    char pad6c[0x30];
    int f9c;
    char pada0[0x4];
    int fa4;
    char pada8[0x4];
    T *fac;
    char padb0[0x4];
    int fb4;
    char padb8[0x10];
    unsigned char fc8;
    unsigned char fc9;
    char padca[0x26];
    int ff0;
    char padf4[0xb8];
    int f1ac;
    char pad1b0[0xc];
    void *f1bc;
    int f1c0;
};

static inline void edges(T *m, unsigned int *x0, unsigned int *y0, unsigned int *x1, unsigned int *y1)
{
    *x0 = (m->b60->p[m->f68].x1 << 7) + m->f40;
    *y0 = ((m->b60->p[m->f68].x2 + m->f1ac) << 7) + m->f44;
    *x1 = (((m->fc8 - 1) - m->b60->p[m->f68].x0) << 7) + m->f40;
    *y1 = (((m->fc9 - 1) - m->b60->p[m->f68].x3) << 7) + m->f44;
}

extern "C" int t_3d53c(T *b)
{
    int i;
    int r;
    unsigned int ax0, ay0, ax1, ay1;
    unsigned int cx0, cy0, cx1, cy1;

    b->f64 = b->fa4;
    if (b->ff0)
        return 1;

    g_16410(b);
    if (b->fb4 == 3)
        return 0;

    if (**(int **)((char *)b->f14 + 0x1f5e8) == 2) {
        for (i = 0; i < RAND_12C() % 3; i++) {
            g_49840(b->f14,
                    new Sub(b->f14, b->f4, b->f8, b->fc, b->f10),
                    (unsigned short)((b->f40 >> 7) + RAND_12C() % b->fc8 - 4),
                    (unsigned short)((b->f44 >> 7) + RAND_12C() % b->fc9 - 8),
                    b->f9c);
        }
    }

    if (b->f1c0 == 0) {
        if (g_150c0(b) == 1) {
            if (b->fac->f20 == 2)
                return 1;
            if (b->f1c == b->fac)
                return 1;
            if (b->fac->f20 == 1 && b->fac->f48 < 0)
                return 1;

            if (b->f9c == 0) {
                edges(b->f1c, &ax0, &ay0, &ax1, &ay1);
                edges(b->fac, &cx0, &cy0, &cx1, &cy1);
                if (((ay0 + ay1) >> 1) <= cy0) {
                    g_9900(b, 3, b->fac);
                    r = 0;
                } else {
                    g_9900(b, 1, b->fac);
                    r = 0;
                }
            } else {
                edges(b->f1c, &ax0, &ay0, &ax1, &ay1);
                edges(b->fac, &cx0, &cy0, &cx1, &cy1);
                if (((ay0 + ay1) >> 1) <= cy0) {
                    g_9900(b, 2, b->fac);
                    r = 3;
                } else {
                    g_9900(b, 0, b->fac);
                    r = 3;
                }
            }

            if (g_15f30(b->fac, b->f48, r) == 1)
                b->f1c->f58 += b->f48;
            b->f1c0 = 1;
        }
    }
    return 1;
}

extern "C" void t_3daac(T *d, void *a)
{
    d->f1bc = (void *)g_1aecc;
    g_1add0(d, a);
}
