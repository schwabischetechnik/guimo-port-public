/* g14.c -- round s50_loaders: the "%s.MAP" / "%s.MAO" loader pair.
 *
 * TWO unplaced census rows of the early game band, written from their own bytes:
 *
 *   0x5bcc 206 B   sprintf(buf, "%s.MAP", arg); load; malloc; read
 *   0x5cac 174 B   sprintf(buf, "%s.MAO", arg);        malloc; read
 *
 * MEASURED LAWS this TU follows (every one read off the target's bytes):
 *
 * 1. FRAME POINTER IS PRESENT (`push %ebp; mov %ebp,%esp; sub $0x30,%esp`) and
 *    the only local is the 0x30-B stack buffer whose ADDRESS is taken -> the TU
 *    is compiled -fno-omit-frame-pointer + the band's -m486/-malign set
 *    (src/g2c/gcc.opt is that flag file; this one copies it).
 * 2. THE FORMAT STRINGS LIVE IN `.text` AT 0x5bbc ("%s.MAP") and 0x5c9a
 *    ("%s.MAO"), i.e. immediately BEFORE their own function and inside the
 *    PRECEDING row's tail.  They are therefore ABSOLUTE operands here
 *    (`g_5bbc`), not C literals: a literal would put the bytes in another
 *    section, and the target's `push imm32` names 0x5bbc.
 * 3. THE ARGUMENT POPS ARE DEFERRED across the next call (the s41 law): the
 *    target pops sprintf's 12 B and malloc's 4 B together (`add $0x10,%esp`
 *    AFTER the malloc call).  Plain sequential expression statements give it;
 *    the `do{}while(0)` macro wrapper does not.
 * 4. THE SIZE EXPRESSION IS SPELLED TWICE (once per call), so gcc re-loads
 *    `[g+0x628]`/`[g+0x62a]` instead of keeping the product in a register --
 *    exactly what the target does at 0x5cdd/0x5cfc and 0x5c1c/0x5c3c.
 * 5. THE FREE PATH RE-LOADS the pointer from the field (`call 0x6679c` with
 *    `[g+0x3eb4]`), not the C variable.
 *
 * Exit codes are the target's own: 1 = ok, -3 = failure.
 */
#define SI(s, o, v) (*(int *)((char *)(s) + (o)) = (v))
#define LI(s, o)    (*(int *)((char *)(s) + (o)))
#define SW(s, o)    (*(unsigned short *)((char *)(s) + (o)))
#define SA(s, o)    ((void *)((char *)(s) + (o)))

extern int g_67bfc(void *buf, void *fmt, void *arg);      /* sprintf */
extern int g_21e0(void *h, void *buf, void *w, void *h2);  /* header reader */
extern int g_1f60(void *h, void *buf, void *dst, int mode, int size);
extern void *g_667b0(int size);                            /* malloc */
extern void g_6679c(void *p);                              /* free */
extern void *g_5bbc;                                       /* "%s.MAP" in .text */
extern void *g_5c9a;                                       /* "%s.MAO" in .text */
extern void *g_582e;   /* "%s.WAL"   in .text */
extern void *g_5835;   /* "DATA\"    in .text */
extern void *g_583b;   /* "%sMETEOR.SPB" */ extern void *g_5848;  /* "%sBAT.SPB" */
extern void *g_5852;   /* "%sPHANTOM.SPB" */ extern void *g_5860; /* "%sLEAF.SPB" */
extern void *g_586b;   /* "%sSATEL.SPB"  */
extern int g_1ac0(void *h, void *name, void *pptr); /* _fio_load: entry count */
extern int g_7512c[];                              /* 16,384-int table */
extern int g_8512c;                                /* its index (wraps) */

/* ANCHOR (the s33/s38/s40 device): claims no target byte. */
void g14_pad0(void)
{
}

