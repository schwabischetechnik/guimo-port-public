#include <pc.h>
#include <string.h>
/* g2d.c -- the PALETTE band's row 0x3b10 (274 B), reconstructed from the
 * target's own bytes (round s30_palrows, series S, continuing S29's row set).
 *
 * 0x3b10 IS a palette FADE, decoded from the bytes:
 *   - reads the object's 768-byte palette at +0xc as 256 RGB triples and
 *     computes  v = (21*r + 72*g + 7*b) / 100  (the target's own strength
 *     reduction 21r = 5r+16r, 72g = 9g*8, 7b = b+2*3b is that expression),
 *   - writes each v into a 768-byte LOCAL buffer as r = b = v, then g = r,
 *   - sets the DAC index (out 0x3c8, 0) and streams the local back with every
 *     component >> 2 to 0x3c9 -- the same skeleton as g2_3a10/g2_3aa0 in
 *     src/g2/g2.c (measured there: OUTB() operand order, `if (i > 0xff) break`
 *     as a REAL loop, and the copy GUARD `if (s->pal.p != pal)`),
 *   - copies the local over s->pal (768 B) behind that guard.
 *
 * The band's flag family (src/g2b, src/g2c): -O3 plus
 * -fno-omit-frame-pointer -m486 -malign-functions=4 -malign-loops=2
 * -malign-jumps=4.
 *
 * The variants below are this round's shape search: ONE guest session compiles
 * them all and probes/s30_palrows/rowsdiff.py compares each against the
 * target's 274 bytes.  Only the winner is placed; the rest claim no byte.
 */

typedef struct G2PAL { unsigned char p[0x300]; } G2PAL;

typedef struct G2D {
    int   v0;      /* 0x000 */
    int   v4;      /* 0x004 */
    char *buf;     /* 0x008 */
    G2PAL pal;     /* 0x00c  768-byte VGA palette (the row reads +0xc) */
} G2D;

#define OUTB(port, val) outportb((unsigned short)(port), (unsigned char)(val))

/* anchor: keep the first real row off object offset 0 (coffsplit's head-pad
 * rule; same device as g2_pad0/g2b_pad0/g2c_pad0).  NOT placed. */
void g2d_pad0(void)
{
}

/* ---- A (kept from the first build, 251/274 differ): unsigned char*,
 * do/while scan, i and off SEPARATE.  Baseline for the diff table. ---- */
void g2d_3b10a(G2D *s)
{
    unsigned char buf[0x300];
    unsigned char *p, *end;
    int i, v;

    i = 0;
    p = buf;
    end = buf + 0x2fd;
    do {
        v = (21 * s->pal.p[i] + 72 * s->pal.p[i + 1] + 7 * s->pal.p[i + 2]) / 100;
        p[0] = v;
        p[2] = v;
        p[1] = p[0];
        p += 3;
        i += 3;
    } while (end >= p);
    p = buf;
    OUTB(0x3c8, 0);
    i = 0;
    {
        int off = 0;

        while (1) {
            if (i > 0xff) break;
            OUTB(0x3c9, p[off] >> 2);
            OUTB(0x3c9, p[off + 1] >> 2);
            OUTB(0x3c9, p[off + 2] >> 2);
            off += 3;
            i++;
        }
    }
    if (s->pal.p != p)
        memcpy(s->pal.p, p, 0x300);
}

/* ---- C: unsigned char*, do/while scan, ONE index i shared by both loops,
 * DAC loop = `for (j = 0; j <= 0xff; j++) { ...; i += 3; }` (the target's own
 * increment order `add i,3; inc j` is the for-body-then-increment order). ---- */
void g2d_3b10c(G2D *s)
{
    unsigned char buf[0x300];
    unsigned char *p, *end;
    int i, j, v;

    i = 0;
    p = buf;
    end = buf + 0x2fd;
    do {
        v = (21 * s->pal.p[i] + 72 * s->pal.p[i + 1] + 7 * s->pal.p[i + 2]) / 100;
        p[0] = v;
        p[2] = v;
        p[1] = p[0];
        p += 3;
        i += 3;
    } while (end >= p);
    p = buf;
    OUTB(0x3c8, 0);
    i = 0;
    for (j = 0; j <= 0xff; j++) {
        OUTB(0x3c9, p[i] >> 2);
        OUTB(0x3c9, p[i + 1] >> 2);
        OUTB(0x3c9, p[i + 2] >> 2);
        i += 3;
    }
    if (s->pal.p != p)
        memcpy(s->pal.p, p, 0x300);
}

