/*
 * m32/data/data_bss_seg.c -- Exact 32-bit ILP32 contiguous .data and .bss layout
 * matching 1997 DJGPP guimo.exe (0x73200..0x86c00 and 0x86c00..0x8b400).
 */
#include <errno.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(__SIZEOF_POINTER__) && __SIZEOF_POINTER__ != 4
#error "m32/data/data_bss_seg.c requires 32-bit ILP32 (-m32)"
#endif

struct __attribute__((packed, aligned(16))) GuimoDataSeg {
    uint8_t  crt0_pad[0x0009c];     /* 0x73200..0x7329c */
    int32_t  v_7329c;               /* 0x7329c */
    int16_t  v_732a0;               /* 0x732a0 */
    uint8_t  pad_732a2[2];          /* 0x732a2 */
    char   **v_732a4;               /* 0x732a4 (4B ILP32) */
    int32_t  v_732a8;               /* 0x732a8 */
    double   v_732ac[360];          /* 0x732ac..0x73dec (sin table) */
    double   v_73dec[360];          /* 0x73dec..0x7492c (cos table) */
    uint8_t  v_7492c[0x00800];      /* 0x7492c..0x7512c (8 x 256B string slots) */
    int32_t  v_7512c[16384];        /* 0x7512c..0x8512c (RNG table; 0x850b4 inside) */
    int32_t  v_8512c;               /* 0x8512c (RNG cursor) */
    int32_t  v_85130;               /* 0x85130 */
    uint8_t  v_85134[128];          /* 0x85134..0x851b4 (keyboard scancode make) */
    uint8_t  v_851b4[128];          /* 0x851b4..0x85234 (keyboard scancode ext) */
    uint8_t  v_85234[0x00024];      /* 0x85234..0x85258 */
    int32_t  v_85258[8];            /* 0x85258..0x85278 (DMA page registers) */
    int32_t  v_85278;               /* 0x85278 */
    int16_t  v_8527c[7];            /* 0x8527c..0x8528a (SB base ports) */
    uint8_t  v_8528a[0x001de];      /* 0x8528a..0x85468 */
    int32_t  v_85468[328];          /* 0x85468..0x85988 (ProTracker + 32B sine at 0x85908) */
    uint8_t  v_85988[0x00048];      /* 0x85988..0x859d0 */
    uint32_t v_859d0[3];            /* 0x859d0..0x859dc (timer float constants) */
    uint8_t  v_859dc[0x00078];      /* 0x859dc..0x85a54 */
    int32_t  v_85a54[2];            /* 0x85a54..0x85a5c */
    uint8_t  v_85a5c[8];            /* 0x85a5c..0x85a64 */
    int32_t  v_85a64[2];            /* 0x85a64..0x85a6c */
    uint8_t  v_85a6c[0x00184];      /* 0x85a6c..0x85bf0 */
    uint8_t  v_85bf0[260];          /* 0x85bf0..0x85cf4 (DJGPP ct_upper; g_85bf1 = +1) */
    uint8_t  tail_85cf4[0x00f0c];   /* 0x85cf4..0x86c00 */
};

_Static_assert(offsetof(struct GuimoDataSeg, v_732ac) == 0x732ac - 0x73200, "g_732ac offset");
_Static_assert(offsetof(struct GuimoDataSeg, v_73dec) == 0x73dec - 0x73200, "g_73dec offset");
_Static_assert(offsetof(struct GuimoDataSeg, v_7512c) == 0x7512c - 0x73200, "g_7512c offset");
_Static_assert(offsetof(struct GuimoDataSeg, v_8512c) == 0x8512c - 0x73200, "g_8512c offset");
_Static_assert(offsetof(struct GuimoDataSeg, v_85134) == 0x85134 - 0x73200, "g_85134 offset");
_Static_assert(offsetof(struct GuimoDataSeg, v_851b4) == 0x851b4 - 0x73200, "g_851b4 offset");
_Static_assert(offsetof(struct GuimoDataSeg, v_85258) == 0x85258 - 0x73200, "g_85258 offset");
_Static_assert(offsetof(struct GuimoDataSeg, v_8527c) == 0x8527c - 0x73200, "g_8527c offset");
_Static_assert(offsetof(struct GuimoDataSeg, v_85468) == 0x85468 - 0x73200, "g_85468 offset");
_Static_assert(offsetof(struct GuimoDataSeg, v_859d0) == 0x859d0 - 0x73200, "g_859d0 offset");
_Static_assert(offsetof(struct GuimoDataSeg, v_85a54) == 0x85a54 - 0x73200, "g_85a54 offset");
_Static_assert(offsetof(struct GuimoDataSeg, v_85a64) == 0x85a64 - 0x73200, "g_85a64 offset");
_Static_assert(offsetof(struct GuimoDataSeg, v_85bf0) == 0x85bf0 - 0x73200, "g_85bf0 offset");
_Static_assert(sizeof(struct GuimoDataSeg) == 0x13a00, "GuimoDataSeg size == 0x13a00");

