/* READABLE.c -- reconstruction of row 0x4111c (unit AI tick + dtor + vtable table + ctor) */
typedef struct T T;

extern "C" {
extern int g_9940(void *);
extern void g_9900(void *, int, void *);
extern int g_14aa0(void *);
extern int g_11b60(void *);
extern void g_165f0(void *, int);
extern int g_150c0(void *);
extern int g_15f30(void *, int, int);
extern void g_9e60(void *);
extern void *g_667c0(int);
extern void g_9740(void *, void *, int, int, int, int);
extern void g_3e76c(void *);
extern void g_49840(void *, void *, unsigned short, unsigned short, int);
#include "arg_order.h"
extern void g_1add0(void *, int);
extern void g_1aecc(void);
extern void g_4108c(void *);
extern void g_40a4c(void *self);
extern void g_402dc(void *self);
extern void g_3fd4c(void *self);
extern void g_3f58c(void *self);
extern void g_3ee5c(void *self);
extern void g_3e76c(void *self);
extern void g_3dcdc(void *self);
extern void g_3dacc(void *self);
extern void g_3d4cc(void *self);
extern void g_3ce5c(void *self);
extern void g_3c73c(void *self);
extern void g_3c22c(void *self);
extern void g_3bf0c(void *self);
extern void g_3b6ec(void *self);
extern void g_3b1ec(void *self);
extern void g_3acdc(void *self);
extern void g_3a50c(void *self);
extern void g_39f9c(void *self);
extern void g_39a7c(void *self);
extern void g_394ac(void *self);
extern void g_38fcc(void *self);
extern void g_38abc(void *self);
extern void g_37ffc(void *self);

extern int t_4111c(T *);
extern int g_40acc(T *);
extern int g_403dc(T *);
extern int g_3fdcc(T *);
extern int g_3f63c(T *);
extern int g_3ef6c(T *);
extern int g_3e85c(T *);
extern int g_3ddcc(T *);
extern int g_3db5c(T *);
extern int g_3d53c(T *);
extern int g_3cefc(T *);
extern int g_3c7dc(T *);
extern int g_3c2ac(T *);
extern int g_3c05c(T *);
extern int g_3b76c(T *);
extern int g_3b26c(T *);
extern int g_3ad7c(T *);
extern int g_3a5bc(T *);
extern int g_3a09c(T *);
extern int g_39b3c(T *);
extern int g_3953c(T *);
extern int g_3903c(T *);
extern int g_38b5c(T *);
extern int g_3812c(T *);

extern int g_8512c;
extern int g_7512c[];
}

#define RAND_12C() ((g_8512c <= 0x3fff) ? g_7512c[g_8512c++] : (g_8512c = 0, g_7512c[0]))

struct VtblEntry {
    short delta;
    short index;
    int (*pfn)(T *);
};

extern "C" const VtblEntry vtbl_417dc[24][2];

typedef struct {
    unsigned char x0, x1, x2, x3;
} Frame;

typedef struct {
    char pad[0x1f4];
    Frame p[1];
} B60;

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
    char padb0[0x18];
    unsigned char fc8;
    unsigned char fc9;
    char padca[0x26];
    int ff0;
    char padf4[0xb8];
    int f1ac;
    char pad1b0[0xc];
    void *f1bc;
    int f1c0;
    int f1c4;
    int f1c8;
    int f1cc;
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
        f1bc = (void *)vtbl_417dc[6];
        g_3e76c(this);
    }
};

static inline void edges(T *m, unsigned int *x0, unsigned int *y0,
                         unsigned int *x1, unsigned int *y1)
{
    *x0 = (m->b60->p[m->f68].x1 << 7) + m->f40;
    *y0 = ((m->b60->p[m->f68].x2 + m->f1ac) << 7) + m->f44;
    *x1 = (((m->fc8 - 1) - m->b60->p[m->f68].x0) << 7) + m->f40;
    *y1 = (((m->fc9 - 1) - m->b60->p[m->f68].x3) << 7) + m->f44;
}

extern "C" int t_4111c(T *b)
{
    int r;
    int d;
    unsigned int ax0, ay0, ax1, ay1;
    unsigned int cx0, cy0, cx1, cy1;

    if (g_9940(b) == 0)
        return 0;

    if (b->ff0 != 0)
        return 1;

    switch (b->f1cc) {
    case 0:
        b->f9c = 0;
        b->f1cc = 3;
        break;
    case 3:
        b->f9c = 3;
        b->f1cc = 0;
        break;
    }

    r = g_14aa0(b);
    if (r == 1 || r == 4 || r == 5)
        g_9900(b, 0xa, b->fac);

    b->f9c = 3;

    if (b->fa4 == 6) {
        g_11b60(b);
        if (b->f1c4 != 0) {
            if (b->f1c4 % 0x3c == 0)
                g_165f0(b, b->f5c[0]);
            b->f1c4--;
        } else {
            b->f1c4 = -1;
            g_165f0(b, b->f5c[0xd]);
            *(int *)((char *)b->f14 + 0x1f640) += 0x28;
        }
    }

    if (b->f1c4 > 0)
        goto tail;

    if (!(RAND_12C() % 3)) {
        Sub *o;
        int ci;
        char c;

        if (g_8512c <= 0x3fff) {
            ci = g_7512c[g_8512c++] & 1;
            c = !ci;
        } else {
            g_8512c = 0;
            ci = ((char *)g_7512c)[0] & 1;
            c = !ci;
        }
        d = 0;
        if (c)
            d = 3;

        o = new Sub(b->f14, b->f4, b->f8, b->fc, b->f10);
        g_49840(b->f14,
                o,
                (unsigned short)((b->f40 >> 7) + RAND_12C() % b->fc8 - 8),
                (unsigned short)(b->f44 >> 7),
                d);
        ((T *)o)->f1c = b->f1c;
    }

    if (b->f1c8 != 0)
        goto tail;

    if (g_150c0(b) != 1)
        goto tail;

    if (b->f1c == b->fac)
        goto tail;
    if (b->fac->f20 == 2)
        goto tail;
    if (b->fac->f20 == 1 && b->fac->f48 < 0)
        goto tail;

    b->fa4 = 6;
    b->f1c8 = 1;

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

tail:
    if (b->f1c0 == 0) {
        if (b->fa4 == 4)
            if (g_11b60(b) == 0)
                b->fa4 = 6;
    } else {
        b->f1c0 = 0;
    }
    g_9e60(b);
    return 1;
}

