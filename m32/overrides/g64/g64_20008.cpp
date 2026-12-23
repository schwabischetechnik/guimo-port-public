extern "C" {
extern int g_8512c;
extern int g_7512c[];
extern void g_9740(void *, void *, void *, void *, int, int);
extern void g_2e024(void);
extern void g_2dab4(void *);
extern void g_49840(void *, void *, unsigned short, unsigned short, int);
extern int g_1d114(void *);
}

#define PICK(n) ((g_8512c <= 0x3fff) ? (g_7512c[g_8512c++] % (n)) : (g_8512c = 0, g_7512c[0] % (n)))

struct BaseObj {
    char pad[0x1bc];
    BaseObj(void *f14, void *f4, void *f8, int fc, int f10) {
        g_9740(this, f14, f4, f8, fc, f10);
    }
};

struct Sub : BaseObj {
    void *f1bc;
    char pad1c0[0x1c8 - 0x1c0];
    Sub(void *f14, void *f4, void *f8, int fc, int f10)
        : BaseObj(f14, f4, f8, fc, f10) {
        f1bc = (void *)g_2e024;
        g_2dab4(this);
    }
};

struct World {
    char pad[0x13f4];
    int loaded[106];            /* +0x13f4: sprite set n is loaded */
    char pad159c[0x1f5e8 - 0x159c];
    int *p1f5e8;
};

struct T {
    int f0;
    void *f4;
    void *f8;
    int fc;
    int f10;
    World *f14;
    char pad18[0x28];
    unsigned int f40;
    unsigned int f44;
    char pad48[0x54];
    int f9c;
    char pada0[0x50];
    int ff0;
};

extern "C" int t_20008(T *b)
{
    if (b->ff0 != 4 && *b->f14->p1f5e8 == 2 && PICK(0x18) == 0 &&
        b->f14->loaded[0x69]) { /* v2.1 archives have no DRIBB sprite set */
        if (b->f9c == 3)
            g_49840(b->f14, new Sub(b->f14, b->f4, b->f8, b->fc, b->f10),
                    (unsigned short)((b->f40 >> 7) + 0x17),
                    (unsigned short)((b->f44 >> 7) + 0xb), 1);
        else
            g_49840(b->f14, new Sub(b->f14, b->f4, b->f8, b->fc, b->f10),
                    (unsigned short)((b->f40 >> 7) + 0xa),
                    (unsigned short)((b->f44 >> 7) + 0xb), 1);
    }
    if (g_1d114(b) == 1)
        return 1;
    return 0;
}

__asm__(".align 4\n");
