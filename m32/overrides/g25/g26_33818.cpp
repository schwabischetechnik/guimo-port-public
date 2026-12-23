extern "C" {
extern void g_165f0(void *, int);
extern void g_4be20(void *, const char *);
extern void g_9740(void *, void *, void *, int, int, int);
extern void g_2c2e4(void *);
extern void g_2c1d4(void *);
extern void g_49840(void *, void *, unsigned short, unsigned short, int);
#include "arg_order.h"
extern void g_2e0a4(void);
extern void g_2e0b4(void);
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

struct Sub1 : BaseObj {
    void *f1bc;
    int f1c0;
    Sub1(void *f14, void *f4, void *f8, int fc, int f10)
        : BaseObj(f14, f4, f8, fc, f10) {
        f1bc = (void *)g_2e0a4;
        g_2c2e4(this);
    }
};

struct Sub2 : BaseObj {
    void *f1bc;
    int f1c0;
    Sub2(void *f14, void *f4, void *f8, int fc, int f10)
        : BaseObj(f14, f4, f8, fc, f10) {
        f1bc = (void *)g_2e0b4;
        g_2c1d4(this);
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
    char pad2[0x204];
    unsigned char f3fc;
    unsigned char f3fd;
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
    char padca[0xaa];
    int f174;
    char pad178[0x34];
    int f1ac;
    char pad1b0[0xc];
    void *f1bc;
    int f1c0;
    int f1c4;
};

struct Rect {
    unsigned int y1, x1, y0, x0;
};

static inline void edges(T *m, Rect *r)
{
    r->x0 = (m->b60->p[m->f68].x1 << 7) + m->f40;
    r->y0 = ((m->b60->p[m->f68].x2 + m->f1ac) << 7) + m->f44;
    r->x1 = (((m->fc8 - 1) - m->b60->p[m->f68].x0) << 7) + m->f40;
    r->y1 = (((m->fc9 - 1) - m->b60->p[m->f68].x3) << 7) + m->f44;
}

extern "C" void t_33828(T *b)
{
    Rect me, it;

    if (b->fac->f20 == 0 && b->f1c0 == 1 && b->fa4 != 6) {
        edges(b, &me);
        edges(b->fac, &it);
        it.x0 += (b->fac->b60->f3fc >> 2) << 7;
        it.x1 -= (b->fac->b60->f3fc >> 2) << 7;
        if ((it.x1 >> 7) >= (me.x0 >> 7) && (it.x0 >> 7) <= (me.x1 >> 7)) {
            unsigned int cy = ((unsigned int)b->fac->f44 >> 7) + b->fac->b60->f3fd;
            if (cy >= (me.y0 >> 7) - 1 && cy < (me.y1 >> 7) - 1) {
                g_165f0(b, b->f5c[0]);
                g_4be20(b->f14, "Wow!");
                b->fa4 = 6;
                b->fac->f174 = 0xc8;
                if (**(int **)((char *)b->f14 + 0x1f5e8) == 2) {
                    int kind, i;
                    for (i = 0; i <= 4; i++) {
                        Sub1 *o;
                        switch (RAND_12C() % 3) {
                        case 0: kind = 3; break;
                        case 1: kind = 0; break;
                        case 2: kind = 1; break;
                        }
                        o = new Sub1(b->f14, b->f4, b->f8, b->fc, b->f10);
                        g_49840(b->f14,
                                o,
                                (unsigned short)((b->f40 >> 7) + RAND_12C() % b->fc8 - 8),
                                (unsigned short)((b->f44 >> 7) + RAND_12C() % b->fc9 + 8),
                                kind);
                        ((T *)o)->fa4 = 3;
                    }
                }
            }
        }
    } else {
        if (**(int **)((char *)b->f14 + 0x1f5e8) == 2) {
            if (b->f1c4 == 0) {
                g_49840(b->f14,
                        new Sub2(b->f14, b->f4, b->f8, b->fc, b->f10),
                        (unsigned short)((b->f40 >> 7) + RAND_12C() % b->fc8),
                        (unsigned short)(b->f44 >> 7),
                        3);
                b->f1c4 = RAND_12C() % 100;
            } else {
                b->f1c4--;
            }
        }
    }
}