/* ---- D: as C but the buffer/pointers are `char` (SIGNED) -- the target's
 * scan test is `jge` (signed) while ours on unsigned char* is `jae`; the DAC
 * loads stay unsigned through an explicit cast. ---- */
void g2d_3b10d(G2D *s)
{
    char buf[0x300];
    char *p, *end;
    int i, j, v;

    i = 0;
    p = buf;
    end = buf + 0x2fd;
    do {
        v = (21 * s->pal.p[i] + 72 * s->pal.p[i + 1] + 7 * s->pal.p[i + 2]) / 100;
        p[0] = v;
        p[2] = v;
        p[1] = p[0];
        p += 3;
        i += 3;
    } while (end >= p);
    p = buf;
    OUTB(0x3c8, 0);
    i = 0;
    for (j = 0; j <= 0xff; j++) {
        OUTB(0x3c9, (unsigned char)p[i] >> 2);
        OUTB(0x3c9, (unsigned char)p[i + 1] >> 2);
        OUTB(0x3c9, (unsigned char)p[i + 2] >> 2);
        i += 3;
    }
    if (s->pal.p != (unsigned char *)p)
        memcpy(s->pal.p, p, 0x300);
}

/* ---- E: unsigned char*, ONE shared index, but the scan is a REAL loop with
 * `break` (the s23 law: a real loop is what -malign-loops pads). ---- */
void g2d_3b10e(G2D *s)
{
    unsigned char buf[0x300];
    unsigned char *p, *end;
    int i, j, v;

    i = 0;
    p = buf;
    end = buf + 0x2fd;
    while (1) {
        if (end < p) break;
        v = (21 * s->pal.p[i] + 72 * s->pal.p[i + 1] + 7 * s->pal.p[i + 2]) / 100;
        p[0] = v;
        p[2] = v;
        p[1] = p[0];
        p += 3;
        i += 3;
    }
    p = buf;
    OUTB(0x3c8, 0);
    i = 0;
    for (j = 0; j <= 0xff; j++) {
        OUTB(0x3c9, p[i] >> 2);
        OUTB(0x3c9, p[i + 1] >> 2);
        OUTB(0x3c9, p[i + 2] >> 2);
        i += 3;
    }
    if (s->pal.p != p)
        memcpy(s->pal.p, p, 0x300);
}

/* ---- F: the write is a STRUCT member store (`q->b = q->r = v; q->g = q->r;`)
 * instead of p[0]/p[2]/p[1]: the array form made gcc CSE a `p+1` pointer in
 * EDI, which evicted `s` to the frame; the struct form uses only [p+disp]. ---- */
typedef struct G2RGB { unsigned char r, g, b; } G2RGB;

void g2d_3b10f(G2D *s)
{
    unsigned char buf[0x300];
    unsigned char *p, *end;
    int i, j, v;

    i = 0;
    p = buf;
    end = buf + 0x2fd;
    do {
        v = (21 * s->pal.p[i] + 72 * s->pal.p[i + 1] + 7 * s->pal.p[i + 2]) / 100;
        ((G2RGB *)p)->b = ((G2RGB *)p)->r = v;
        ((G2RGB *)p)->g = ((G2RGB *)p)->r;
        p += 3;
        i += 3;
    } while (end >= p);
    p = buf;
    OUTB(0x3c8, 0);
    i = 0;
    for (j = 0; j <= 0xff; j++) {
        OUTB(0x3c9, p[i] >> 2);
        OUTB(0x3c9, p[i + 1] >> 2);
        OUTB(0x3c9, p[i + 2] >> 2);
        i += 3;
    }
    if (s->pal.p != p)
        memcpy(s->pal.p, p, 0x300);
}

/* ---- G: F with `char` pointers (the target's scan test is `jge`, signed) and
 * the DAC byte made unsigned explicitly. ---- */
void g2d_3b10g(G2D *s)
{
    char buf[0x300];
    char *p, *end;
    int i, j, v;

    i = 0;
    p = buf;
    end = buf + 0x2fd;
    do {
        v = (21 * s->pal.p[i] + 72 * s->pal.p[i + 1] + 7 * s->pal.p[i + 2]) / 100;
        ((G2RGB *)p)->b = ((G2RGB *)p)->r = v;
        ((G2RGB *)p)->g = ((G2RGB *)p)->r;
        p += 3;
        i += 3;
    } while (end >= p);
    p = buf;
    OUTB(0x3c8, 0);
    i = 0;
    for (j = 0; j <= 0xff; j++) {
        OUTB(0x3c9, (unsigned char)p[i] >> 2);
        OUTB(0x3c9, (unsigned char)p[i + 1] >> 2);
        OUTB(0x3c9, (unsigned char)p[i + 2] >> 2);
        i += 3;
    }
    if (s->pal.p != (unsigned char *)p)
        memcpy(s->pal.p, p, 0x300);
}

