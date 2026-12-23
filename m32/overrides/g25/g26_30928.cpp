extern "C" {
extern void g_4be20(void *, const char *);
extern int g_98c0(void *, int);
extern void g_165f0(void *, int);
extern int g_16780(void *, int);
extern void g_a650(void *, int);
extern void g_9740(void *, void *, void *, int, int, int);
extern void g_2c2e4(void *);
extern void g_49840(void *, void *, unsigned short, unsigned short, int);
#include "arg_order.h"
extern void g_2e0a4(void);
extern int g_8512c;
extern int g_7512c[];
}

#define RAND_12C() ((g_8512c <= 0x3fff) ? g_7512c[g_8512c++] : (g_8512c = 0, g_7512c[0]))

struct BaseObj {
    char pad[0x1bc];
    BaseObj(void *f14, void *f4, void *f8, int fc, int f10) {
        g_9740(this, f14, f4, f8, fc, f10);
    }
};

struct Sub : BaseObj {
    void *f1bc;
    int f1c0;
    Sub(void *f14, void *f4, void *f8, int fc, int f10)
        : BaseObj(f14, f4, f8, fc, f10) {
        f1bc = (void *)g_2e0a4;
        g_2c2e4(this);
    }
};

struct B60Item {
    unsigned char x0;
    unsigned char x1;
    unsigned char x2;
    unsigned char x3;
};

struct B60 {
    char pad[0x1f4];
    B60Item p[1];
};

struct T {
    int f0;
    void *f4;
    void *f8;
    int fc;
    int f10;
    void *f14;
    char pad18[0x8];
    int f20;
    char pad24[0x1c];
    unsigned int f40;
    unsigned int f44;
    char pad48[0x14];
    int *f5c;
    B60 *b60;
    int f64;
    int f68;
    char pad6c[0x38];
    int fa4;
    char pada8[0x4];
    T *fac;
    char padb0[0x18];
    unsigned char fc8;
    unsigned char fc9;
    char padca[0xa8];
    int f174;
    char pad178[0x34];
    int f1ac;
    char pad1b0[0xc];
    void *f1bc;
    int f1c0;
};

struct Rect {
    unsigned int y1, x1, y0, x0;
};

static inline void edges(T *m, Rect *r)
{
    r->x0 = (m->b60->p[m->f68].x1 << 7) + m->f40;
    r->y0 = ((m->b60->p[m->f68].x2 + m->f1ac) << 7) + m->f44;
    r->x1 = (((m->fc8 - 1) - m->b60->p[m->f68].x0) << 7) + m->f40;
    r->y1 = m->f44 + (((m->fc9 - 1) - m->b60->p[m->f68].x3) << 7);
}

extern "C" void t_30928(T *b)
{
    Rect c, a;

    if (b->f1c0 == 0) {
        if (b->fac->f20 != 0)
            return;
        if (g_98c0(b->fac, 0xb) == 1) {
            b->f1c0 = 1;
            g_4be20(b->f14, "Activated!");
            g_165f0(b, b->f5c[1]);
            b->fac->f174 = 0xc8;
        } else {
            g_4be20(b->f14, "Insert coin?");
            return;
        }
    }

    if (b->fac->f20 == 2)
        return;

    edges(b, &c);
    edges(b->fac, &a);

    if (a.x1 > c.x0 && a.x0 < c.x1 && a.y0 < c.y1) {
        if (b->fac->fa4 == 4 && g_16780(b->fac, 0) == 1) {
            g_a650(b, 7);
            g_165f0(b, b->f5c[0]);
            if (**(int **)((char *)b->f14 + 0x1f5e8) == 2) {
                int kind, i;
                for (i = 0; i <= 9; i++) {
                    Sub *o;
                    switch (RAND_12C() % 3) {
                    case 0: kind = 3; break;
                    case 1: kind = 0; break;
                    case 2: kind = 1; break;
                    }
                    o = new Sub(b->f14, b->f4, b->f8, b->fc, b->f10);
                    g_49840(b->f14,
                            o,
                            (unsigned short)((b->f40 >> 7) + RAND_12C() % b->fc8 - 8),
                            (unsigned short)((b->f44 >> 7) + (b->fc9 >> 1) + 8),
                            kind);
                    ((T *)o)->fa4 = 3;
                }
            }
        }
    }
}
