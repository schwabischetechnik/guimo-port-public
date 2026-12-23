/*
 * m32/data/vtables.c -- Exact 1997 DJGPP GCC 2.7.2 8-byte C++ vtables.
 * Layout: { int16_t delta; int16_t index; void *fn; }
 * Slot [0] = {0, 0, NULL}; Slot [1] = primary virtual step()/v0(); Slot [2..] = v1..
 */
#include <stddef.h>
#include <stdint.h>

#if defined(__SIZEOF_POINTER__) && __SIZEOF_POINTER__ != 4
#error "m32/data/vtables.c requires 32-bit ILP32 (-m32)"
#endif

typedef struct M32VtableSlot {
    int16_t delta;
    int16_t index;
    void (*fn)(void *self);
} M32VtableSlot;

_Static_assert(sizeof(M32VtableSlot) == 8, "DJGPP vtable slot must be 8 bytes");

/* External virtual method targets (resolved via upstream TUs + sym_aliases_m32.ld) */
extern void g_9940(void *self);
extern void g_1b7a0(void *self);
extern void g_1ccf4(void *self);
extern void g_1cd04(void *self);
extern void g_1cd14(void *self);
extern void g_1cd24(void *self);
extern void g_1ce74(void *self);
extern void g_1d114(void *self);
extern void g_1d668(void *self);
extern void g_1d828(void *self);
extern void g_1de88(void *self);
extern void g_1ede8(void *self);
extern void g_1f0b8(void *self);
extern void g_20008(void *self);
extern void g_201f8(void *self);
extern void g_202e8(void *self);
extern void g_21298(void *self);
extern void g_21388(void *self);
extern void g_214f8(void *self);
extern void g_216b8(void *self);
extern void g_21868(void *self);
extern void g_21a38(void *self);
extern void g_22a18(void *self);
extern void g_22b08(void *self);
extern void g_22d48(void *self);
extern void g_22f48(void *self);
extern void g_230f8(void *self);
extern void g_23ab8(void *self);
extern void g_23b08(void *self);
extern void g_244d8(void *self);
extern void g_24a98(void *self);
extern void g_24fe8(void *self);
extern void g_250f8(void *self);
extern void g_256b8(void *self);
extern void g_257d8(void *self);
extern void g_25968(void *self);
extern void g_26858(void *self);
extern void g_26a38(void *self);
extern void g_26c68(void *self);
extern void g_26d48(void *self);
extern void g_277e8(void *self);
extern void g_27a28(void *self);
extern void g_27cc8(void *self);
extern void g_28be8(void *self);
extern void g_29960(void *self);
extern void g_29ad0(void *self);
extern void g_2a3c0(void *self);
extern void g_2af50(void *self);
extern void g_2b1a0(void *self);
extern void g_2b414(void *self);
extern void g_2b504(void *self);
extern void g_2b5f4(void *self);
extern void g_2b6c4(void *self);
extern void g_2bb34(void *self);
extern void g_2bd24(void *self);
extern void g_2be84(void *self);
extern void g_2c0c4(void *self);
extern void g_2c254(void *self);
extern void g_2c3e4(void *self);
extern void g_2c994(void *self);
extern void g_2cb04(void *self);
extern void g_2cc94(void *self);
extern void g_2cf94(void *self);
extern void g_2d3e4(void *self);
extern void g_2d534(void *self);
extern void g_2da34(void *self);
extern void g_2dbd4(void *self);
extern void g_2e768(void *self);
extern void g_2e938(void *self);
extern void g_2ed88(void *self);
extern void g_2f0f8(void *self);
extern void g_2f348(void *self);
extern void g_2f638(void *self);
extern void g_2f918(void *self);
extern void g_2fb78(void *self);
extern void g_2fdb8(void *self);
extern void g_30018(void *self);
extern void g_30288(void *self);
extern void g_303d8(void *self);
extern void g_308b8(void *self);
extern void g_30dd8(void *self);
extern void g_30f38(void *self);
extern void g_31088(void *self);
extern void g_31458(void *self);
extern void g_31eb8(void *self);
extern void g_32078(void *self);
extern void g_321e8(void *self);
extern void g_32488(void *self);
extern void g_32608(void *self);
extern void g_327e8(void *self);
extern void g_332b8(void *self);
extern void g_33768(void *self);
extern void g_33e38(void *self);
extern void g_33f88(void *self);
extern void g_34118(void *self);
extern void g_343a8(void *self);
extern void g_347d8(void *self);
extern void g_34b08(void *self);
extern void g_34cf8(void *self);
extern void g_34f78(void *self);
extern void g_35278(void *self);
extern void g_35618(void *self);
extern void g_358a8(void *self);
extern void g_36048(void *self);
extern void g_36118(void *self);
extern void g_363b8(void *self);
extern void g_36658(void *self);
extern void g_368d8(void *self);
extern void g_36be8(void *self);
extern void g_36e08(void *self);
extern void g_3812c(void *self);
extern void g_38b5c(void *self);
extern void g_3903c(void *self);
extern void g_3953c(void *self);
extern void g_39b3c(void *self);
extern void g_3a09c(void *self);
extern void g_3a5bc(void *self);
extern void g_3ad7c(void *self);
extern void g_3b26c(void *self);
extern void g_3b76c(void *self);
extern void g_3c05c(void *self);
extern void g_3c2ac(void *self);
extern void g_3c7dc(void *self);
extern void g_3cefc(void *self);
extern void g_3d53c(void *self);
extern void g_3db5c(void *self);
extern void g_3ddcc(void *self);
extern void g_3e85c(void *self);
extern void g_3ef6c(void *self);
extern void g_3f63c(void *self);
extern void g_3fdcc(void *self);
extern void g_403dc(void *self);
extern void g_40acc(void *self);
extern void g_4111c(void *self);

