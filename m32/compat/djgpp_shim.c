/* djgpp_shim.c -- 32-bit ILP32 DJGPP, DOS, DPMI, VGA/G20, Sound Blaster,
 * keyboard/mouse IRQ, C++ operator new/delete, and libc shims for -m32.
 */
#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "guimo_hal.h"
#include "guimo_rec.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fnmatch.h>
#include <go32.h>
#include <math.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

/* ---- External 32-bit game globals (defined in m32/data/) ---- */
extern char   **g_732a4;
extern int32_t  g_732a8;
extern uint8_t  g_85134[];
extern uint8_t  g_851b4[];

extern uint16_t g_8528c;
extern uint16_t g_8528e;
extern uint16_t g_85290;
extern uint16_t g_85292;
extern int32_t  g_85294;
extern int32_t  g_85298;
extern int32_t  g_8529c;
extern int32_t  g_852f0;
extern int32_t  g_852f4;
extern int32_t  g_85308;
extern int32_t *g_85350;
extern int32_t *g_85354;
extern int32_t *g_85358;
extern int32_t  g_859c8;
extern void    *g_86fb8;
extern float    g_859d0;
extern float    g_859d4;
extern float    g_859d8;
extern uint8_t  g_859dc;
extern uint32_t g_859e4;
extern uint32_t g_859e8;
extern uint32_t g_85300[];

/* ---- External upstream ProTracker/SB mixer entry points ---- */
extern int32_t g_5ffd0(void);
extern void    g_64394(void);
extern void    g_614c4(void);
extern void    g_5f920(void);
extern void    g_63de4(void);
extern void    g_5f550(void);
extern void    g_5e254(uint32_t addr, int32_t len);
extern void    g_5e120(int32_t len);

/* ---- Host-side Sound Blaster DMA ping-pong output buffers ---- */
uint8_t guimo_sb_dma_stereo[2][48];
uint8_t guimo_sb_dma_mono[2][24];
static volatile int g_sb_active = 0;

/* ---- Exit unwind hook for hal_m32_main.c ---- */
static int      g_m32_exit_armed = 0;
static int      g_m32_exit_code  = 0;
static jmp_buf  g_m32_exit_jmp;

void guimo_m32_arm_exit_jmp(int armed)
{
    g_m32_exit_armed = armed;
}

jmp_buf *guimo_m32_exit_jmp_buf(void)
{
    return &g_m32_exit_jmp;
}

int guimo_m32_exit_status(void)
{
    return g_m32_exit_code;
}

/* ---- Deterministic seed override for time(0) during --record/--replay/--seed ---- */
static int      g_m32_has_fixed_seed = 0;
static uint32_t g_m32_fixed_seed     = 0x19970511u;

void guimo_m32_set_fixed_seed(uint32_t seed, int enabled)
{
    g_m32_fixed_seed = seed;
    g_m32_has_fixed_seed = enabled ? 1 : 0;
}

/* ---- VGA 0xA0000 & DOS low-memory farptr backing ---- */
uint8_t  g_vga_fb[65536];
static uint8_t g_dos_lowmem[1048576];
static uint16_t g_far_sel = 0;
unsigned short _dos_ds = 0;

_Go32_Info_Block _go32_info_block = {
    sizeof(_Go32_Info_Block),
    0xA0000u,
    0xA0000u,
    0u,
    0u,
    1u,
    8u,
    0x70u,
    0u,
    0u,
    0u,
    0u,
    0u
};

void guimo_farsetsel(uint16_t sel)
{
    g_far_sel = sel;
}

uint16_t guimo_fargetsel(void)
{
    return g_far_sel;
}

uint8_t *guimo_farptr_resolve(uint16_t sel, unsigned long offset)
{
    (void)sel;
    if (offset >= 0xA0000u && offset < 0xB0000u)
        return &g_vga_fb[offset - 0xA0000u];
    if (offset >= 0x100000u)
        return (uint8_t *)(uintptr_t)offset;
    return &g_dos_lowmem[offset];
}

void dosmemget(unsigned long offset, int length, void *buffer)
{
    if (!buffer || length <= 0)
        return;
    if (offset < 0x100000u) {
        size_t avail = 0x100000u - (size_t)offset;
        size_t n = ((size_t)length < avail) ? (size_t)length : avail;
        memcpy(buffer, guimo_farptr_resolve(0, offset), n);
    } else {
        memcpy(buffer, (const void *)(uintptr_t)offset, (size_t)length);
    }
}

