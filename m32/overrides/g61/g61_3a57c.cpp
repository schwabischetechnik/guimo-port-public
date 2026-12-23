#include <stdint.h>
extern "C" {
extern unsigned char g_1aecc[];
extern unsigned char g_2e0d4[];
extern unsigned char g_3a574[];
extern unsigned char g_3a57f[];
extern unsigned char g_3a58c[];
extern unsigned char g_3a597[];
extern unsigned char g_3a5a2[];
extern unsigned char g_3a5ad[];
}
struct guimo_pad4 {
    unsigned char f1f4;
    unsigned char f1f5;
    unsigned char f1f6;
    unsigned char f1f7;
};

struct guimo_bank {
    char pad000[0x1f4];
    struct guimo_pad4 p[1];
};

struct guimo_world_sub {
    int mode;                  /* 0x00 */
};

struct guimo_world {
    char pad000[0x1f5e8];
    struct guimo_world_sub *sub; /* 0x1f5e8 */
};

struct guimo_sprite {
    int arg00;                 /* 0x00 */
    int arg04;                 /* 0x04 */
    int arg08;                 /* 0x08 */
    int arg0c;                 /* 0x0c */
    int arg10;                 /* 0x10 */
    struct guimo_world *world; /* 0x14 */
    int pad18;                 /* 0x18 */
    struct guimo_sprite *owner;/* 0x1c */
    int entity_kind;           /* 0x20 */
    char pad24[0x1a];          /* 0x24..0x3d */
    unsigned char anim_step;   /* 0x3e */
    unsigned char pad3f;       /* 0x3f */
    int x40;                   /* 0x40 */
    int y44;                   /* 0x44 */
    int damage;                /* 0x48 */
    char pad4c[0x08];          /* 0x4c..0x53 */
    unsigned short move_speed; /* 0x54 */
    char pad56[0x02];          /* 0x56..0x57 */
    int score_reward;          /* 0x58 */
    void *p5c;                 /* 0x5c */
    struct guimo_bank *b60;    /* 0x60 */
    int pad64;                 /* 0x64 */
    int frame68;               /* 0x68 */
    char pad6c[0x30];          /* 0x6c..0x9b */
    int facing;                /* 0x9c */
    int anim_dir;              /* 0xa0 */
    int state;                 /* 0xa4 */
    char padA8[0x04];          /* 0xa8..0xab */
    struct guimo_sprite *collider; /* 0xac */
    char padB0[0x18];          /* 0xb0..0xc7 */
    unsigned char w_c8;        /* 0xc8 */
    unsigned char h_c9;        /* 0xc9 */
    char padCA[0x22];          /* 0xca..0xeb */
    int hit_blocked;           /* 0xec */
    int paused;                /* 0xf0 */
    char padF4[0xb8];          /* 0xf4..0x1ab */
    int yoff_1ac;              /* 0x1ac */
    char pad1b0[0x0c];         /* 0x1b0..0x1bb */
    int vtbl;                  /* 0x1bc */
    int first_tick;            /* 0x1c0 */
    int taunt_id;              /* 0x1c4 */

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

extern "C" {
extern int g_7512c[];
extern int g_8512c;

extern int g_9940(void *s);
extern void g_4be20(void *world, int msg);
extern struct guimo_sprite *g_667c0(int n);
extern void g_9740(void *c, void *a1, void *a2, void *a3, void *a4, void *a5);
extern void g_2bd74(void *c);
extern void g_49840(void *world, void *c, int x, int y, int k);
#include "arg_order.h"
extern int g_150c0(void *s);
extern int g_9900(void *s, int k, void *t);
extern int g_15f30(void *t, int n, int v);
extern int g_a790(void *s);
extern void g_a750(void *s);
extern void g_165f0(void *s, void *v);
extern int g_11b60(void *s);
extern void g_12a70(void *s);
extern void g_9e60(void *s);
extern void g_1add0(void *s, int flags);
}

#define RAND()  ((g_8512c <= 0x3fff) ? g_7512c[g_8512c++] : (g_8512c = 0, g_7512c[0]))
#define PICK(n) (RAND() % (n))
#define PICK4() (RAND() & 3)

extern "C" const char p_3a57c[0x3e] = "\x74\x21\0"
	"Your clumsy!\0"
	"Bone head!\0"
	"Brainless!\0"
	"Watch out!\0"
	"You're sick!";

extern "C" const char pad_3a57c[2] = "\x8d\x36";

static inline void finish_2bd74(struct guimo_sprite *c) {
    c->vtbl = (uintptr_t)g_2e0d4;
    g_2bd74(c);
}

static inline struct guimo_sprite *ctor_2bd74(struct guimo_sprite *c, void *a1, void *a2, void *a3, void *a4, void *a5) {
    g_9740(c, a1, a2, a3, a4, a5);
    finish_2bd74(c);
    return c;
}

extern "C" int t_3a57c(struct guimo_sprite *p)
{
    int x1, y1, x2, y2;
    int x3, y3, x4, y4;
    int v;

    if (g_9940(p) == 0)
        return 0;
    if (p->paused != 0)
        return 1;

    if (p->world->sub->mode == 2 && PICK4() == 0) {
        g_49840(p->world,
                ctor_2bd74(g_667c0(0x1c4), p->world, (void *)p->arg04,
                           (void *)p->arg08, (void *)p->arg0c, (void *)p->arg10),
                ((((unsigned)p->x40 >> 7) + PICK(p->w_c8)) - 4) & 0xffff,
                ((((unsigned)p->y44 >> 7) + PICK(p->h_c9)) - 8) & 0xffff,
                1);
    }

    if (p->first_tick == 1 || p->state == 6)
        goto done;
    if (g_150c0(p) != 1)
        goto tail;

    if (p->collider == p->owner)
        goto tail;
    if (p->collider->entity_kind == 2)
        goto tail;
    if (p->collider->entity_kind == 1 && p->collider->damage < 0)
        goto tail;

    p->state = 6;
    if (p->collider->entity_kind == 0) {
        switch (PICK(6)) {
        case 0: g_4be20(p->world, (int)(uintptr_t)g_3a574); break;
        case 1: g_4be20(p->world, (int)(uintptr_t)g_3a57f); break;
        case 2: g_4be20(p->world, (int)(uintptr_t)g_3a58c); break;
        case 3: g_4be20(p->world, (int)(uintptr_t)g_3a597); break;
        case 4: g_4be20(p->world, (int)(uintptr_t)g_3a5a2); break;
        case 5: g_4be20(p->world, (int)(uintptr_t)g_3a5ad); break;
        }
    }

    if (p->facing == 0) {
        p->owner->get_bbox(x1, y1, x2, y2);
        p->collider->get_bbox(x3, y3, x4, y4);
        if (((unsigned)(y1 + y2) >> 1) <= (unsigned)y3) {
            g_9900(p, 3, p->collider);
            v = 0;
        } else {
            g_9900(p, 1, p->collider);
            v = 0;
        }
    } else {
        p->owner->get_bbox(x1, y1, x2, y2);
        p->collider->get_bbox(x3, y3, x4, y4);
        if (((unsigned)(y1 + y2) >> 1) <= (unsigned)y3) {
            g_9900(p, 2, p->collider);
            v = 3;
        } else {
            g_9900(p, 0, p->collider);
            v = 3;
        }
    }

    if (g_15f30(p->collider, p->damage, v) == 1)
        p->owner->score_reward += p->damage;
    else
        p->hit_blocked = 1;

tail:
    if (g_a790(p) == 0) {
        g_a750(p);
        g_165f0(p, *(void **)((char *)p->p5c + 4));
    }
    switch (p->state) {
    case 4:
        if (!g_11b60(p)) {
            p->state = 3;
            g_165f0(p, *(void **)((char *)p->p5c + 4));
            {
                int d = (int)p->move_speed - (p->anim_step << 3);
                if (d <= 0x80)
                    p->state = 6;
                else
                    p->move_speed = (unsigned short)d;
            }
        }
        break;
    case 3:
        g_12a70(p);
        break;
    }
    goto epi2;
done:
    p->first_tick = 0;
epi2:
    g_9e60(p);
    return 1;
}

extern "C" void t_3acbc(struct guimo_sprite *p, int flags)
{
    p->vtbl = (uintptr_t)g_1aecc;
    g_1add0(p, flags);
}
