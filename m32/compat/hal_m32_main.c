/* hal_m32_main.c -- 32-bit ILP32 SDL2 + headless entry point for the
 * direct-from-decomp Guimo port (calls upstream t_5d0e0).
 */
#define _POSIX_C_SOURCE 200809L

#include "guimo_hal.h"
#include "guimo_rec.h"

#include <errno.h>
#ifndef __vita__
#include <execinfo.h>
#endif
#include <math.h>
#include <setjmp.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

/* ---- Hooks provided by djgpp_shim.c ---- */
extern void     guimo_djgpp_srand(uint32_t seed);
extern int32_t  guimo_djgpp_rand(void);
extern void     guimo_m32_arm_exit_jmp(int armed);
extern jmp_buf *guimo_m32_exit_jmp_buf(void);
extern int      guimo_m32_exit_status(void);
extern void     guimo_m32_set_fixed_seed(uint32_t seed, int enabled);
extern void     g_5e9ec(void);
extern void     g_693c4(int status);

extern uint8_t  guimo_sb_dma_stereo[2][48];
extern uint8_t  guimo_sb_dma_mono[2][24];

/* ---- 32-bit upstream game symbols (from m32/data/ and upstream TUs) ---- */
extern int32_t  t_5d0e0(int32_t argc, char **argv);
extern int32_t  t_16780(void *actor, int32_t mode);
extern void     t_4c6dc(char *table, char *code);
extern void     t_4630(void *p, int ms);
extern void     t_4550(void *p, int ms);

extern char   **g_732a4;
extern int32_t  g_732a8;
extern double   g_732ac[360];
extern double   g_73dec[360];
extern int32_t  g_7512c[16384];
extern int32_t  g_8512c;
extern int32_t  g_8529c;
extern int32_t  g_85308;

#ifdef __vita__
static void guimo_install_diag_handlers(void) {}
#else
static void guimo_diag_signal(int sig)
{
    guimo_rec_flush_crash();
    void *bt[32];
    int n = backtrace(bt, 32);
    const char *hdr = "\n=== GUIMO M32 DIAGNOSTIC BACKTRACE ===\n";
    ssize_t r = write(STDERR_FILENO, hdr, strlen(hdr));
    (void)r;
    backtrace_symbols_fd(bt, n, STDERR_FILENO);
    if (sig != SIGUSR1) {
        signal(sig, SIG_DFL);
        raise(sig);
    }
}

static void guimo_install_diag_handlers(void)
{
    signal(SIGUSR1, guimo_diag_signal);
    signal(SIGSEGV, guimo_diag_signal);
    signal(SIGABRT, guimo_diag_signal);
    signal(SIGFPE,  guimo_diag_signal);
}
#endif

static uint32_t parse_seed_value(const char *seed_str)
{
    if (!seed_str || !*seed_str) {
        const char *env = getenv("GUIMO_SEED");
        if (env && *env)
            seed_str = env;
    }
    if (!seed_str || !*seed_str)
        return (uint32_t)time(NULL);
    if (strcmp(seed_str, "time") == 0)
        return (uint32_t)time(NULL);
    char *end = NULL;
    unsigned long val = strtoul(seed_str, &end, 0);
    if (end && end != seed_str && *end == '\0')
        return (uint32_t)val;
    return 0x19970511u;
}

static void init_m32_tables(uint32_t seed)
{
    const double pi = 3.14159265358979323846;
    for (int i = 0; i < 360; i++) {
        double rad = (double)i * pi / 180.0;
        g_732ac[i] = sin(rad);
        g_73dec[i] = cos(rad);
    }
    guimo_djgpp_srand(seed);
    for (int i = 0; i < 16384; i++)
        g_7512c[i] = guimo_djgpp_rand() % 0xfffffff;
    g_8512c = 0;
}

typedef struct PlayAudioState {
    int16_t pending[24 * 2];
    int32_t pending_pos;
    int32_t pending_len;
} PlayAudioState;

