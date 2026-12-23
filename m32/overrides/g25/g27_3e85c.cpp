extern "C" {
extern int g_9940(void *);
extern void g_9740(void *, void *, int, int, int, int);
extern void g_2c9f4(void *);
extern void g_49840(void *, void *, unsigned short, unsigned short, int);
#include "arg_order.h"
extern void g_9900(void *, int, void *);
extern int g_15f30(void *, int, int);
extern int g_a790(void *);
extern void g_a750(void *);
extern void g_1add0(void *, int);
extern void g_1aecc(void);
extern void g_165f0(void *, int);
extern int g_11b60(void *);
extern void g_12a70(void *);
extern void g_9e60(void *);
extern int g_150c0(void *);
extern void g_4099c(void *);
extern void g_2e084(void);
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
        f1bc = (void *)g_2e084;
        g_2c9f4(this);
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
    int *f5c;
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
    char padca[0x22];
    int fec;
    int ff0;
    char padf4[0xb8];
    int f1ac;
    char pad1b0[0x10];
    int f1c0;
};

static inline void edges(T *m, unsigned int *x0, unsigned int *y0, unsigned int *x1, unsigned int *y1)
{
    *x0 = (m->b60->p[m->f68].x1 << 7) + m->f40;
    *y0 = ((m->b60->p[m->f68].x2 + m->f1ac) << 7) + m->f44;
    *x1 = (((m->fc8 - 1) - m->b60->p[m->f68].x0) << 7) + m->f40;
    *y1 = (((m->fc9 - 1) - m->b60->p[m->f68].x3) << 7) + m->f44;
}

extern "C" int t_3e85c(T *b)
{
    int m;
    unsigned int ax0, ay0, ax1, ay1;
    unsigned int cx0, cy0, cx1, cy1;

    if (g_9940(b) == 0)
        return 0;
    if (b->ff0 != 0)
        return 1;

    if (**(int **)((char *)b->f14 + 0x1f5e8) == 2 && !((unsigned)RAND_12C() % 4)) {
        g_49840(b->f14,
                new Sub(b->f14, b->f4, b->f8, b->fc, b->f10),
                (unsigned short)((b->f40 >> 7) + RAND_12C() % b->fc8 - 4),
                (unsigned short)((b->f44 >> 7) + RAND_12C() % b->fc9 - 8),
                1);
    }

    if (b->f1c0 != 1 && b->fa4 != 6) {
        if (g_150c0(b) == 1) {
            if (b->fac->f20 != 2 && b->fac->fa4 != 6 &&
                !(b->fac->f20 == 1 && b->fac->f48 < 0)) {
                b->fa4 = 6;
                if (b->f9c == 0) {
                    edges(b->f1c, &ax0, &ay0, &ax1, &ay1);
                    edges(b->fac, &cx0, &cy0, &cx1, &cy1);
                    if (((ay0 + ay1) >> 1) <= cy0) {
                        g_9900(b, 3, b->fac);
                        m = 0;
                    } else {
                        g_9900(b, 1, b->fac);
                        m = 0;
                    }
                } else {
                    edges(b->f1c, &ax0, &ay0, &ax1, &ay1);
                    edges(b->fac, &cx0, &cy0, &cx1, &cy1);
                    if (((ay0 + ay1) >> 1) <= cy0) {
                        g_9900(b, 2, b->fac);
                        m = 3;
                    } else {
                        g_9900(b, 0, b->fac);
                        m = 3;
                    }
                }

                if (g_15f30(b->fac, b->f48, m) == 1)
                    b->f1c->f58 += b->f48;
                else
                    b->fec = 1;
            }
        }

        if (g_a790(b) == 0) {
            g_a750(b);
            g_165f0(b, b->f5c[1]);
        }

        switch (b->fa4) {
        case 4:
            if (g_11b60(b) == 0)
                b->fa4 = 6;
            break;
        case 3:
            g_12a70(b);
            break;
        }
    } else {
        b->f1c0 = 0;
    }

    g_9e60(b);
    return 1;
}

extern "C" void t_3ee3c(Sub *d, int f)
{
    d->f1bc = (void *)g_1aecc;
    g_1add0(d, f);
}