void dosmemput(const void *buffer, int length, unsigned long offset)
{
    if (!buffer || length <= 0)
        return;
    if (offset < 0x100000u) {
        size_t avail = 0x100000u - (size_t)offset;
        size_t n = ((size_t)length < avail) ? (size_t)length : avail;
        memcpy(guimo_farptr_resolve(0, offset), buffer, n);
    } else {
        memcpy((void *)(uintptr_t)offset, buffer, (size_t)length);
    }
}

void movedata(unsigned src_sel, unsigned src_ofs,
              unsigned dst_sel, unsigned dst_ofs, size_t length)
{
    (void)src_sel;
    (void)dst_sel;
    if (length == 0)
        return;
    memmove(guimo_farptr_resolve((uint16_t)dst_sel, dst_ofs),
            guimo_farptr_resolve((uint16_t)src_sel, src_ofs),
            length);
}

/* ---- Extra 16/32-bit port helpers complementing hal_sdl2.c ---- */
uint16_t guimo_inportw(uint16_t port)
{
    return (uint16_t)guimo_inportb(port);
}

void guimo_outportw(uint16_t port, uint16_t data)
{
    guimo_outportb(port, (uint8_t)(data & 0xffu));
}

uint32_t guimo_inportl(uint16_t port)
{
    return (uint32_t)guimo_inportb(port);
}

void guimo_outportl(uint16_t port, uint32_t data)
{
    guimo_outportb(port, (uint8_t)(data & 0xffu));
}

/* ---- G20 32-bit ILP32 VGA framebuffer & viewport shims ---- */
/* Upstream 32-bit layout (src/g20/g20.c):
 *   +0x000: void *fh
 *   +0x004: int32_t mode (1 = vsync)
 *   +0x008: uint8_t *pixels
 *   +0x00c: uint8_t pal[768] (8-bit RGB, >> 2 for 6-bit VGA DAC)
 *   +0x668: int16_t cam_x
 *   +0x66a: int16_t cam_y
 *   stride: 336 (0x150)
 */
void g_41d0(const void *surf)
{
    if (!surf)
        return;
    const uint8_t *fb = *(const uint8_t *const *)((const char *)surf + 0x8);
    if (fb)
        guimo_hal_present_320x200(fb);
}

void g_4220(const void *surf)
{
    uint8_t pal6[768];
    if (!surf) {
        memset(pal6, 0, sizeof(pal6));
    } else {
        const uint8_t *pal8 = (const uint8_t *)surf + 0xc;
        for (int i = 0; i < 768; i++)
            pal6[i] = (uint8_t)(pal8[i] >> 2);
    }
    guimo_hal_clear_and_palette(pal6);
}

void g_614c(const void *map)
{
    if (!map)
        return;
    const uint8_t *pixels = *(const uint8_t *const *)((const char *)map + 0x8);
    if (!pixels)
        return;
    int16_t x = *(const int16_t *)((const char *)map + 0x668);
    int16_t y = *(const int16_t *)((const char *)map + 0x66a);
    int32_t xr = (int32_t)(x & 15);
    int32_t yr = (int32_t)(y & 15);
    guimo_hal_present_viewport_320x192(pixels + (size_t)yr * 336u + (size_t)xr, 336);
}

void g_64ac(void *map)
{
    uint8_t *ov_buf = NULL;
    int32_t ov_w = 0, ov_h = 0;
    if (guimo_hal_overscan_get_target(&ov_buf, &ov_w, &ov_h, NULL, NULL) && ov_buf) {
        memset(ov_buf, 0, (size_t)ov_w * (size_t)ov_h);
        return;
    }
    if (!map)
        return;
    uint8_t *pixels = *(uint8_t *const *)((const char *)map + 0x8);
    if (!pixels)
        return;
    int16_t x = *(const int16_t *)((const char *)map + 0x668);
    int16_t y = *(const int16_t *)((const char *)map + 0x66a);
    int32_t xr = (int32_t)(x % 16);
    int32_t yr = (int32_t)(y % 16);
    guimo_hal_clear_viewport_320x192(pixels + (ptrdiff_t)yr * 336 + (ptrdiff_t)xr, 336);
}

void g_8fdc(const void *map, void *dst)
{
    if (!map || !dst)
        return;
    const uint8_t *pixels = *(const uint8_t *const *)((const char *)map + 0x8);
    if (!pixels)
        return;
    int16_t x = *(const int16_t *)((const char *)map + 0x668);
    int16_t y = *(const int16_t *)((const char *)map + 0x66a);
    int32_t xr = (int32_t)(x % 16);
    int32_t yr = (int32_t)(y % 16);
    guimo_hal_copy_viewport_320x192((uint8_t *)dst,
                                    pixels + (ptrdiff_t)yr * 336 + (ptrdiff_t)xr,
                                    336);
}

