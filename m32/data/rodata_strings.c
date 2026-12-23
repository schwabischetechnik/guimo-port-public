/*
 * m32/data/rodata_strings.c -- Clean 32-bit ILP32 definitions for all .text
 * string literals, float/double constants, pointer tables, and lock markers.
 */
#include <stdint.h>

#if defined(__SIZEOF_POINTER__) && __SIZEOF_POINTER__ != 4
#error "m32/data/rodata_strings.c requires 32-bit ILP32 (-m32)"
#endif

/* ---- High-score default empty name (g31/g31.c: "........") ---- */
const unsigned int g_2faa = 0x2e2e2e2eu;
const unsigned int g_2fae = 0x2e2e2e2eu;
const unsigned char g_2fb2 = 0x00u;

/* ---- File mode literal for fio2/fio2.c ---- */
const char fio2_wbmode[] = "wb";

/* ---- Floating-point constants (< 0x73200) ---- */
const double g_6bb8 = 128.0;
const double g_1cd6c = 0.6666666666666666;
const double g_1d104 = 0.6666666666666666;
const float g_46b0c = 0.0010000000474974513f;
struct __attribute__((packed)) fd_pool_525c8_t {
    double f_525c8;
    float f_525d0;
    float f_525d4;
};
static const struct fd_pool_525c8_t __attribute__((used)) fd_pool_525c8 = { 10.0, 360.0f, 3.75f };
__asm__(
    ".globl g_525c8\n.set g_525c8, fd_pool_525c8 + 0x0\n.type g_525c8, %object\n"
    ".globl g_525d0\n.set g_525d0, fd_pool_525c8 + 0x8\n.type g_525d0, %object\n"
    ".globl g_525d4\n.set g_525d4, fd_pool_525c8 + 0xc\n.type g_525d4, %object\n"
);
struct __attribute__((packed)) fd_pool_57c30_t {
    double f_57c30;
    float f_57c38;
    float f_57c3c;
};
static const struct fd_pool_57c30_t __attribute__((used)) fd_pool_57c30 = { 10.0, 360.0f, 3.75f };
__asm__(
    ".globl g_57c30\n.set g_57c30, fd_pool_57c30 + 0x0\n.type g_57c30, %object\n"
    ".globl g_57c38\n.set g_57c38, fd_pool_57c30 + 0x8\n.type g_57c38, %object\n"
    ".globl g_57c3c\n.set g_57c3c, fd_pool_57c30 + 0xc\n.type g_57c3c, %object\n"
);
struct __attribute__((packed)) fd_pool_58f28_t {
    double f_58f28;
    float f_58f30;
    float f_58f34;
};
static const struct fd_pool_58f28_t __attribute__((used)) fd_pool_58f28 = { 10.0, 360.0f, 3.75f };
__asm__(
    ".globl g_58f28\n.set g_58f28, fd_pool_58f28 + 0x0\n.type g_58f28, %object\n"
    ".globl g_58f30\n.set g_58f30, fd_pool_58f28 + 0x8\n.type g_58f30, %object\n"
    ".globl g_58f34\n.set g_58f34, fd_pool_58f28 + 0xc\n.type g_58f34, %object\n"
);
struct __attribute__((packed)) fd_pool_59960_t {
    double f_59960;
    float f_59968;
    float f_5996c;
    float f_59970;
    double f_59974;
};
static const struct fd_pool_59960_t __attribute__((used)) fd_pool_59960 = { 10.0, 360.0f, 3.75f, 100.0f, 100.0 };
__asm__(
    ".globl g_59960\n.set g_59960, fd_pool_59960 + 0x0\n.type g_59960, %object\n"
    ".globl g_59968\n.set g_59968, fd_pool_59960 + 0x8\n.type g_59968, %object\n"
    ".globl g_5996c\n.set g_5996c, fd_pool_59960 + 0xc\n.type g_5996c, %object\n"
    ".globl g_59970\n.set g_59970, fd_pool_59960 + 0x10\n.type g_59970, %object\n"
    ".globl g_59974\n.set g_59974, fd_pool_59960 + 0x14\n.type g_59974, %object\n"
);
const double g_5d0d4 = 0.017453292500000002;
struct __attribute__((packed)) fd_pool_5d9d0_t {
    float f_5d9d0;
    float f_5d9d4;
};
static const struct fd_pool_5d9d0_t __attribute__((used)) fd_pool_5d9d0 = { 12800.0f, 14.0f };
__asm__(
    ".globl g_5d9d0\n.set g_5d9d0, fd_pool_5d9d0 + 0x0\n.type g_5d9d0, %object\n"
    ".globl g_5d9d4\n.set g_5d9d4, fd_pool_5d9d0 + 0x4\n.type g_5d9d4, %object\n"
);
struct __attribute__((packed)) fd_pool_64330_t {
    double f_64330;
    double f_64338;
};
static const struct fd_pool_64330_t __attribute__((used)) fd_pool_64330 = { 3579545.25, 65536.0 };
__asm__(
    ".globl g_64330\n.set g_64330, fd_pool_64330 + 0x0\n.type g_64330, %object\n"
    ".globl g_64338\n.set g_64338, fd_pool_64330 + 0x8\n.type g_64338, %object\n"
);
struct __attribute__((packed)) fd_pool_64384_t {
    double f_64384;
    double f_6438c;
};
static const struct fd_pool_64384_t __attribute__((used)) fd_pool_64384 = { 3579545.25, 65536.0 };
__asm__(
    ".globl g_64384\n.set g_64384, fd_pool_64384 + 0x0\n.type g_64384, %object\n"
    ".globl g_6438c\n.set g_6438c, fd_pool_64384 + 0x8\n.type g_6438c, %object\n"
);
struct __attribute__((packed)) fd_pool_651fc_t {
    float f_651fc;
    float f_65200;
};
static const struct fd_pool_651fc_t __attribute__((used)) fd_pool_651fc = { 0.0010000000474974513f, 1000.0f };
__asm__(
    ".globl g_651fc\n.set g_651fc, fd_pool_651fc + 0x0\n.type g_651fc, %object\n"
    ".globl g_65200\n.set g_65200, fd_pool_651fc + 0x4\n.type g_65200, %object\n"
);
struct __attribute__((packed)) fd_pool_65350_t {
    float f_65350;
    float f_65354;
    double f_65358;
};
static const struct fd_pool_65350_t __attribute__((used)) fd_pool_65350 = { 3600.0f, 60.0f, 18.2067597 };
__asm__(
    ".globl g_65350\n.set g_65350, fd_pool_65350 + 0x0\n.type g_65350, %object\n"
    ".globl g_65354\n.set g_65354, fd_pool_65350 + 0x4\n.type g_65354, %object\n"
    ".globl g_65358\n.set g_65358, fd_pool_65350 + 0x8\n.type g_65358, %object\n"
);
struct __attribute__((packed)) fd_pool_65e70_t {
    double f_65e70;
    double f_65e78;
};
static const struct fd_pool_65e70_t __attribute__((used)) fd_pool_65e70 = { 0.7, 1.3 };
__asm__(
    ".globl g_65e70\n.set g_65e70, fd_pool_65e70 + 0x0\n.type g_65e70, %object\n"
    ".globl g_65e78\n.set g_65e78, fd_pool_65e70 + 0x8\n.type g_65e78, %object\n"
);
const double g_66164 = 0.25;

/* ---- HUD / sprite name pointer table (g64/g64_46720.cpp) ---- */
const char * const g_46704[6] = { "jackfont", "vitality", "friends", "mapoint", "numbers", "weapon" };

/* ---- Fatal error message table (g29/g29_5d0e0.c) ---- */
struct M32MsgTable {
    const char *s[2][11];
};
const struct M32MsgTable g_5cf04 = {
    {
        {
            "ERRO FATAL: ",
            "Erro de inicializacao!",
            "Nao inicializou os graficos por falta de memoria!",
            "Nao encontrei arquivo de dados!",
            "Falta de memoria!",
            "Erro ao acessar arquivo de dados!",
            "Erro ao iniciar dispositivo de som!",
            "Arquivo GUIMO.JBC nao encontrado no diretorio atual.\r\n            Por favor, execute dentro do diretorio do Guimo!",
            "Para mais informacoes, execute \"MANUAL.EXE\".",
            "Voce esta executando diretamente do CDROM.\r\n            Instale no Hard Disk.",
            "Problemas durante a instalacao da versao completa.\r\n            Faltou espaco em disco.",
        },
        {
            "FATAL ERROR: ",
            "Start up error!",
            "Graphics not initialized because there are not enough memory!",
            "Data file not found!",
            "Not enough memory!",
            "Error while acessing a data file!",
            "Error while starting sound device!",
            "File GUIMO.JBC not found in the current directory.\r\n             Please execute the game from Guimo's directory!",
            "For more information, execute \"MANUAL.EXE\".",
            "You are running directly from CDROM.\r\n             You must install in the Hard Disk.",
            "Problems while installing the full version.\r\n             Not enough disk space.",
        },
    }
};

/* ---- Code-lock address marker pairs (g_65134/g_65144 are in djgpp_shim.c) ---- */
static const char __attribute__((used)) g_lock_5e180[2] = { 0, 0 };
static const char __attribute__((used)) g_lock_609c0[2] = { 0, 0 };
static const char __attribute__((used)) g_lock_65780[2] = { 0, 0 };
static const char __attribute__((used)) g_lock_657d0[2] = { 0, 0 };
const char g_659c0[1] = { 0 };
const char g_65b70[1] = { 0 };
__asm__(
    ".globl g_5e1c0\n.set g_5e1c0, g_lock_5e180 + 0\n.type g_5e1c0, %object\n"
    ".globl g_5e1b0\n.set g_5e1b0, g_lock_5e180 + 1\n.type g_5e1b0, %object\n"
    ".globl g_609d0\n.set g_609d0, g_lock_609c0 + 0\n.type g_609d0, %object\n"
    ".globl g_609c0\n.set g_609c0, g_lock_609c0 + 1\n.type g_609c0, %object\n"
    ".globl g_65780\n.set g_65780, g_lock_65780 + 0\n.type g_65780, %object\n"
    ".globl g_657c0\n.set g_657c0, g_lock_65780 + 1\n.type g_657c0, %object\n"
    ".globl g_657d0\n.set g_657d0, g_lock_657d0 + 0\n.type g_657d0, %object\n"
    ".globl g_65810\n.set g_65810, g_lock_657d0 + 1\n.type g_65810, %object\n"
);

