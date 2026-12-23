#include <stdint.h>
extern "C" {
extern unsigned char g_2e084[];
}
extern "C" {
extern int g_8512c;
extern int g_7512c[];
extern void g_9740(void *, void *, void *, void *, void *, void *);
extern void g_2c9f4(void *);
extern void g_49840(void *, void *, int, int, int);
#include "arg_order.h"
extern int g_1d114(void *);
extern void g_19540(void *, int, int);
extern int g_9940(void *);
}

#define RAND_12C() ((g_8512c <= 0x3fff) ? g_7512c[g_8512c++] : (g_8512c = 0, g_7512c[0]))

struct Derived {
    char pad[0x1bc];
    void *vptr;
    char pad2[0x4];

    inline Derived(void *a1, void *a2, void *a3, void *a4, void *a5) {
        g_9740(this, a1, a2, a3, a4, a5);
    l1:
        vptr = (void *)g_2e084;
        g_2c9f4(this);
    l2:;
    }
};

struct T {
    char pad0[0x4];
    void *f04;
    void *f08;
    void *f0c;
    void *f10;
    void *f14;
    char pad18[0x28];
    unsigned int f40;
    unsigned int f44;
    char pad48[0x80];
    unsigned char fc8;
    unsigned char fc9;
    char padca[0x26];
    int ff0;
    char padf4[0x1b4];
    int f2a8;
};

extern "C" int t_27a28(T *b)
{
    if (b->ff0 != 4) {
        if (**(int **)((char *)b->f14 + 0x1f5e8) == 2) {
            if (RAND_12C() % 5 == 0) {
                g_49840(
                    b->f14,
                    new Derived(b->f14, b->f04, b->f08, b->f0c, b->f10),
                    (unsigned short)((b->f40 >> 7) + (RAND_12C() % (b->fc8 - 8))),
                    (unsigned short)((b->f44 >> 7) + (RAND_12C() % (b->fc9 - 8))),
                    1);
            }
        }
        if (g_1d114(b) == 1) {
            if (b->f2a8 == 1) {
                g_19540(b, 0, 0);
                b->f2a8 = 0;
            }
        } else {
            return 0;
        }
    } else {
        if (!g_9940(b))
            goto ret_zero;
    }
    return 1;
ret_zero:
    return 0;
}

__asm__(".align 4");