/* ---- DJGPP v2.01 64-bit LCG rand / srand (0x6a050 / 0x6a0c4) ---- */
static uint64_t g_djgpp_rand_next = 0ULL;

void guimo_djgpp_srand(uint32_t seed)
{
    g_djgpp_rand_next = (uint64_t)seed;
}

int32_t guimo_djgpp_rand(void)
{
#ifdef GUIMO_DEVTEST
    /* constant numbers: makes test runs independent of argument evaluation order */
    static int flat = -2;
    if (flat == -2) {
        const char *e = getenv("GUIMO_TEST_FLATRNG");
        flat = e ? atoi(e) : -1;
    }
    if (flat >= 0)
        return flat;
#endif
    g_djgpp_rand_next = g_djgpp_rand_next * 0x5deece66dULL + 0xbULL;
    return (int32_t)((g_djgpp_rand_next >> 16) & 0x7fffffffULL);
}

int32_t g_6a050(void)
{
    return guimo_djgpp_rand();
}

void g_6a0c4(uint32_t seed)
{
    guimo_djgpp_srand(seed);
}

/* ---- Keyboard / Mouse / IRQ9 shims (0x9144..0x9324) ---- */
void g_92d4(void *unused)
{
    (void)unused;
    memset(g_85134, 0, 128);
    memset(g_851b4, 0, 128);
    guimo_hal_ascii_flush();
}

void g_9254(void *unused)
{
    (void)unused;
    guimo_hal_poll_events();
}

void g_91e4(void *status)
{
    g_92d4(status);
    guimo_hal_poll_events();
}

void g_9234(void *status)
{
    (void)status;
    guimo_hal_ascii_flush();
}

void *g_9144(int32_t *status)
{
    g_92d4(status);
    if (status) {
        *status = 1;
        if (g_732a4) {
            for (int32_t i = 1; i < g_732a8; i++) {
                if (g_732a4[i] && strcasecmp(g_732a4[i], "-nojoystick") == 0) {
                    *status = 0;
                    break;
                }
            }
        }
    }
    return status;
}

int32_t g_9324(void)
{
    return 0;
}

void g_92f4(void *owner, uint8_t key)
{
    (void)owner;
    while (g_85134[key] == 0) {
        if (!guimo_hal_poll_events())
            return;
        guimo_hal_delay_ms(1);
    }
    while (g_85134[key] == 1) {
        if (!guimo_hal_poll_events())
            return;
        guimo_hal_delay_ms(1);
    }
}

/* ---- PIT Timer / RTC / Joystick shims (0x65114..0x65e80) ---- */
void g_65114(int32_t a) { (void)a; }
void g_65134(void) {}
void g_65144(void) {}
void g_65148(void) {}
void g_651f8(void) {}

void g_65208(void)
{
    uint32_t now = (uint32_t)guimo_hal_ticks_ms();
    g_859dc = 1u;
    g_859d0 = 1.0f;
    g_859d4 = 1.0f;
    g_859d8 = 1000.0f;
    g_859e4 = now;
    g_859e8 = now;
}

void g_65368(void)
{
    g_859dc = 0u;
}

void g_65438(void)
{
    uint32_t now = (uint32_t)guimo_hal_ticks_ms();
    g_859e4 = now;
    g_859e8 = now;
}

int32_t g_65448(void)
{
    static uint32_t last_same_ms_count = 0;
    guimo_hal_poll_events();
    uint32_t now = (uint32_t)guimo_hal_ticks_ms();
    if (now == g_859e4) {
        if (!guimo_hal_get_window_info(NULL, NULL, NULL) && !guimo_rec_is_replaying()) {
            /* Headless mode (non-replay): fake clock only advances on delay. */
            guimo_hal_delay_ms(1);
            now = (uint32_t)guimo_hal_ticks_ms();
        } else if (!guimo_rec_is_replaying() && ++last_same_ms_count >= 64u) {
            /* Windowed tight busy-wait loop: yield 1 ms without stalling per-frame calls. */
            last_same_ms_count = 0;
            guimo_hal_delay_ms(1);
            now = (uint32_t)guimo_hal_ticks_ms();
        }
    } else {
        last_same_ms_count = 0;
    }
    g_859e4 = now;
    if (now < g_859e8)
        return 0;
    uint32_t diff = now - g_859e8;
    return (int32_t)diff;
}

void g_654a8(int32_t adjust)
{
    uint32_t now = (uint32_t)guimo_hal_ticks_ms();
    g_859e4 = now;
    g_859e8 = (uint32_t)((int32_t)now - adjust);
}