/* ---- H: F with a SECOND pointer q that the write uses (q = p each pass), so
 * the struct form is reached through a variable rather than a cast.  This is
 * the hostile control: it should cost a register and revert to A's spill. ---- */
void g2d_3b10h(G2D *s)
{
    unsigned char buf[0x300];
    unsigned char *p, *end;
    G2RGB *q;
    int i, j, v;

    i = 0;
    p = buf;
    end = buf + 0x2fd;
    do {
        v = (21 * s->pal.p[i] + 72 * s->pal.p[i + 1] + 7 * s->pal.p[i + 2]) / 100;
        q = (G2RGB *)p;
        q->b = q->r = v;
        q->g = q->r;
        p += 3;
        i += 3;
    } while (end >= p);
    p = buf;
    OUTB(0x3c8, 0);
    i = 0;
    for (j = 0; j <= 0xff; j++) {
        OUTB(0x3c9, p[i] >> 2);
        OUTB(0x3c9, p[i + 1] >> 2);
        OUTB(0x3c9, p[i + 2] >> 2);
        i += 3;
    }
    if (s->pal.p != p)
        memcpy(s->pal.p, p, 0x300);
}

/* ---- I: F with the scan index declared VOLATILE -- the experiment that tests
 * the one measured fact the shapes so far cannot produce: in the target the
 * index lives in the FRAME (loaded 3x per iteration, `add [ebp-0x310],3`)
 * while `s` sits in EDI; every non-volatile shape gives the reverse (index in
 * EBX, s reloaded from the frame).  If this reproduces the target's allocation
 * it is the mechanism, not a guess: the bytes decide. ---- */
void g2d_3b10i(G2D *s)
{
    unsigned char buf[0x300];
    unsigned char *p, *end;
    volatile int i;
    int j, v;

    i = 0;
    p = buf;
    end = buf + 0x2fd;
    do {
        v = (21 * s->pal.p[i] + 72 * s->pal.p[i + 1] + 7 * s->pal.p[i + 2]) / 100;
        ((G2RGB *)p)->b = ((G2RGB *)p)->r = v;
        ((G2RGB *)p)->g = ((G2RGB *)p)->r;
        p += 3;
        i += 3;
    } while (end >= p);
    p = buf;
    OUTB(0x3c8, 0);
    i = 0;
    for (j = 0; j <= 0xff; j++) {
        OUTB(0x3c9, p[i] >> 2);
        OUTB(0x3c9, p[i + 1] >> 2);
        OUTB(0x3c9, p[i + 2] >> 2);
        i += 3;
    }
    if (s->pal.p != p)
        memcpy(s->pal.p, p, 0x300);
}

#if defined(__i386__) /* matching experiments, never called */
/* ---- K: rung 5 for the THREE stores only (the s19/s23 device).  Pinning p to
 * EBX and v to ECX removes the `p+1` general induction variable gcc otherwise
 * creates (measured in A/F: `lea edi,[ebp-0x2ff]` + `add edi,3`), which is what
 * evicts `s` from EDI and spills the sum to the frame.  Loop head, induction,
 * expression and the whole DAC tail stay compiler-generated C. ---- */
void g2d_3b10k(G2D *s)
{
    unsigned char buf[0x300];
    unsigned char *p, *end;
    int i, j, v;

    i = 0;
    p = buf;
    end = buf + 0x2fd;
    do {
        v = (21 * s->pal.p[i] + 72 * s->pal.p[i + 1] + 7 * s->pal.p[i + 2]) / 100;
        __asm__ __volatile__("movb %%cl,(%%ebx)\n\t"
                             "movb %%cl,0x2(%%ebx)\n\t"
                             "movb (%%ebx),%%al\n\t"
                             "movb %%al,0x1(%%ebx)"
                             :: "b"(p), "c"(v) : "eax");
        p += 3;
        i += 3;
    } while (end >= p);
    p = buf;
    OUTB(0x3c8, 0);
    i = 0;
    for (j = 0; j <= 0xff; j++) {
        OUTB(0x3c9, p[i] >> 2);
        OUTB(0x3c9, p[i + 1] >> 2);
        OUTB(0x3c9, p[i + 2] >> 2);
        i += 3;
    }
    if (s->pal.p != p)
        memcpy(s->pal.p, p, 0x300);
}

