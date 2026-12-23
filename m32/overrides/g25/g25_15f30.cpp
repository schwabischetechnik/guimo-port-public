/* MATCHED -- row 0x15f30 (team_20261114-075309-eff8_15f30, 1197 B, src/g25/g25.c).
 *
 * Hit/damage and debris-spawn stepper on actor record `b` (`t_15f30(b, d, id)`).
 * Compiled with the G25 C++ chain (`extern "C"` selects cc1plus 2.7.2.1 with
 * src/g25/gcc.opt + src/g25/flags_sem.opt).
 *
 * Key structural facts measured from the target slice 0x15f30..0x163dd:
 *   1. The 0x15f8c..0x16088 block is two inlined calls `a650(b, 9)` and
 *      `a650(b, 8)` to the TU-local helper at 0xa650 (`b->b60->f384[v * 3]`
 *      folds to offsets 0x3f0 and 0x3e4).
 *   2. The spawn loop `for (i = 0; i < RAND_12C() % 4 + 4; i++)` allocates
 *      and initializes a 0x1c4-byte `Sub` object via `new Sub(...)` (inline
 *      base + derived C++ constructors calling `g_9740`, setting `f1bc =
 *      g_2e0a4`, and calling `g_2c2e4`).
 *   3. `if (!((unsigned)RAND_12C() % 2))` branches between `g_49840(..., 0)`
 *      and `g_49840(..., 3)`; cc1plus distributes the `(unsigned short)` cast
 *      and arithmetic into both ternary arms of `RAND_12C()` and cross-jumps
 *      the shared X-coordinate evaluation tail at 0x16258 -> 0x162ea/0x16310.
 *   4. Switch case order `0x0c`, `0x0f/0x11/0x50`, `0x2f/0x30`, `default`
 *      places case 1 at 0x16370 after the 15-byte `.align 4,0x90` pad at
 *      0x16361.
 */
extern "C" {
extern int g_8512c;
extern int g_7512c[];
extern void g_a6e0(void *, int);
extern void g_165f0(void *, int);
extern void g_9740(void *, void *, int, int, int, int);
extern void g_2c2e4(void *);
extern void g_49840(void *, void *, unsigned short, unsigned short, int);
#include "arg_order.h"
extern void g_2e0a4(void);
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
        f1bc = (void *)g_2e0a4;
        g_2c2e4(this);
    }
};

struct B60 {
    char pad0[0x190];
    char f190[0x1f4];
    int f384[32];
    int f404;
};

struct T {
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    void *f14;
    char pad18[0xc];
    int f24;
    char pad28[0x18];
    unsigned int f40;
    unsigned int f44;
    int f48;
    char pad4c[0x10];
    int *f5c;
    B60 *b60;
    int f64;
    int f68;
    int f6c;
    int f70;
    char f74;
    char pad75[3];
    int f78;
    char pad7c[0xc];
    int f88;
    int f8c;
    int f90;
    char f94;
    char pad95[3];
    int f98;
    int f9c;
    int fa0;
    int fa4;
    char pada8[0x20];
    unsigned char fc8;
    unsigned char fc9;
    char padca[0x3a];
    int f104;
    int f108;
    int f10c;
    char pad110[0xa0];
    int f1b0;
    int f1b4;
};

static inline void a650(T *b, int v)
{
    if (b->f104 != 1) {
        if (b->b60->f404 != 0) {
            g_a6e0(b, v);
        } else if (b->f8c == 0) {
            b->f90 = b->f6c;
            b->f98 = b->f78;
            b->f94 = b->f74;
            b->f6c = 0;
            b->f78 = 1;
            b->f88 = v;
            b->f74 = b->b60->f190[b->b60->f384[v * 3]];
            b->f8c = 1;
        }
    }
}

extern "C" int t_15f30(T *b, int d, int id)
{
    int i;

    if (b->f10c == 1)
        return 0;
    if (b->f48 < 0 || b->f1b4 > 0)
        return 0;
    b->f48 -= d;

    if (b->fa4 != 6) {
        if (b->f9c == id)
            a650(b, 9);
        else
            a650(b, 8);
        if (b->f1b0 == 0)
            g_165f0(b, b->f5c[1]);
    }

    if (b->f1b0 == 0) {
        if (b->fa4 != 6)
            b->f1b0 = 0x5a;
        else
            b->f1b0 = 0x2d;

        if (**(int **)((char *)b->f14 + 0x1f5e8) == 2) {
            for (i = 0; i < RAND_12C() % 4 + 4; i++) {
                Sub *o = new Sub(b->f14, b->f4, b->f8, b->fc, b->f10);
                if (!((unsigned)RAND_12C() % 2)) {
                    g_49840(b->f14,
                            o,
                            (unsigned short)((b->f40 >> 7) + RAND_12C() % b->fc8),
                            (unsigned short)((b->f44 >> 7) + (RAND_12C() % b->fc9 >> 1)),
                            0);
                } else {
                    g_49840(b->f14,
                            o,
                            (unsigned short)((b->f40 >> 7) + RAND_12C() % b->fc8),
                            (unsigned short)((b->f44 >> 7) + (RAND_12C() % b->fc9 >> 1)),
                            3);
                }
                switch (b->f24) {
                case 0x0c:
                    ((T *)o)->fa4 = 1;
                    break;
                case 0x0f:
                case 0x11:
                case 0x50:
                    ((T *)o)->fa4 = 2;
                    break;
                case 0x2f:
                case 0x30:
                    ((T *)o)->fa4 = 3;
                    break;
                default:
                    ((T *)o)->fa4 = 0;
                    break;
                }
            }
        }
    }

    if (b->f48 <= 0)
        b->fa4 = 6;
    return 1;
}
