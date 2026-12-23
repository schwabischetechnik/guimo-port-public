/* vita_main.c -- PS Vita entry point and controller mapping for Guimo.
 *
 * Game data (GUIMO.JBC, optionally GUIMO.DNA) lives in ux0:data/guimo/.
 * Optional ux0:data/guimo/guimo.cfg: whitespace separated command line options
 * that replace the defaults ("--overscan --scale 2"); '#' starts a comment.
 */
#include <psp2/ctrl.h>
#include <psp2/display.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/power.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "messages.h"
#include "vita_port.h"

#define DATA_DIR "ux0:data/guimo"

int          _newlib_heap_size_user   = 160 * 1024 * 1024;
unsigned int sceUserMainThreadStackSize = 1024 * 1024;

extern int guimo_main(int argc, char **argv);

/* ---- controller -> AT set-1 scancodes ---- */
enum {
    K_ESC = 0x01, K_TAB = 0x0F, K_E = 0x12, K_Y = 0x15, K_P = 0x19, K_ENTER = 0x1C,
    K_CTRL = 0x1D, K_S = 0x1F, K_N = 0x31, K_ALT = 0x38, K_SPACE = 0x39,
    K_UP = 0x48, K_LEFT = 0x4B, K_RIGHT = 0x4D, K_DOWN = 0x50
};

typedef struct PadMap {
    uint32_t button;
    uint8_t  stage[2];
    uint8_t  menu[2];
} PadMap;

/* Y/N only matter in the "quit?" / "continue?" prompts, so they can share the
 * jump and weapon buttons during a stage. */
static const PadMap k_map[] = {
    { SCE_CTRL_UP,       { K_UP },          { K_UP } },
    { SCE_CTRL_DOWN,     { K_DOWN },        { K_DOWN } },
    { SCE_CTRL_LEFT,     { K_LEFT },        { K_LEFT } },
    { SCE_CTRL_RIGHT,    { K_RIGHT },       { K_RIGHT } },
    { SCE_CTRL_CROSS,    { K_ALT, K_Y },    { K_SPACE, K_Y } },
    { SCE_CTRL_CIRCLE,   { K_CTRL, K_N },   { K_ESC, K_N } },
    { SCE_CTRL_SQUARE,   { K_SPACE },       { K_SPACE } },
    { SCE_CTRL_TRIANGLE, { K_E },           { 0 } },
    { SCE_CTRL_LTRIGGER, { K_S },           { 0 } },
    { SCE_CTRL_RTRIGGER, { K_SPACE },       { K_SPACE } },
    { SCE_CTRL_SELECT,   { K_TAB },         { 0 } },
};
#define NMAP ((int)(sizeof(k_map) / sizeof(k_map[0])))

#define STICK_DEAD 48
#define TAP_US     120000u

/* Menus repeat a held cursor key almost every frame, so directions are sent
 * there as short pulses with a normal key repeat. */
#define PULSE_US   60000u
#define DELAY_US   400000u
#define REPEAT_US  200000u

static bool menu_pulse(uint64_t held_us)
{
    if (held_us < DELAY_US)
        return held_us < PULSE_US;
    return (held_us - DELAY_US) % REPEAT_US < PULSE_US;
}

static uint8_t s_key[128];                  /* what the game currently sees */

void vita_pad_poll(bool in_stage, uint64_t now_us, void (*key)(uint8_t sc, bool down))
{
    static uint32_t prev;
    static bool     latched_stage[NMAP];    /* mapping chosen at press time */
    static uint64_t pressed_us[NMAP];
    static bool     start_combo;
    static uint8_t  tap_sc;
    static uint64_t tap_until;
    SceCtrlData pad;

    memset(&pad, 0, sizeof(pad));
    pad.lx = pad.ly = 128;
    if (sceCtrlPeekBufferPositive(0, &pad, 1) < 0)
        return;

    uint32_t b = pad.buttons;
    if (pad.lx < 128 - STICK_DEAD) b |= SCE_CTRL_LEFT;
    if (pad.lx > 128 + STICK_DEAD) b |= SCE_CTRL_RIGHT;
    if (pad.ly < 128 - STICK_DEAD - 16) b |= SCE_CTRL_UP;
    if (pad.ly > 128 + STICK_DEAD + 16) b |= SCE_CTRL_DOWN;

    uint8_t want[128];
    memset(want, 0, sizeof(want));

    /* START alone = pause (menu: Enter), START+SELECT = Esc. */
    const uint32_t both = SCE_CTRL_START | SCE_CTRL_SELECT;
    if ((b & both) == both && !start_combo) {
        start_combo = true;
        tap_sc = K_ESC;
        tap_until = now_us + TAP_US;
    }
    if ((prev & SCE_CTRL_START) && !(b & SCE_CTRL_START) && !start_combo) {
        tap_sc = in_stage ? K_P : K_ENTER;
        tap_until = now_us + TAP_US;
    }
    if (!(b & both))
        start_combo = false;
    if (tap_sc) {
        if (now_us < tap_until)
            want[tap_sc] = 1;
        else
            tap_sc = 0;
    }

    for (int i = 0; i < NMAP; i++) {
        if (!(b & k_map[i].button))
            continue;
        if (!(prev & k_map[i].button)) {
            latched_stage[i] = in_stage;
            pressed_us[i] = now_us;
        }
        /* directions held while a stage starts or ends follow the new screen */
        if (i < 4 && latched_stage[i] != in_stage) {
            latched_stage[i] = in_stage;
            pressed_us[i] = now_us;
        }
        if (i < 4 && !in_stage && !menu_pulse(now_us - pressed_us[i]))
            continue;
        if (k_map[i].button == SCE_CTRL_SELECT && start_combo)
            continue;
        const uint8_t *k = latched_stage[i] ? k_map[i].stage : k_map[i].menu;
        for (int j = 0; j < 2; j++)
            if (k[j])
                want[k[j]] = 1;
    }
    prev = b;

    for (int sc = 1; sc < 128; sc++) {
        if (want[sc] != s_key[sc]) {
            s_key[sc] = want[sc];
            key((uint8_t)sc, want[sc] != 0);
        }
    }
}