/* ---- M: K with the pointer PINNED to EBX across the loop: the asm block takes
 * `p` as a tied output operand and advances it (`addl $3,%%ebx`), so gcc must
 * keep the induction variable in EBX for the whole loop -- which is where the
 * target has it -- instead of parking it in ESI and copying to EBX per
 * iteration (`mov %esi,%ebx`, the 2 bytes that kept K from matching).  The
 * expression's scratch then falls to ESI, as in the target
 * (`lea %edx,%esi; lea (%edx,%esi,4),%eax`). ---- */
void g2d_3b10m(G2D *s)
{
    unsigned char buf[0x300];
    unsigned char *p, *end;
    int i, j, v;

    p = buf;
    i = 0;
    end = buf + 0x2fd;
    do {
        v = (21 * s->pal.p[i] + 72 * s->pal.p[i + 1] + 7 * s->pal.p[i + 2]) / 100;
        __asm__ __volatile__("movb %%cl,(%%ebx)\n\t"
                             "movb %%cl,0x2(%%ebx)\n\t"
                             "movb (%%ebx),%%al\n\t"
                             "movb %%al,0x1(%%ebx)\n\t"
                             "addl $3,%%ebx"
                             : "=b"(p) : "0"(p), "c"(v) : "eax");
        i += 3;
    } while (end >= p);
    OUTB(0x3c8, 0);
    p = buf;
    i = 0;
    for (j = 0; j <= 0xff; j++) {
        OUTB(0x3c9, p[i] >> 2);
        OUTB(0x3c9, p[i + 1] >> 2);
        OUTB(0x3c9, p[i + 2] >> 2);
        i += 3;
    }
    if (s->pal.p != p)
        memcpy(s->pal.p, p, 0x300);
}

/* ---- N: as M, but the induction pointer is a REGISTER VARIABLE pinned to EBX
 * for the whole function (`register unsigned char *p __asm__("ebx")`).  M still
 * put p in ESI and paid `mov %esi,%ebx` / `mov %ebx,%esi` per iteration, so the
 * allocator -- not the constraint -- chose the register.  If the pinned form is
 * refused by this gcc the compile log says so and this variant disappears from
 * the comparison. ---- */
void g2d_3b10n(G2D *s)
{
    unsigned char buf[0x300];
    register unsigned char *p __asm__("ebx");
    unsigned char *end;
    int i, j, v;

    p = buf;
    i = 0;
    end = buf + 0x2fd;
    do {
        v = (21 * s->pal.p[i] + 72 * s->pal.p[i + 1] + 7 * s->pal.p[i + 2]) / 100;
        __asm__ __volatile__("movb %%cl,(%%ebx)\n\t"
                             "movb %%cl,0x2(%%ebx)\n\t"
                             "movb (%%ebx),%%al\n\t"
                             "movb %%al,0x1(%%ebx)\n\t"
                             "addl $3,%%ebx"
                             : "=b"(p) : "0"(p), "c"(v) : "eax");
        i += 3;
    } while (end >= p);
    OUTB(0x3c8, 0);
    p = buf;
    i = 0;
    for (j = 0; j <= 0xff; j++) {
        OUTB(0x3c9, p[i] >> 2);
        OUTB(0x3c9, p[i + 1] >> 2);
        OUTB(0x3c9, p[i + 2] >> 2);
        i += 3;
    }
    if (s->pal.p != p)
        memcpy(s->pal.p, p, 0x300);
}

#endif

/* ---- P: register-pinned EBX pointer + the stores back in C (the struct form).
 * N pinned EBX and the pointer DID land there, but the index then went into
 * ESI (frame 0x30c).  This keeps N's pin and F's store shape. ---- */
void g2d_3b10p(G2D *s)
{
    unsigned char buf[0x300];
    unsigned char *p;
    unsigned char *end;
    int i, j, v;

    p = buf;
    i = 0;
    end = buf + 0x2fd;
    do {
        v = (21 * s->pal.p[i] + 72 * s->pal.p[i + 1] + 7 * s->pal.p[i + 2]) / 100;
        ((G2RGB *)p)->b = ((G2RGB *)p)->r = v;
        ((G2RGB *)p)->g = ((G2RGB *)p)->r;
        p += 3;
        i += 3;
    } while (end >= p);
    OUTB(0x3c8, 0);
    p = buf;
    i = 0;
    for (j = 0; j <= 0xff; j++) {
        OUTB(0x3c9, p[i] >> 2);
        OUTB(0x3c9, p[i + 1] >> 2);
        OUTB(0x3c9, p[i + 2] >> 2);
        i += 3;
    }
    if (s->pal.p != p)
        memcpy(s->pal.p, p, 0x300);
}