int32_t g_654f8(void)
{
    g_859e4 = (uint32_t)guimo_hal_ticks_ms();
    return (int32_t)g_859e4;
}

void g_65508(uint32_t ms)
{
    guimo_hal_delay_ms(ms);
    g_859e4 = (uint32_t)guimo_hal_ticks_ms();
}

unsigned char *g_65598(void)
{
    static unsigned char rtc_time[6];
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    if (tm) {
        rtc_time[0] = (unsigned char)tm->tm_hour;
        rtc_time[1] = (unsigned char)tm->tm_min;
        rtc_time[2] = (unsigned char)tm->tm_sec;
        rtc_time[3] = (unsigned char)(tm->tm_isdst > 0 ? 1 : 0);
        rtc_time[4] = 0;
        rtc_time[5] = 0;
    } else {
        memset(rtc_time, 0, sizeof(rtc_time));
    }
    return rtc_time;
}

int32_t g_65648(void (*fn)(void), int32_t period)
{
    (void)fn;
    (void)period;
    return 0;
}

void g_656d8(uint32_t idx, int32_t val)
{
    (void)idx;
    (void)val;
}

void g_65728(int32_t slot)
{
    (void)slot;
}

int32_t g_65b80(int32_t joy)
{
    (void)joy;
    return 0;
}

int32_t g_65bf0(int32_t type)
{
    (void)type;
    return 0;
}

int32_t g_65e80(int32_t joy, int32_t *up, int32_t *down, int32_t *left,
                int32_t *right, int32_t *btn1, int32_t *btn2)
{
    (void)joy;
    if (up) *up = 0;
    if (down) *down = 0;
    if (left) *left = 0;
    if (right) *right = 0;
    if (btn1) *btn1 = 0;
    if (btn2) *btn2 = 0;
    return 0;
}

/* ---- Sound Blaster shims (0x5e368..0x5f440) ---- */
const char g_5eb6a[] = "Unable to allocate DOS memory buffer!";
const char g_5eb90[] = "Unable to lock appropriate memory.";
const char g_5ebb3[] = "BLASTER environment variable incomplete!";
const char g_5ebdc[] = "Incorrect address specified in BLASTER environment variable!";
const char g_5ec19[] = "Incorrect IRQ specified in BLASTER environment variable!";
const char g_5ec52[] = "Incorrect DMA channel specified in BLASTER environment variable!";
const char g_5ec93[] = "General failure/No sound card detected.";

static uint8_t clamp_u8(int32_t v)
{
    if (v < 0)
        return 0u;
    if (v > 0xff)
        return 0xffu;
    return (uint8_t)v;
}

int32_t g_5e368(void)
{
    return 5;
}

int32_t g_5e698(void)
{
    g_8528c = 0x226u;
    g_8528e = 0x22au;
    g_85290 = 0x22cu;
    g_85292 = 0x22eu;
    g_85294 = 5;
    g_85298 = 1;
    g_8529c = 0x400;
    return 0;
}

void g_5e9ec(void)
{
    int slot = g_85308 & 1;

    if (!g_sb_active || !g_85350 || !g_85354 || !g_85358) {
        memset(guimo_sb_dma_stereo[slot], 0x80, sizeof(guimo_sb_dma_stereo[slot]));
        memset(guimo_sb_dma_mono[slot], 0x80, sizeof(guimo_sb_dma_mono[slot]));
        g_85308 ^= 1;
        return;
    }

    for (int i = 0; i < 96; i++)
        g_85350[i] = 0x80;

    if (g_8529c > 0x2ff) {
        if (g_859c8 && g_86fb8)
            g_614c4();
        g_5f920();
        for (int j = 0; j < 24; j++) {
            guimo_sb_dma_stereo[slot][j * 2 + 0] = clamp_u8(g_85354[j]);
            guimo_sb_dma_stereo[slot][j * 2 + 1] = clamp_u8(g_85358[j]);
        }
        g_85308 ^= 1;
    } else {
        if (g_859c8 && g_86fb8)
            g_63de4();
        g_5f550();
        for (int j = 0; j < 24; j++)
            guimo_sb_dma_mono[slot][j] = clamp_u8(g_85350[j]);
        g_85308 ^= 1;
    }

    if (g_8529c <= 0x1ff) {
        g_5e254(g_85300[g_85308 & 1], 0x17);
        g_5e120(0x17);
    }

    (void)guimo_inportb(g_85292);
    guimo_outportb(0x20, 0x20);
    guimo_outportb(0xa0, 0x20);
}