struct GuimoDataSeg guimo_data_seg = {
    .v_85258 = { 135, 131, 129, 130, -1, 139, 137, 138 },
    .v_8527c = { 544, 576, 528, 560, 592, 608, 640 },
    .v_85468 = {
        907, 900, 894, 887, 881, 875, 868, 862,
        856, 850, 844, 838, 832, 826, 820, 814,
        808, 802, 796, 791, 785, 779, 774, 768,
        762, 757, 752, 746, 741, 736, 730, 725,
        720, 715, 709, 704, 699, 694, 689, 684,
        678, 675, 670, 665, 660, 655, 651, 646,
        640, 636, 632, 628, 623, 619, 614, 610,
        604, 601, 597, 592, 588, 584, 580, 575,
        570, 567, 563, 559, 555, 551, 547, 543,
        538, 535, 532, 528, 524, 520, 516, 513,
        508, 505, 502, 498, 494, 491, 487, 484,
        480, 477, 474, 470, 467, 463, 460, 457,
        453, 450, 447, 444, 441, 437, 434, 431,
        428, 425, 422, 419, 416, 413, 410, 407,
        404, 401, 398, 395, 392, 390, 387, 384,
        381, 379, 376, 373, 370, 368, 365, 363,
        360, 357, 355, 352, 350, 347, 345, 342,
        339, 337, 335, 332, 330, 328, 325, 323,
        320, 318, 316, 314, 312, 309, 307, 305,
        302, 300, 298, 296, 294, 292, 290, 288,
        285, 284, 282, 280, 278, 276, 274, 272,
        269, 268, 266, 264, 262, 260, 258, 256,
        254, 253, 251, 249, 247, 245, 244, 242,
        240, 238, 237, 235, 233, 232, 230, 228,
        226, 225, 223, 222, 220, 219, 217, 216,
        214, 212, 211, 209, 208, 206, 205, 203,
        202, 200, 199, 198, 196, 195, 193, 192,
        190, 189, 188, 187, 185, 184, 183, 181,
        180, 179, 177, 176, 175, 174, 172, 171,
        170, 169, 167, 166, 165, 164, 163, 161,
        160, 159, 158, 157, 156, 155, 154, 152,
        151, 150, 149, 148, 147, 146, 145, 144,
        143, 142, 141, 140, 139, 138, 137, 136,
        135, 134, 133, 132, 131, 130, 129, 128,
        127, 126, 125, 125, 123, 123, 122, 121,
        120, 119, 118, 118, 117, 116, 115, 114,
        113, 113, 112, 111, 110, 109, 109, 108,
          0,  24,  49,  74,  97, 120, 141, 161,
        180, 197, 212, 224, 235, 244, 250, 253,
        255, 253, 250, 244, 235, 224, 212, 197,
        180, 161, 141, 120,  97,  74,  49,  24,
    },
    .v_859d0 = { 0x3c95266du, 0x425bb2d9u, 0x4191a772u },
    .v_85a54 = { -1, -1 },
    .v_85a64 = { -1, -1 },
    .v_85bf0 = {
        0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e,
        0x0f, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e,
        0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e,
        0x2f, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e,
        0x3f, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e,
        0x4f, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x5b, 0x5c, 0x5d, 0x5e,
        0x5f, 0x60, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e,
        0x4f, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x7b, 0x7c, 0x7d, 0x7e,
        0x7f, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x8b, 0x8c, 0x8d, 0x8e,
        0x8f, 0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0x9b, 0x9c, 0x9d, 0x9e,
        0x9f, 0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae,
        0xaf, 0xb0, 0xb1, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xbb, 0xbc, 0xbd, 0xbe,
        0xbf, 0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xcb, 0xcc, 0xcd, 0xce,
        0xcf, 0xd0, 0xd1, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xdb, 0xdc, 0xdd, 0xde,
        0xdf, 0xe0, 0xe1, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xeb, 0xec, 0xed, 0xee,
        0xef, 0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe,
        0xff, 0x00, 0x00, 0x00,
    },
};

