extern "C" {
extern void g_4be20(void *, const char *);
extern int g_9940(void *);
extern void g_9900(void *, int, void *);
extern void g_9740(void *, void *, void *, int, int, void *);
extern void g_2bd74(void *);
extern void g_3e76c(void *);
extern void g_49840(void *, void *, unsigned short, unsigned short, int);
#include "arg_order.h"
extern int g_150c0(void *);
extern int g_a790(void *);
extern void g_a750(void *);
extern void g_165f0(void *, int);
extern int g_11b60(void *);
extern void g_12a70(void *);
extern void g_9e60(void *);
extern int g_15f30(void *, int, int);
extern void g_1add0(void *, int);
extern void g_2e0d4(void);
extern void g_4183c(void);
extern void g_1aecc(void);
extern const char g_3dcc9[];
extern int g_8512c;
extern int g_7512c[];
}

#define RAND_12C() ((g_8512c <= 0x3fff) ? g_7512c[g_8512c++] : (g_8512c = 0, g_7512c[0]))

struct BaseObj {
    char pad[0x1bc];
    BaseObj(void *f14, void *f4, void *f8, int fc, int f10) {
        g_9740(this, f14, f4, f8, fc, f10);
    }
    ~BaseObj() {}
};

struct Sub1 : BaseObj {
    void *f1bc;
    int f1c0;
    Sub1(void *f14, void *f4, void *f8, int fc, int f10)
        : BaseObj(f14, f4, f8, fc, f10) {
        f1bc = (void *)g_2e0d4;
        g_2bd74(this);
    }
};

struct Sub2 : BaseObj {
    void *f1bc;
    int f1c0;
    Sub2(void *f14, void *f4, void *f8, int fc, int f10)
        : BaseObj(f14, f4, f8, fc, f10) {
        f1bc = (void *)g_4183c;
        g_3e76c(this);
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
    char pad18[0x4];
    T *f1c;
    int f20;
    int f24;
    char pad28[0x8];
    int f30;
    char pad34[0x2];
    short f36;
    short f38;
    short f3a;
    short f3c;
    unsigned char f3e;
    char pad3f;
    unsigned int f40;
    unsigned int f44;
    int f48;
    char pad4c[0x8];
    unsigned short f54;
    char pad56[0x2];
    int f58;
    int *f5c;
    B60 *b60;
    int f64;
    int f68;
    char pad6c[0x30];
    int f9c;
    int fa0;
    int fa4;
    char pada8[0x4];
    T *fac;
    char padb0[0x18];
    unsigned char fc8;
    unsigned char fc9;
    char padca[0x22];
    int fec;
    int ff0;
    char padf4[0xb8];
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
    r->y1 = m->f44 + (((m->fc9 - 1) - m->b60->p[m->f68].x3) << 7);
}

extern "C" void t_3dcdc(T *p)
{
    p->f24 = 0x53;
    p->f1c0 = 1;
    p->f20 = 2;
    p->f30 = 0x4b;
    p->f36 = 0x3200;
    p->f38 = 1;
    p->f3a = 0x100;
    p->f3c = 0x100;
    p->f3e = 0x10;
    p->f9c = 3;
    p->fa0 = 1;
    p->fa4 = 3;
    p->fec = 0;

    if (*(int *)((char *)p->f14 + 0x16e8) > 1)
        g_4be20(p->f14, g_3dcc9);

    p->f1c4 = 1;
}

extern "C" int t_3ddcc2(T *b)
{
    if (!g_9940(b))
        return 0;
    if (b->ff0)
        return 1;

    if (**(int **)((char *)b->f14 + 0x1f5e8) == 2) {
        if (!((unsigned)RAND_12C() % 4)) {
            g_49840(b->f14,
                    new Sub1(b->f14, b->f4, b->f8, b->fc, b->f10),
                    (unsigned short)((b->f40 >> 7) + (RAND_12C() % b->fc8) - 4),
                    (unsigned short)((b->f44 >> 7) + (RAND_12C() % b->fc9) - 8),
                    1);
        }
    }

    if (b->fa4 == 6) {
        if (RAND_12C() % 3 == 0) {
            unsigned char c = !((unsigned)RAND_12C() % 2);
            int sel = 0;
            if (c)
                sel = 3;
            Sub2 *o = new Sub2(b->f14, b->f4, b->f8, b->fc, b->f10);
            g_49840(b->f14, o,
                    (unsigned short)((b->f40 >> 7) + RAND_12C() % b->fc8 - 8),
                    (unsigned short)(b->f44 >> 7), sel);
            ((T *)o)->f1c = b->f1c;
        }
    }

    if (b->f1c0 != 1 && b->fa4 != 6) {

    if (g_150c0(b) == 1) {
        T *other = b->fac;
        if (other == b->f1c)
            goto done;
        if (other->f20 == 2)
            goto done;
        if (other->f20 == 1 && other->f48 < 0)
            goto done;

        b->fa4 = 6;
        *(int *)((char *)b->f14 + 0x1f640) += 0x3c;

        if (b->f1c->f20 == 0) {
            if (b->f1c4 == 1) {
                switch (RAND_12C() % 4) {
                case 0: g_4be20(b->f14, "Strike!"); break;
                case 1: g_4be20(b->f14, "Hasta la vista!"); break;
                case 2: g_4be20(b->f14, "Bye!"); break;
                case 3: g_4be20(b->f14, "Bingo!"); break;
                }
            } else {
                switch (RAND_12C() % 4) {
                case 0: g_4be20(b->f14, "Good bye!"); break;
                case 2: g_4be20(b->f14, "Tchau!"); break;
                case 3: g_4be20(b->f14, "What a mess!"); break;
                }
            }
        }

        Rect c, a;
        int dir;
        if (b->f9c == 0) {
            edges(b->f1c, &c);
            edges(b->fac, &a);
            if (((c.y0 + c.y1) >> 1) <= a.y0) {
                g_9900(b, 3, b->fac);
                dir = 0;
            } else {
                g_9900(b, 1, b->fac);
                dir = 0;
            }
        } else {
            edges(b->f1c, &c);
            edges(b->fac, &a);
            if (((c.y0 + c.y1) >> 1) <= a.y0) {
                g_9900(b, 2, b->fac);
                dir = 3;
            } else {
                g_9900(b, 0, b->fac);
                dir = 3;
            }
        }
        if (g_15f30(b->fac, b->f48, dir) == 1)
            b->f1c->f58 += b->f48;
        else
            b->fec = 1;
    }

done:
    if (!g_a790(b)) {
        b->f1c4 = 0;
        g_a750(b);
        g_165f0(b, b->f5c[1]);
    }

    if (b->fa4 != 3) {
        if (b->fa4 == 4) {
            if (!g_11b60(b)) {
                b->f1c4 = 0;
                b->fa4 = 3;
                g_165f0(b, b->f5c[1]);
                int v = b->f54 - (b->f3e << 2);
                if (v <= 0x80) {
                    b->fa4 = 6;
                    if (b->f1c->f20 == 0) {
                        if (!((unsigned)RAND_12C() % 2))
                            g_4be20(b->f14, "I missed!");
                        else
                            g_4be20(b->f14, "What a bad luck!");
                    }
                    *(int *)((char *)b->f14 + 0x1f640) += 0x3c;
                } else {
                    b->f54 = (unsigned short)v;
                }
            }
        }
    } else {
        g_12a70(b);
    }

    } else {
        b->f1c0 = 0;
    }

    g_9e60(b);
    return 1;
}

extern "C" void t_3e74c(T *a, int b)
{
    a->f1bc = (void *)g_1aecc;
    g_1add0(a, b);
}