/* newlib declares fnmatch() but does not ship it; the game only uses * and ?. */
int fnmatch(const char *pat, const char *str, int flags)
{
    (void)flags;                            /* always FNM_CASEFOLD */
    for (; *pat; pat++, str++) {
        if (*pat == '*') {
            while (*pat == '*')
                pat++;
            for (;; str++) {
                if (fnmatch(pat, str, flags) == 0)
                    return 0;
                if (!*str)
                    return 1;
            }
        }
        if (!*str || (*pat != '?' &&
                      tolower((unsigned char)*pat) != tolower((unsigned char)*str)))
            return 1;
    }
    return *str ? 1 : 0;
}

/* ---- startup ---- */
/* Plain framebuffer text screen: works before SDL starts and after it ended. */
static void fatal_screen(const unsigned char *bits)
{
    enum { SW = 960, SH = 544 };
    SceUID mem = sceKernelAllocMemBlock("msg", SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,
                                        2 * 1024 * 1024 + 256 * 1024, NULL);
    uint32_t *fb = NULL;
    if (mem < 0 || sceKernelGetMemBlockBase(mem, (void **)&fb) < 0 || !fb)
        return;
    for (int i = 0; i < SW * SH; i++)
        fb[i] = 0xFF200800u;
    for (int y = 0; y < MSG_H; y++)
        for (int x = 0; x < MSG_W; x++)
            if (bits[y * (MSG_W / 8) + x / 8] & (0x80 >> (x & 7)))
                fb[(y + (SH - MSG_H) / 2) * SW + x + (SW - MSG_W) / 2] = 0xFFFFFFFFu;

    SceDisplayFrameBuf d;
    memset(&d, 0, sizeof(d));
    d.size = sizeof(d);
    d.base = fb;
    d.pitch = SW;
    d.pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8;
    d.width = SW;
    d.height = SH;
    sceDisplaySetFrameBuf(&d, SCE_DISPLAY_SETBUF_NEXTFRAME);

    SceCtrlData pad;
    bool released = false;
    for (;;) {
        sceDisplayWaitVblankStart();
        memset(&pad, 0, sizeof(pad));
        sceCtrlPeekBufferPositive(0, &pad, 1);
        bool down = (pad.buttons & (SCE_CTRL_CROSS | SCE_CTRL_CIRCLE | SCE_CTRL_START)) != 0;
        if (!down)
            released = true;
        else if (released)
            break;
    }
}

static bool have_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return false;
    fclose(f);
    return true;
}

#define MAX_ARGS 32

static int load_cfg(char *buf, size_t sz, char **argv, int argc)
{
    FILE *f = fopen(DATA_DIR "/guimo.cfg", "r");
    if (!f)
        return argc;
    size_t n = fread(buf, 1, sz - 1, f);
    fclose(f);
    buf[n] = 0;
    for (char *p = buf; (p = strchr(p, '#')) != NULL;)
        while (*p && *p != '\n')
            *p++ = ' ';
    for (char *t = strtok(buf, " \t\r\n"); t && argc < MAX_ARGS; t = strtok(NULL, " \t\r\n")) {
        char *eq = strchr(t, '=');
        if (t[0] != '-' && eq) {            /* NAME=value: debug environment */
            *eq = 0;
            setenv(t, eq + 1, 1);
        } else {
            argv[argc++] = t;
        }
    }
    return argc;
}

int main(void)
{
    static char  cfg[2048];
    static char *argv[MAX_ARGS + 1];
    int argc = 0;

    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);

    sceIoMkdir("ux0:data", 0777);
    sceIoMkdir(DATA_DIR, 0777);
    freopen(DATA_DIR "/log.txt", "w", stdout);
    freopen(DATA_DIR "/log.txt", "a", stderr);
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

    if (!have_file(DATA_DIR "/GUIMO.JBC") && !have_file(DATA_DIR "/guimo.jbc")) {
        fprintf(stderr, "GUIMO.JBC not found in %s\n", DATA_DIR);
        fatal_screen(msg_nodata);
        sceKernelExitProcess(0);
    }
    if (chdir(DATA_DIR) != 0)
        fprintf(stderr, "chdir(%s) failed\n", DATA_DIR);

    argv[argc++] = "guimo";
    argv[argc++] = "--play";
    int base = argc;
    argc = load_cfg(cfg, sizeof(cfg), argv, argc);
    if (argc == base) {
        argv[argc++] = "--overscan";
        argv[argc++] = "--scale";
        argv[argc++] = "2";
    }
    argv[argc] = NULL;

    int rc = guimo_main(argc, argv);
    printf("guimo_main returned %d\n", rc);
    if (rc != 0)
        fatal_screen(msg_failed);
    sceKernelExitProcess(0);
    return 0;
}