int32_t g_5ecbc(int32_t rate)
{
    g_sb_active = 0;
    (void)g_5e698();
    g_85308 = 0;
    g_852f0 = (rate > 0) ? rate : 22050;
    if (g_852f0 < 11025)
        g_852f0 = 11025;
    if (g_852f0 > 44100)
        g_852f0 = 44100;
    switch (g_852f0) {
    case 22050: g_852f4 = 1; break;
    case 44100: g_852f4 = 3; break;
    default:    g_852f4 = 0; break;
    }
    if (g_5ffd0() != 0)
        return 1;
    g_64394();
    g_sb_active = 1;
    return 0;
}

void g_5f34c(void)
{
    g_sb_active = 0;
    g_859c8 = 0;
}

void g_5f41c(void) {}
void g_5f42c(void) {}
void g_5f430(void) {}
void g_5f440(uint16_t ticks) { (void)ticks; }

/* ---- C++ operator new / delete (linking g++ -m32 .o files without -lstdc++) ---- */
void *__builtin_new(size_t sz)
{
    return malloc(sz ? sz : 1u);
}

void *__builtin_vec_new(size_t sz)
{
    return malloc(sz ? sz : 1u);
}

void __builtin_delete(void *ptr)
{
    free(ptr);
}

void __builtin_vec_delete(void *ptr)
{
    free(ptr);
}

void *_Znwj(unsigned int sz)
{
    return malloc(sz ? sz : 1u);
}

void *_Znaj(unsigned int sz)
{
    return malloc(sz ? sz : 1u);
}

void _ZdlPv(void *ptr)
{
    free(ptr);
}

void _ZdlPvj(void *ptr, unsigned int sz)
{
    (void)sz;
    free(ptr);
}

void _ZdaPv(void *ptr)
{
    free(ptr);
}

void _ZdaPvj(void *ptr, unsigned int sz)
{
    (void)sz;
    free(ptr);
}

void __cxa_pure_virtual(void) {}

void  g_6679c(void *ptr) { free(ptr); }
void *g_667b0(unsigned int sz) { return malloc(sz ? sz : 1u); }
void *g_667c0(unsigned int sz) { return malloc(sz ? sz : 1u); }

/* ---- DOS / DPMI / BIOS compatibility implementations (standalone without hal_dos_compat.c) ---- */
static int32_t g_m32_biostime_base = 0;

int32_t guimo_dos_int86(int32_t intno, void *inregs, void *outregs)
{
    (void)intno;
    (void)inregs;
    (void)outregs;
    return 0;
}

int32_t guimo_dos_dpmi_noop(void)
{
    return 0;
}

void guimo_dos_delay(uint32_t ms)
{
    guimo_hal_delay_ms(ms);
}

int32_t guimo_dos_biostime(int32_t cmd, int32_t newtime)
{
    int32_t ticks = (int32_t)((guimo_hal_ticks_ms() * 182u) / 10000u);
    if (cmd != 0) {
        g_m32_biostime_base = newtime - ticks;
        return newtime;
    }
    return g_m32_biostime_base + ticks;
}

void guimo_dos_conio_noop(void)
{
}

int32_t guimo_dos_kbhit(void)
{
    return guimo_hal_ascii_kbhit();
}

int32_t guimo_dos_getch(void)
{
    return guimo_hal_ascii_getch();
}

char *guimo_dos_strupr(char *s)
{
    if (!s)
        return NULL;
    for (char *p = s; *p != '\0'; p++) {
        if (*p >= 'a' && *p <= 'z')
            *p = (char)(*p - ('a' - 'A'));
    }
    return s;
}

int32_t guimo_dos_getfileattr(const char *path, uint32_t *attr)
{
    (void)path;
    if (attr)
        *attr = 0;
    return 0;
}

int32_t guimo_dos_setfileattr(const char *path, uint32_t attr)
{
    (void)path;
    (void)attr;
    return 0;
}

int32_t guimo_dos_getdiskfree(uint32_t drive, void *df_out)
{
    (void)drive;
    if (df_out) {
        uint32_t *d = (uint32_t *)df_out;
        d[0] = 65536u;
        d[1] = 65536u;
        d[2] = 8u;
        d[3] = 512u;
    }
    return 0;
}

/* ---- DPMI / GO32 / DOS / conio / io / bios implementations ---- */
int __dpmi_int(int vec, void *regs)
{
    return guimo_dos_int86(vec, regs, regs);
}

int __dpmi_simulate_real_mode_interrupt(int vec, void *regs)
{
    return guimo_dos_int86(vec, regs, regs);
}

