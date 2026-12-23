/* The original compiler (and GCC on i386) evaluates call arguments right to
 * left, ARM GCC left to right.  Several spawns draw one random number per
 * coordinate inside the call, so the order is pinned here to keep the RNG
 * sequence identical.  Include after the g_49840 declaration. */
#ifndef __i386__
#define g_49840(w, o, x, y, d) __extension__ ({ \
    __typeof__((d)) d_ = (d);                   \
    __typeof__((y)) y_ = (y);                   \
    __typeof__((x)) x_ = (x);                   \
    __typeof__((o)) o_ = (o);                   \
    g_49840((w), o_, x_, y_, d_); })
#endif