__attribute__((aligned(16))) uint8_t guimo_bss_seg[0x4800]; /* 0x86c00..0x8b400 */

/* Deterministic pre-main init of trig & RNG tables (matches t_5d0e0 / DJGPP LCG). */
static uint32_t m32_parse_seed_env(void)
{
    const uint32_t default_seed = 0x19970511u;
    const char *env = getenv("GUIMO_SEED");
    if (!env || env[0] == '\0')
        return default_seed;
    if (strcmp(env, "time") == 0)
        return (uint32_t)time(NULL);
    errno = 0;
    char *end = NULL;
    unsigned long val = strtoul(env, &end, 0);
    if (errno == 0 && end != env && *end == '\0')
        return (uint32_t)val;
    return default_seed;
}

__attribute__((constructor))
static void guimo_m32_init_data_tables(void)
{
    const double deg2rad = 0.0174532925;
    uint64_t rng = (uint64_t)m32_parse_seed_env();
    for (int i = 0; i < 16384; i++) {
        rng = rng * 0x5deece66dULL + 0xbULL;
        int32_t r = (int32_t)((rng >> 16) & 0x7fffffffULL);
        guimo_data_seg.v_7512c[i] = r % 0xfffffff;
    }
    guimo_data_seg.v_8512c = 0;
    for (int i = 0; i < 360; i++) {
        double rad = (double)i * deg2rad;
        guimo_data_seg.v_732ac[i] = sin(rad);
        guimo_data_seg.v_73dec[i] = cos(rad);
    }
}