int __dpmi_simulate_real_mode_procedure_retf(void *regs) { (void)regs; return 0; }
int __dpmi_lock_linear_region(void *info) { (void)info; return 0; }
int __dpmi_unlock_linear_region(void *info) { (void)info; return 0; }
int __dpmi_get_protected_mode_interrupt_vector(int vec, void *addr) { (void)vec; (void)addr; return 0; }
int __dpmi_set_protected_mode_interrupt_vector(int vec, void *addr) { (void)vec; (void)addr; return 0; }
int __dpmi_allocate_dos_memory(int paragraphs, int *ret_sel)
{
    (void)paragraphs;
    if (ret_sel) *ret_sel = 1;
    return 0x100;
}
int __dpmi_free_dos_memory(int sel) { (void)sel; return 0; }
int __dpmi_physical_address_mapping(void *info) { (void)info; return 0; }
int __dpmi_free_physical_address_mapping(void *info) { (void)info; return 0; }
void __dpmi_yield(void) {}
int __dpmi_get_version(void *ret) { (void)ret; return 0; }
int __dpmi_get_free_memory_information(void *info) { (void)info; return 0; }
int __dpmi_get_segment_base_address(int sel, unsigned long *addr)
{
    (void)sel;
    if (addr) *addr = 0;
    return 0;
}
int __dpmi_set_segment_base_address(int sel, unsigned long addr) { (void)sel; (void)addr; return 0; }
int __dpmi_set_segment_limit(int sel, unsigned long lim) { (void)sel; (void)lim; return 0; }

int _go32_dpmi_lock_data(void *addr, unsigned long size) { (void)addr; (void)size; return 0; }
int _go32_dpmi_lock_code(void *addr, unsigned long size) { (void)addr; (void)size; return 0; }
int _go32_dpmi_allocate_iret_wrapper(_go32_dpmi_seginfo *info) { (void)info; return 0; }
int _go32_dpmi_free_iret_wrapper(_go32_dpmi_seginfo *info) { (void)info; return 0; }
int _go32_dpmi_get_protected_mode_interrupt_vector(int vec, _go32_dpmi_seginfo *info) { (void)vec; (void)info; return 0; }
int _go32_dpmi_set_protected_mode_interrupt_vector(int vec, _go32_dpmi_seginfo *info) { (void)vec; (void)info; return 0; }
int _go32_dpmi_chain_protected_mode_interrupt_vector(int vec, _go32_dpmi_seginfo *info) { (void)vec; (void)info; return 0; }
int _go32_dpmi_allocate_dos_memory(_go32_dpmi_seginfo *info) { (void)info; return 0; }
int _go32_dpmi_free_dos_memory(_go32_dpmi_seginfo *info) { (void)info; return 0; }
int _go32_want_ctrl_break(int yes) { (void)yes; return 0; }

int int86(int vec, void *in, void *out) { return guimo_dos_int86(vec, in, out); }
int int86x(int vec, void *in, void *out, void *seg) { (void)seg; return guimo_dos_int86(vec, in, out); }
void delay(unsigned msec) { guimo_dos_delay(msec); }
void sound(unsigned freq) { (void)freq; }
void nosound(void) {}
long biostime(int cmd, long newtime) { return (long)guimo_dos_biostime(cmd, (int32_t)newtime); }
void disable(void) {}
void enable(void) {}

static DIR *g_find_dir = NULL;
static char g_find_pat[260];

int findnext(void *ff_ptr)
{
    if (!g_find_dir || !ff_ptr)
        return -1;
    struct dirent *de;
    while ((de = readdir(g_find_dir)) != NULL) {
        if (fnmatch(g_find_pat, de->d_name, FNM_CASEFOLD) == 0) {
            /* struct ffblk::ff_name is at offset 30 (21 + 1 + 2 + 2 + 4) */
            char *name_out = (char *)ff_ptr + 30;
            snprintf(name_out, 260, "%s", de->d_name);
            return 0;
        }
    }
    closedir(g_find_dir);
    g_find_dir = NULL;
    return -1;
}

int findfirst(const char *pathname, void *ff_ptr, int attrib)
{
    (void)attrib;
    if (g_find_dir) {
        closedir(g_find_dir);
        g_find_dir = NULL;
    }
    if (!pathname || !ff_ptr)
        return -1;
    const char *slash = strrchr(pathname, '/');
    const char *bslash = strrchr(pathname, '\\');
    if (bslash && (!slash || bslash > slash))
        slash = bslash;
    char dirpath[512];
    if (slash) {
        size_t dlen = (size_t)(slash - pathname);
        if (dlen >= sizeof(dirpath))
            dlen = sizeof(dirpath) - 1;
        memcpy(dirpath, pathname, dlen);
        dirpath[dlen] = '\0';
        for (size_t i = 0; i < dlen; i++) {
            if (dirpath[i] == '\\')
                dirpath[i] = '/';
        }
        snprintf(g_find_pat, sizeof(g_find_pat), "%s", slash + 1);
    } else {
        strcpy(dirpath, ".");
        snprintf(g_find_pat, sizeof(g_find_pat), "%s", pathname);
    }
    g_find_dir = opendir(dirpath[0] ? dirpath : ".");
    if (!g_find_dir)
        return -1;
    return findnext(ff_ptr);
}

