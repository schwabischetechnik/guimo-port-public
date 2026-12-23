/* g28load.c -- M5 round m34_6616c: a CARRIER TU for ONE recovered function,
 * the 420-B resource-loader step at 0x6616c.
 *
 * WHY ITS OWN TU.  The g28.c block sat at object offset 0xAA69 (1 mod 4), while
 * every jump-aligned label of the target is a multiple of 16 RELATIVE TO THE
 * FUNCTION (the 4-B `lea 0x0(%esi,%eiz,1),%esi` before +0x60, the two 6-B
 * `lea 0x0(%esi),%esi` before +0xF0, the `jmp`+13-nop fills before +0xB0 and
 * +0x140).  Under the build's -malign-jumps=4 those are gas `.align 16,0x90`
 * directives relative to the section, so the original function must have been
 * 16-aligned in its object.  The m06 carrier law fixes it: an empty pad0 +
 * `.balign 16` puts the function at object 0x10 (0 mod 16).  The target is
 * FRAMELESS (`sub $0x8,%esp; push %edi; push %esi; push %ebx`), so this carrier
 * uses the TU's own chain (gcc.opt + flags_sem.opt: -O3, no frame pointer,
 * -malign-functions=0), not flags_min.
 *
 * WHAT IT DOES (read off the target's own bytes at 0x6616c..0x66310):
 * a resource-loader step.  It converts 0.25*n to int (g_66164 = 0.25) and keeps
 * it in g_85ad4, clamped to at least 1; computes a 10-shifted size in g_85ad0
 * (4 when n%4==0, else (n<<10) - ((n&3)-8)); allocates a 12-byte-stride array
 * g_85abc (n*12 bytes) and an 8-byte-stride array g_85ac4 (n*8 bytes) with
 * g_6609c, releasing the earlier buffers with g_6614c on failure; reads 4 bytes
 * into g_85acc with g_67c3c; zeroes the second int of every 8-B record in
 * g_85ac4 and every 12-B record in g_85abc; then stores g_85acc and g_85ad0
 * into the first record and arms g_85ac8=1 / g_85ac0=0, returning 1 (0 on the
 * early failures).
 *
 * THE SCREEN (probes/m34_6616c/v84.c, pinned cc1 + pinned gas): 420 B, 0
 * differing after the SEVEN `e8` call rel32s are masked (verify.py); the plant
 * (drop one object byte) bites (419 vs 420).  Three measured source laws:
 * (a) `(n & 3)` must live in %eax and the non-zero arm's `n << 10` in %edx, or
 * the compiler merges the two stores into one 5-B moffs store; the explicit
 * `register int r asm("eax")` plus `s = n << 10; r -= 8;` keeps the target's
 * `add %eax,-8; sub %edx,%eax` (a plain `(n<<10)-((n&3)-8)` reassociates to
 * `add %edx,8`);
 * (b) the loop's b/j setup must sit in the loop PREHEADER after the entry test
 * (`mov %esi,g_85abc; xor %ecx,%ecx` after `jge`); the `if (i < g_85ad4)`
 * guard around `b = ...; j = 0;` is what makes the pinned cc1 place them there
 * (with the plain pre-loop assignments they are emitted before the test);
 * (c) the byte-offset operand is written `j + (int)b` -- the SIB base is the
 * SECOND plus operand, so this is the spelling that prints `[%esi+%ecx]` (the
 * pointer-first form prints `[%ecx+%esi]`).
 *
 * Removing the g28.c block (object slice 420 B = 0x1A4, G28_AA69.O) shifts the
 * later G28 object offsets by -0x1A4, but every G28 slice after 0xAA69 was an
 * UNPLACED shadow, so no placed layout name and no trim moves; the 0x6616c row
 * names this carrier's G8L_0010.O slice (prefix G8L).
 *
 * READABLE C, NOT recovered original source.
 */
void g28load_pad0(void)
{
}

__asm__(".balign 16");

extern double g_66164;
extern int g_85ad4;
extern int g_85ad0;
extern int g_85acc;
extern int g_85abc;
extern int g_85ac4;
extern int g_85ac8;
extern int g_85ac0;
extern int g_6609c(int);
extern int g_660ec(int);
extern void g_6614c(int);
extern void g_67c3c(int *, int);

int t_6616c(int n)
{
    int v;
    int i;
    int j;
    int r;
    int s;

    v = (int)(g_66164 * n);
    g_85ad4 = v;
    if (v == 0)
        g_85ad4 = 1;

    r = n & 3;
    if (r == 0)
        g_85ad0 = (n << 10) | 4;
    else {
        s = n << 10;
        r -= 8;
        g_85ad0 = s - r;
    }

    g_85acc = g_660ec(g_85ad0);
    g_67c3c(&g_85acc, 4);
    if (g_85acc == 0)
        return 0;

    g_85abc = g_6609c(g_85ad4 * 12);
    if (g_85abc == 0) {
        g_6614c(g_85acc);
        return 0;
    }
    g_85ac4 = g_6609c(g_85ad4 * 8);
    if (g_85ac4 == 0) {
        g_6614c(g_85acc);
        g_6614c(g_85abc);
        return 0;
    }
    {
        int *a = (int *)g_85ac4;
        char *b;
        i = 0;
        if (i < g_85ad4) {
            b = (char *)g_85abc;
            j = 0;
        }
        for (; i < g_85ad4; i++) {
            a[1] = 0;
            *(int *)((char *)(j + (int)b) + 4) = 0;
            a += 2;
            j += 12;
        }
    }
    {
        int *z = (int *)g_85ac4;
        z[0] = g_85acc;
        z[1] = g_85ad0;
    }
    g_85ac8 = 1;
    g_85ac0 = 0;
    return 1;
}