__asm__(
    ".globl g_7329c\n.set g_7329c, guimo_data_seg + 0x9c\n.type g_7329c, %object\n"
    ".globl g_732a0\n.set g_732a0, guimo_data_seg + 0xa0\n.type g_732a0, %object\n"
    ".globl g_732a4\n.set g_732a4, guimo_data_seg + 0xa4\n.type g_732a4, %object\n"
    ".globl g_732a8\n.set g_732a8, guimo_data_seg + 0xa8\n.type g_732a8, %object\n"
    ".globl g_732ac\n.set g_732ac, guimo_data_seg + 0xac\n.type g_732ac, %object\n"
    ".globl g_73dec\n.set g_73dec, guimo_data_seg + 0xbec\n.type g_73dec, %object\n"
    ".globl g_7492c\n.set g_7492c, guimo_data_seg + 0x172c\n.type g_7492c, %object\n"
    ".globl g_74930\n.set g_74930, guimo_data_seg + 0x1730\n.type g_74930, %object\n"
    ".globl g_74934\n.set g_74934, guimo_data_seg + 0x1734\n.type g_74934, %object\n"
    ".globl g_74a2c\n.set g_74a2c, guimo_data_seg + 0x182c\n.type g_74a2c, %object\n"
    ".globl g_74a30\n.set g_74a30, guimo_data_seg + 0x1830\n.type g_74a30, %object\n"
    ".globl g_74a34\n.set g_74a34, guimo_data_seg + 0x1834\n.type g_74a34, %object\n"
    ".globl g_74b2c\n.set g_74b2c, guimo_data_seg + 0x192c\n.type g_74b2c, %object\n"
    ".globl g_74b30\n.set g_74b30, guimo_data_seg + 0x1930\n.type g_74b30, %object\n"
    ".globl g_74b34\n.set g_74b34, guimo_data_seg + 0x1934\n.type g_74b34, %object\n"
    ".globl g_74c2c\n.set g_74c2c, guimo_data_seg + 0x1a2c\n.type g_74c2c, %object\n"
    ".globl g_74c30\n.set g_74c30, guimo_data_seg + 0x1a30\n.type g_74c30, %object\n"
    ".globl g_74c34\n.set g_74c34, guimo_data_seg + 0x1a34\n.type g_74c34, %object\n"
    ".globl g_74c38\n.set g_74c38, guimo_data_seg + 0x1a38\n.type g_74c38, %object\n"
    ".globl g_74d2c\n.set g_74d2c, guimo_data_seg + 0x1b2c\n.type g_74d2c, %object\n"
    ".globl g_74d30\n.set g_74d30, guimo_data_seg + 0x1b30\n.type g_74d30, %object\n"
    ".globl g_74d34\n.set g_74d34, guimo_data_seg + 0x1b34\n.type g_74d34, %object\n"
    ".globl g_74e2c\n.set g_74e2c, guimo_data_seg + 0x1c2c\n.type g_74e2c, %object\n"
    ".globl g_74e30\n.set g_74e30, guimo_data_seg + 0x1c30\n.type g_74e30, %object\n"
    ".globl g_74e34\n.set g_74e34, guimo_data_seg + 0x1c34\n.type g_74e34, %object\n"
    ".globl g_74e36\n.set g_74e36, guimo_data_seg + 0x1c36\n.type g_74e36, %object\n"
    ".globl g_74f2c\n.set g_74f2c, guimo_data_seg + 0x1d2c\n.type g_74f2c, %object\n"
    ".globl g_74f30\n.set g_74f30, guimo_data_seg + 0x1d30\n.type g_74f30, %object\n"
    ".globl g_74f34\n.set g_74f34, guimo_data_seg + 0x1d34\n.type g_74f34, %object\n"
    ".globl g_74f36\n.set g_74f36, guimo_data_seg + 0x1d36\n.type g_74f36, %object\n"
    ".globl g_7502c\n.set g_7502c, guimo_data_seg + 0x1e2c\n.type g_7502c, %object\n"
    ".globl g_75030\n.set g_75030, guimo_data_seg + 0x1e30\n.type g_75030, %object\n"
    ".globl g_75034\n.set g_75034, guimo_data_seg + 0x1e34\n.type g_75034, %object\n"
    ".globl g_75038\n.set g_75038, guimo_data_seg + 0x1e38\n.type g_75038, %object\n"
    ".globl g_7512c\n.set g_7512c, guimo_data_seg + 0x1f2c\n.type g_7512c, %object\n"
    ".globl g_850b4\n.set g_850b4, guimo_data_seg + 0x11eb4\n.type g_850b4, %object\n"
    ".globl g_8512c\n.set g_8512c, guimo_data_seg + 0x11f2c\n.type g_8512c, %object\n"
    ".globl g_85130\n.set g_85130, guimo_data_seg + 0x11f30\n.type g_85130, %object\n"
    ".globl g_85134\n.set g_85134, guimo_data_seg + 0x11f34\n.type g_85134, %object\n"
    ".globl g_85135\n.set g_85135, guimo_data_seg + 0x11f35\n.type g_85135, %object\n"
    ".globl g_85136\n.set g_85136, guimo_data_seg + 0x11f36\n.type g_85136, %object\n"
    ".globl g_85137\n.set g_85137, guimo_data_seg + 0x11f37\n.type g_85137, %object\n"
    ".globl g_85138\n.set g_85138, guimo_data_seg + 0x11f38\n.type g_85138, %object\n"
    ".globl g_85139\n.set g_85139, guimo_data_seg + 0x11f39\n.type g_85139, %object\n"
    ".globl g_8513a\n.set g_8513a, guimo_data_seg + 0x11f3a\n.type g_8513a, %object\n"
    ".globl g_8513b\n.set g_8513b, guimo_data_seg + 0x11f3b\n.type g_8513b, %object\n"
    ".globl g_8513c\n.set g_8513c, guimo_data_seg + 0x11f3c\n.type g_8513c, %object\n"
    ".globl g_8513d\n.set g_8513d, guimo_data_seg + 0x11f3d\n.type g_8513d, %object\n"
    ".globl g_8513e\n.set g_8513e, guimo_data_seg + 0x11f3e\n.type g_8513e, %object\n"
    ".globl g_85143\n.set g_85143, guimo_data_seg + 0x11f43\n.type g_85143, %object\n"
    ".globl g_85146\n.set g_85146, guimo_data_seg + 0x11f46\n.type g_85146, %object\n"
    ".globl g_85149\n.set g_85149, guimo_data_seg + 0x11f49\n.type g_85149, %object\n"
    ".globl g_8514d\n.set g_8514d, guimo_data_seg + 0x11f4d\n.type g_8514d, %object\n"
    ".globl g_85150\n.set g_85150, guimo_data_seg + 0x11f50\n.type g_85150, %object\n"
    ".globl g_85151\n.set g_85151, guimo_data_seg + 0x11f51\n.type g_85151, %object\n"
    ".globl g_85153\n.set g_85153, guimo_data_seg + 0x11f53\n.type g_85153, %object\n"
    ".globl g_8515e\n.set g_8515e, guimo_data_seg + 0x11f5e\n.type g_8515e, %object\n"
    ".globl g_85165\n.set g_85165, guimo_data_seg + 0x11f65\n.type g_85165, %object\n"
    ".globl g_8516a\n.set g_8516a, guimo_data_seg + 0x11f6a\n.type g_8516a, %object\n"
    ".globl g_8516c\n.set g_8516c, guimo_data_seg + 0x11f6c\n.type g_8516c, %object\n"
    ".globl g_8516d\n.set g_8516d, guimo_data_seg + 0x11f6d\n.type g_8516d, %object\n"
    ".globl g_8516f\n.set g_8516f, guimo_data_seg + 0x11f6f\n.type g_8516f, %object\n"
    ".globl g_8517c\n.set g_8517c, guimo_data_seg + 0x11f7c\n.type g_8517c, %object\n"
    ".globl g_8517f\n.set g_8517f, guimo_data_seg + 0x11f7f\n.type g_8517f, %object\n"
    ".globl g_85180\n.set g_85180, guimo_data_seg + 0x11f80\n.type g_85180, %object\n"
    ".globl g_85181\n.set g_85181, guimo_data_seg + 0x11f81\n.type g_85181, %object\n"
    ".globl g_85184\n.set g_85184, guimo_data_seg + 0x11f84\n.type g_85184, %object\n"
    ".globl g_8518c\n.set g_8518c, guimo_data_seg + 0x11f8c\n.type g_8518c, %object\n"
    ".globl g_851b4\n.set g_851b4, guimo_data_seg + 0x11fb4\n.type g_851b4, %object\n"
    ".globl g_851d1\n.set g_851d1, guimo_data_seg + 0x11fd1\n.type g_851d1, %object\n"
    ".globl g_851ec\n.set g_851ec, guimo_data_seg + 0x11fec\n.type g_851ec, %object\n"
    ".globl g_851fc\n.set g_851fc, guimo_data_seg + 0x11ffc\n.type g_851fc, %object\n"
    ".globl g_851ff\n.set g_851ff, guimo_data_seg + 0x11fff\n.type g_851ff, %object\n"
    ".globl g_85201\n.set g_85201, guimo_data_seg + 0x12001\n.type g_85201, %object\n"
    ".globl g_85204\n.set g_85204, guimo_data_seg + 0x12004\n.type g_85204, %object\n"
    ".globl g_85233\n.set g_85233, guimo_data_seg + 0x12033\n.type g_85233, %object\n"
    ".globl g_85234\n.set g_85234, guimo_data_seg + 0x12034\n.type g_85234, %object\n"
    ".globl g_85238\n.set g_85238, guimo_data_seg + 0x12038\n.type g_85238, %object\n"
    ".globl g_85248\n.set g_85248, guimo_data_seg + 0x12048\n.type g_85248, %object\n"
    ".globl g_8524c\n.set g_8524c, guimo_data_seg + 0x1204c\n.type g_8524c, %object\n"
    ".globl g_85250\n.set g_85250, guimo_data_seg + 0x12050\n.type g_85250, %object\n"
    ".globl g_85258\n.set g_85258, guimo_data_seg + 0x12058\n.type g_85258, %object\n"
    ".globl g_85278\n.set g_85278, guimo_data_seg + 0x12078\n.type g_85278, %object\n"
    ".globl g_8527c\n.set g_8527c, guimo_data_seg + 0x1207c\n.type g_8527c, %object\n"
    ".globl g_8528a\n.set g_8528a, guimo_data_seg + 0x1208a\n.type g_8528a, %object\n"
    ".globl g_8528c\n.set g_8528c, guimo_data_seg + 0x1208c\n.type g_8528c, %object\n"
    ".globl g_8528e\n.set g_8528e, guimo_data_seg + 0x1208e\n.type g_8528e, %object\n"
    ".globl g_85290\n.set g_85290, guimo_data_seg + 0x12090\n.type g_85290, %object\n"
    ".globl g_85292\n.set g_85292, guimo_data_seg + 0x12092\n.type g_85292, %object\n"
    ".globl g_85294\n.set g_85294, guimo_data_seg + 0x12094\n.type g_85294, %object\n"
    ".globl g_85298\n.set g_85298, guimo_data_seg + 0x12098\n.type g_85298, %object\n"
    ".globl g_8529c\n.set g_8529c, guimo_data_seg + 0x1209c\n.type g_8529c, %object\n"
    ".globl g_852a0\n.set g_852a0, guimo_data_seg + 0x120a0\n.type g_852a0, %object\n"
    ".globl g_852f0\n.set g_852f0, guimo_data_seg + 0x120f0\n.type g_852f0, %object\n"
    ".globl g_852f4\n.set g_852f4, guimo_data_seg + 0x120f4\n.type g_852f4, %object\n"
    ".globl g_852f8\n.set g_852f8, guimo_data_seg + 0x120f8\n.type g_852f8, %object\n"
    ".globl g_85300\n.set g_85300, guimo_data_seg + 0x12100\n.type g_85300, %object\n"
    ".globl g_85308\n.set g_85308, guimo_data_seg + 0x12108\n.type g_85308, %object\n"
    ".globl g_8530c\n.set g_8530c, guimo_data_seg + 0x1210c\n.type g_8530c, %object\n"
    ".globl g_85310\n.set g_85310, guimo_data_seg + 0x12110\n.type g_85310, %object\n"
    ".globl g_85350\n.set g_85350, guimo_data_seg + 0x12150\n.type g_85350, %object\n"
    ".globl g_85354\n.set g_85354, guimo_data_seg + 0x12154\n.type g_85354, %object\n"
    ".globl g_85358\n.set g_85358, guimo_data_seg + 0x12158\n.type g_85358, %object\n"
    ".globl g_8535c\n.set g_8535c, guimo_data_seg + 0x1215c\n.type g_8535c, %object\n"
    ".globl g_8539c\n.set g_8539c, guimo_data_seg + 0x1219c\n.type g_8539c, %object\n"
    ".globl g_853a0\n.set g_853a0, guimo_data_seg + 0x121a0\n.type g_853a0, %object\n"
    ".globl g_85460\n.set g_85460, guimo_data_seg + 0x12260\n.type g_85460, %object\n"
    ".globl g_85464\n.set g_85464, guimo_data_seg + 0x12264\n.type g_85464, %object\n"
    ".globl g_85468\n.set g_85468, guimo_data_seg + 0x12268\n.type g_85468, %object\n"
    ".globl g_85908\n.set g_85908, guimo_data_seg + 0x12708\n.type g_85908, %object\n"
    ".globl g_85988\n.set g_85988, guimo_data_seg + 0x12788\n.type g_85988, %object\n"
    ".globl g_859c8\n.set g_859c8, guimo_data_seg + 0x127c8\n.type g_859c8, %object\n"
    ".globl g_859cc\n.set g_859cc, guimo_data_seg + 0x127cc\n.type g_859cc, %object\n"
    ".globl g_859d0\n.set g_859d0, guimo_data_seg + 0x127d0\n.type g_859d0, %object\n"
    ".globl g_859d4\n.set g_859d4, guimo_data_seg + 0x127d4\n.type g_859d4, %object\n"
    ".globl g_859d8\n.set g_859d8, guimo_data_seg + 0x127d8\n.type g_859d8, %object\n"
    ".globl g_859dc\n.set g_859dc, guimo_data_seg + 0x127dc\n.type g_859dc, %object\n"
    ".globl g_859dd\n.set g_859dd, guimo_data_seg + 0x127dd\n.type g_859dd, %object\n"
    ".globl g_859e0\n.set g_859e0, guimo_data_seg + 0x127e0\n.type g_859e0, %object\n"
    ".globl g_859e4\n.set g_859e4, guimo_data_seg + 0x127e4\n.type g_859e4, %object\n"
    ".globl g_859e8\n.set g_859e8, guimo_data_seg + 0x127e8\n.type g_859e8, %object\n"
    ".globl g_859ec\n.set g_859ec, guimo_data_seg + 0x127ec\n.type g_859ec, %object\n"
    ".globl g_85a4c\n.set g_85a4c, guimo_data_seg + 0x1284c\n.type g_85a4c, %object\n"
    ".globl g_85a50\n.set g_85a50, guimo_data_seg + 0x12850\n.type g_85a50, %object\n"
    ".globl g_85a54\n.set g_85a54, guimo_data_seg + 0x12854\n.type g_85a54, %object\n"
    ".globl g_85a58\n.set g_85a58, guimo_data_seg + 0x12858\n.type g_85a58, %object\n"
    ".globl g_85a5c\n.set g_85a5c, guimo_data_seg + 0x1285c\n.type g_85a5c, %object\n"
    ".globl g_85a60\n.set g_85a60, guimo_data_seg + 0x12860\n.type g_85a60, %object\n"
    ".globl g_85a64\n.set g_85a64, guimo_data_seg + 0x12864\n.type g_85a64, %object\n"
    ".globl g_85a68\n.set g_85a68, guimo_data_seg + 0x12868\n.type g_85a68, %object\n"
    ".globl g_85a6c\n.set g_85a6c, guimo_data_seg + 0x1286c\n.type g_85a6c, %object\n"
    ".globl g_85a70\n.set g_85a70, guimo_data_seg + 0x12870\n.type g_85a70, %object\n"
    ".globl g_85a74\n.set g_85a74, guimo_data_seg + 0x12874\n.type g_85a74, %object\n"
    ".globl g_85a78\n.set g_85a78, guimo_data_seg + 0x12878\n.type g_85a78, %object\n"
    ".globl g_85a7c\n.set g_85a7c, guimo_data_seg + 0x1287c\n.type g_85a7c, %object\n"
    ".globl g_85a80\n.set g_85a80, guimo_data_seg + 0x12880\n.type g_85a80, %object\n"
    ".globl g_85a94\n.set g_85a94, guimo_data_seg + 0x12894\n.type g_85a94, %object\n"
    ".globl g_85a98\n.set g_85a98, guimo_data_seg + 0x12898\n.type g_85a98, %object\n"
    ".globl g_85a9c\n.set g_85a9c, guimo_data_seg + 0x1289c\n.type g_85a9c, %object\n"
    ".globl g_85aa0\n.set g_85aa0, guimo_data_seg + 0x128a0\n.type g_85aa0, %object\n"
    ".globl g_85aa4\n.set g_85aa4, guimo_data_seg + 0x128a4\n.type g_85aa4, %object\n"
    ".globl g_85aa8\n.set g_85aa8, guimo_data_seg + 0x128a8\n.type g_85aa8, %object\n"
    ".globl g_85abc\n.set g_85abc, guimo_data_seg + 0x128bc\n.type g_85abc, %object\n"
    ".globl g_85ac0\n.set g_85ac0, guimo_data_seg + 0x128c0\n.type g_85ac0, %object\n"
    ".globl g_85ac4\n.set g_85ac4, guimo_data_seg + 0x128c4\n.type g_85ac4, %object\n"
    ".globl g_85ac8\n.set g_85ac8, guimo_data_seg + 0x128c8\n.type g_85ac8, %object\n"
    ".globl g_85acc\n.set g_85acc, guimo_data_seg + 0x128cc\n.type g_85acc, %object\n"
    ".globl g_85ad0\n.set g_85ad0, guimo_data_seg + 0x128d0\n.type g_85ad0, %object\n"
    ".globl g_85ad4\n.set g_85ad4, guimo_data_seg + 0x128d4\n.type g_85ad4, %object\n"
    ".globl g_85bf0\n.set g_85bf0, guimo_data_seg + 0x129f0\n.type g_85bf0, %object\n"
    ".globl g_85bf1\n.set g_85bf1, guimo_data_seg + 0x129f1\n.type g_85bf1, %object\n"
    ".globl g_86c10\n.set g_86c10, guimo_bss_seg + 0x10\n.type g_86c10, %object\n"
    ".globl g_86c14\n.set g_86c14, guimo_bss_seg + 0x14\n.type g_86c14, %object\n"
    ".globl g_86c18\n.set g_86c18, guimo_bss_seg + 0x18\n.type g_86c18, %object\n"
    ".globl g_86c1c\n.set g_86c1c, guimo_bss_seg + 0x1c\n.type g_86c1c, %object\n"
    ".globl g_86c20\n.set g_86c20, guimo_bss_seg + 0x20\n.type g_86c20, %object\n"
    ".globl g_86c24\n.set g_86c24, guimo_bss_seg + 0x24\n.type g_86c24, %object\n"
    ".globl g_86c28\n.set g_86c28, guimo_bss_seg + 0x28\n.type g_86c28, %object\n"
    ".globl g_86c2c\n.set g_86c2c, guimo_bss_seg + 0x2c\n.type g_86c2c, %object\n"
    ".globl g_86c34\n.set g_86c34, guimo_bss_seg + 0x34\n.type g_86c34, %object\n"
    ".globl g_86c3c\n.set g_86c3c, guimo_bss_seg + 0x3c\n.type g_86c3c, %object\n"
    ".globl g_86c44\n.set g_86c44, guimo_bss_seg + 0x44\n.type g_86c44, %object\n"
    ".globl g_86c54\n.set g_86c54, guimo_bss_seg + 0x54\n.type g_86c54, %object\n"
    ".globl g_86f36\n.set g_86f36, guimo_bss_seg + 0x336\n.type g_86f36, %object\n"
    ".globl g_86f94\n.set g_86f94, guimo_bss_seg + 0x394\n.type g_86f94, %object\n"
    ".globl g_86f98\n.set g_86f98, guimo_bss_seg + 0x398\n.type g_86f98, %object\n"
    ".globl g_86f9c\n.set g_86f9c, guimo_bss_seg + 0x39c\n.type g_86f9c, %object\n"
    ".globl g_86fa0\n.set g_86fa0, guimo_bss_seg + 0x3a0\n.type g_86fa0, %object\n"
    ".globl g_86fa4\n.set g_86fa4, guimo_bss_seg + 0x3a4\n.type g_86fa4, %object\n"
    ".globl g_86fa8\n.set g_86fa8, guimo_bss_seg + 0x3a8\n.type g_86fa8, %object\n"
    ".globl g_86fac\n.set g_86fac, guimo_bss_seg + 0x3ac\n.type g_86fac, %object\n"
    ".globl g_86fb0\n.set g_86fb0, guimo_bss_seg + 0x3b0\n.type g_86fb0, %object\n"
    ".globl g_86fb4\n.set g_86fb4, guimo_bss_seg + 0x3b4\n.type g_86fb4, %object\n"
    ".globl g_86fb8\n.set g_86fb8, guimo_bss_seg + 0x3b8\n.type g_86fb8, %object\n"
    ".globl g_86fbc\n.set g_86fbc, guimo_bss_seg + 0x3bc\n.type g_86fbc, %object\n"
    ".globl g_86fc0\n.set g_86fc0, guimo_bss_seg + 0x3c0\n.type g_86fc0, %object\n"
    ".globl g_86fc4\n.set g_86fc4, guimo_bss_seg + 0x3c4\n.type g_86fc4, %object\n"
    ".globl g_86fc8\n.set g_86fc8, guimo_bss_seg + 0x3c8\n.type g_86fc8, %object\n"
    ".globl g_86fcc\n.set g_86fcc, guimo_bss_seg + 0x3cc\n.type g_86fcc, %object\n"
    ".globl g_86fd0\n.set g_86fd0, guimo_bss_seg + 0x3d0\n.type g_86fd0, %object\n"
    ".globl g_86fd4\n.set g_86fd4, guimo_bss_seg + 0x3d4\n.type g_86fd4, %object\n"
    ".globl g_86fd8\n.set g_86fd8, guimo_bss_seg + 0x3d8\n.type g_86fd8, %object\n"
    ".globl g_86fe0\n.set g_86fe0, guimo_bss_seg + 0x3e0\n.type g_86fe0, %object\n"
    ".globl g_86ff0\n.set g_86ff0, guimo_bss_seg + 0x3f0\n.type g_86ff0, %object\n"
    ".globl g_86ff4\n.set g_86ff4, guimo_bss_seg + 0x3f4\n.type g_86ff4, %object\n"
    ".globl g_86ff8\n.set g_86ff8, guimo_bss_seg + 0x3f8\n.type g_86ff8, %object\n"
    ".globl g_87000\n.set g_87000, guimo_bss_seg + 0x400\n.type g_87000, %object\n"
    ".globl g_8b27a\n.set g_8b27a, guimo_bss_seg + 0x467a\n.type g_8b27a, %object\n"
);