unsigned _dos_getfileattr(const char *filename, unsigned *p_attr)
{
    return (unsigned)guimo_dos_getfileattr(filename, (uint32_t *)p_attr);
}

unsigned _dos_setfileattr(const char *filename, unsigned attr)
{
    return (unsigned)guimo_dos_setfileattr(filename, attr);
}

unsigned _dos_getdiskfree(unsigned drive, void *df)
{
    return (unsigned)guimo_dos_getdiskfree(drive, df);
}

void _dos_getdate(void *date_out)
{
    if (!date_out)
        return;
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    uint8_t *d = (uint8_t *)date_out;
    if (tm) {
        d[0] = (uint8_t)tm->tm_mday;
        d[1] = (uint8_t)(tm->tm_mon + 1);
        uint16_t yr = (uint16_t)(tm->tm_year + 1900);
        memcpy(d + 2, &yr, 2);
        d[4] = (uint8_t)tm->tm_wday;
    }
}

void _dos_gettime(void *time_out)
{
    if (!time_out)
        return;
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    uint8_t *t = (uint8_t *)time_out;
    if (tm) {
        t[0] = (uint8_t)tm->tm_hour;
        t[1] = (uint8_t)tm->tm_min;
        t[2] = (uint8_t)tm->tm_sec;
        t[3] = 0;
    }
}

void gotoxy(int x, int y) { (void)x; (void)y; }
void clrscr(void) {}
void textcolor(int color) { (void)color; }
void textbackground(int color) { (void)color; }
int  cprintf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int r = vfprintf(stderr, fmt, ap);
    va_end(ap);
    return r;
}
int  kbhit(void) { return guimo_dos_kbhit(); }
int  getch(void) { return guimo_dos_getch(); }
int  getche(void) { return guimo_dos_getch(); }
void _setcursortype(int t) { (void)t; }
int  wherex(void) { return 1; }
int  wherey(void) { return 1; }
int  bioskey(int cmd) { (void)cmd; return 0; }
int  setmode(int handle, int mode) { (void)handle; (void)mode; return 0; }
int  __setmode(int handle, int mode) { (void)handle; (void)mode; return 0; }

long filelength(int fd)
{
    struct stat st;
    if (fstat(fd, &st) != 0)
        return -1L;
    return (long)st.st_size;
}

long tell(int fd)
{
    return (long)lseek(fd, 0, SEEK_CUR);
}

/* ---- DJGPP libc g_67xxx..g_6axxx entry points ---- */
static FILE *fopen_case_fallback(const char *path, const char *mode)
{
    if (!path || !mode)
        return NULL;
    char norm[512];
    snprintf(norm, sizeof(norm), "%s", path);
    for (char *p = norm; *p; p++) {
        if (*p == '\\')
            *p = '/';
    }
    FILE *fp = fopen(norm, mode);
    if (fp)
        return fp;
    if (strchr(norm, '/') == NULL && strchr(mode, 'r') != NULL) {
        DIR *d = opendir(".");
        if (d) {
            struct dirent *de;
            while ((de = readdir(d)) != NULL) {
                if (strcasecmp(de->d_name, norm) == 0) {
                    fp = fopen(de->d_name, mode);
                    break;
                }
            }
            closedir(d);
        }
    }
    return fp;
}

FILE *g_67134(const char *path, const char *mode)
{
    return fopen_case_fallback(path, mode);
}

size_t g_672ac(void *ptr, size_t size, size_t nmemb, FILE *fp)
{
    return fread(ptr, size, nmemb, fp);
}

int g_673d8(FILE *fp)
{
    return fclose(fp);
}

char *g_67484(char *dst, const char *src)
{
    return strcpy(dst, src);
}

int g_674ac(const char *a, const char *b)
{
    return strcasecmp(a, b);
}

int g_674b4(FILE *fp, long off, int whence)
{
    return fseek(fp, off, whence);
}

long g_675a4(FILE *fp)
{
    return ftell(fp);
}