static void play_audio_cb(int16_t *out_interleaved, int32_t frames, void *userdata)
{
    PlayAudioState *st = (PlayAudioState *)userdata;
    if (!out_interleaved || frames <= 0 || !st)
        return;

    int32_t written = 0;
    while (written < frames) {
        if (st->pending_pos >= st->pending_len) {
            g_5e9ec();
            int slot = (g_85308 ^ 1) & 1;
            if (g_8529c > 0x2ff) {
                for (int j = 0; j < 24; j++) {
                    int32_t l = ((int32_t)guimo_sb_dma_stereo[slot][j * 2 + 0] - 128) << 8;
                    int32_t r = ((int32_t)guimo_sb_dma_stereo[slot][j * 2 + 1] - 128) << 8;
                    st->pending[j * 2 + 0] = (int16_t)l;
                    st->pending[j * 2 + 1] = (int16_t)r;
                }
            } else {
                for (int j = 0; j < 24; j++) {
                    int16_t s = (int16_t)(((int32_t)guimo_sb_dma_mono[slot][j] - 128) << 8);
                    st->pending[j * 2 + 0] = s;
                    st->pending[j * 2 + 1] = s;
                }
            }
            st->pending_pos = 0;
            st->pending_len = 24;
        }

        int32_t avail = st->pending_len - st->pending_pos;
        int32_t take = frames - written;
        if (take > avail)
            take = avail;

        memcpy(out_interleaved + written * 2,
               st->pending + st->pending_pos * 2,
               (size_t)take * 2u * sizeof(int16_t));
        st->pending_pos += take;
        written += take;
    }
}

static bool jbc_file_exists(void)
{
    const char *cands[] = { "guimo.jbc", "GUIMO.JBC", NULL };
    for (int i = 0; cands[i]; i++) {
        FILE *fp = fopen(cands[i], "rb");
        if (fp) {
            fclose(fp);
            return true;
        }
    }
    return false;
}

static bool resolve_path_before_chdir(const char *in_path, char *out_buf, size_t out_sz)
{
    if (!in_path || !*in_path || !out_buf || out_sz < 2)
        return false;
    if (in_path[0] == '/' || strchr(in_path, ':')) {
        snprintf(out_buf, out_sz, "%s", in_path);
        return true;
    }
    char cwd[1024];
    if (!getcwd(cwd, sizeof(cwd)))
        return false;
    int n = snprintf(out_buf, out_sz, "%s/%s", cwd, in_path);
    return n > 0 && (size_t)n < out_sz;
}

/* 32-bit ILP32 actor record matching src/g64/g64_16780.c */
typedef struct M32SmokeActor {
    uint8_t  pad0[0x54];
    uint16_t f54;
    uint8_t  pad56[0xa4 - 0x56];
    int32_t  fa4;
    uint8_t  pada8[0xaa - 0xa8];
    uint16_t faa;
    uint8_t  padac[0xf0 - 0xac];
    int32_t  ff0;
    uint8_t  padf4[0xf8 - 0xf4];
    int32_t  ff8;
    int32_t  ffc;
} M32SmokeActor;