const M32VtableSlot g_1aecc[2] = { {0, 0, NULL}, {0, 0, g_9940} };
__asm__(
    ".globl guimo_vtbl_1aecc\n.set guimo_vtbl_1aecc, g_1aecc\n.type guimo_vtbl_1aecc, %object\n"
);
const M32VtableSlot g_1cca0[2] = { {0, 0, NULL}, {0, 0, g_1b7a0} };
__asm__(
    ".globl guimo_vtbl_1cca0\n.set guimo_vtbl_1cca0, g_1cca0\n.type guimo_vtbl_1cca0, %object\n"
);
const M32VtableSlot g_1d5e4[7] = { {0, 0, NULL}, {0, 0, g_1d114}, {0, 0, g_1ce74}, {0, 0, g_1ccf4}, {0, 0, g_1cd04}, {0, 0, g_1cd14}, {0, 0, g_1cd24} };
__asm__(
    ".globl guimo_vtbl_1d5e4\n.set guimo_vtbl_1d5e4, g_1d5e4\n.type guimo_vtbl_1d5e4, %object\n"
);
static const M32VtableSlot __attribute__((used)) vtbl_bank_28c58[142] = {
    /* 0x28c58 */ {0, 0, NULL}, {0, 0, g_28be8}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_27cc8}, {0, 0, g_1ede8},
    /* 0x28c90 */ {0, 0, NULL}, {0, 0, g_27a28}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_26d48}, {0, 0, g_277e8},
    /* 0x28cc8 */ {0, 0, NULL}, {0, 0, g_26c68}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_1de88}, {0, 0, g_26a38},
    /* 0x28d00 */ {0, 0, NULL}, {0, 0, g_26858}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_1de88}, {0, 0, g_1ede8},
    /* 0x28d38 */ {0, 0, NULL}, {0, 0, g_257d8}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_25968}, {0, 0, g_1ede8},
    /* 0x28d70 */ {0, 0, NULL}, {0, 0, g_256b8}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_250f8}, {0, 0, g_1ede8},
    /* 0x28da8 */ {0, 0, NULL}, {0, 0, g_24fe8}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_1de88}, {0, 0, g_1ede8},
    /* 0x28de0 */ {0, 0, NULL}, {0, 0, g_24a98}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_1de88}, {0, 0, g_1ede8},
    /* 0x28e18 */ {0, 0, NULL}, {0, 0, g_244d8}, {0, 0, g_23b08}, {0, 0, g_1ccf4}, {0, 0, g_1cd04}, {0, 0, g_1cd14}, {0, 0, g_1cd24},
    /* 0x28e50 */ {0, 0, NULL}, {0, 0, g_23ab8}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_230f8}, {0, 0, g_1ede8},
    /* 0x28e88 */ {0, 0, NULL}, {0, 0, g_22f48}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_1de88}, {0, 0, g_1ede8},
    /* 0x28ec0 */ {0, 0, NULL}, {0, 0, g_22d48}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_1de88}, {0, 0, g_1ede8},
    /* 0x28ef8 */ {0, 0, NULL}, {0, 0, g_22b08}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_1de88}, {0, 0, g_1ede8},
    /* 0x28f30 */ {0, 0, NULL}, {0, 0, g_22a18}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_21a38}, {0, 0, g_1ede8},
    /* 0x28f68 */ {0, 0, NULL}, {0, 0, g_21868}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_1de88}, {0, 0, g_1ede8}, {0, 0, g_216b8},
    /* 0x28fa8 */ {0, 0, NULL}, {0, 0, g_214f8}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_1de88}, {0, 0, g_1ede8}, {0, 0, g_21388},
    /* 0x28fe8 */ {0, 0, NULL}, {0, 0, g_21298}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_202e8}, {0, 0, g_1ede8},
    /* 0x29020 */ {0, 0, NULL}, {0, 0, g_201f8}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_1de88}, {0, 0, g_1ede8},
    /* 0x29058 */ {0, 0, NULL}, {0, 0, g_20008}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_1f0b8}, {0, 0, g_1ede8},
    /* 0x29090 */ {0, 0, NULL}, {0, 0, g_1d114}, {0, 0, g_1ce74}, {0, 0, g_1d668}, {0, 0, g_1d828}, {0, 0, g_1de88}, {0, 0, g_1ede8},
};
__asm__(
    ".globl g_28c58\n.set g_28c58, vtbl_bank_28c58 + 0x0\n.type g_28c58, %object\n"
    ".globl guimo_vtbl_28c58\n.set guimo_vtbl_28c58, vtbl_bank_28c58 + 0x0\n.type guimo_vtbl_28c58, %object\n"
    ".globl g_28c90\n.set g_28c90, vtbl_bank_28c58 + 0x38\n.type g_28c90, %object\n"
    ".globl guimo_vtbl_28c90\n.set guimo_vtbl_28c90, vtbl_bank_28c58 + 0x38\n.type guimo_vtbl_28c90, %object\n"
    ".globl g_28cc8\n.set g_28cc8, vtbl_bank_28c58 + 0x70\n.type g_28cc8, %object\n"
    ".globl guimo_vtbl_28cc8\n.set guimo_vtbl_28cc8, vtbl_bank_28c58 + 0x70\n.type guimo_vtbl_28cc8, %object\n"
    ".globl g_28d00\n.set g_28d00, vtbl_bank_28c58 + 0xa8\n.type g_28d00, %object\n"
    ".globl guimo_vtbl_28d00\n.set guimo_vtbl_28d00, vtbl_bank_28c58 + 0xa8\n.type guimo_vtbl_28d00, %object\n"
    ".globl g_28d38\n.set g_28d38, vtbl_bank_28c58 + 0xe0\n.type g_28d38, %object\n"
    ".globl guimo_vtbl_28d38\n.set guimo_vtbl_28d38, vtbl_bank_28c58 + 0xe0\n.type guimo_vtbl_28d38, %object\n"
    ".globl g_28d70\n.set g_28d70, vtbl_bank_28c58 + 0x118\n.type g_28d70, %object\n"
    ".globl guimo_vtbl_28d70\n.set guimo_vtbl_28d70, vtbl_bank_28c58 + 0x118\n.type guimo_vtbl_28d70, %object\n"
    ".globl g_28da8\n.set g_28da8, vtbl_bank_28c58 + 0x150\n.type g_28da8, %object\n"
    ".globl guimo_vtbl_28da8\n.set guimo_vtbl_28da8, vtbl_bank_28c58 + 0x150\n.type guimo_vtbl_28da8, %object\n"
    ".globl g_28de0\n.set g_28de0, vtbl_bank_28c58 + 0x188\n.type g_28de0, %object\n"
    ".globl guimo_vtbl_28de0\n.set guimo_vtbl_28de0, vtbl_bank_28c58 + 0x188\n.type guimo_vtbl_28de0, %object\n"
    ".globl g_28e18\n.set g_28e18, vtbl_bank_28c58 + 0x1c0\n.type g_28e18, %object\n"
    ".globl guimo_vtbl_28e18\n.set guimo_vtbl_28e18, vtbl_bank_28c58 + 0x1c0\n.type guimo_vtbl_28e18, %object\n"
    ".globl g_28e50\n.set g_28e50, vtbl_bank_28c58 + 0x1f8\n.type g_28e50, %object\n"
    ".globl guimo_vtbl_28e50\n.set guimo_vtbl_28e50, vtbl_bank_28c58 + 0x1f8\n.type guimo_vtbl_28e50, %object\n"
    ".globl g_28e88\n.set g_28e88, vtbl_bank_28c58 + 0x230\n.type g_28e88, %object\n"
    ".globl guimo_vtbl_28e88\n.set guimo_vtbl_28e88, vtbl_bank_28c58 + 0x230\n.type guimo_vtbl_28e88, %object\n"
    ".globl g_28ec0\n.set g_28ec0, vtbl_bank_28c58 + 0x268\n.type g_28ec0, %object\n"
    ".globl guimo_vtbl_28ec0\n.set guimo_vtbl_28ec0, vtbl_bank_28c58 + 0x268\n.type guimo_vtbl_28ec0, %object\n"
    ".globl g_28ef8\n.set g_28ef8, vtbl_bank_28c58 + 0x2a0\n.type g_28ef8, %object\n"
    ".globl guimo_vtbl_28ef8\n.set guimo_vtbl_28ef8, vtbl_bank_28c58 + 0x2a0\n.type guimo_vtbl_28ef8, %object\n"
    ".globl g_28f30\n.set g_28f30, vtbl_bank_28c58 + 0x2d8\n.type g_28f30, %object\n"
    ".globl guimo_vtbl_28f30\n.set guimo_vtbl_28f30, vtbl_bank_28c58 + 0x2d8\n.type guimo_vtbl_28f30, %object\n"
    ".globl g_28f68\n.set g_28f68, vtbl_bank_28c58 + 0x310\n.type g_28f68, %object\n"
    ".globl guimo_vtbl_28f68\n.set guimo_vtbl_28f68, vtbl_bank_28c58 + 0x310\n.type guimo_vtbl_28f68, %object\n"
    ".globl g_28fa8\n.set g_28fa8, vtbl_bank_28c58 + 0x350\n.type g_28fa8, %object\n"
    ".globl guimo_vtbl_28fa8\n.set guimo_vtbl_28fa8, vtbl_bank_28c58 + 0x350\n.type guimo_vtbl_28fa8, %object\n"
    ".globl g_28fe8\n.set g_28fe8, vtbl_bank_28c58 + 0x390\n.type g_28fe8, %object\n"
    ".globl guimo_vtbl_28fe8\n.set guimo_vtbl_28fe8, vtbl_bank_28c58 + 0x390\n.type guimo_vtbl_28fe8, %object\n"
    ".globl g_29020\n.set g_29020, vtbl_bank_28c58 + 0x3c8\n.type g_29020, %object\n"
    ".globl guimo_vtbl_29020\n.set guimo_vtbl_29020, vtbl_bank_28c58 + 0x3c8\n.type guimo_vtbl_29020, %object\n"
    ".globl g_29058\n.set g_29058, vtbl_bank_28c58 + 0x400\n.type g_29058, %object\n"
    ".globl guimo_vtbl_29058\n.set guimo_vtbl_29058, vtbl_bank_28c58 + 0x400\n.type guimo_vtbl_29058, %object\n"
    ".globl g_29090\n.set g_29090, vtbl_bank_28c58 + 0x438\n.type g_29090, %object\n"
    ".globl guimo_vtbl_29090\n.set guimo_vtbl_29090, vtbl_bank_28c58 + 0x438\n.type guimo_vtbl_29090, %object\n"
);
static const M32VtableSlot __attribute__((used)) vtbl_bank_2b210[14] = {
    /* 0x2b210 */ {0, 0, NULL}, {0, 0, g_2b1a0}, {0, 0, g_1ce74}, {0, 0, g_29960}, {0, 0, g_29ad0}, {0, 0, g_2a3c0}, {0, 0, g_2af50},
    /* 0x2b248 */ {0, 0, NULL}, {0, 0, g_1d114}, {0, 0, g_1ce74}, {0, 0, g_29960}, {0, 0, g_29ad0}, {0, 0, g_2a3c0}, {0, 0, g_2af50},
};
__asm__(
    ".globl g_2b210\n.set g_2b210, vtbl_bank_2b210 + 0x0\n.type g_2b210, %object\n"
    ".globl guimo_vtbl_2b210\n.set guimo_vtbl_2b210, vtbl_bank_2b210 + 0x0\n.type guimo_vtbl_2b210, %object\n"
    ".globl g_2b248\n.set g_2b248, vtbl_bank_2b210 + 0x38\n.type g_2b248, %object\n"
    ".globl guimo_vtbl_2b248\n.set guimo_vtbl_2b248, vtbl_bank_2b210 + 0x38\n.type guimo_vtbl_2b248, %object\n"
);
static const M32VtableSlot __attribute__((used)) vtbl_bank_2e024[36] = {
    /* 0x2e024 */ {0, 0, NULL}, {0, 0, g_2dbd4},
    /* 0x2e034 */ {0, 0, NULL}, {0, 0, g_2da34},
    /* 0x2e044 */ {0, 0, NULL}, {0, 0, g_2d534},
    /* 0x2e054 */ {0, 0, NULL}, {0, 0, g_2d3e4},
    /* 0x2e064 */ {0, 0, NULL}, {0, 0, g_2cf94},
    /* 0x2e074 */ {0, 0, NULL}, {0, 0, g_2cc94},
    /* 0x2e084 */ {0, 0, NULL}, {0, 0, g_2cb04},
    /* 0x2e094 */ {0, 0, NULL}, {0, 0, g_2c994},
    /* 0x2e0a4 */ {0, 0, NULL}, {0, 0, g_2c3e4},
    /* 0x2e0b4 */ {0, 0, NULL}, {0, 0, g_2c254},
    /* 0x2e0c4 */ {0, 0, NULL}, {0, 0, g_2c0c4},
    /* 0x2e0d4 */ {0, 0, NULL}, {0, 0, g_2be84},
    /* 0x2e0e4 */ {0, 0, NULL}, {0, 0, g_2bd24},
    /* 0x2e0f4 */ {0, 0, NULL}, {0, 0, g_2bb34},
    /* 0x2e104 */ {0, 0, NULL}, {0, 0, g_2b6c4},
    /* 0x2e114 */ {0, 0, NULL}, {0, 0, g_2b5f4},
    /* 0x2e124 */ {0, 0, NULL}, {0, 0, g_2b504},
    /* 0x2e134 */ {0, 0, NULL}, {0, 0, g_2b414},
};
__asm__(
    ".globl g_2e024\n.set g_2e024, vtbl_bank_2e024 + 0x0\n.type g_2e024, %object\n"
    ".globl guimo_vtbl_2e024\n.set guimo_vtbl_2e024, vtbl_bank_2e024 + 0x0\n.type guimo_vtbl_2e024, %object\n"
    ".globl g_2e034\n.set g_2e034, vtbl_bank_2e024 + 0x10\n.type g_2e034, %object\n"
    ".globl guimo_vtbl_2e034\n.set guimo_vtbl_2e034, vtbl_bank_2e024 + 0x10\n.type guimo_vtbl_2e034, %object\n"
    ".globl g_2e044\n.set g_2e044, vtbl_bank_2e024 + 0x20\n.type g_2e044, %object\n"
    ".globl guimo_vtbl_2e044\n.set guimo_vtbl_2e044, vtbl_bank_2e024 + 0x20\n.type guimo_vtbl_2e044, %object\n"
    ".globl g_2e054\n.set g_2e054, vtbl_bank_2e024 + 0x30\n.type g_2e054, %object\n"
    ".globl guimo_vtbl_2e054\n.set guimo_vtbl_2e054, vtbl_bank_2e024 + 0x30\n.type guimo_vtbl_2e054, %object\n"
    ".globl g_2e064\n.set g_2e064, vtbl_bank_2e024 + 0x40\n.type g_2e064, %object\n"
    ".globl guimo_vtbl_2e064\n.set guimo_vtbl_2e064, vtbl_bank_2e024 + 0x40\n.type guimo_vtbl_2e064, %object\n"
    ".globl g_2e074\n.set g_2e074, vtbl_bank_2e024 + 0x50\n.type g_2e074, %object\n"
    ".globl guimo_vtbl_2e074\n.set guimo_vtbl_2e074, vtbl_bank_2e024 + 0x50\n.type guimo_vtbl_2e074, %object\n"
    ".globl g_2e084\n.set g_2e084, vtbl_bank_2e024 + 0x60\n.type g_2e084, %object\n"
    ".globl guimo_vtbl_2e084\n.set guimo_vtbl_2e084, vtbl_bank_2e024 + 0x60\n.type guimo_vtbl_2e084, %object\n"
    ".globl g_2e094\n.set g_2e094, vtbl_bank_2e024 + 0x70\n.type g_2e094, %object\n"
    ".globl guimo_vtbl_2e094\n.set guimo_vtbl_2e094, vtbl_bank_2e024 + 0x70\n.type guimo_vtbl_2e094, %object\n"
    ".globl g_2e0a4\n.set g_2e0a4, vtbl_bank_2e024 + 0x80\n.type g_2e0a4, %object\n"
    ".globl guimo_vtbl_2e0a4\n.set guimo_vtbl_2e0a4, vtbl_bank_2e024 + 0x80\n.type guimo_vtbl_2e0a4, %object\n"
    ".globl g_2e0b4\n.set g_2e0b4, vtbl_bank_2e024 + 0x90\n.type g_2e0b4, %object\n"
    ".globl guimo_vtbl_2e0b4\n.set guimo_vtbl_2e0b4, vtbl_bank_2e024 + 0x90\n.type guimo_vtbl_2e0b4, %object\n"
    ".globl g_2e0c4\n.set g_2e0c4, vtbl_bank_2e024 + 0xa0\n.type g_2e0c4, %object\n"
    ".globl guimo_vtbl_2e0c4\n.set guimo_vtbl_2e0c4, vtbl_bank_2e024 + 0xa0\n.type guimo_vtbl_2e0c4, %object\n"
    ".globl g_2e0d4\n.set g_2e0d4, vtbl_bank_2e024 + 0xb0\n.type g_2e0d4, %object\n"
    ".globl guimo_vtbl_2e0d4\n.set guimo_vtbl_2e0d4, vtbl_bank_2e024 + 0xb0\n.type guimo_vtbl_2e0d4, %object\n"
    ".globl g_2e0e4\n.set g_2e0e4, vtbl_bank_2e024 + 0xc0\n.type g_2e0e4, %object\n"
    ".globl guimo_vtbl_2e0e4\n.set guimo_vtbl_2e0e4, vtbl_bank_2e024 + 0xc0\n.type guimo_vtbl_2e0e4, %object\n"
    ".globl g_2e0f4\n.set g_2e0f4, vtbl_bank_2e024 + 0xd0\n.type g_2e0f4, %object\n"
    ".globl guimo_vtbl_2e0f4\n.set guimo_vtbl_2e0f4, vtbl_bank_2e024 + 0xd0\n.type guimo_vtbl_2e0f4, %object\n"
    ".globl g_2e104\n.set g_2e104, vtbl_bank_2e024 + 0xe0\n.type g_2e104, %object\n"
    ".globl guimo_vtbl_2e104\n.set guimo_vtbl_2e104, vtbl_bank_2e024 + 0xe0\n.type guimo_vtbl_2e104, %object\n"
    ".globl g_2e114\n.set g_2e114, vtbl_bank_2e024 + 0xf0\n.type g_2e114, %object\n"
    ".globl guimo_vtbl_2e114\n.set guimo_vtbl_2e114, vtbl_bank_2e024 + 0xf0\n.type guimo_vtbl_2e114, %object\n"
    ".globl g_2e124\n.set g_2e124, vtbl_bank_2e024 + 0x100\n.type g_2e124, %object\n"
    ".globl guimo_vtbl_2e124\n.set guimo_vtbl_2e124, vtbl_bank_2e024 + 0x100\n.type guimo_vtbl_2e124, %object\n"
    ".globl g_2e134\n.set g_2e134, vtbl_bank_2e024 + 0x110\n.type g_2e134, %object\n"
    ".globl guimo_vtbl_2e134\n.set guimo_vtbl_2e134, vtbl_bank_2e024 + 0x110\n.type guimo_vtbl_2e134, %object\n"
);
static const M32VtableSlot __attribute__((used)) vtbl_bank_36fb8[86] = {
    /* 0x36fb8 */ {0, 0, NULL}, {0, 0, g_36e08},
    /* 0x36fc8 */ {0, 0, NULL}, {0, 0, g_36be8},
    /* 0x36fd8 */ {0, 0, NULL}, {0, 0, g_368d8},
    /* 0x36fe8 */ {0, 0, NULL}, {0, 0, g_36658},
    /* 0x36ff8 */ {0, 0, NULL}, {0, 0, g_363b8},
    /* 0x37008 */ {0, 0, NULL}, {0, 0, g_36118},
    /* 0x37018 */ {0, 0, NULL}, {0, 0, g_36048},
    /* 0x37028 */ {0, 0, NULL}, {0, 0, g_358a8},
    /* 0x37038 */ {0, 0, NULL}, {0, 0, g_35618},
    /* 0x37048 */ {0, 0, NULL}, {0, 0, g_35278},
    /* 0x37058 */ {0, 0, NULL}, {0, 0, g_34f78},
    /* 0x37068 */ {0, 0, NULL}, {0, 0, g_34cf8},
    /* 0x37078 */ {0, 0, NULL}, {0, 0, g_34b08},
    /* 0x37088 */ {0, 0, NULL}, {0, 0, g_347d8},
    /* 0x37098 */ {0, 0, NULL}, {0, 0, g_343a8},
    /* 0x370a8 */ {0, 0, NULL}, {0, 0, g_34118},
    /* 0x370b8 */ {0, 0, NULL}, {0, 0, g_33f88},
    /* 0x370c8 */ {0, 0, NULL}, {0, 0, g_33e38},
    /* 0x370d8 */ {0, 0, NULL}, {0, 0, g_33768},
    /* 0x370e8 */ {0, 0, NULL}, {0, 0, g_332b8},
    /* 0x370f8 */ {0, 0, NULL}, {0, 0, g_31458},
    /* 0x37108 */ {0, 0, NULL}, {0, 0, g_32608},
    /* 0x37118 */ {0, 0, NULL}, {0, 0, g_32488},
    /* 0x37128 */ {0, 0, NULL}, {0, 0, g_321e8},
    /* 0x37138 */ {0, 0, NULL}, {0, 0, g_32078},
    /* 0x37148 */ {0, 0, NULL}, {0, 0, g_31eb8},
    /* 0x37158 */ {0, 0, NULL}, {0, 0, g_327e8},
    /* 0x37168 */ {0, 0, NULL}, {0, 0, g_31088},
    /* 0x37178 */ {0, 0, NULL}, {0, 0, g_30f38},
    /* 0x37188 */ {0, 0, NULL}, {0, 0, g_30dd8},
    /* 0x37198 */ {0, 0, NULL}, {0, 0, g_308b8},
    /* 0x371a8 */ {0, 0, NULL}, {0, 0, g_303d8},
    /* 0x371b8 */ {0, 0, NULL}, {0, 0, g_30288},
    /* 0x371c8 */ {0, 0, NULL}, {0, 0, g_30018},
    /* 0x371d8 */ {0, 0, NULL}, {0, 0, g_2fdb8},
    /* 0x371e8 */ {0, 0, NULL}, {0, 0, g_2fb78},
    /* 0x371f8 */ {0, 0, NULL}, {0, 0, g_2f918},
    /* 0x37208 */ {0, 0, NULL}, {0, 0, g_2f638},
    /* 0x37218 */ {0, 0, NULL}, {0, 0, g_2f348},
    /* 0x37228 */ {0, 0, NULL}, {0, 0, g_2f0f8},
    /* 0x37238 */ {0, 0, NULL}, {0, 0, g_2ed88},
    /* 0x37248 */ {0, 0, NULL}, {0, 0, g_2e938},
    /* 0x37258 */ {0, 0, NULL}, {0, 0, g_2e768},
};
__asm__(
    ".globl g_36fb8\n.set g_36fb8, vtbl_bank_36fb8 + 0x0\n.type g_36fb8, %object\n"
    ".globl guimo_vtbl_36fb8\n.set guimo_vtbl_36fb8, vtbl_bank_36fb8 + 0x0\n.type guimo_vtbl_36fb8, %object\n"
    ".globl g_36fc8\n.set g_36fc8, vtbl_bank_36fb8 + 0x10\n.type g_36fc8, %object\n"
    ".globl guimo_vtbl_36fc8\n.set guimo_vtbl_36fc8, vtbl_bank_36fb8 + 0x10\n.type guimo_vtbl_36fc8, %object\n"
    ".globl g_36fd8\n.set g_36fd8, vtbl_bank_36fb8 + 0x20\n.type g_36fd8, %object\n"
    ".globl guimo_vtbl_36fd8\n.set guimo_vtbl_36fd8, vtbl_bank_36fb8 + 0x20\n.type guimo_vtbl_36fd8, %object\n"
    ".globl g_36fe8\n.set g_36fe8, vtbl_bank_36fb8 + 0x30\n.type g_36fe8, %object\n"
    ".globl guimo_vtbl_36fe8\n.set guimo_vtbl_36fe8, vtbl_bank_36fb8 + 0x30\n.type guimo_vtbl_36fe8, %object\n"
    ".globl g_36ff8\n.set g_36ff8, vtbl_bank_36fb8 + 0x40\n.type g_36ff8, %object\n"
    ".globl guimo_vtbl_36ff8\n.set guimo_vtbl_36ff8, vtbl_bank_36fb8 + 0x40\n.type guimo_vtbl_36ff8, %object\n"
    ".globl g_37008\n.set g_37008, vtbl_bank_36fb8 + 0x50\n.type g_37008, %object\n"
    ".globl guimo_vtbl_37008\n.set guimo_vtbl_37008, vtbl_bank_36fb8 + 0x50\n.type guimo_vtbl_37008, %object\n"
    ".globl g_37018\n.set g_37018, vtbl_bank_36fb8 + 0x60\n.type g_37018, %object\n"
    ".globl guimo_vtbl_37018\n.set guimo_vtbl_37018, vtbl_bank_36fb8 + 0x60\n.type guimo_vtbl_37018, %object\n"
    ".globl g_37028\n.set g_37028, vtbl_bank_36fb8 + 0x70\n.type g_37028, %object\n"
    ".globl guimo_vtbl_37028\n.set guimo_vtbl_37028, vtbl_bank_36fb8 + 0x70\n.type guimo_vtbl_37028, %object\n"
    ".globl g_37038\n.set g_37038, vtbl_bank_36fb8 + 0x80\n.type g_37038, %object\n"
    ".globl guimo_vtbl_37038\n.set guimo_vtbl_37038, vtbl_bank_36fb8 + 0x80\n.type guimo_vtbl_37038, %object\n"
    ".globl g_37048\n.set g_37048, vtbl_bank_36fb8 + 0x90\n.type g_37048, %object\n"
    ".globl guimo_vtbl_37048\n.set guimo_vtbl_37048, vtbl_bank_36fb8 + 0x90\n.type guimo_vtbl_37048, %object\n"
    ".globl g_37058\n.set g_37058, vtbl_bank_36fb8 + 0xa0\n.type g_37058, %object\n"
    ".globl guimo_vtbl_37058\n.set guimo_vtbl_37058, vtbl_bank_36fb8 + 0xa0\n.type guimo_vtbl_37058, %object\n"
    ".globl g_37068\n.set g_37068, vtbl_bank_36fb8 + 0xb0\n.type g_37068, %object\n"
    ".globl guimo_vtbl_37068\n.set guimo_vtbl_37068, vtbl_bank_36fb8 + 0xb0\n.type guimo_vtbl_37068, %object\n"
    ".globl g_37078\n.set g_37078, vtbl_bank_36fb8 + 0xc0\n.type g_37078, %object\n"
    ".globl guimo_vtbl_37078\n.set guimo_vtbl_37078, vtbl_bank_36fb8 + 0xc0\n.type guimo_vtbl_37078, %object\n"
    ".globl g_37088\n.set g_37088, vtbl_bank_36fb8 + 0xd0\n.type g_37088, %object\n"
    ".globl guimo_vtbl_37088\n.set guimo_vtbl_37088, vtbl_bank_36fb8 + 0xd0\n.type guimo_vtbl_37088, %object\n"
    ".globl g_37098\n.set g_37098, vtbl_bank_36fb8 + 0xe0\n.type g_37098, %object\n"
    ".globl guimo_vtbl_37098\n.set guimo_vtbl_37098, vtbl_bank_36fb8 + 0xe0\n.type guimo_vtbl_37098, %object\n"
    ".globl g_370a8\n.set g_370a8, vtbl_bank_36fb8 + 0xf0\n.type g_370a8, %object\n"
    ".globl guimo_vtbl_370a8\n.set guimo_vtbl_370a8, vtbl_bank_36fb8 + 0xf0\n.type guimo_vtbl_370a8, %object\n"
    ".globl g_370b8\n.set g_370b8, vtbl_bank_36fb8 + 0x100\n.type g_370b8, %object\n"
    ".globl guimo_vtbl_370b8\n.set guimo_vtbl_370b8, vtbl_bank_36fb8 + 0x100\n.type guimo_vtbl_370b8, %object\n"
    ".globl g_370c8\n.set g_370c8, vtbl_bank_36fb8 + 0x110\n.type g_370c8, %object\n"
    ".globl guimo_vtbl_370c8\n.set guimo_vtbl_370c8, vtbl_bank_36fb8 + 0x110\n.type guimo_vtbl_370c8, %object\n"
    ".globl g_370d8\n.set g_370d8, vtbl_bank_36fb8 + 0x120\n.type g_370d8, %object\n"
    ".globl guimo_vtbl_370d8\n.set guimo_vtbl_370d8, vtbl_bank_36fb8 + 0x120\n.type guimo_vtbl_370d8, %object\n"
    ".globl g_370e8\n.set g_370e8, vtbl_bank_36fb8 + 0x130\n.type g_370e8, %object\n"
    ".globl guimo_vtbl_370e8\n.set guimo_vtbl_370e8, vtbl_bank_36fb8 + 0x130\n.type guimo_vtbl_370e8, %object\n"
    ".globl g_370f8\n.set g_370f8, vtbl_bank_36fb8 + 0x140\n.type g_370f8, %object\n"
    ".globl guimo_vtbl_370f8\n.set guimo_vtbl_370f8, vtbl_bank_36fb8 + 0x140\n.type guimo_vtbl_370f8, %object\n"
    ".globl g_37108\n.set g_37108, vtbl_bank_36fb8 + 0x150\n.type g_37108, %object\n"
    ".globl guimo_vtbl_37108\n.set guimo_vtbl_37108, vtbl_bank_36fb8 + 0x150\n.type guimo_vtbl_37108, %object\n"
    ".globl g_37118\n.set g_37118, vtbl_bank_36fb8 + 0x160\n.type g_37118, %object\n"
    ".globl guimo_vtbl_37118\n.set guimo_vtbl_37118, vtbl_bank_36fb8 + 0x160\n.type guimo_vtbl_37118, %object\n"
    ".globl g_37128\n.set g_37128, vtbl_bank_36fb8 + 0x170\n.type g_37128, %object\n"
    ".globl guimo_vtbl_37128\n.set guimo_vtbl_37128, vtbl_bank_36fb8 + 0x170\n.type guimo_vtbl_37128, %object\n"
    ".globl g_37138\n.set g_37138, vtbl_bank_36fb8 + 0x180\n.type g_37138, %object\n"
    ".globl guimo_vtbl_37138\n.set guimo_vtbl_37138, vtbl_bank_36fb8 + 0x180\n.type guimo_vtbl_37138, %object\n"
    ".globl g_37148\n.set g_37148, vtbl_bank_36fb8 + 0x190\n.type g_37148, %object\n"
    ".globl guimo_vtbl_37148\n.set guimo_vtbl_37148, vtbl_bank_36fb8 + 0x190\n.type guimo_vtbl_37148, %object\n"
    ".globl g_37158\n.set g_37158, vtbl_bank_36fb8 + 0x1a0\n.type g_37158, %object\n"
    ".globl guimo_vtbl_37158\n.set guimo_vtbl_37158, vtbl_bank_36fb8 + 0x1a0\n.type guimo_vtbl_37158, %object\n"
    ".globl g_37168\n.set g_37168, vtbl_bank_36fb8 + 0x1b0\n.type g_37168, %object\n"
    ".globl guimo_vtbl_37168\n.set guimo_vtbl_37168, vtbl_bank_36fb8 + 0x1b0\n.type guimo_vtbl_37168, %object\n"
    ".globl g_37178\n.set g_37178, vtbl_bank_36fb8 + 0x1c0\n.type g_37178, %object\n"
    ".globl guimo_vtbl_37178\n.set guimo_vtbl_37178, vtbl_bank_36fb8 + 0x1c0\n.type guimo_vtbl_37178, %object\n"
    ".globl g_37188\n.set g_37188, vtbl_bank_36fb8 + 0x1d0\n.type g_37188, %object\n"
    ".globl guimo_vtbl_37188\n.set guimo_vtbl_37188, vtbl_bank_36fb8 + 0x1d0\n.type guimo_vtbl_37188, %object\n"
    ".globl g_37198\n.set g_37198, vtbl_bank_36fb8 + 0x1e0\n.type g_37198, %object\n"
    ".globl guimo_vtbl_37198\n.set guimo_vtbl_37198, vtbl_bank_36fb8 + 0x1e0\n.type guimo_vtbl_37198, %object\n"
    ".globl g_371a8\n.set g_371a8, vtbl_bank_36fb8 + 0x1f0\n.type g_371a8, %object\n"
    ".globl guimo_vtbl_371a8\n.set guimo_vtbl_371a8, vtbl_bank_36fb8 + 0x1f0\n.type guimo_vtbl_371a8, %object\n"
    ".globl g_371b8\n.set g_371b8, vtbl_bank_36fb8 + 0x200\n.type g_371b8, %object\n"
    ".globl guimo_vtbl_371b8\n.set guimo_vtbl_371b8, vtbl_bank_36fb8 + 0x200\n.type guimo_vtbl_371b8, %object\n"
    ".globl g_371c8\n.set g_371c8, vtbl_bank_36fb8 + 0x210\n.type g_371c8, %object\n"
    ".globl guimo_vtbl_371c8\n.set guimo_vtbl_371c8, vtbl_bank_36fb8 + 0x210\n.type guimo_vtbl_371c8, %object\n"
    ".globl g_371d8\n.set g_371d8, vtbl_bank_36fb8 + 0x220\n.type g_371d8, %object\n"
    ".globl guimo_vtbl_371d8\n.set guimo_vtbl_371d8, vtbl_bank_36fb8 + 0x220\n.type guimo_vtbl_371d8, %object\n"
    ".globl g_371e8\n.set g_371e8, vtbl_bank_36fb8 + 0x230\n.type g_371e8, %object\n"
    ".globl guimo_vtbl_371e8\n.set guimo_vtbl_371e8, vtbl_bank_36fb8 + 0x230\n.type guimo_vtbl_371e8, %object\n"
    ".globl g_371f8\n.set g_371f8, vtbl_bank_36fb8 + 0x240\n.type g_371f8, %object\n"
    ".globl guimo_vtbl_371f8\n.set guimo_vtbl_371f8, vtbl_bank_36fb8 + 0x240\n.type guimo_vtbl_371f8, %object\n"
    ".globl g_37208\n.set g_37208, vtbl_bank_36fb8 + 0x250\n.type g_37208, %object\n"
    ".globl guimo_vtbl_37208\n.set guimo_vtbl_37208, vtbl_bank_36fb8 + 0x250\n.type guimo_vtbl_37208, %object\n"
    ".globl g_37218\n.set g_37218, vtbl_bank_36fb8 + 0x260\n.type g_37218, %object\n"
    ".globl guimo_vtbl_37218\n.set guimo_vtbl_37218, vtbl_bank_36fb8 + 0x260\n.type guimo_vtbl_37218, %object\n"
    ".globl g_37228\n.set g_37228, vtbl_bank_36fb8 + 0x270\n.type g_37228, %object\n"
    ".globl guimo_vtbl_37228\n.set guimo_vtbl_37228, vtbl_bank_36fb8 + 0x270\n.type guimo_vtbl_37228, %object\n"
    ".globl g_37238\n.set g_37238, vtbl_bank_36fb8 + 0x280\n.type g_37238, %object\n"
    ".globl guimo_vtbl_37238\n.set guimo_vtbl_37238, vtbl_bank_36fb8 + 0x280\n.type guimo_vtbl_37238, %object\n"
    ".globl g_37248\n.set g_37248, vtbl_bank_36fb8 + 0x290\n.type g_37248, %object\n"
    ".globl guimo_vtbl_37248\n.set guimo_vtbl_37248, vtbl_bank_36fb8 + 0x290\n.type guimo_vtbl_37248, %object\n"
    ".globl g_37258\n.set g_37258, vtbl_bank_36fb8 + 0x2a0\n.type g_37258, %object\n"
    ".globl guimo_vtbl_37258\n.set guimo_vtbl_37258, vtbl_bank_36fb8 + 0x2a0\n.type guimo_vtbl_37258, %object\n"
);
static const M32VtableSlot __attribute__((used)) vtbl_bank_417dc[48] = {
    /* 0x417dc */ {0, 0, NULL}, {0, 0, g_4111c},
    /* 0x417ec */ {0, 0, NULL}, {0, 0, g_40acc},
    /* 0x417fc */ {0, 0, NULL}, {0, 0, g_403dc},
    /* 0x4180c */ {0, 0, NULL}, {0, 0, g_3fdcc},
    /* 0x4181c */ {0, 0, NULL}, {0, 0, g_3f63c},
    /* 0x4182c */ {0, 0, NULL}, {0, 0, g_3ef6c},
    /* 0x4183c */ {0, 0, NULL}, {0, 0, g_3e85c},
    /* 0x4184c */ {0, 0, NULL}, {0, 0, g_3ddcc},
    /* 0x4185c */ {0, 0, NULL}, {0, 0, g_3db5c},
    /* 0x4186c */ {0, 0, NULL}, {0, 0, g_3d53c},
    /* 0x4187c */ {0, 0, NULL}, {0, 0, g_3cefc},
    /* 0x4188c */ {0, 0, NULL}, {0, 0, g_3c7dc},
    /* 0x4189c */ {0, 0, NULL}, {0, 0, g_3c2ac},
    /* 0x418ac */ {0, 0, NULL}, {0, 0, g_3c05c},
    /* 0x418bc */ {0, 0, NULL}, {0, 0, g_3b76c},
    /* 0x418cc */ {0, 0, NULL}, {0, 0, g_3b26c},
    /* 0x418dc */ {0, 0, NULL}, {0, 0, g_3ad7c},
    /* 0x418ec */ {0, 0, NULL}, {0, 0, g_3a5bc},
    /* 0x418fc */ {0, 0, NULL}, {0, 0, g_3a09c},
    /* 0x4190c */ {0, 0, NULL}, {0, 0, g_39b3c},
    /* 0x4191c */ {0, 0, NULL}, {0, 0, g_3953c},
    /* 0x4192c */ {0, 0, NULL}, {0, 0, g_3903c},
    /* 0x4193c */ {0, 0, NULL}, {0, 0, g_38b5c},
    /* 0x4194c */ {0, 0, NULL}, {0, 0, g_3812c},
};
__asm__(
    ".globl g_417dc\n.set g_417dc, vtbl_bank_417dc + 0x0\n.type g_417dc, %object\n"
    ".globl guimo_vtbl_417dc\n.set guimo_vtbl_417dc, vtbl_bank_417dc + 0x0\n.type guimo_vtbl_417dc, %object\n"
    ".globl g_417ec\n.set g_417ec, vtbl_bank_417dc + 0x10\n.type g_417ec, %object\n"
    ".globl guimo_vtbl_417ec\n.set guimo_vtbl_417ec, vtbl_bank_417dc + 0x10\n.type guimo_vtbl_417ec, %object\n"
    ".globl g_417fc\n.set g_417fc, vtbl_bank_417dc + 0x20\n.type g_417fc, %object\n"
    ".globl guimo_vtbl_417fc\n.set guimo_vtbl_417fc, vtbl_bank_417dc + 0x20\n.type guimo_vtbl_417fc, %object\n"
    ".globl g_4180c\n.set g_4180c, vtbl_bank_417dc + 0x30\n.type g_4180c, %object\n"
    ".globl guimo_vtbl_4180c\n.set guimo_vtbl_4180c, vtbl_bank_417dc + 0x30\n.type guimo_vtbl_4180c, %object\n"
    ".globl g_4181c\n.set g_4181c, vtbl_bank_417dc + 0x40\n.type g_4181c, %object\n"
    ".globl guimo_vtbl_4181c\n.set guimo_vtbl_4181c, vtbl_bank_417dc + 0x40\n.type guimo_vtbl_4181c, %object\n"
    ".globl g_4182c\n.set g_4182c, vtbl_bank_417dc + 0x50\n.type g_4182c, %object\n"
    ".globl guimo_vtbl_4182c\n.set guimo_vtbl_4182c, vtbl_bank_417dc + 0x50\n.type guimo_vtbl_4182c, %object\n"
    ".globl g_4183c\n.set g_4183c, vtbl_bank_417dc + 0x60\n.type g_4183c, %object\n"
    ".globl guimo_vtbl_4183c\n.set guimo_vtbl_4183c, vtbl_bank_417dc + 0x60\n.type guimo_vtbl_4183c, %object\n"
    ".globl g_4184c\n.set g_4184c, vtbl_bank_417dc + 0x70\n.type g_4184c, %object\n"
    ".globl guimo_vtbl_4184c\n.set guimo_vtbl_4184c, vtbl_bank_417dc + 0x70\n.type guimo_vtbl_4184c, %object\n"
    ".globl g_4185c\n.set g_4185c, vtbl_bank_417dc + 0x80\n.type g_4185c, %object\n"
    ".globl guimo_vtbl_4185c\n.set guimo_vtbl_4185c, vtbl_bank_417dc + 0x80\n.type guimo_vtbl_4185c, %object\n"
    ".globl g_4186c\n.set g_4186c, vtbl_bank_417dc + 0x90\n.type g_4186c, %object\n"
    ".globl guimo_vtbl_4186c\n.set guimo_vtbl_4186c, vtbl_bank_417dc + 0x90\n.type guimo_vtbl_4186c, %object\n"
    ".globl g_4187c\n.set g_4187c, vtbl_bank_417dc + 0xa0\n.type g_4187c, %object\n"
    ".globl guimo_vtbl_4187c\n.set guimo_vtbl_4187c, vtbl_bank_417dc + 0xa0\n.type guimo_vtbl_4187c, %object\n"
    ".globl g_4188c\n.set g_4188c, vtbl_bank_417dc + 0xb0\n.type g_4188c, %object\n"
    ".globl guimo_vtbl_4188c\n.set guimo_vtbl_4188c, vtbl_bank_417dc + 0xb0\n.type guimo_vtbl_4188c, %object\n"
    ".globl g_4189c\n.set g_4189c, vtbl_bank_417dc + 0xc0\n.type g_4189c, %object\n"
    ".globl guimo_vtbl_4189c\n.set guimo_vtbl_4189c, vtbl_bank_417dc + 0xc0\n.type guimo_vtbl_4189c, %object\n"
    ".globl g_418ac\n.set g_418ac, vtbl_bank_417dc + 0xd0\n.type g_418ac, %object\n"
    ".globl guimo_vtbl_418ac\n.set guimo_vtbl_418ac, vtbl_bank_417dc + 0xd0\n.type guimo_vtbl_418ac, %object\n"
    ".globl g_418bc\n.set g_418bc, vtbl_bank_417dc + 0xe0\n.type g_418bc, %object\n"
    ".globl guimo_vtbl_418bc\n.set guimo_vtbl_418bc, vtbl_bank_417dc + 0xe0\n.type guimo_vtbl_418bc, %object\n"
    ".globl g_418cc\n.set g_418cc, vtbl_bank_417dc + 0xf0\n.type g_418cc, %object\n"
    ".globl guimo_vtbl_418cc\n.set guimo_vtbl_418cc, vtbl_bank_417dc + 0xf0\n.type guimo_vtbl_418cc, %object\n"
    ".globl g_418dc\n.set g_418dc, vtbl_bank_417dc + 0x100\n.type g_418dc, %object\n"
    ".globl guimo_vtbl_418dc\n.set guimo_vtbl_418dc, vtbl_bank_417dc + 0x100\n.type guimo_vtbl_418dc, %object\n"
    ".globl g_418ec\n.set g_418ec, vtbl_bank_417dc + 0x110\n.type g_418ec, %object\n"
    ".globl guimo_vtbl_418ec\n.set guimo_vtbl_418ec, vtbl_bank_417dc + 0x110\n.type guimo_vtbl_418ec, %object\n"
    ".globl g_418fc\n.set g_418fc, vtbl_bank_417dc + 0x120\n.type g_418fc, %object\n"
    ".globl guimo_vtbl_418fc\n.set guimo_vtbl_418fc, vtbl_bank_417dc + 0x120\n.type guimo_vtbl_418fc, %object\n"
    ".globl g_4190c\n.set g_4190c, vtbl_bank_417dc + 0x130\n.type g_4190c, %object\n"
    ".globl guimo_vtbl_4190c\n.set guimo_vtbl_4190c, vtbl_bank_417dc + 0x130\n.type guimo_vtbl_4190c, %object\n"
    ".globl g_4191c\n.set g_4191c, vtbl_bank_417dc + 0x140\n.type g_4191c, %object\n"
    ".globl guimo_vtbl_4191c\n.set guimo_vtbl_4191c, vtbl_bank_417dc + 0x140\n.type guimo_vtbl_4191c, %object\n"
    ".globl g_4192c\n.set g_4192c, vtbl_bank_417dc + 0x150\n.type g_4192c, %object\n"
    ".globl guimo_vtbl_4192c\n.set guimo_vtbl_4192c, vtbl_bank_417dc + 0x150\n.type guimo_vtbl_4192c, %object\n"
    ".globl g_4193c\n.set g_4193c, vtbl_bank_417dc + 0x160\n.type g_4193c, %object\n"
    ".globl guimo_vtbl_4193c\n.set guimo_vtbl_4193c, vtbl_bank_417dc + 0x160\n.type guimo_vtbl_4193c, %object\n"
    ".globl g_4194c\n.set g_4194c, vtbl_bank_417dc + 0x170\n.type g_4194c, %object\n"
    ".globl guimo_vtbl_4194c\n.set guimo_vtbl_4194c, vtbl_bank_417dc + 0x170\n.type guimo_vtbl_4194c, %object\n"
);