/* row 0x5bcc, 206 B */
int g14_5bcc(void *g, void *arg)
{
    char buf[0x30];
    void *p;

    g_67bfc(buf, &g_5bbc, arg);
    if (g_21e0(LI(g, 0), buf, SA(g, 0x628), SA(g, 0x62a)) != 1) return -3;
    p = g_667b0(SW(g, 0x628) * SW(g, 0x62a) * 2);
    SI(g, 0x624, (int)p);
    if (!p) return -3;
    if (g_1f60(LI(g, 0), buf, p, 4, SW(g, 0x628) * SW(g, 0x62a) * 2) != 1) {
        g_6679c((void *)LI(g, 0x624));
        SI(g, 0x624, 0);
        return -3;
    }
    return 1;
}

/* row 0x5cac, 174 B */
/* Guimo v2.1 archives ship the per-cell object map as "%s.MAT" (four bytes per
 * cell, each 0..15) instead of the later "%s.MAO" (the same four values packed
 * as nibbles in one 16-bit word).  Convert it on load.  Cell 0 holds a leftover
 * w-1/h-1 header in every shipped .MAT, so it is cleared. */
static int load_v21_mat(void *g, void *arg, unsigned short *dst)
{
    char buf[0x30];
    int i, n = SW(g, 0x628) * SW(g, 0x62a);
    unsigned char *t = (unsigned char *)g_667b0(n * 4);

    if (!t) return -3;
    g_67bfc(buf, (void *)"%s.MAT", arg);
    if (g_1f60(LI(g, 0), buf, t, 0, n * 4) != 1) {
        g_6679c(t);
        return -3;
    }
    for (i = 0; i < n; i++)
        dst[i] = (unsigned short)((t[i * 4] & 15) | (t[i * 4 + 1] & 15) << 4 |
                                  (t[i * 4 + 2] & 15) << 8 | (t[i * 4 + 3] & 15) << 12);
    dst[0] = 0;
    g_6679c(t);
    return 1;
}

int g14_5cac(void *g, void *arg)
{
    char buf[0x30];
    void *p;

    g_67bfc(buf, &g_5c9a, arg);
    p = g_667b0(SW(g, 0x628) * SW(g, 0x62a) * 2);
    SI(g, 0x3eb4, (int)p);
    if (!p) return -3;
    if (g_1f60(LI(g, 0), buf, p, 0, SW(g, 0x628) * SW(g, 0x62a) * 2) != 1) {
        if (load_v21_mat(g, arg, (unsigned short *)p) == 1) return 1;
        g_6679c((void *)LI(g, 0x3eb4));
        SI(g, 0x3eb4, 0);
        return -3;
    }
    return 1;
}