static int run_smoke(void)
{
    GuimoHalConfig cfg = { true, 1, "Guimo M32 Smoke" };
    if (!guimo_hal_init(&cfg)) {
        fprintf(stderr, "FAIL: guimo_hal_init\n");
        return 1;
    }

    init_m32_tables(0x19970511u);

    uint8_t pal[768];
    for (int i = 0; i < 256; i++) {
        pal[i * 3 + 0] = (uint8_t)(i >> 2);
        pal[i * 3 + 1] = (uint8_t)((i * 3) >> 4);
        pal[i * 3 + 2] = (uint8_t)((255 - i) >> 2);
    }
    guimo_hal_clear_and_palette(pal);

    uint8_t backbuf[336 * GUIMO_VIEW_H];
    guimo_hal_clear_viewport_320x192(backbuf, 336);
    for (int y = 0; y < GUIMO_VIEW_H; y++) {
        for (int x = 0; x < GUIMO_VIEW_W; x++)
            backbuf[y * 336 + x] = (uint8_t)((x ^ y) & 0xFF);
    }
    guimo_hal_present_viewport_320x192(backbuf, 336);
    uint32_t crc1 = guimo_hal_frame_crc32();
    guimo_hal_present_viewport_320x192(backbuf, 336);
    uint32_t crc2 = guimo_hal_frame_crc32();
    if (crc1 == 0 || crc1 != crc2) {
        fprintf(stderr, "FAIL: non-deterministic or zero frame CRC (0x%08x vs 0x%08x)\n", crc1, crc2);
        guimo_hal_shutdown();
        return 1;
    }

    M32SmokeActor a;
    memset(&a, 0, sizeof(a));
    a.ff0 = 1;
    a.f54 = 20;
    a.ff8 = 1;
    a.ffc = 1;
    int32_t step_rc = t_16780(&a, 2);
    if (step_rc != 1 || a.ff0 != 0 || a.f54 != 10 || a.ff8 != 0 || a.ffc != 0) {
        fprintf(stderr, "FAIL: t_16780(mode=2) mismatch (rc=%d ff0=%d f54=%u ff8=%d ffc=%d)\n",
                step_rc, a.ff0, a.f54, a.ff8, a.ffc);
        guimo_hal_shutdown();
        return 1;
    }

    int32_t r0 = guimo_djgpp_rand();
    int32_t r1 = guimo_djgpp_rand();

    char tbl[11 * 16];
    memset(tbl, '0', sizeof(tbl));
    char code[16] = "1234";
    t_4c6dc(tbl, code);

    guimo_hal_delay_ms(16);
    uint64_t t1 = guimo_hal_ticks_ms();
    if (t1 != 16) {
        fprintf(stderr, "FAIL: headless clock expected 16, got %llu\n", (unsigned long long)t1);
        guimo_hal_shutdown();
        return 1;
    }

    guimo_hal_shutdown();
    printf("SMOKE PASS: frame_crc32=0x%08x actor_t16780=ok decode_t4c6dc=%s rand=(%d,%d) ticks=%llu\n",
           crc1, code, r0, r1, (unsigned long long)t1);
    return 0;
}

/* 32-bit ILP32 layout matching src/g64/g64_4550.cpp & g64_4630.cpp */
typedef struct CheckFadeStateM32 {
    void    *fh;        /* +0x000 */
    int32_t  mode;      /* +0x004 */
    uint8_t *pixels;    /* +0x008 */
    uint8_t  pal[768];  /* +0x00c */
} CheckFadeStateM32;