/* ---- String literals (< 0x73200), preserving contiguous substring offsets ---- */
const char g_1571[3] = "rb";
static const char __attribute__((used)) str_pool_2fb3[8] = "r+b\0a+b";
__asm__(
    ".globl g_2fb3\n.set g_2fb3, str_pool_2fb3 + 0x0\n.type g_2fb3, %object\n"
    ".globl g_2fb7\n.set g_2fb7, str_pool_2fb3 + 0x4\n.type g_2fb7, %object\n"
);
const char g_4abe[7] = "%s.TCT";
static const char __attribute__((used)) str_pool_52e8[16] = "%s.BK%d\0%s.AT%d";
__asm__(
    ".globl g_52e8\n.set g_52e8, str_pool_52e8 + 0x0\n.type g_52e8, %object\n"
    ".globl g_52f0\n.set g_52f0, str_pool_52e8 + 0x8\n.type g_52f0, %object\n"
);
static const char __attribute__((used)) str_pool_582e[26] = "%s.WAL\0DATA\\\0%sMETEOR.SPB";
__asm__(
    ".globl g_582e\n.set g_582e, str_pool_582e + 0x0\n.type g_582e, %object\n"
    ".globl g_5835\n.set g_5835, str_pool_582e + 0x7\n.type g_5835, %object\n"
    ".globl g_583b\n.set g_583b, str_pool_582e + 0xd\n.type g_583b, %object\n"
);
const char g_5852[14] = "%sPHANTOM.SPB";
const char g_586b[12] = "%sSATEL.SPB";
const char g_5bbc[7] = "%s.MAP";
const char g_5c9a[7] = "%s.MAO";
const char g_5d5a[7] = "%s.MAA";
const char g_5df9[7] = "%s.MIN";
const char g_5ea4[7] = "%s.RGB";
const char g_9134[12] = "-nojoystick";
const char g_11b54[12] = "Bye, bye...";
const char g_1b420[14] = "KID MODE OFF!";
static const char __attribute__((used)) str_pool_29a8d[66] = "Hi!\0Hello!\0Bonjour!\0Good luck!\0Go up!\0Go down!\0Go left!\0Go right!";
__asm__(
    ".globl g_29a8d\n.set g_29a8d, str_pool_29a8d + 0x0\n.type g_29a8d, %object\n"
    ".globl g_29a91\n.set g_29a91, str_pool_29a8d + 0x4\n.type g_29a91, %object\n"
    ".globl g_29a98\n.set g_29a98, str_pool_29a8d + 0xb\n.type g_29a98, %object\n"
    ".globl g_29aa1\n.set g_29aa1, str_pool_29a8d + 0x14\n.type g_29aa1, %object\n"
    ".globl g_29aac\n.set g_29aac, str_pool_29a8d + 0x1f\n.type g_29aac, %object\n"
    ".globl g_29ab3\n.set g_29ab3, str_pool_29a8d + 0x26\n.type g_29ab3, %object\n"
    ".globl g_29abc\n.set g_29abc, str_pool_29a8d + 0x2f\n.type g_29abc, %object\n"
    ".globl g_29ac5\n.set g_29ac5, str_pool_29a8d + 0x38\n.type g_29ac5, %object\n"
);
static const char __attribute__((used)) str_pool_2b68c[42] = "Real action!\0Twist action!\0Door unlocked!";
__asm__(
    ".globl g_2b68c\n.set g_2b68c, str_pool_2b68c + 0x0\n.type g_2b68c, %object\n"
    ".globl g_2b699\n.set g_2b699, str_pool_2b68c + 0xd\n.type g_2b699, %object\n"
    ".globl g_2b6a7\n.set g_2b6a7, str_pool_2b68c + 0x1b\n.type g_2b6a7, %object\n"
);
static const char __attribute__((used)) str_pool_2e756[15] = "Energy!\0Oh no!";
__asm__(
    ".globl g_2e756\n.set g_2e756, str_pool_2e756 + 0x0\n.type g_2e756, %object\n"
    ".globl g_2e75e\n.set g_2e75e, str_pool_2e756 + 0x8\n.type g_2e75e, %object\n"
);
static const char __attribute__((used)) str_pool_2fffa[18] = "Eggy Robot!\0Eggy!";
__asm__(
    ".globl g_2fffa\n.set g_2fffa, str_pool_2fffa + 0x0\n.type g_2fffa, %object\n"
    ".globl g_30006\n.set g_30006, str_pool_2fffa + 0xc\n.type g_30006, %object\n"
);
static const char __attribute__((used)) str_pool_30468[12] = "Ouch!\0Cool!";
__asm__(
    ".globl g_30468\n.set g_30468, str_pool_30468 + 0x0\n.type g_30468, %object\n"
    ".globl g_3046e\n.set g_3046e, str_pool_30468 + 0x6\n.type g_3046e, %object\n"
);
const char g_30dc0[13] = "Jumper coin!";
const char g_30f20[11] = "Skull key!";
static const char __attribute__((used)) str_pool_31158[16] = "Action!\0No key!";
__asm__(
    ".globl g_31158\n.set g_31158, str_pool_31158 + 0x0\n.type g_31158, %object\n"
    ".globl g_31160\n.set g_31160, str_pool_31158 + 0x8\n.type g_31160, %object\n"
);
const char g_31f68[15] = "Stone surfing!";
const char g_320ac[13] = "Trapdoor ON!";
static const char __attribute__((used)) str_pool_321ca[27] = "Power ray!\0Power ray ammo!";
__asm__(
    ".globl g_321ca\n.set g_321ca, str_pool_321ca + 0x0\n.type g_321ca, %object\n"
    ".globl g_321d5\n.set g_321d5, str_pool_321ca + 0xb\n.type g_321d5, %object\n"
);
const char g_32470[10] = "Eye gems!";
static const char __attribute__((used)) str_pool_325ea[26] = "Down to the pit!\0No eyes?";
__asm__(
    ".globl g_325ea\n.set g_325ea, str_pool_325ea + 0x0\n.type g_325ea, %object\n"
    ".globl g_325fb\n.set g_325fb, str_pool_325ea + 0x11\n.type g_325fb, %object\n"
);
const char g_32948[13] = "It's locked!";
const char g_33e20[13] = "Water proof!";
static const char __attribute__((used)) str_pool_340fa[28] = "Flamer weapon!\0Flamer ammo!";
__asm__(
    ".globl g_340fa\n.set g_340fa, str_pool_340fa + 0x0\n.type g_340fa, %object\n"
    ".globl g_34109\n.set g_34109, str_pool_340fa + 0xf\n.type g_34109, %object\n"
);
static const char __attribute__((used)) str_pool_34cda[24] = "Lash weapon!\0Lash ammo!";
__asm__(
    ".globl g_34cda\n.set g_34cda, str_pool_34cda + 0x0\n.type g_34cda, %object\n"
    ".globl g_34ce7\n.set g_34ce7, str_pool_34cda + 0xd\n.type g_34ce7, %object\n"
);
const char g_34fcd[10] = "Unlocked!";
const char g_352ac[17] = "Let's finish it!";
const char g_35604[8] = "Shield!";
const char g_3610a[9] = "Grenade!";
const char g_3639a[16] = "Swarm missiles!";
static const char __attribute__((used)) str_pool_3663a[26] = "Power missiles!\0Missiles!";
__asm__(
    ".globl g_3663a\n.set g_3663a, str_pool_3663a + 0x0\n.type g_3663a, %object\n"
    ".globl g_3664a\n.set g_3664a, str_pool_3663a + 0x10\n.type g_3664a, %object\n"
);
static const char __attribute__((used)) str_pool_36bb3[49] = "Ready!\0001 more to go!\0002 more to go!\0003 more to go!";
__asm__(
    ".globl g_36bb3\n.set g_36bb3, str_pool_36bb3 + 0x0\n.type g_36bb3, %object\n"
    ".globl g_36bba\n.set g_36bba, str_pool_36bb3 + 0x7\n.type g_36bba, %object\n"
    ".globl g_36bc8\n.set g_36bc8, str_pool_36bb3 + 0x15\n.type g_36bc8, %object\n"
    ".globl g_36bd6\n.set g_36bd6, str_pool_36bb3 + 0x23\n.type g_36bd6, %object\n"
);
const char g_37fe9[6] = "HELL!";
static const char __attribute__((used)) str_pool_380cb[93] = "What a bad day!\0That hurts!\0Who is calling?\0Help!\0Give me more!\0Peanuts!\0That's it?\0Come on!";
__asm__(
    ".globl g_380cb\n.set g_380cb, str_pool_380cb + 0x0\n.type g_380cb, %object\n"
    ".globl g_380db\n.set g_380db, str_pool_380cb + 0x10\n.type g_380db, %object\n"
    ".globl g_380e7\n.set g_380e7, str_pool_380cb + 0x1c\n.type g_380e7, %object\n"
    ".globl g_380f7\n.set g_380f7, str_pool_380cb + 0x2c\n.type g_380f7, %object\n"
    ".globl g_380fd\n.set g_380fd, str_pool_380cb + 0x32\n.type g_380fd, %object\n"
    ".globl g_3810b\n.set g_3810b, str_pool_380cb + 0x40\n.type g_3810b, %object\n"
    ".globl g_38114\n.set g_38114, str_pool_380cb + 0x49\n.type g_38114, %object\n"
    ".globl g_3811f\n.set g_3811f, str_pool_380cb + 0x54\n.type g_3811f, %object\n"
);
const char g_3951e[16] = "Slowing down...";
static const char __attribute__((used)) str_pool_3a574[70] = "Stop that!\0Your clumsy!\0Bone head!\0Brainless!\0Watch out!\0You're sick!";
__asm__(
    ".globl g_3a574\n.set g_3a574, str_pool_3a574 + 0x0\n.type g_3a574, %object\n"
    ".globl g_3a57f\n.set g_3a57f, str_pool_3a574 + 0xb\n.type g_3a57f, %object\n"
    ".globl g_3a58c\n.set g_3a58c, str_pool_3a574 + 0x18\n.type g_3a58c, %object\n"
    ".globl g_3a597\n.set g_3a597, str_pool_3a574 + 0x23\n.type g_3a597, %object\n"
    ".globl g_3a5a2\n.set g_3a5a2, str_pool_3a574 + 0x2e\n.type g_3a5a2, %object\n"
    ".globl g_3a5ad\n.set g_3a5ad, str_pool_3a574 + 0x39\n.type g_3a5ad, %object\n"
);
static const char __attribute__((used)) str_pool_3bec9[66] = "DATA\\\0%sVOYAGE.RGB\0Pinga ni mim!\0Dizzy world!\0Twisting...\0Oh boy!";
__asm__(
    ".globl g_3bec9\n.set g_3bec9, str_pool_3bec9 + 0x0\n.type g_3bec9, %object\n"
    ".globl g_3becf\n.set g_3becf, str_pool_3bec9 + 0x6\n.type g_3becf, %object\n"
    ".globl g_3bedc\n.set g_3bedc, str_pool_3bec9 + 0x13\n.type g_3bedc, %object\n"
    ".globl g_3beea\n.set g_3beea, str_pool_3bec9 + 0x21\n.type g_3beea, %object\n"
    ".globl g_3bef7\n.set g_3bef7, str_pool_3bec9 + 0x2e\n.type g_3bef7, %object\n"
    ".globl g_3bf03\n.set g_3bf03, str_pool_3bec9 + 0x3a\n.type g_3bf03, %object\n"
);
const char g_3dcc9[12] = "Earthquake!";
const char g_3f579[10] = "Eat this!";
const char g_420d0[1] = "";
static const char __attribute__((used)) str_pool_423cb[653] = "GUIMO\0EYENER\0JUMPER\0WODOOR\0ROCK\0GRAPHD\0SOUNDQ\0MUSICV\0EFFECV\0STEREO\0DIFFIC\0HELMET\0ONEYED\0CAPMAN\0MUDRAY\0TANK\0JAMAIC\0JOKER\0MISSIL\0RAY\0BULLET\0ANEST\0FRIBON\0EXIT\0TRAP\0MGUN\0COINED\0COIN\0SKULLK\0SKDOOR\0MUDEYE\0ELEVH\0BRAIN\0BOMB\0FIRE\0CAMERA\0TRAPD\0SWITCH\0PRAY\0PUP\0JAM\0FACE\0ELEVH2\0BRANCH\0START\0PLAT\0LIGHT\0MOEYE\0MOAI\0MSOUL\0MORAY\0MOBALL\0VOYAGE\0COGU\0DIVER\0XLMOAI\0LIVING\0LIVRAY\0FUP\0FRAY\0ROLLD\0SHARK\0RAYJMP\0IRONF\0SMOKE\0MLEAF\0DROP\0HIT\0MAGIC\0HOMING\0HUP\0GFIRE\0GPATH\0PINO\0WIZ\0TELEP\0MSMOKE\0SHIELD\0SUP\0ELRAY\0TERM\0HOLOG\0ROCKM\0GREN\0GUP\0PIECE\0SPREAD\0SPREUP\0PMISS\0MUP\0TEKDOR\0GCOIN\0DRAGON\0DRAGF1\0DRAGF2\0DRAGRO\0DTAIL\0ROCKC\0FLAME\0ROBOT\0TGUY\0MINE\0SHELL\0SLIGHT\0NECT\0DRIBB\0.AGE\0RIGHT\0LEFT";
__asm__(
    ".globl g_423cb\n.set g_423cb, str_pool_423cb + 0x0\n.type g_423cb, %object\n"
    ".globl g_423d1\n.set g_423d1, str_pool_423cb + 0x6\n.type g_423d1, %object\n"
    ".globl g_423d8\n.set g_423d8, str_pool_423cb + 0xd\n.type g_423d8, %object\n"
    ".globl g_423df\n.set g_423df, str_pool_423cb + 0x14\n.type g_423df, %object\n"
    ".globl g_423e6\n.set g_423e6, str_pool_423cb + 0x1b\n.type g_423e6, %object\n"
    ".globl g_423eb\n.set g_423eb, str_pool_423cb + 0x20\n.type g_423eb, %object\n"
    ".globl g_423f2\n.set g_423f2, str_pool_423cb + 0x27\n.type g_423f2, %object\n"
    ".globl g_423f9\n.set g_423f9, str_pool_423cb + 0x2e\n.type g_423f9, %object\n"
    ".globl g_42400\n.set g_42400, str_pool_423cb + 0x35\n.type g_42400, %object\n"
    ".globl g_42407\n.set g_42407, str_pool_423cb + 0x3c\n.type g_42407, %object\n"
    ".globl g_4240e\n.set g_4240e, str_pool_423cb + 0x43\n.type g_4240e, %object\n"
    ".globl g_42415\n.set g_42415, str_pool_423cb + 0x4a\n.type g_42415, %object\n"
    ".globl g_4241c\n.set g_4241c, str_pool_423cb + 0x51\n.type g_4241c, %object\n"
    ".globl g_42423\n.set g_42423, str_pool_423cb + 0x58\n.type g_42423, %object\n"
    ".globl g_4242a\n.set g_4242a, str_pool_423cb + 0x5f\n.type g_4242a, %object\n"
    ".globl g_42431\n.set g_42431, str_pool_423cb + 0x66\n.type g_42431, %object\n"
    ".globl g_42436\n.set g_42436, str_pool_423cb + 0x6b\n.type g_42436, %object\n"
    ".globl g_4243d\n.set g_4243d, str_pool_423cb + 0x72\n.type g_4243d, %object\n"
    ".globl g_42443\n.set g_42443, str_pool_423cb + 0x78\n.type g_42443, %object\n"
    ".globl g_4244a\n.set g_4244a, str_pool_423cb + 0x7f\n.type g_4244a, %object\n"
    ".globl g_4244e\n.set g_4244e, str_pool_423cb + 0x83\n.type g_4244e, %object\n"
    ".globl g_42455\n.set g_42455, str_pool_423cb + 0x8a\n.type g_42455, %object\n"
    ".globl g_4245b\n.set g_4245b, str_pool_423cb + 0x90\n.type g_4245b, %object\n"
    ".globl g_42462\n.set g_42462, str_pool_423cb + 0x97\n.type g_42462, %object\n"
    ".globl g_42467\n.set g_42467, str_pool_423cb + 0x9c\n.type g_42467, %object\n"
    ".globl g_4246c\n.set g_4246c, str_pool_423cb + 0xa1\n.type g_4246c, %object\n"
    ".globl g_42471\n.set g_42471, str_pool_423cb + 0xa6\n.type g_42471, %object\n"
    ".globl g_42478\n.set g_42478, str_pool_423cb + 0xad\n.type g_42478, %object\n"
    ".globl g_4247d\n.set g_4247d, str_pool_423cb + 0xb2\n.type g_4247d, %object\n"
    ".globl g_42484\n.set g_42484, str_pool_423cb + 0xb9\n.type g_42484, %object\n"
    ".globl g_4248b\n.set g_4248b, str_pool_423cb + 0xc0\n.type g_4248b, %object\n"
    ".globl g_42492\n.set g_42492, str_pool_423cb + 0xc7\n.type g_42492, %object\n"
    ".globl g_42498\n.set g_42498, str_pool_423cb + 0xcd\n.type g_42498, %object\n"
    ".globl g_4249e\n.set g_4249e, str_pool_423cb + 0xd3\n.type g_4249e, %object\n"
    ".globl g_424a3\n.set g_424a3, str_pool_423cb + 0xd8\n.type g_424a3, %object\n"
    ".globl g_424a8\n.set g_424a8, str_pool_423cb + 0xdd\n.type g_424a8, %object\n"
    ".globl g_424af\n.set g_424af, str_pool_423cb + 0xe4\n.type g_424af, %object\n"
    ".globl g_424b5\n.set g_424b5, str_pool_423cb + 0xea\n.type g_424b5, %object\n"
    ".globl g_424bc\n.set g_424bc, str_pool_423cb + 0xf1\n.type g_424bc, %object\n"
    ".globl g_424c1\n.set g_424c1, str_pool_423cb + 0xf6\n.type g_424c1, %object\n"
    ".globl g_424c5\n.set g_424c5, str_pool_423cb + 0xfa\n.type g_424c5, %object\n"
    ".globl g_424c9\n.set g_424c9, str_pool_423cb + 0xfe\n.type g_424c9, %object\n"
    ".globl g_424ce\n.set g_424ce, str_pool_423cb + 0x103\n.type g_424ce, %object\n"
    ".globl g_424d5\n.set g_424d5, str_pool_423cb + 0x10a\n.type g_424d5, %object\n"
    ".globl g_424dc\n.set g_424dc, str_pool_423cb + 0x111\n.type g_424dc, %object\n"
    ".globl g_424e2\n.set g_424e2, str_pool_423cb + 0x117\n.type g_424e2, %object\n"
    ".globl g_424e7\n.set g_424e7, str_pool_423cb + 0x11c\n.type g_424e7, %object\n"
    ".globl g_424ed\n.set g_424ed, str_pool_423cb + 0x122\n.type g_424ed, %object\n"
    ".globl g_424f3\n.set g_424f3, str_pool_423cb + 0x128\n.type g_424f3, %object\n"
    ".globl g_424f8\n.set g_424f8, str_pool_423cb + 0x12d\n.type g_424f8, %object\n"
    ".globl g_424fe\n.set g_424fe, str_pool_423cb + 0x133\n.type g_424fe, %object\n"
    ".globl g_42504\n.set g_42504, str_pool_423cb + 0x139\n.type g_42504, %object\n"
    ".globl g_4250b\n.set g_4250b, str_pool_423cb + 0x140\n.type g_4250b, %object\n"
    ".globl g_42512\n.set g_42512, str_pool_423cb + 0x147\n.type g_42512, %object\n"
    ".globl g_42517\n.set g_42517, str_pool_423cb + 0x14c\n.type g_42517, %object\n"
    ".globl g_4251d\n.set g_4251d, str_pool_423cb + 0x152\n.type g_4251d, %object\n"
    ".globl g_42524\n.set g_42524, str_pool_423cb + 0x159\n.type g_42524, %object\n"
    ".globl g_4252b\n.set g_4252b, str_pool_423cb + 0x160\n.type g_4252b, %object\n"
    ".globl g_42532\n.set g_42532, str_pool_423cb + 0x167\n.type g_42532, %object\n"
    ".globl g_42536\n.set g_42536, str_pool_423cb + 0x16b\n.type g_42536, %object\n"
    ".globl g_4253b\n.set g_4253b, str_pool_423cb + 0x170\n.type g_4253b, %object\n"
    ".globl g_42541\n.set g_42541, str_pool_423cb + 0x176\n.type g_42541, %object\n"
    ".globl g_42547\n.set g_42547, str_pool_423cb + 0x17c\n.type g_42547, %object\n"
    ".globl g_4254e\n.set g_4254e, str_pool_423cb + 0x183\n.type g_4254e, %object\n"
    ".globl g_42554\n.set g_42554, str_pool_423cb + 0x189\n.type g_42554, %object\n"
    ".globl g_4255a\n.set g_4255a, str_pool_423cb + 0x18f\n.type g_4255a, %object\n"
    ".globl g_42560\n.set g_42560, str_pool_423cb + 0x195\n.type g_42560, %object\n"
    ".globl g_42565\n.set g_42565, str_pool_423cb + 0x19a\n.type g_42565, %object\n"
    ".globl g_42569\n.set g_42569, str_pool_423cb + 0x19e\n.type g_42569, %object\n"
    ".globl g_4256f\n.set g_4256f, str_pool_423cb + 0x1a4\n.type g_4256f, %object\n"
    ".globl g_42576\n.set g_42576, str_pool_423cb + 0x1ab\n.type g_42576, %object\n"
    ".globl g_4257a\n.set g_4257a, str_pool_423cb + 0x1af\n.type g_4257a, %object\n"
    ".globl g_42580\n.set g_42580, str_pool_423cb + 0x1b5\n.type g_42580, %object\n"
    ".globl g_42586\n.set g_42586, str_pool_423cb + 0x1bb\n.type g_42586, %object\n"
    ".globl g_4258b\n.set g_4258b, str_pool_423cb + 0x1c0\n.type g_4258b, %object\n"
    ".globl g_4258f\n.set g_4258f, str_pool_423cb + 0x1c4\n.type g_4258f, %object\n"
    ".globl g_42595\n.set g_42595, str_pool_423cb + 0x1ca\n.type g_42595, %object\n"
    ".globl g_4259c\n.set g_4259c, str_pool_423cb + 0x1d1\n.type g_4259c, %object\n"
    ".globl g_425a3\n.set g_425a3, str_pool_423cb + 0x1d8\n.type g_425a3, %object\n"
    ".globl g_425a7\n.set g_425a7, str_pool_423cb + 0x1dc\n.type g_425a7, %object\n"
    ".globl g_425ad\n.set g_425ad, str_pool_423cb + 0x1e2\n.type g_425ad, %object\n"
    ".globl g_425b2\n.set g_425b2, str_pool_423cb + 0x1e7\n.type g_425b2, %object\n"
    ".globl g_425b8\n.set g_425b8, str_pool_423cb + 0x1ed\n.type g_425b8, %object\n"
    ".globl g_425be\n.set g_425be, str_pool_423cb + 0x1f3\n.type g_425be, %object\n"
    ".globl g_425c3\n.set g_425c3, str_pool_423cb + 0x1f8\n.type g_425c3, %object\n"
    ".globl g_425c7\n.set g_425c7, str_pool_423cb + 0x1fc\n.type g_425c7, %object\n"
    ".globl g_425cd\n.set g_425cd, str_pool_423cb + 0x202\n.type g_425cd, %object\n"
    ".globl g_425d4\n.set g_425d4, str_pool_423cb + 0x209\n.type g_425d4, %object\n"
    ".globl g_425db\n.set g_425db, str_pool_423cb + 0x210\n.type g_425db, %object\n"
    ".globl g_425e1\n.set g_425e1, str_pool_423cb + 0x216\n.type g_425e1, %object\n"
    ".globl g_425e5\n.set g_425e5, str_pool_423cb + 0x21a\n.type g_425e5, %object\n"
    ".globl g_425ec\n.set g_425ec, str_pool_423cb + 0x221\n.type g_425ec, %object\n"
    ".globl g_425f2\n.set g_425f2, str_pool_423cb + 0x227\n.type g_425f2, %object\n"
    ".globl g_425f9\n.set g_425f9, str_pool_423cb + 0x22e\n.type g_425f9, %object\n"
    ".globl g_42600\n.set g_42600, str_pool_423cb + 0x235\n.type g_42600, %object\n"
    ".globl g_42607\n.set g_42607, str_pool_423cb + 0x23c\n.type g_42607, %object\n"
    ".globl g_4260e\n.set g_4260e, str_pool_423cb + 0x243\n.type g_4260e, %object\n"
    ".globl g_42614\n.set g_42614, str_pool_423cb + 0x249\n.type g_42614, %object\n"
    ".globl g_4261a\n.set g_4261a, str_pool_423cb + 0x24f\n.type g_4261a, %object\n"
    ".globl g_42620\n.set g_42620, str_pool_423cb + 0x255\n.type g_42620, %object\n"
    ".globl g_42626\n.set g_42626, str_pool_423cb + 0x25b\n.type g_42626, %object\n"
    ".globl g_4262b\n.set g_4262b, str_pool_423cb + 0x260\n.type g_4262b, %object\n"
    ".globl g_42630\n.set g_42630, str_pool_423cb + 0x265\n.type g_42630, %object\n"
    ".globl g_42636\n.set g_42636, str_pool_423cb + 0x26b\n.type g_42636, %object\n"
    ".globl g_4263d\n.set g_4263d, str_pool_423cb + 0x272\n.type g_4263d, %object\n"
    ".globl g_42642\n.set g_42642, str_pool_423cb + 0x277\n.type g_42642, %object\n"
    ".globl g_42648\n.set g_42648, str_pool_423cb + 0x27d\n.type g_42648, %object\n"
    ".globl g_4264d\n.set g_4264d, str_pool_423cb + 0x282\n.type g_4264d, %object\n"
    ".globl g_42653\n.set g_42653, str_pool_423cb + 0x288\n.type g_42653, %object\n"
);
static const char __attribute__((used)) str_pool_4646d[29] = "DATA\\\0.SPS\0.SPB\0%s%s%02d.WAV";
__asm__(
    ".globl g_4646d\n.set g_4646d, str_pool_4646d + 0x0\n.type g_4646d, %object\n"
    ".globl g_46471\n.set g_46471, str_pool_4646d + 0x4\n.type g_46471, %object\n"
    ".globl g_46473\n.set g_46473, str_pool_4646d + 0x6\n.type g_46473, %object\n"
    ".globl g_46478\n.set g_46478, str_pool_4646d + 0xb\n.type g_46478, %object\n"
    ".globl g_4647d\n.set g_4647d, str_pool_4646d + 0x10\n.type g_4647d, %object\n"
);
static const char __attribute__((used)) str_pool_4685d[44] = "pause\0congrat\0kill\0powerup\0explode\0%s%s.WAV";
__asm__(
    ".globl g_4685d\n.set g_4685d, str_pool_4685d + 0x0\n.type g_4685d, %object\n"
    ".globl g_46863\n.set g_46863, str_pool_4685d + 0x6\n.type g_46863, %object\n"
    ".globl g_4686b\n.set g_4686b, str_pool_4685d + 0xe\n.type g_4686b, %object\n"
    ".globl g_46870\n.set g_46870, str_pool_4685d + 0x13\n.type g_46870, %object\n"
    ".globl g_46878\n.set g_46878, str_pool_4685d + 0x1b\n.type g_46878, %object\n"
    ".globl g_46880\n.set g_46880, str_pool_4685d + 0x23\n.type g_46880, %object\n"
);
const char g_4695e[5] = ".MOD";
static const char __attribute__((used)) str_pool_469d9[307] = "JBCKFA\0ARMAGEFUNK\0GUIMONSTER\0FLASH\0SETUP\0Hit the Switches!\0SURFACE\0SURFACE\\\0Deekore Ruins\0FOREST\0FOREST\\\0Forest Village\0FALLS\0FALLS\\\0Orongo Falls\0CASTLE\0CASTLE\\\0Ghost Castle\0SHIP\0SHIP\\\0Star Gate\0DATA\\DISK\0Continue? (Yes/No)\0Exit? (Y/N)\0[Medium detail]\0[Low detail]\0[High detail]\0NECTERION!\0Level Completed!";
__asm__(
    ".globl g_469d9\n.set g_469d9, str_pool_469d9 + 0x0\n.type g_469d9, %object\n"
    ".globl g_469e0\n.set g_469e0, str_pool_469d9 + 0x7\n.type g_469e0, %object\n"
    ".globl g_469eb\n.set g_469eb, str_pool_469d9 + 0x12\n.type g_469eb, %object\n"
    ".globl g_469f6\n.set g_469f6, str_pool_469d9 + 0x1d\n.type g_469f6, %object\n"
    ".globl g_469fc\n.set g_469fc, str_pool_469d9 + 0x23\n.type g_469fc, %object\n"
    ".globl g_46a02\n.set g_46a02, str_pool_469d9 + 0x29\n.type g_46a02, %object\n"
    ".globl g_46a14\n.set g_46a14, str_pool_469d9 + 0x3b\n.type g_46a14, %object\n"
    ".globl g_46a1c\n.set g_46a1c, str_pool_469d9 + 0x43\n.type g_46a1c, %object\n"
    ".globl g_46a25\n.set g_46a25, str_pool_469d9 + 0x4c\n.type g_46a25, %object\n"
    ".globl g_46a33\n.set g_46a33, str_pool_469d9 + 0x5a\n.type g_46a33, %object\n"
    ".globl g_46a3a\n.set g_46a3a, str_pool_469d9 + 0x61\n.type g_46a3a, %object\n"
    ".globl g_46a42\n.set g_46a42, str_pool_469d9 + 0x69\n.type g_46a42, %object\n"
    ".globl g_46a51\n.set g_46a51, str_pool_469d9 + 0x78\n.type g_46a51, %object\n"
    ".globl g_46a57\n.set g_46a57, str_pool_469d9 + 0x7e\n.type g_46a57, %object\n"
    ".globl g_46a5e\n.set g_46a5e, str_pool_469d9 + 0x85\n.type g_46a5e, %object\n"
    ".globl g_46a6b\n.set g_46a6b, str_pool_469d9 + 0x92\n.type g_46a6b, %object\n"
    ".globl g_46a72\n.set g_46a72, str_pool_469d9 + 0x99\n.type g_46a72, %object\n"
    ".globl g_46a7a\n.set g_46a7a, str_pool_469d9 + 0xa1\n.type g_46a7a, %object\n"
    ".globl g_46a87\n.set g_46a87, str_pool_469d9 + 0xae\n.type g_46a87, %object\n"
    ".globl g_46a8c\n.set g_46a8c, str_pool_469d9 + 0xb3\n.type g_46a8c, %object\n"
    ".globl g_46a92\n.set g_46a92, str_pool_469d9 + 0xb9\n.type g_46a92, %object\n"
    ".globl g_46a9c\n.set g_46a9c, str_pool_469d9 + 0xc3\n.type g_46a9c, %object\n"
    ".globl g_46aa6\n.set g_46aa6, str_pool_469d9 + 0xcd\n.type g_46aa6, %object\n"
    ".globl g_46ab9\n.set g_46ab9, str_pool_469d9 + 0xe0\n.type g_46ab9, %object\n"
    ".globl g_46ac5\n.set g_46ac5, str_pool_469d9 + 0xec\n.type g_46ac5, %object\n"
    ".globl g_46ad5\n.set g_46ad5, str_pool_469d9 + 0xfc\n.type g_46ad5, %object\n"
    ".globl g_46ae2\n.set g_46ae2, str_pool_469d9 + 0x109\n.type g_46ae2, %object\n"
    ".globl g_46af0\n.set g_46af0, str_pool_469d9 + 0x117\n.type g_46af0, %object\n"
    ".globl g_46afb\n.set g_46afb, str_pool_469d9 + 0x122\n.type g_46afb, %object\n"
);
const char g_4b3b0[10] = "GUIMO.DNA";
char g_4c01c[2] = "?";
const char g_4c2bc[2] = " ";
static const char __attribute__((used)) str_pool_4c9df[5340] = "VISA\0MASTERCARD\0DINERS\0SOLLO\0AMERICANEXPRESS\0Credit Card:\0 [ ]\0%08d\0                                                                                \r\n\0                                  G U I M O                                     \r\n\0                              Shareware Version\r\n\0________________________________________________________________________________\r\n\0                        Jack in the Box Computing 1997                           \r\n\0                    You can have \0NOW\0 all of Guimo's action!\r\n\0                  You are just playing 1/5 of the full version.\r\n\r\n\0            Downloading the full version upgrade pack at our web site\r\n\0                               www.jackbox.com\r\n\0               you can play all the five levels for ONLY US$ 14.95\r\n\r\n\0                                                       Press any key to start\0                        You got the \"UPGRADE.ZIP\" file!\r\n\r\n\0                   Please unzip this file before registering!\r\n\r\n\0                  To do so, type the command \"pkunzip upgrade\".\r\n\0                        You got the \"UPGRADE.PAK\" file!\r\n\r\n\0                   Do you want to play the full version (Y/N)?\0             Remember, you're having only 20%% of Guimo's excitement!\n\r\n\r\0                                   HAVE FUN!\n\r\0                                 Registering\r\n\0             To register the full version, you need the access code\n\r\0                    provided by Jack in the Box Computing.\n\r\n\r\0                      Do you have the access code (Y/N)?\0                   Not enough free memory in your hard disk:\n\r\0               You need %d KBytes to install the full version\n\r\n\r\0                            Continue anyway (Y/N)?\0               Type the access code to install the full version\n\r\0>            <\n\r\0%08ld\0                               Wrong access code.\n\r\n\r\0                               Congratulations!\n\r\n\r\0                    Now you have all of Guimo's features enabled,\n\r\0             with five different levels of pure action waiting for you!\n\r\n\r\0                  Read your full manual in the file \"MANUAL.TXT\"\n\r\n\r\0                ...and don't forget to visit our web site to know\n\r\0                       more about your next coolest game!\n\r\n\r\0                                  HAVE FUN!\n\r\0                                                     What you're waiting for?\0:\r\n\0          To obtain the access code, fill the following order form\n\r\0             and send it to us by e-mail, fax or stardard mail.\n\r\0            You can play all the five levels for ONLY US$ 14.95\n\r\0                     When done, press [Esc] to exit.\n\r\0                Invalid field or field missing. Retype (Y/N)?\0                              Registering canceled.\n\r\n\r\0\r                     When done, press [Esc] to exit.         \n\0--------------------------------------------------------------------------------\r\n\0Name       :\n\r\0Address    :\n\r\0City       :\n\r\0State      :\n\r\0Zip Code   :\n\r\0Country    :\n\r\0Phone      :\n\r\0E-mail     :\n\r\0%s\n\r\0Card Number:\n\r\0Expire Date:\n\r\0--------------------------------------------------------------------------------\0x\0         This form was saved as plain text file, with name \"ORDER.TXT\"\n\r\0             You can send it by e-mail, fax or standard mail to us.\n\r\n\r\0              If you wish to send the file by e-mail we recommend,\n\r\0             for your security, to encrypt your credit card number.\n\r\n\r\0             Do you want to encrypt your credit card number (Y/N)?\0            Now you can review your form, editing the file \"ORDER.TXT\"\n\r\0          using any text editor, as EDIT, WORDPAD or even Window's WORD.\n\r\n\r\0         For your convenience, our address, fax number and e-mail address\n\r\0                        can be read in your form file.\n\r\n\r\0                    Jack in the Box Computing would like to\n\r\0                       congratulate you for your choice,\n\r\n\r\0                                                        Press any key to exit\0w+b\0ORDER.TXT\0\r\n\0-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\r\n\0                                                  Jack in the Box Computing\r\n\0                      -= O R D E R I N G   F O R M =-\r\n\0   Product    : GUIMO Full Version (upgrade installation)\r\n\0   Price      : US$ 14.95\r\n\0   Name       : %s\r\n\0   Address    : %s\r\n\0   City       : %s\r\n\0   State      : %s\r\n\0   Zip Code   : %s\r\n\0   Country    : %s\r\n\0   Phone      : %s\r\n\0   E-mail     : %s\r\n\0   %s\r\n\0   Card Number: %s\r\n\0   Card Number: %s (encrypted)\r\n\0   Expire Date: %s\r\n\0   Serial #   : %s (internal use, do not change)\r\n\0   Address: Ave Cairu 1208/201\r\n\0            Porto Alegre - Brazil\r\n\0            90230 030\r\n\0   Fax    : +55 (51)343-3300\r\n\0   E-mail : order@jackbox.com\r\n\0SUPPORT.TXT\0                       -= S U P P O R T   F O R M =-\r\n\0   Product    : GUIMO\r\n\0   Machine    : [ ]486  [ ]Pentium   [ ]Other:______\r\n\0   Clock      : ___Mhz\r\n\0   RAM Memory : [ ]8Mb  [ ]12Mb      [ ]16Mb            [ ]more-than-16Mb\r\n\0   Op.System  : [ ]DOS  [ ]Windows-3 [ ]Windows-95      [ ]Windows-NT\r\n\0   SoundCard  : [ ]SoundBlaster-pro  [ ]SoundBlaster16  [ ]SoundBlaster-AWE32\r\n\0   Problem    : _____________________________________________________________\r\n\0                _____________________________________________________________\r\n\0   E-mail : support@jackbox.com\r\n";
__asm__(
    ".globl g_4c9df\n.set g_4c9df, str_pool_4c9df + 0x0\n.type g_4c9df, %object\n"
    ".globl g_4c9e4\n.set g_4c9e4, str_pool_4c9df + 0x5\n.type g_4c9e4, %object\n"
    ".globl g_4c9ef\n.set g_4c9ef, str_pool_4c9df + 0x10\n.type g_4c9ef, %object\n"
    ".globl g_4c9f6\n.set g_4c9f6, str_pool_4c9df + 0x17\n.type g_4c9f6, %object\n"
    ".globl g_4c9fc\n.set g_4c9fc, str_pool_4c9df + 0x1d\n.type g_4c9fc, %object\n"
    ".globl g_4ca0c\n.set g_4ca0c, str_pool_4c9df + 0x2d\n.type g_4ca0c, %object\n"
    ".globl g_4ca10\n.set g_4ca10, str_pool_4c9df + 0x31\n.type g_4ca10, %object\n"
    ".globl g_4ca14\n.set g_4ca14, str_pool_4c9df + 0x35\n.type g_4ca14, %object\n"
    ".globl g_4ca18\n.set g_4ca18, str_pool_4c9df + 0x39\n.type g_4ca18, %object\n"
    ".globl g_4ca19\n.set g_4ca19, str_pool_4c9df + 0x3a\n.type g_4ca19, %object\n"
    ".globl g_4ca1e\n.set g_4ca1e, str_pool_4c9df + 0x3f\n.type g_4ca1e, %object\n"
    ".globl g_4ca23\n.set g_4ca23, str_pool_4c9df + 0x44\n.type g_4ca23, %object\n"
    ".globl g_4ca76\n.set g_4ca76, str_pool_4c9df + 0x97\n.type g_4ca76, %object\n"
    ".globl g_4cac9\n.set g_4cac9, str_pool_4c9df + 0xea\n.type g_4cac9, %object\n"
    ".globl g_4cafb\n.set g_4cafb, str_pool_4c9df + 0x11c\n.type g_4cafb, %object\n"
    ".globl g_4cb4e\n.set g_4cb4e, str_pool_4c9df + 0x16f\n.type g_4cb4e, %object\n"
    ".globl g_4cba2\n.set g_4cba2, str_pool_4c9df + 0x1c3\n.type g_4cba2, %object\n"
    ".globl g_4cbc4\n.set g_4cbc4, str_pool_4c9df + 0x1e5\n.type g_4cbc4, %object\n"
    ".globl g_4cbc8\n.set g_4cbc8, str_pool_4c9df + 0x1e9\n.type g_4cbc8, %object\n"
    ".globl g_4cbe2\n.set g_4cbe2, str_pool_4c9df + 0x203\n.type g_4cbe2, %object\n"
    ".globl g_4cc26\n.set g_4cc26, str_pool_4c9df + 0x247\n.type g_4cc26, %object\n"
    ".globl g_4cc6e\n.set g_4cc6e, str_pool_4c9df + 0x28f\n.type g_4cc6e, %object\n"
    ".globl g_4cc9f\n.set g_4cc9f, str_pool_4c9df + 0x2c0\n.type g_4cc9f, %object\n"
    ".globl g_4cce6\n.set g_4cce6, str_pool_4c9df + 0x307\n.type g_4cce6, %object\n"
    ".globl g_4cd34\n.set g_4cd34, str_pool_4c9df + 0x355\n.type g_4cd34, %object\n"
    ".globl g_4cd70\n.set g_4cd70, str_pool_4c9df + 0x391\n.type g_4cd70, %object\n"
    ".globl g_4cdb2\n.set g_4cdb2, str_pool_4c9df + 0x3d3\n.type g_4cdb2, %object\n"
    ".globl g_4cdf4\n.set g_4cdf4, str_pool_4c9df + 0x415\n.type g_4cdf4, %object\n"
    ".globl g_4ce30\n.set g_4ce30, str_pool_4c9df + 0x451\n.type g_4ce30, %object\n"
    ".globl g_4ce6f\n.set g_4ce6f, str_pool_4c9df + 0x490\n.type g_4ce6f, %object\n"
    ".globl g_4ceb9\n.set g_4ceb9, str_pool_4c9df + 0x4da\n.type g_4ceb9, %object\n"
    ".globl g_4cee8\n.set g_4cee8, str_pool_4c9df + 0x509\n.type g_4cee8, %object\n"
    ".globl g_4cf17\n.set g_4cf17, str_pool_4c9df + 0x538\n.type g_4cf17, %object\n"
    ".globl g_4cf5d\n.set g_4cf5d, str_pool_4c9df + 0x57e\n.type g_4cf5d, %object\n"
    ".globl g_4cf9c\n.set g_4cf9c, str_pool_4c9df + 0x5bd\n.type g_4cf9c, %object\n"
    ".globl g_4cfd5\n.set g_4cfd5, str_pool_4c9df + 0x5f6\n.type g_4cfd5, %object\n"
    ".globl g_4d014\n.set g_4d014, str_pool_4c9df + 0x635\n.type g_4d014, %object\n"
    ".globl g_4d056\n.set g_4d056, str_pool_4c9df + 0x677\n.type g_4d056, %object\n"
    ".globl g_4d089\n.set g_4d089, str_pool_4c9df + 0x6aa\n.type g_4d089, %object\n"
    ".globl g_4d0cb\n.set g_4d0cb, str_pool_4c9df + 0x6ec\n.type g_4d0cb, %object\n"
    ".globl g_4d0dc\n.set g_4d0dc, str_pool_4c9df + 0x6fd\n.type g_4d0dc, %object\n"
    ".globl g_4d0e2\n.set g_4d0e2, str_pool_4c9df + 0x703\n.type g_4d0e2, %object\n"
    ".globl g_4d118\n.set g_4d118, str_pool_4c9df + 0x739\n.type g_4d118, %object\n"
    ".globl g_4d14c\n.set g_4d14c, str_pool_4c9df + 0x76d\n.type g_4d14c, %object\n"
    ".globl g_4d190\n.set g_4d190, str_pool_4c9df + 0x7b1\n.type g_4d190, %object\n"
    ".globl g_4d1dc\n.set g_4d1dc, str_pool_4c9df + 0x7fd\n.type g_4d1dc, %object\n"
    ".globl g_4d221\n.set g_4d221, str_pool_4c9df + 0x842\n.type g_4d221, %object\n"
    ".globl g_4d265\n.set g_4d265, str_pool_4c9df + 0x886\n.type g_4d265, %object\n"
    ".globl g_4d2a3\n.set g_4d2a3, str_pool_4c9df + 0x8c4\n.type g_4d2a3, %object\n"
    ".globl g_4d2d1\n.set g_4d2d1, str_pool_4c9df + 0x8f2\n.type g_4d2d1, %object\n"
    ".globl g_4d31f\n.set g_4d31f, str_pool_4c9df + 0x940\n.type g_4d31f, %object\n"
    ".globl g_4d323\n.set g_4d323, str_pool_4c9df + 0x944\n.type g_4d323, %object\n"
    ".globl g_4d368\n.set g_4d368, str_pool_4c9df + 0x989\n.type g_4d368, %object\n"
    ".globl g_4d3aa\n.set g_4d3aa, str_pool_4c9df + 0x9cb\n.type g_4d3aa, %object\n"
    ".globl g_4d3ec\n.set g_4d3ec, str_pool_4c9df + 0xa0d\n.type g_4d3ec, %object\n"
    ".globl g_4d423\n.set g_4d423, str_pool_4c9df + 0xa44\n.type g_4d423, %object\n"
    ".globl g_4d461\n.set g_4d461, str_pool_4c9df + 0xa82\n.type g_4d461, %object\n"
    ".globl g_4d499\n.set g_4d499, str_pool_4c9df + 0xaba\n.type g_4d499, %object\n"
    ".globl g_4d4d9\n.set g_4d4d9, str_pool_4c9df + 0xafa\n.type g_4d4d9, %object\n"
    ".globl g_4d52c\n.set g_4d52c, str_pool_4c9df + 0xb4d\n.type g_4d52c, %object\n"
    ".globl g_4d53b\n.set g_4d53b, str_pool_4c9df + 0xb5c\n.type g_4d53b, %object\n"
    ".globl g_4d54a\n.set g_4d54a, str_pool_4c9df + 0xb6b\n.type g_4d54a, %object\n"
    ".globl g_4d559\n.set g_4d559, str_pool_4c9df + 0xb7a\n.type g_4d559, %object\n"
    ".globl g_4d568\n.set g_4d568, str_pool_4c9df + 0xb89\n.type g_4d568, %object\n"
    ".globl g_4d577\n.set g_4d577, str_pool_4c9df + 0xb98\n.type g_4d577, %object\n"
    ".globl g_4d586\n.set g_4d586, str_pool_4c9df + 0xba7\n.type g_4d586, %object\n"
    ".globl g_4d595\n.set g_4d595, str_pool_4c9df + 0xbb6\n.type g_4d595, %object\n"
    ".globl g_4d5a4\n.set g_4d5a4, str_pool_4c9df + 0xbc5\n.type g_4d5a4, %object\n"
    ".globl g_4d5a9\n.set g_4d5a9, str_pool_4c9df + 0xbca\n.type g_4d5a9, %object\n"
    ".globl g_4d5b8\n.set g_4d5b8, str_pool_4c9df + 0xbd9\n.type g_4d5b8, %object\n"
    ".globl g_4d5c7\n.set g_4d5c7, str_pool_4c9df + 0xbe8\n.type g_4d5c7, %object\n"
    ".globl g_4d618\n.set g_4d618, str_pool_4c9df + 0xc39\n.type g_4d618, %object\n"
    ".globl g_4d61a\n.set g_4d61a, str_pool_4c9df + 0xc3b\n.type g_4d61a, %object\n"
    ".globl g_4d663\n.set g_4d663, str_pool_4c9df + 0xc84\n.type g_4d663, %object\n"
    ".globl g_4d6ab\n.set g_4d6ab, str_pool_4c9df + 0xccc\n.type g_4d6ab, %object\n"
    ".globl g_4d6f0\n.set g_4d6f0, str_pool_4c9df + 0xd11\n.type g_4d6f0, %object\n"
    ".globl g_4d738\n.set g_4d738, str_pool_4c9df + 0xd59\n.type g_4d738, %object\n"
    ".globl g_4d77b\n.set g_4d77b, str_pool_4c9df + 0xd9c\n.type g_4d77b, %object\n"
    ".globl g_4d7c4\n.set g_4d7c4, str_pool_4c9df + 0xde5\n.type g_4d7c4, %object\n"
    ".globl g_4d811\n.set g_4d811, str_pool_4c9df + 0xe32\n.type g_4d811, %object\n"
    ".globl g_4d85d\n.set g_4d85d, str_pool_4c9df + 0xe7e\n.type g_4d85d, %object\n"
    ".globl g_4d898\n.set g_4d898, str_pool_4c9df + 0xeb9\n.type g_4d898, %object\n"
    ".globl g_4d8d6\n.set g_4d8d6, str_pool_4c9df + 0xef7\n.type g_4d8d6, %object\n"
    ".globl g_4d913\n.set g_4d913, str_pool_4c9df + 0xf34\n.type g_4d913, %object\n"
    ".globl g_4d961\n.set g_4d961, str_pool_4c9df + 0xf82\n.type g_4d961, %object\n"
    ".globl g_4d965\n.set g_4d965, str_pool_4c9df + 0xf86\n.type g_4d965, %object\n"
    ".globl g_4d96f\n.set g_4d96f, str_pool_4c9df + 0xf90\n.type g_4d96f, %object\n"
    ".globl g_4d972\n.set g_4d972, str_pool_4c9df + 0xf93\n.type g_4d972, %object\n"
    ".globl g_4d9c2\n.set g_4d9c2, str_pool_4c9df + 0xfe3\n.type g_4d9c2, %object\n"
    ".globl g_4da10\n.set g_4da10, str_pool_4c9df + 0x1031\n.type g_4da10, %object\n"
    ".globl g_4da48\n.set g_4da48, str_pool_4c9df + 0x1069\n.type g_4da48, %object\n"
    ".globl g_4da84\n.set g_4da84, str_pool_4c9df + 0x10a5\n.type g_4da84, %object\n"
    ".globl g_4daa0\n.set g_4daa0, str_pool_4c9df + 0x10c1\n.type g_4daa0, %object\n"
    ".globl g_4dab5\n.set g_4dab5, str_pool_4c9df + 0x10d6\n.type g_4dab5, %object\n"
    ".globl g_4daca\n.set g_4daca, str_pool_4c9df + 0x10eb\n.type g_4daca, %object\n"
    ".globl g_4dadf\n.set g_4dadf, str_pool_4c9df + 0x1100\n.type g_4dadf, %object\n"
    ".globl g_4daf4\n.set g_4daf4, str_pool_4c9df + 0x1115\n.type g_4daf4, %object\n"
    ".globl g_4db09\n.set g_4db09, str_pool_4c9df + 0x112a\n.type g_4db09, %object\n"
    ".globl g_4db1e\n.set g_4db1e, str_pool_4c9df + 0x113f\n.type g_4db1e, %object\n"
    ".globl g_4db33\n.set g_4db33, str_pool_4c9df + 0x1154\n.type g_4db33, %object\n"
    ".globl g_4db48\n.set g_4db48, str_pool_4c9df + 0x1169\n.type g_4db48, %object\n"
    ".globl g_4db50\n.set g_4db50, str_pool_4c9df + 0x1171\n.type g_4db50, %object\n"
    ".globl g_4db65\n.set g_4db65, str_pool_4c9df + 0x1186\n.type g_4db65, %object\n"
    ".globl g_4db86\n.set g_4db86, str_pool_4c9df + 0x11a7\n.type g_4db86, %object\n"
    ".globl g_4db9b\n.set g_4db9b, str_pool_4c9df + 0x11bc\n.type g_4db9b, %object\n"
    ".globl g_4dbce\n.set g_4dbce, str_pool_4c9df + 0x11ef\n.type g_4dbce, %object\n"
    ".globl g_4dbef\n.set g_4dbef, str_pool_4c9df + 0x1210\n.type g_4dbef, %object\n"
    ".globl g_4dc13\n.set g_4dc13, str_pool_4c9df + 0x1234\n.type g_4dc13, %object\n"
    ".globl g_4dc2b\n.set g_4dc2b, str_pool_4c9df + 0x124c\n.type g_4dc2b, %object\n"
    ".globl g_4dc4a\n.set g_4dc4a, str_pool_4c9df + 0x126b\n.type g_4dc4a, %object\n"
    ".globl g_4dc6a\n.set g_4dc6a, str_pool_4c9df + 0x128b\n.type g_4dc6a, %object\n"
    ".globl g_4dc76\n.set g_4dc76, str_pool_4c9df + 0x1297\n.type g_4dc76, %object\n"
    ".globl g_4dcad\n.set g_4dcad, str_pool_4c9df + 0x12ce\n.type g_4dcad, %object\n"
    ".globl g_4dcc5\n.set g_4dcc5, str_pool_4c9df + 0x12e6\n.type g_4dcc5, %object\n"
    ".globl g_4dcfc\n.set g_4dcfc, str_pool_4c9df + 0x131d\n.type g_4dcfc, %object\n"
    ".globl g_4dd15\n.set g_4dd15, str_pool_4c9df + 0x1336\n.type g_4dd15, %object\n"
    ".globl g_4dd61\n.set g_4dd61, str_pool_4c9df + 0x1382\n.type g_4dd61, %object\n"
    ".globl g_4dda9\n.set g_4dda9, str_pool_4c9df + 0x13ca\n.type g_4dda9, %object\n"
    ".globl g_4ddf9\n.set g_4ddf9, str_pool_4c9df + 0x141a\n.type g_4ddf9, %object\n"
    ".globl g_4de49\n.set g_4de49, str_pool_4c9df + 0x146a\n.type g_4de49, %object\n"
    ".globl g_4de99\n.set g_4de99, str_pool_4c9df + 0x14ba\n.type g_4de99, %object\n"
);
const char g_4fccd[11] = "AZXWVRHYLO";
const char g_4fed2[9] = "Hacking?";
const char g_525b7[14] = "DATA\\INFO.TXT";
static const char __attribute__((used)) str_pool_530f5[16] = "GuimO\0GUIMO.SET";
__asm__(
    ".globl g_530f5\n.set g_530f5, str_pool_530f5 + 0x0\n.type g_530f5, %object\n"
    ".globl g_530fb\n.set g_530fb, str_pool_530f5 + 0x6\n.type g_530fb, %object\n"
);
static const char __attribute__((used)) str_pool_532f5[428] = "play\0setup\0order\0exit\0DATA\\MAINMENU.SPR\0DATA\\MENUOPT.SPB\0DATA\\MAINMENU.RGB\0DATA\\JACKFONT.SPB\0DATA\\DISK.SPR\0DATA\\GUIMOTIT.SPR\0DATA\\SPIN.SPB\0DATA\\JACKLOGO.SPR\0DATA\\WATPLASM.SPB\0DATA\\INTRO00.SPR\0DATA\\INTRO01.SPB\0DATA\\INTRO00\0DATA\\INTRO00.RGB\0DATA\\GUIMO.RGB\0DATA\\JACKLOGO.RGB\0DATA\\GUIMOTIT.RGB\0DATA\\DISK.RGB\0DATA\\WATPAL%d.RGB\0DATA\\\0.WAV\0Error loading sound effects from control!\r\n\0DATA\\INTRO.MOD\0Error loading music from control!\r\n";
__asm__(
    ".globl g_532f5\n.set g_532f5, str_pool_532f5 + 0x0\n.type g_532f5, %object\n"
    ".globl g_532fa\n.set g_532fa, str_pool_532f5 + 0x5\n.type g_532fa, %object\n"
    ".globl g_53300\n.set g_53300, str_pool_532f5 + 0xb\n.type g_53300, %object\n"
    ".globl g_53306\n.set g_53306, str_pool_532f5 + 0x11\n.type g_53306, %object\n"
    ".globl g_5330b\n.set g_5330b, str_pool_532f5 + 0x16\n.type g_5330b, %object\n"
    ".globl g_5331d\n.set g_5331d, str_pool_532f5 + 0x28\n.type g_5331d, %object\n"
    ".globl g_5332e\n.set g_5332e, str_pool_532f5 + 0x39\n.type g_5332e, %object\n"
    ".globl g_53340\n.set g_53340, str_pool_532f5 + 0x4b\n.type g_53340, %object\n"
    ".globl g_53352\n.set g_53352, str_pool_532f5 + 0x5d\n.type g_53352, %object\n"
    ".globl g_53360\n.set g_53360, str_pool_532f5 + 0x6b\n.type g_53360, %object\n"
    ".globl g_53372\n.set g_53372, str_pool_532f5 + 0x7d\n.type g_53372, %object\n"
    ".globl g_53380\n.set g_53380, str_pool_532f5 + 0x8b\n.type g_53380, %object\n"
    ".globl g_53392\n.set g_53392, str_pool_532f5 + 0x9d\n.type g_53392, %object\n"
    ".globl g_533a4\n.set g_533a4, str_pool_532f5 + 0xaf\n.type g_533a4, %object\n"
    ".globl g_533b5\n.set g_533b5, str_pool_532f5 + 0xc0\n.type g_533b5, %object\n"
    ".globl g_533c6\n.set g_533c6, str_pool_532f5 + 0xd1\n.type g_533c6, %object\n"
    ".globl g_533d3\n.set g_533d3, str_pool_532f5 + 0xde\n.type g_533d3, %object\n"
    ".globl g_533e4\n.set g_533e4, str_pool_532f5 + 0xef\n.type g_533e4, %object\n"
    ".globl g_533f3\n.set g_533f3, str_pool_532f5 + 0xfe\n.type g_533f3, %object\n"
    ".globl g_53405\n.set g_53405, str_pool_532f5 + 0x110\n.type g_53405, %object\n"
    ".globl g_53417\n.set g_53417, str_pool_532f5 + 0x122\n.type g_53417, %object\n"
    ".globl g_53425\n.set g_53425, str_pool_532f5 + 0x130\n.type g_53425, %object\n"
    ".globl g_53437\n.set g_53437, str_pool_532f5 + 0x142\n.type g_53437, %object\n"
    ".globl g_5343d\n.set g_5343d, str_pool_532f5 + 0x148\n.type g_5343d, %object\n"
    ".globl g_53442\n.set g_53442, str_pool_532f5 + 0x14d\n.type g_53442, %object\n"
    ".globl g_5346e\n.set g_5346e, str_pool_532f5 + 0x179\n.type g_5346e, %object\n"
    ".globl g_5347d\n.set g_5347d, str_pool_532f5 + 0x188\n.type g_5347d, %object\n"
);
static const char __attribute__((used)) str_pool_53c81[830] = "CDROM.DAT\0SURFACE\0FOREST\0FALLS\0CASTLE\0SHIP\0.MAP\0r+b\0                            Shareware Version 2.2\r\n\0                        Full Version 2.2\0 Nao Distribuir\r\n\0                Copyright (c) 1997 by Jack in the Box Computing\r\n\0                           web site\0 www.jackbox.com\r\n\0                             fax\0 +55 (51)343-3300\r\n\0                         e-mail\0 webmaster@jackbox.com\r\n\0                           e-mail\0 order@jackbox.com\r\n\0          Publicacao, Distribuicao e Suporte Tecnico: Soft Logic LTDA\r\n\0         Av. Antartico, 249 - Sao Bernardo do Campo/SP - CEP 09726 150\r\n\0                         web site \0www.softlogic.com.br\r\n\0                               PABX \0(011)414-6855\r\n\0                       e-mail \0softlogic@softlogic.com.br\r\n\0File \"ORDER.TXT\" saved! Read it and send to the address above!\r\n";
__asm__(
    ".globl g_53c81\n.set g_53c81, str_pool_53c81 + 0x0\n.type g_53c81, %object\n"
    ".globl g_53c8b\n.set g_53c8b, str_pool_53c81 + 0xa\n.type g_53c8b, %object\n"
    ".globl g_53c93\n.set g_53c93, str_pool_53c81 + 0x12\n.type g_53c93, %object\n"
    ".globl g_53c9a\n.set g_53c9a, str_pool_53c81 + 0x19\n.type g_53c9a, %object\n"
    ".globl g_53ca0\n.set g_53ca0, str_pool_53c81 + 0x1f\n.type g_53ca0, %object\n"
    ".globl g_53ca7\n.set g_53ca7, str_pool_53c81 + 0x26\n.type g_53ca7, %object\n"
    ".globl g_53cac\n.set g_53cac, str_pool_53c81 + 0x2b\n.type g_53cac, %object\n"
    ".globl g_53cb1\n.set g_53cb1, str_pool_53c81 + 0x30\n.type g_53cb1, %object\n"
    ".globl g_53cb5\n.set g_53cb5, str_pool_53c81 + 0x34\n.type g_53cb5, %object\n"
    ".globl g_53ce9\n.set g_53ce9, str_pool_53c81 + 0x68\n.type g_53ce9, %object\n"
    ".globl g_53d12\n.set g_53d12, str_pool_53c81 + 0x91\n.type g_53d12, %object\n"
    ".globl g_53d24\n.set g_53d24, str_pool_53c81 + 0xa3\n.type g_53d24, %object\n"
    ".globl g_53d66\n.set g_53d66, str_pool_53c81 + 0xe5\n.type g_53d66, %object\n"
    ".globl g_53d8a\n.set g_53d8a, str_pool_53c81 + 0x109\n.type g_53d8a, %object\n"
    ".globl g_53d9d\n.set g_53d9d, str_pool_53c81 + 0x11c\n.type g_53d9d, %object\n"
    ".globl g_53dbe\n.set g_53dbe, str_pool_53c81 + 0x13d\n.type g_53dbe, %object\n"
    ".globl g_53dd2\n.set g_53dd2, str_pool_53c81 + 0x151\n.type g_53dd2, %object\n"
    ".globl g_53df2\n.set g_53df2, str_pool_53c81 + 0x171\n.type g_53df2, %object\n"
    ".globl g_53e0b\n.set g_53e0b, str_pool_53c81 + 0x18a\n.type g_53e0b, %object\n"
    ".globl g_53e2d\n.set g_53e2d, str_pool_53c81 + 0x1ac\n.type g_53e2d, %object\n"
    ".globl g_53e42\n.set g_53e42, str_pool_53c81 + 0x1c1\n.type g_53e42, %object\n"
    ".globl g_53e8a\n.set g_53e8a, str_pool_53c81 + 0x209\n.type g_53e8a, %object\n"
    ".globl g_53ed3\n.set g_53ed3, str_pool_53c81 + 0x252\n.type g_53ed3, %object\n"
    ".globl g_53ef6\n.set g_53ef6, str_pool_53c81 + 0x275\n.type g_53ef6, %object\n"
    ".globl g_53f0d\n.set g_53f0d, str_pool_53c81 + 0x28c\n.type g_53f0d, %object\n"
    ".globl g_53f32\n.set g_53f32, str_pool_53c81 + 0x2b1\n.type g_53f32, %object\n"
    ".globl g_53f42\n.set g_53f42, str_pool_53c81 + 0x2c1\n.type g_53f42, %object\n"
    ".globl g_53f61\n.set g_53f61, str_pool_53c81 + 0x2e0\n.type g_53f61, %object\n"
    ".globl g_53f7e\n.set g_53f7e, str_pool_53c81 + 0x2fd\n.type g_53f7e, %object\n"
);
static const char __attribute__((used)) str_pool_55877[131] = "select\0activate\0%sSELECT%d.RGB\0%sSELECT%d.SPR\0%sLOAD.RGB\0%sLOAD.SPR\0%sSAVE.RGB\0%sSAVE.SPR\0%sARROWS.RGB\0%sARROWS.SPR\0DATA\\BREAK.MOD";
__asm__(
    ".globl g_55877\n.set g_55877, str_pool_55877 + 0x0\n.type g_55877, %object\n"
    ".globl g_5587e\n.set g_5587e, str_pool_55877 + 0x7\n.type g_5587e, %object\n"
    ".globl g_55887\n.set g_55887, str_pool_55877 + 0x10\n.type g_55887, %object\n"
    ".globl g_55896\n.set g_55896, str_pool_55877 + 0x1f\n.type g_55896, %object\n"
    ".globl g_558a5\n.set g_558a5, str_pool_55877 + 0x2e\n.type g_558a5, %object\n"
    ".globl g_558b0\n.set g_558b0, str_pool_55877 + 0x39\n.type g_558b0, %object\n"
    ".globl g_558bb\n.set g_558bb, str_pool_55877 + 0x44\n.type g_558bb, %object\n"
    ".globl g_558c6\n.set g_558c6, str_pool_55877 + 0x4f\n.type g_558c6, %object\n"
    ".globl g_558d1\n.set g_558d1, str_pool_55877 + 0x5a\n.type g_558d1, %object\n"
    ".globl g_558de\n.set g_558de, str_pool_55877 + 0x67\n.type g_558de, %object\n"
    ".globl g_558eb\n.set g_558eb, str_pool_55877 + 0x74\n.type g_558eb, %object\n"
);
static const char __attribute__((used)) str_pool_5786c[106] = "-NOSOUND\0-LOWMEM\0-HELP\0/HELP\0-H\0/H\0-O\0/O\0-?\0/?\0-OPTIONS\0\nUsage: guimo [-nosound] [-nojoystick] [-lowmem]\n";
__asm__(
    ".globl g_5786c\n.set g_5786c, str_pool_5786c + 0x0\n.type g_5786c, %object\n"
    ".globl g_57875\n.set g_57875, str_pool_5786c + 0x9\n.type g_57875, %object\n"
    ".globl g_5787d\n.set g_5787d, str_pool_5786c + 0x11\n.type g_5787d, %object\n"
    ".globl g_57883\n.set g_57883, str_pool_5786c + 0x17\n.type g_57883, %object\n"
    ".globl g_57889\n.set g_57889, str_pool_5786c + 0x1d\n.type g_57889, %object\n"
    ".globl g_5788c\n.set g_5788c, str_pool_5786c + 0x20\n.type g_5788c, %object\n"
    ".globl g_5788f\n.set g_5788f, str_pool_5786c + 0x23\n.type g_5788f, %object\n"
    ".globl g_57892\n.set g_57892, str_pool_5786c + 0x26\n.type g_57892, %object\n"
    ".globl g_57895\n.set g_57895, str_pool_5786c + 0x29\n.type g_57895, %object\n"
    ".globl g_57898\n.set g_57898, str_pool_5786c + 0x2c\n.type g_57898, %object\n"
    ".globl g_5789b\n.set g_5789b, str_pool_5786c + 0x2f\n.type g_5789b, %object\n"
    ".globl g_578a4\n.set g_578a4, str_pool_5786c + 0x38\n.type g_578a4, %object\n"
);
static const char __attribute__((used)) str_pool_57bea[68] = "letter.wav\0backspc.wav\0%d\0\0Your Score:\0Enter your name!\0_\0Anonymous";
__asm__(
    ".globl g_57bea\n.set g_57bea, str_pool_57bea + 0x0\n.type g_57bea, %object\n"
    ".globl g_57bf5\n.set g_57bf5, str_pool_57bea + 0xb\n.type g_57bf5, %object\n"
    ".globl g_57c01\n.set g_57c01, str_pool_57bea + 0x17\n.type g_57c01, %object\n"
    ".globl g_57c04\n.set g_57c04, str_pool_57bea + 0x1a\n.type g_57c04, %object\n"
    ".globl g_57c05\n.set g_57c05, str_pool_57bea + 0x1b\n.type g_57c05, %object\n"
    ".globl g_57c11\n.set g_57c11, str_pool_57bea + 0x27\n.type g_57c11, %object\n"
    ".globl g_57c22\n.set g_57c22, str_pool_57bea + 0x38\n.type g_57c22, %object\n"
    ".globl g_57c24\n.set g_57c24, str_pool_57bea + 0x3a\n.type g_57c24, %object\n"
    ".globl g_57c28\n.set g_57c28, str_pool_57bea + 0x3e\n.type g_57c28, %object\n"
    ".globl g_57c2c\n.set g_57c2c, str_pool_57bea + 0x42\n.type g_57c2c, %object\n"
);
static const char __attribute__((used)) str_pool_58f0f[25] = "HISCORES\n \n\0\n\0%d\n\0\n \n\0\n_";
__asm__(
    ".globl g_58f0f\n.set g_58f0f, str_pool_58f0f + 0x0\n.type g_58f0f, %object\n"
    ".globl g_58f13\n.set g_58f13, str_pool_58f0f + 0x4\n.type g_58f13, %object\n"
    ".globl g_58f17\n.set g_58f17, str_pool_58f0f + 0x8\n.type g_58f17, %object\n"
    ".globl g_58f1b\n.set g_58f1b, str_pool_58f0f + 0xc\n.type g_58f1b, %object\n"
    ".globl g_58f1d\n.set g_58f1d, str_pool_58f0f + 0xe\n.type g_58f1d, %object\n"
    ".globl g_58f21\n.set g_58f21, str_pool_58f0f + 0x12\n.type g_58f21, %object\n"
    ".globl g_58f25\n.set g_58f25, str_pool_58f0f + 0x16\n.type g_58f25, %object\n"
);
static const char __attribute__((used)) str_pool_5993c[35] = "Score %d\0Player Rate %d%%\0Total %d";
__asm__(
    ".globl g_5993c\n.set g_5993c, str_pool_5993c + 0x0\n.type g_5993c, %object\n"
    ".globl g_59945\n.set g_59945, str_pool_5993c + 0x9\n.type g_59945, %object\n"
    ".globl g_59956\n.set g_59956, str_pool_5993c + 0x1a\n.type g_59956, %object\n"
);
static const char __attribute__((used)) str_pool_5a79c[27] = "Hmrs`kkhmf\0%s%d%%\0........";
__asm__(
    ".globl g_5a79c\n.set g_5a79c, str_pool_5a79c + 0x0\n.type g_5a79c, %object\n"
    ".globl g_5a7a7\n.set g_5a7a7, str_pool_5a79c + 0xb\n.type g_5a7a7, %object\n"
    ".globl g_5a7ae\n.set g_5a7ae, str_pool_5a79c + 0x12\n.type g_5a7ae, %object\n"
);
static const char __attribute__((used)) str_pool_5b03c[75] = "SHOT%02d.SPR\0SHOT%02d.RGB\0Deekore Ruins\0Orongo Falls\0Ghost Castle\0StarGate";
__asm__(
    ".globl g_5b03c\n.set g_5b03c, str_pool_5b03c + 0x0\n.type g_5b03c, %object\n"
    ".globl g_5b049\n.set g_5b049, str_pool_5b03c + 0xd\n.type g_5b049, %object\n"
    ".globl g_5b056\n.set g_5b056, str_pool_5b03c + 0x1a\n.type g_5b056, %object\n"
    ".globl g_5b064\n.set g_5b064, str_pool_5b03c + 0x28\n.type g_5b064, %object\n"
    ".globl g_5b071\n.set g_5b071, str_pool_5b03c + 0x35\n.type g_5b071, %object\n"
    ".globl g_5b07e\n.set g_5b07e, str_pool_5b03c + 0x42\n.type g_5b07e, %object\n"
);
static const char __attribute__((used)) str_pool_5b83d[159] = "FINAL00.SPR\0FINAL01.SPR\0INTRO00.SPR\0INTRO01.SPB\0INTRO00\0INTRO00.RGB\0FINAL00.RGB\0FINAL01.RGB\0JACKFONT.SPB\0pause.wav\0FINAL.TXT\0CREDITS.TXT\0FINAL.MOD\0CREDITS.MOD";
__asm__(
    ".globl g_5b83d\n.set g_5b83d, str_pool_5b83d + 0x0\n.type g_5b83d, %object\n"
    ".globl g_5b849\n.set g_5b849, str_pool_5b83d + 0xc\n.type g_5b849, %object\n"
    ".globl g_5b855\n.set g_5b855, str_pool_5b83d + 0x18\n.type g_5b855, %object\n"
    ".globl g_5b861\n.set g_5b861, str_pool_5b83d + 0x24\n.type g_5b861, %object\n"
    ".globl g_5b86d\n.set g_5b86d, str_pool_5b83d + 0x30\n.type g_5b86d, %object\n"
    ".globl g_5b875\n.set g_5b875, str_pool_5b83d + 0x38\n.type g_5b875, %object\n"
    ".globl g_5b881\n.set g_5b881, str_pool_5b83d + 0x44\n.type g_5b881, %object\n"
    ".globl g_5b88d\n.set g_5b88d, str_pool_5b83d + 0x50\n.type g_5b88d, %object\n"
    ".globl g_5b899\n.set g_5b899, str_pool_5b83d + 0x5c\n.type g_5b899, %object\n"
    ".globl g_5b8a6\n.set g_5b8a6, str_pool_5b83d + 0x69\n.type g_5b8a6, %object\n"
    ".globl g_5b8b0\n.set g_5b8b0, str_pool_5b83d + 0x73\n.type g_5b8b0, %object\n"
    ".globl g_5b8ba\n.set g_5b8ba, str_pool_5b83d + 0x7d\n.type g_5b8ba, %object\n"
    ".globl g_5b8c6\n.set g_5b8c6, str_pool_5b83d + 0x89\n.type g_5b8c6, %object\n"
    ".globl g_5b8d0\n.set g_5b8d0, str_pool_5b83d + 0x93\n.type g_5b8d0, %object\n"
);
static const char __attribute__((used)) str_pool_5cf5c[17] = "\n\r%s\0%s\r\n\r\n\0%s\r\n";
__asm__(
    ".globl g_5cf5c\n.set g_5cf5c, str_pool_5cf5c + 0x0\n.type g_5cf5c, %object\n"
    ".globl g_5cf61\n.set g_5cf61, str_pool_5cf5c + 0x5\n.type g_5cf61, %object\n"
    ".globl g_5cf68\n.set g_5cf68, str_pool_5cf5c + 0xc\n.type g_5cf68, %object\n"
);
static const char __attribute__((used)) str_pool_5d041[144] = "Starting up Guimo...\n\r\0tofq`cd-o`j\0hvjnp/kcd\0`bshu`sd-c`s\0NQCDQ-SWS\0rdsshmfr-c`s\0VQHSBEF/[JQ\0l`mt`k-sws\0SNJDMR-SWS\0-nojoystick\0-nosound\0-lowmem";
__asm__(
    ".globl g_5d041\n.set g_5d041, str_pool_5d041 + 0x0\n.type g_5d041, %object\n"
    ".globl g_5d058\n.set g_5d058, str_pool_5d041 + 0x17\n.type g_5d058, %object\n"
    ".globl g_5d0b4\n.set g_5d0b4, str_pool_5d041 + 0x73\n.type g_5d0b4, %object\n"
    ".globl g_5d0c0\n.set g_5d0c0, str_pool_5d041 + 0x7f\n.type g_5d0c0, %object\n"
    ".globl g_5d0c9\n.set g_5d0c9, str_pool_5d041 + 0x88\n.type g_5d0c9, %object\n"
);
static const char __attribute__((used)) str_pool_5e688[15] = "BLASTER\0%hx\0%d";
__asm__(
    ".globl g_5e688\n.set g_5e688, str_pool_5e688 + 0x0\n.type g_5e688, %object\n"
    ".globl g_5e690\n.set g_5e690, str_pool_5e688 + 0x8\n.type g_5e690, %object\n"
    ".globl g_5e694\n.set g_5e694, str_pool_5e688 + 0xc\n.type g_5e694, %object\n"
);
static const char __attribute__((used)) str_pool_5fdfb[50] = "Could not lock appropriate memory.\0Out of memory!";
__asm__(
    ".globl g_5fdfb\n.set g_5fdfb, str_pool_5fdfb + 0x0\n.type g_5fdfb, %object\n"
    ".globl g_5fe0e\n.set g_5fe0e, str_pool_5fdfb + 0x13\n.type g_5fe0e, %object\n"
    ".globl g_5fe1e\n.set g_5fe1e, str_pool_5fdfb + 0x23\n.type g_5fe1e, %object\n"
);
static const char __attribute__((used)) str_pool_601d4[37] = "File not found!\0Invalid file format!";
__asm__(
    ".globl g_601d4\n.set g_601d4, str_pool_601d4 + 0x0\n.type g_601d4, %object\n"
    ".globl g_601e4\n.set g_601e4, str_pool_601d4 + 0x10\n.type g_601e4, %object\n"
);
static const char __attribute__((used)) str_pool_60347[101] = "Creative Voice File\0Not a valid .VOC file!\0Unsupported .VOC file version!\0Can't handle packed .VOCs!";
__asm__(
    ".globl g_60347\n.set g_60347, str_pool_60347 + 0x0\n.type g_60347, %object\n"
    ".globl g_6035b\n.set g_6035b, str_pool_60347 + 0x14\n.type g_6035b, %object\n"
    ".globl g_60372\n.set g_60372, str_pool_60347 + 0x2b\n.type g_60372, %object\n"
    ".globl g_60391\n.set g_60391, str_pool_60347 + 0x4a\n.type g_60391, %object\n"
);
static const char __attribute__((used)) str_pool_60694[28] = "WAVE\0Not a valid .WAV file!";
__asm__(
    ".globl g_60694\n.set g_60694, str_pool_60694 + 0x0\n.type g_60694, %object\n"
    ".globl g_60699\n.set g_60699, str_pool_60694 + 0x5\n.type g_60699, %object\n"
);
static const char __attribute__((used)) str_pool_60852[44] = "Error reading file!\0Seek error!\0Tell error!";
__asm__(
    ".globl g_60852\n.set g_60852, str_pool_60852 + 0x0\n.type g_60852, %object\n"
    ".globl g_60866\n.set g_60866, str_pool_60852 + 0x14\n.type g_60866, %object\n"
    ".globl g_60872\n.set g_60872, str_pool_60852 + 0x20\n.type g_60872, %object\n"
);
static const char __attribute__((used)) str_pool_647bf[71] = "Out of memory!\0File not found!\0M.K.\0FLT4\0M!K!\0006CHN\08CHN\0Bad .MOD file!";
__asm__(
    ".globl g_647bf\n.set g_647bf, str_pool_647bf + 0x0\n.type g_647bf, %object\n"
    ".globl g_647ce\n.set g_647ce, str_pool_647bf + 0xf\n.type g_647ce, %object\n"
    ".globl g_647de\n.set g_647de, str_pool_647bf + 0x1f\n.type g_647de, %object\n"
    ".globl g_647e3\n.set g_647e3, str_pool_647bf + 0x24\n.type g_647e3, %object\n"
    ".globl g_647e8\n.set g_647e8, str_pool_647bf + 0x29\n.type g_647e8, %object\n"
    ".globl g_647ed\n.set g_647ed, str_pool_647bf + 0x2e\n.type g_647ed, %object\n"
    ".globl g_647f2\n.set g_647f2, str_pool_647bf + 0x33\n.type g_647f2, %object\n"
    ".globl g_647f7\n.set g_647f7, str_pool_647bf + 0x38\n.type g_647f7, %object\n"
);

/* ---- Compatibility string aliases (g_11b54_msg) ---- */
__asm__(
    ".globl g_11b54_msg\n.set g_11b54_msg, g_11b54\n.type g_11b54_msg, %object\n"
);