/* ===================== row 0x587c, 832 B -- round s51_sprand ==============
 *
 * THE LEVEL'S FIVE SPRITE-INDEX BLOCKS.  One function, five IDENTICAL bodies:
 *
 *   sprintf(buf, "%sMETEOR.SPB", "DATA\")   -> _fio_load -> count
 *   for (i = 0; i <= N; i++)  arr[i] = tbl[counter++] % count   (N = 3,2,1,3,1)
 *
 * MEASURED off the target's own 247 instructions (0x587c..0x5bbb):
 *
 * 1. The header read / malloc / read triplet is s50's, with SIZE = w*h (no
 *    `* 2` here -- the target's `imul %edx,%eax` goes straight to g_667b0 and
 *    to g_1f60's 5th argument unshifted).
 * 2. EVERY failure returns -5 (0xfffffffb), not s50's -3: the shared failure
 *    block is 0x5b54 `mov $0xfffffffb,%eax; jmp 0x5bb2`, reached from all its
 *    failure sites (0x58b7/0x58e1/0x590b/0x5951/0x59d5/0x5a55/0x5ad5).
 * 3. The count is stored to the field only AFTER the null test
 *    (0x5957/0x59db/0x5a5b/0x5ad7/0x5b5c), so it is `n = call(); if (!n)
 *    return -5; SI(...)`.
 * 4. The random index is a TERNARY WITH THE `%` DUPLICATED IN BOTH ARMS: two
 *    `idiv` sites per block (0x597c and 0x599e in the first), and the reset arm
 *    uses the CONSTANT index 0 (`mov 0x7512c,%eax`, an absolute load).  The
 *    counter `incl 0x8512c` lands AFTER the idiv.
 * 4a. THE TERNARY'S POLARITY IS MEASURED, NOT COSMETIC: the THEN arm is the
 *    NORMAL one (`g_8512c <= 0x3fff`), so gcc emits `jg` to the reset block and
 *    keeps the reset arm OUT OF LINE (`0x5970 jg 0x598c`).  Written the other
 *    way round (`> 0x3fff ? reset : normal`) gcc inlines the reset arm instead:
 *    measured 322 differing non-reloc bytes with the field operand and 507 with
 *    the .. same source otherwise.
 * 4b. THE COUNT IS READ INTO A LOCAL INSIDE THE LOOP (`int c = LI(g, cnt);`),
 *    never used as the division operand directly.  The direct form
 *    (`RND(LI(g, cnt))`) makes gcc divide by the MEMORY operand,
 *    `idivl 0x7c50(%esi)`, which drops the `edi` push entirely: 233 instructions
 *    / 322 differing bytes.  With the local, the count lands in edx and is
 *    moved to edi before `cltd` (edx holds the dividend's high half) -- 247
 *    instructions, the target's count.  The reload is NOT hoisted out of the
 *    loop because the `arr[i]` store may alias `g`.
 * 4c. PROBE FLAG CHAIN: a source probe is only comparable if it is compiled with
 *    the SAME chain as the link (`@G14.OPT @B1.OPT @G14.FLG`, i.e. -m486 plus
 *    the align set before -fno-omit-frame-pointer).  Measured: without -m486 the
 *    same source emits `push 0xc(%ebp)` where the target emits
 *    `mov 0xc(%ebp),%eax; push %eax` -- a codegen delta with no source cause.
 * 5. The format strings and the "DATA\" prefix live in `.text` at 0x582e /
 *    0x5835 / 0x583b / 0x5848 / 0x5852 / 0x5860 / 0x586b, inside the PRECEDING
 *    row's tail, so they are absolute operands (never C literals).
 * 6. `_fio_load` (0x1ac0, row still unwritten -- S3 OPEN) is called with
 *    (handle, name, &field) and returns the ENTRY COUNT, which the five loops
 *    then use as a modulus.
 */
#define RND(n) (g_8512c <= 0x3fff ? g_7512c[g_8512c++] % (n) \
                                 : ((g_8512c = 0), g_7512c[0] % (n)))

/* one sprite block: load `name`, then fill top+1 ints at `arr` with
 * tbl[counter++] % count.  Plain statements, never do{}while(0) (s41 law). */
#define SPRBLK(arr, cnt, ptr, name, top)                    \
    g_67bfc(buf, name, &g_5835);                            \
    n = g_1ac0(LI(g, 0), buf, SA(g, ptr));                  \
    if (!n) return -5;                                      \
    SI(g, cnt, n);                                          \
    for (i = 0; i <= top; i++) {                            \
        int c = LI(g, cnt);                                 \
        ((int *)SA(g, arr))[i] = RND(c);                    \
    }

/* row 0x587c, 832 B */
int g14_587c(void *g, void *arg)
{
    char buf[0x30];
    void *p;
    int n, i;

    g_67bfc(buf, &g_582e, arg);
    if (g_21e0(LI(g, 0), buf, SA(g, 0x630), SA(g, 0x632)) != 1) return -5;
    p = g_667b0(SW(g, 0x630) * SW(g, 0x632));
    SI(g, 0x62c, (int)p);
    if (!p) return -5;
    if (g_1f60(LI(g, 0), buf, p, 4, SW(g, 0x630) * SW(g, 0x632)) != 1) {
        g_6679c((void *)LI(g, 0x62c));
        return -5;
    }
    SPRBLK(0x7c40, 0x7c50, 0x7c54, &g_583b, 3)
    SPRBLK(0x7cac, 0x7cb8, 0x7cc0, &g_5848, 2)
    SPRBLK(0x7cf8, 0x7d00, 0x7d08, &g_5852, 1)
    SPRBLK(0x7bd0, 0x7bec, 0x7bf0, &g_5860, 3)
    SPRBLK(0x7d38, 0x7d40, 0x7d48, &g_586b, 1)
    return 1;
}