size_t g_67604(const void *ptr, size_t size, size_t nmemb, FILE *fp)
{
    return fwrite(ptr, size, nmemb, fp);
}

void *g_67818(void *s, int c, size_t n)
{
    return memset(s, c, n);
}

int32_t g_67858(int32_t intno, void *inregs, void *outregs)
{
    return guimo_dos_int86(intno, inregs, outregs);
}

int g_67bfc(char *buf, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int r = vsprintf(buf, fmt, ap);
    va_end(ap);
    return r;
}

int32_t g_67c3c(void *addr, unsigned long len) { (void)addr; (void)len; return 0; }
int32_t g_67c94(void *addr, unsigned long len) { (void)addr; (void)len; return 0; }
int32_t g_67ee0(int32_t vec, void *info) { (void)vec; (void)info; return 0; }
int32_t g_6809c(void *info) { (void)info; return 0; }
int32_t g_680b0(void *info) { (void)info; return 0; }
int32_t g_680dc(int32_t vec, void *info) { (void)vec; (void)info; return 0; }
int32_t g_680f0(int32_t vec, void *info) { (void)vec; (void)info; return 0; }

double g_68104(double x) { return sqrt(x); }
char  *g_6810c(char *dst, const char *src) { return strcat(dst, src); }
int    g_6813c(const char *s) { return atoi(s); }
double g_68150(double x) { return floor(x); }

void g_68264(int x, int y) { (void)x; (void)y; }
void g_683ac(int color) { (void)color; }
void g_683d0(int color) { (void)color; }
void g_68590(void) {}
int  g_68784(void) { return guimo_dos_getch(); }
int  g_687e4(void) { return guimo_dos_kbhit(); }

int g_68bb0(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int r = vfprintf(stderr, fmt, ap);
    va_end(ap);
    return r;
}

int32_t g_692a4(uint32_t drive, void *df_out)
{
    return guimo_dos_getdiskfree(drive, df_out);
}

int g_69318(FILE *fp, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int r = vfprintf(fp, fmt, ap);
    va_end(ap);
    return r;
}

int g_6939c(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int r = vprintf(fmt, ap);
    va_end(ap);
    return r;
}

void g_693c4(int status)
{
    if (g_m32_exit_armed) {
        g_m32_exit_code = status;
        longjmp(g_m32_exit_jmp, 1);
    }
    exit(status);
}

void *g_6942c(void *dst, const void *src, size_t n)
{
    return memcpy(dst, src, n);
}

void (*g_69b88(int sig, void (*handler)(int)))(int)
{
    (void)sig;
    return handler;
}

int32_t g_69ff4(int32_t enable_flag) { (void)enable_flag; return 0; }
int     g_6a0dc(const char *path) { return unlink(path); }
int32_t g_6a0e4(const char *path, uint32_t *attr) { return guimo_dos_getfileattr(path, attr); }
int32_t g_6a168(const char *path, uint32_t attr) { return guimo_dos_setfileattr(path, attr); }
void    g_6a1cc(void) {}
int32_t g_6a210(int32_t yes) { (void)yes; return 0; }
int32_t g_6a284(int32_t flag) { (void)flag; return 0; }

time_t g_6a2ac(time_t *t)
{
    time_t val = g_m32_has_fixed_seed ? (time_t)g_m32_fixed_seed : time(NULL);
    if (t)
        *t = val;
    return val;
}

void    g_6a2e0(void) {}
double  g_6a348(double x) { return log(x); }
int32_t g_6a354(int32_t vec, void *addr) { (void)vec; (void)addr; return 0; }
int32_t g_6a380(int32_t vec, void *addr) { (void)vec; (void)addr; return 0; }
char   *g_6a3ac(const char *name) { return getenv(name); }
char   *g_6a408(char *s) { return guimo_dos_strupr(s); }
char   *g_6a430(const char *s, int c) { return strrchr(s, c); }

int g_6a458(const char *str, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int r = vsscanf(str, fmt, ap);
    va_end(ap);
    return r;
}

int32_t g_6a49c(int32_t paragraphs, int32_t *ret_sel)
{
    (void)paragraphs;
    if (ret_sel) *ret_sel = 1;
    return 0x100;
}

int32_t g_6a4d8(int32_t sel) { (void)sel; return 0; }
void   *g_6a4fc(size_t sz) { return malloc(sz ? sz : 1u); }
void    g_6a640(void *ptr) { free(ptr); }
int32_t g_6a730(int32_t cmd, int32_t newtime) { return guimo_dos_biostime(cmd, newtime); }
int32_t g_6a768(int32_t vec, void *regs) { (void)vec; (void)regs; return 0; }