static int run_check_window_fade(int32_t scale)
{
    GuimoHalConfig cfg = { false, scale, "Guimo Window/Fade Check (M32)" };
    if (!guimo_hal_init(&cfg)) {
        fprintf(stderr, "FAIL: guimo_hal_init(windowed) failed\n");
        return 1;
    }

    int32_t win_w = 0;
    int32_t win_h = 0;
    bool resizable = false;
    if (!guimo_hal_get_window_info(&win_w, &win_h, &resizable)) {
        fprintf(stderr, "FAIL: guimo_hal_get_window_info failed\n");
        guimo_hal_shutdown();
        return 1;
    }

    int32_t exp_w = GUIMO_SCREEN_W * scale;
    int32_t exp_h = GUIMO_SCREEN_H * scale;
    if (win_w != exp_w || win_h != exp_h || !resizable) {
        fprintf(stderr,
                "FAIL: window check mismatch got=%dx%d resizable=%d expected=%dx%d resizable=1\n",
                win_w, win_h, resizable ? 1 : 0, exp_w, exp_h);
        guimo_hal_shutdown();
        return 1;
    }

    uint8_t fb[GUIMO_SCREEN_W * GUIMO_SCREEN_H];
    for (int y = 0; y < GUIMO_SCREEN_H; y++)
        for (int x = 0; x < GUIMO_SCREEN_W; x++)
            fb[y * GUIMO_SCREEN_W + x] = (uint8_t)((x + y) & 0xFF);
    guimo_hal_present_320x200(fb);

    CheckFadeStateM32 st;
    memset(&st, 0, sizeof(st));
    for (int i = 0; i < 256; i++) {
        st.pal[i * 3 + 0] = (uint8_t)i;
        st.pal[i * 3 + 1] = (uint8_t)(255 - i);
        st.pal[i * 3 + 2] = (uint8_t)((i * 3) & 0xFF);
    }

    uint64_t t0 = guimo_hal_ticks_ms();
    t_4630(&st, 1);
    uint64_t t1 = guimo_hal_ticks_ms();
    t_4550(&st, 1);
    uint64_t t2 = guimo_hal_ticks_ms();

    uint64_t fade_in_ms = t1 - t0;
    uint64_t fade_out_ms = t2 - t1;
    guimo_hal_shutdown();

    bool ok = (fade_in_ms >= 150 && fade_in_ms < 600 &&
               fade_out_ms >= 150 && fade_out_ms < 600);
    printf("WINDOW_FADE_%s: window=%dx%d resizable=%d fade_in_ms=%llu fade_out_ms=%llu\n",
           ok ? "PASS" : "FAIL",
           win_w, win_h, resizable ? 1 : 0,
           (unsigned long long)fade_in_ms,
           (unsigned long long)fade_out_ms);
    return ok ? 0 : 1;
}

static uint32_t read_grec_seed(const char *path)
{
    FILE *fp = fopen(path, "rb");
    if (!fp)
        return 0x19970511u;
    uint8_t hdr[16];
    uint32_t seed = 0x19970511u;
    if (fread(hdr, 1, sizeof(hdr), fp) == sizeof(hdr) && memcmp(hdr, "GREC0001", 8) == 0)
        memcpy(&seed, hdr + 12, 4);
    fclose(fp);
    return seed;
}

typedef struct M32GameArgs {
    int    argc;
    char **argv;
} M32GameArgs;

static int run_game_thread_body(void *ud)
{
    M32GameArgs *ga = (M32GameArgs *)ud;
    int rc = 0;
    guimo_m32_arm_exit_jmp(1);
    if (setjmp(*guimo_m32_exit_jmp_buf()) == 0) {
        rc = t_5d0e0((int32_t)ga->argc, ga->argv);
    } else {
        rc = guimo_m32_exit_status();
    }
    guimo_m32_arm_exit_jmp(0);
    return rc;
}