extern "C" void h_417bc(T *p, int v)
{
    p->f1bc = (void *)g_1aecc;
    g_1add0(p, v);
}

extern "C" const VtblEntry vtbl_417dc[24][2] = {
    { { 0, 0, 0 }, { 0, 0, t_4111c } },
    { { 0, 0, 0 }, { 0, 0, g_40acc } },
    { { 0, 0, 0 }, { 0, 0, g_403dc } },
    { { 0, 0, 0 }, { 0, 0, g_3fdcc } },
    { { 0, 0, 0 }, { 0, 0, g_3f63c } },
    { { 0, 0, 0 }, { 0, 0, g_3ef6c } },
    { { 0, 0, 0 }, { 0, 0, g_3e85c } },
    { { 0, 0, 0 }, { 0, 0, g_3ddcc } },
    { { 0, 0, 0 }, { 0, 0, g_3db5c } },
    { { 0, 0, 0 }, { 0, 0, g_3d53c } },
    { { 0, 0, 0 }, { 0, 0, g_3cefc } },
    { { 0, 0, 0 }, { 0, 0, g_3c7dc } },
    { { 0, 0, 0 }, { 0, 0, g_3c2ac } },
    { { 0, 0, 0 }, { 0, 0, g_3c05c } },
    { { 0, 0, 0 }, { 0, 0, g_3b76c } },
    { { 0, 0, 0 }, { 0, 0, g_3b26c } },
    { { 0, 0, 0 }, { 0, 0, g_3ad7c } },
    { { 0, 0, 0 }, { 0, 0, g_3a5bc } },
    { { 0, 0, 0 }, { 0, 0, g_3a09c } },
    { { 0, 0, 0 }, { 0, 0, g_39b3c } },
    { { 0, 0, 0 }, { 0, 0, g_3953c } },
    { { 0, 0, 0 }, { 0, 0, g_3903c } },
    { { 0, 0, 0 }, { 0, 0, g_38b5c } },
    { { 0, 0, 0 }, { 0, 0, g_3812c } },
};

static inline void base_ctor(void *o, void *a1, int a2, int a3, int a4, int a5)
{
    g_9740(o, a1, a2, a3, a4, a5);
}

static inline void post_ctor(void *o)
{
    g_4108c(o);
}

extern "C" void *h_4195c(T *o, void *a1, int a2, int a3, int a4, int a5)
{
    base_ctor(o, a1, a2, a3, a4, a5);
    o->f1bc = (void *)vtbl_417dc[0];
    post_ctor(o);
    return o;
}

extern "C" {
static inline void run_init(void (*fn)(void *), void *self)
{
	fn(self);
}

void *l_419ac(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[1];
	run_init(g_40a4c, self);
	return self;
}

void *l_419fc(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[2];
	run_init(g_402dc, self);
	return self;
}

void *l_41a4c(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[3];
	run_init(g_3fd4c, self);
	return self;
}

void *l_41a9c(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[4];
	run_init(g_3f58c, self);
	return self;
}

void *l_41aec(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[5];
	run_init(g_3ee5c, self);
	return self;
}

void *l_41b3c(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[6];
	run_init(g_3e76c, self);
	return self;
}

void *l_41b8c(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[7];
	run_init(g_3dcdc, self);
	return self;
}

void *l_41bdc(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[8];
	run_init(g_3dacc, self);
	return self;
}

void *l_41c2c(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[9];
	run_init(g_3d4cc, self);
	return self;
}

void *l_41c7c(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[10];
	run_init(g_3ce5c, self);
	return self;
}

void *l_41ccc(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[11];
	run_init(g_3c73c, self);
	return self;
}

void *l_41d1c(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[12];
	run_init(g_3c22c, self);
	return self;
}

void *l_41d6c(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[13];
	run_init(g_3bf0c, self);
	return self;
}

void *l_41dbc(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[14];
	run_init(g_3b6ec, self);
	return self;
}

void *l_41e0c(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[15];
	run_init(g_3b1ec, self);
	return self;
}

void *l_41e5c(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[16];
	run_init(g_3acdc, self);
	return self;
}

void *l_41eac(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[17];
	run_init(g_3a50c, self);
	return self;
}

void *l_41efc(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[18];
	run_init(g_39f9c, self);
	return self;
}

void *l_41f4c(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[19];
	run_init(g_39a7c, self);
	return self;
}

void *l_41f9c(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[20];
	run_init(g_394ac, self);
	return self;
}

void *l_41fec(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[21];
	run_init(g_38fcc, self);
	return self;
}

void *l_4203c(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[22];
	run_init(g_38abc, self);
	return self;
}

void *l_4208c(void *self, int a1, int a2, int a3, int a4, int a5)
{
	base_ctor(self, a1, a2, a3, a4, a5);
	*(void **)((char *)self + 0x1bc) = (void *)vtbl_417dc[23];
	run_init(g_37ffc, self);
	return self;
}
}