static int run_play(bool headless, int32_t scale, const char *assets_dir,
                    const char *record_path, const char *replay_path,
                    bool replay_realtime, const char *seed_str,
                    int game_argc, char **game_argv)
{
    char abs_rec[1536];
    char abs_rep[1536];
    const char *rec_resolved = NULL;
    const char *rep_resolved = NULL;

    if (record_path) {
        if (!resolve_path_before_chdir(record_path, abs_rec, sizeof(abs_rec))) {
            fprintf(stderr, "ERROR: cannot resolve --record path '%s'\n", record_path);
            return 1;
        }
        rec_resolved = abs_rec;
    }
    if (replay_path) {
        if (!resolve_path_before_chdir(replay_path, abs_rep, sizeof(abs_rep))) {
            fprintf(stderr, "ERROR: cannot resolve --replay path '%s'\n", replay_path);
            return 1;
        }
        rep_resolved = abs_rep;
    }

    if (assets_dir) {
        if (chdir(assets_dir) != 0) {
            fprintf(stderr, "ERROR: cannot change to assets directory '%s': %s\n",
                    assets_dir, strerror(errno));
            return 1;
        }
    }

    if (!jbc_file_exists()) {
        fprintf(stderr,
                "ERROR: guimo.jbc (or GUIMO.JBC) not found in %s.\n"
                "Please place your user-supplied guimo.jbc asset archive in a directory and run:\n"
                "  guimo --play --assets <dir>\n",
                assets_dir ? assets_dir : "the current directory");
        return 1;
    }

    const char *env_seed = getenv("GUIMO_SEED");
    uint32_t seed = parse_seed_value(seed_str);
    if (rep_resolved)
        seed = read_grec_seed(rep_resolved);

    int fix_seed = (rec_resolved || rep_resolved || seed_str || (env_seed && *env_seed)) ? 1 : 0;
    guimo_m32_set_fixed_seed(seed, fix_seed);
    init_m32_tables(seed);

    if (rec_resolved && !guimo_rec_start_record(rec_resolved, seed))
        return 1;
    if (rep_resolved && !guimo_rec_start_replay(rep_resolved, replay_realtime))
        return 1;

    GuimoHalConfig cfg = { headless, (headless && !guimo_hal_is_overscan()) ? 1 : scale, "Guimo" };
    if (!guimo_hal_init(&cfg)) {
        fprintf(stderr, "ERROR: guimo_hal_init failed\n");
        guimo_rec_stop();
        return 1;
    }

    PlayAudioState audio_state;
    memset(&audio_state, 0, sizeof(audio_state));
    if (!guimo_hal_audio_init(22050)) {
        fprintf(stderr, "WARNING: guimo_hal_audio_init(22050) failed; continuing without audio\n");
    } else {
        guimo_hal_audio_set_callback(play_audio_cb, &audio_state);
    }

    g_732a4 = game_argv;
    g_732a8 = (int32_t)game_argc;

    guimo_install_diag_handlers();

    M32GameArgs ga = { game_argc, game_argv };
    guimo_hal_set_quit_unwind(g_693c4);
    int rc = guimo_hal_run_decoupled(run_game_thread_body, &ga);
    guimo_hal_set_quit_unwind(NULL);

    uint32_t fc = 0, cm = 0, rm = 0;
    bool was_replaying = guimo_rec_is_replaying();
    if (was_replaying)
        guimo_rec_get_stats(&fc, &cm, &rm);
    guimo_rec_stop();

    guimo_hal_audio_set_callback(NULL, NULL);
    guimo_hal_shutdown();
    if (was_replaying && (cm != 0 || rm != 0))
        return 2;
    return rc;
}

static void print_usage(const char *prog)
{
    printf("Usage: %s [options]\n"
           "  --smoke              Run deterministic headless self-test\n"
           "  --play               Launch full game via t_5d0e0 (requires guimo.jbc)\n"
           "  --assets <dir>       Directory containing guimo.jbc for --play\n"
           "  --record <file>      Record deterministic playtest (RNG + timing + keys + frame CRCs)\n"
           "  --replay <file>      Replay a recorded .grec file frame-by-frame with CRC/RNG verification\n"
           "  --replay-realtime    Pace windowed --replay at real-time speed\n"
           "  --seed <val|time>    RNG seed for --record/run (default: current time or GUIMO_SEED)\n"
           "  --scale <1..6>       Windowed scale factor (default: 1 -> 320x200)\n"
           "  --smooth             Smooth 1:1 monitor-locked VSync with fixed-timestep render interpolation\n"
           "  --speed <0.25..4.0>  Gameplay speed multiplier (default: 1.0; interpolated 1:1 under VSync)\n"
           "  --overscan           Start fullscreen and render map tiles/actors beyond 320x192 at --scale\n"
           "  --hi-res             Use high-resolution true-color replacement assets (from assets/hires)\n"
           "  --hi-res-dir <dir>   Custom directory for --hi-res replacement assets (implies --hi-res)\n"
           "  --no-vsync           Disable hardware VSync (present immediately on game frame publish / VRR)\n"
           "  --fps-overlay        Show live presenter/game FPS, frame time, and cadence overlay\n"
           "  --invincible         Player takes no damage from enemies/projectiles/hazards (testing mode)\n"
           "  --weapons            Start with all weapons and infinite ammo (testing mode)\n"
           "  --instant-clear      Immediately trigger Stage Clear after entering a stage (testing mode)\n"
           "  --check-window-fade  Open SDL2 window, verify size/resizability and fade timing\n"
           "  --headless           Run without SDL2 window/audio\n"
           "  -h, --help           Show this help\n"
           "\n"
           "Hotkeys:\n"
           "  Alt+Enter            Cycle display mode:\n"
           "                         1) Fullscreen (keep windowed scale, centered)\n"
           "                         2) Fullscreen (largest pixel-perfect integer scale)\n"
           "                         3) Fullscreen (non-pixel-perfect aspect-fit scale)\n"
           "                         4) Return to windowed mode\n",
           prog ? prog : "guimo");
}

#ifdef __vita__
#define main guimo_main     /* called from vita/vita_main.c */
#endif
int main(int argc, char **argv)
{
    bool        smoke      = false;
    bool        play       = false;
    bool        check_win  = false;
    bool        headless   = false;
    bool        smooth     = false;
    bool        overscan   = false;
    bool        hires      = false;
    const char *hires_dir  = NULL;
    bool        no_vsync   = false;
    bool        fps_overlay = false;
    bool        invincible = false;
    bool        weapons    = false;
    bool        instant_clear = false;
    bool        speed_set  = false;
    double      speed      = 1.0;
    int32_t     scale      = 1;
    const char *assets_dir = NULL;
    const char *record_path = NULL;
    const char *replay_path = NULL;
    const char *seed_str = NULL;
    bool        replay_realtime = false;

    char **game_argv = (char **)calloc((size_t)argc + 1u, sizeof(char *));
    if (!game_argv)
        return 1;
    int game_argc = 0;
    game_argv[game_argc++] = (argc > 0 && argv[0]) ? argv[0] : (char *)"guimo";

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--smoke") == 0) {
            smoke = true;
        } else if (strcmp(argv[i], "--play") == 0) {
            play = true;
        } else if (strcmp(argv[i], "--check-window-fade") == 0) {
            check_win = true;
        } else if (strcmp(argv[i], "--headless") == 0) {
            headless = true;
        } else if (strcmp(argv[i], "--smooth") == 0) {
            smooth = true;
        } else if (strcmp(argv[i], "--speed") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "ERROR: --speed requires a multiplier argument (0.25..4.0)\n");
                free(game_argv);
                return 1;
            }
            char *end = NULL;
            double val = strtod(argv[++i], &end);
            if (!end || *end != '\0' || !(val >= 0.25 && val <= 4.0)) {
                fprintf(stderr, "ERROR: invalid --speed value '%s' (expected 0.25..4.0)\n", argv[i]);
                free(game_argv);
                return 1;
            }
            speed = val;
            speed_set = true;
        } else if (strcmp(argv[i], "--overscan") == 0) {
            overscan = true;
        } else if (strcmp(argv[i], "--hi-res") == 0) {
            hires = true;
        } else if (strcmp(argv[i], "--hi-res-dir") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "ERROR: --hi-res-dir requires a directory path\n");
                free(game_argv);
                return 1;
            }
            hires = true;
            hires_dir = argv[++i];
        } else if (strcmp(argv[i], "--no-vsync") == 0) {
            no_vsync = true;
        } else if (strcmp(argv[i], "--fps-overlay") == 0) {
            fps_overlay = true;
        } else if (strcmp(argv[i], "--invincible") == 0) {
            invincible = true;
        } else if (strcmp(argv[i], "--weapons") == 0) {
            weapons = true;
        } else if (strcmp(argv[i], "--instant-clear") == 0) {
            instant_clear = true;
        } else if (strcmp(argv[i], "--replay-realtime") == 0) {
            replay_realtime = true;
        } else if (strcmp(argv[i], "--record") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "ERROR: --record requires a file path\n");
                free(game_argv);
                return 1;
            }
            record_path = argv[++i];
            play = true;
        } else if (strcmp(argv[i], "--replay") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "ERROR: --replay requires a file path\n");
                free(game_argv);
                return 1;
            }
            replay_path = argv[++i];
            play = true;
        } else if (strcmp(argv[i], "--seed") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "ERROR: --seed requires a value\n");
                free(game_argv);
                return 1;
            }
            seed_str = argv[++i];
        } else if (strcmp(argv[i], "--scale") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "ERROR: --scale requires an integer argument (1..6)\n");
                free(game_argv);
                return 1;
            }
            char *end = NULL;
            long val = strtol(argv[++i], &end, 10);
            if (!end || *end != '\0' || val < 1 || val > 6) {
                fprintf(stderr, "ERROR: invalid --scale value '%s' (expected 1..6)\n", argv[i]);
                free(game_argv);
                return 1;
            }
            scale = (int32_t)val;
        } else if (strcmp(argv[i], "--assets") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "ERROR: --assets requires a directory path\n");
                free(game_argv);
                return 1;
            }
            assets_dir = argv[++i];
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            free(game_argv);
            return 0;
        } else {
            game_argv[game_argc++] = argv[i];
        }
    }

    guimo_hal_set_smooth(smooth && !headless);
    if (speed_set && !headless)
        guimo_hal_set_speed(speed);
    guimo_hal_set_overscan(overscan);
    if (hires && !headless) {
        char abs_hires[1536] = {0};
        char abs_fallback[1536] = {0};
        if (hires_dir) {
            resolve_path_before_chdir(hires_dir, abs_hires, sizeof(abs_hires));
        } else {
            if (resolve_path_before_chdir("assets/hires", abs_hires, sizeof(abs_hires)) &&
                access(abs_hires, F_OK) == 0) {
                /* found ./assets/hires */
            } else {
                abs_hires[0] = '\0';
                char exe_path[1024];
#ifdef __vita__
                ssize_t n = 0;
#else
                ssize_t n = readlink("/proc/self/exe", exe_path, sizeof(exe_path) - 1);
#endif
                if (n > 0) {
                    exe_path[n] = '\0';
                    char *sl = strrchr(exe_path, '/');
                    if (sl) {
                        *sl = '\0';
                        snprintf(abs_hires, sizeof(abs_hires), "%s/../../assets/hires", exe_path);
                        if (access(abs_hires, F_OK) != 0)
                            abs_hires[0] = '\0';
                    }
                }
            }
        }
        if (assets_dir) {
            char abs_assets[1400];
            if (resolve_path_before_chdir(assets_dir, abs_assets, sizeof(abs_assets)))
                snprintf(abs_fallback, sizeof(abs_fallback), "%s/hires", abs_assets);
        }
        guimo_hal_set_hires(true, abs_hires[0] ? abs_hires : abs_fallback);
        if (abs_hires[0] && abs_fallback[0])
            guimo_hal_set_hires_fallback_dir(abs_fallback);
    } else {
        guimo_hal_set_hires(false, NULL);
    }
    guimo_hal_set_no_vsync(no_vsync);
    guimo_hal_set_fps_overlay(fps_overlay && !headless);
    guimo_hal_set_invincible(invincible);
    guimo_hal_set_weapons(weapons);
    guimo_hal_set_instant_clear(instant_clear);

    int ret = 0;
    if (check_win) {
        ret = run_check_window_fade(scale);
    } else if (smoke) {
        ret = run_smoke();
    } else if (record_path && replay_path) {
        fprintf(stderr, "ERROR: --record and --replay cannot be combined\n");
        ret = 1;
    } else if (play) {
        ret = run_play(headless, scale, assets_dir, record_path, replay_path,
                       replay_realtime, seed_str, game_argc, game_argv);
    } else {
        GuimoHalConfig cfg = { headless, headless ? 1 : scale, "Guimo (Linux M32 Port)" };
        if (!guimo_hal_init(&cfg)) {
            free(game_argv);
            return 1;
        }
        printf("guimo-5th-port (m32) initialized (%s). Run with --smoke or --play.\n",
               headless ? "headless" : "SDL2");
        guimo_hal_shutdown();
    }

    free(game_argv);
    return ret;
}
