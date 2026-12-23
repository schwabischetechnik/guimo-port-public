#!/usr/bin/env python3
"""gen_syms.py -- Auto-generate m32/build/sym_aliases_m32.ld (and libc trampolines).

Parses ../guimo-decomp-public/src/link/djgpp.djl and compiled .o/.a symbol tables
via `nm` to produce:
  1. m32/build/sym_aliases_m32.ld  -- GNU ld PROVIDE() aliases mapping every
     g_XXXXX / fn_XXXXX / m*_2A0 / mangled C++ g_ call to its exact defined
     t_XXXXX / data / bss / vtable / shim symbol.
  2. m32/build/libc_trampolines_m32.S -- non-PIC 32-bit `jmp <libc_fn>` stubs
     for DJGPP libc/libm addresses (since GNU ld cannot PROVIDE() aliases to
     dynamic shared-library symbols).
"""
from __future__ import annotations

import argparse
import os
import pathlib
import re
import subprocess
import sys

FIO_ADDR_MAP: dict[int, str] = {
    0x1550: "fio_unset",
    0x1560: "fio_nop",
    0x1570: "fio_nop2",
    0x1580: "fio_open",
    0x1640: "fio_close",
    0x1670: "fio_find",
    0x1710: "fio_reset",
    0x1740: "fio_read",
    0x1810: "fio_getc",
    0x18B0: "fio_seek",
    0x1A40: "fio_tell",
    0x1A90: "fio_basename",
    0x1AC0: "fio_load",
    0x1F60: "fio_entry",
}

SPECIAL_OFFSET_MAP: dict[int, str] = {
    0x37B0: "g2b_37b0",
    0x3930: "g2b_3930",
    0x39A0: "g2b_39a0",
    0x3D60: "rect_outline",
    0x4BAC: "t_4bb0",
    0x1B7A0: "t_1b79e",
    0x28BE8: "h_27cc8_a",
    0x2B6C4: "t_2b6c8",
    0x2CC94: "t_2cc98",
    0x36E08: "t_36d78_2",
    0x3953C: "t_3952c",
    0x3A5BC: "t_3a57c",
    0x3DDCC: "t_3ddcc2",
    0x3EF6C: "t_3ef60",
}

# Verified from DJGPP 2.01 guimo MAP.TXT
DJGPP_LIBC_MAP: dict[int, str] = {
    0x6679C: "free",       # __builtin_delete
    0x667B0: "malloc",     # __builtin_vec_new
    0x667C0: "malloc",     # __builtin_new
    0x67134: "fopen",
    0x672AC: "fread",
    0x673D8: "fclose",
    0x67484: "strcpy",
    0x674AC: "strcasecmp",
    0x674B4: "fseek",
    0x675A4: "ftell",
    0x67604: "fwrite",
    0x67818: "memset",
    0x67BFC: "sprintf",
    0x67C34: "fabs",
    0x68104: "sqrt",
    0x6810C: "strcat",
    0x6813C: "atoi",
    0x68150: "floor",
    0x68BB0: "printf",     # cprintf
    0x69318: "fprintf",
    0x6939C: "printf",
    0x693C4: "exit",
    0x69B88: "signal",
    0x6A0DC: "unlink",
    0x6A2AC: "time",
    0x6A348: "log",
    0x6A3AC: "getenv",
    0x6A430: "strrchr",
    0x6A458: "sscanf",
    0x6A4FC: "malloc",
    0x6A640: "free",
}

NM = "nm"

PREFIX_PRIORITY = {
    "t": 0,
    "g_t": 1,
    "pre": 2,
    "fio2": 3,
    "g": 4,
    "l": 6,
    "n": 7,
    "vtbl": 8,
    "vtbls": 9,
    "c": 10,
    "h": 11,
    "f": 12,
}


def symbol_priority(sym: str) -> tuple[int, str]:
    m = re.match(r"^(t|g_t|pre|fio2|g\d+|g|l|n|vtbl|vtbls|c|h|f)_0*[0-9a-fA-F]+$", sym)
    if not m:
        return (99, sym)
    pfx = m.group(1)
    if pfx.startswith("g") and pfx[1:].isdigit():
        return (5, sym)
    return (PREFIX_PRIORITY.get(pfx, 50), sym)


def resolve_upstream(repo_root: pathlib.Path, explicit: str | None) -> pathlib.Path | None:
    if explicit:
        p = pathlib.Path(explicit).resolve()
        return p if p.is_dir() else None
    cand = repo_root.parent / "guimo-decomp-5th"
    if cand.is_dir():
        return cand.resolve()
    try:
        common = subprocess.check_output(
            ["git", "rev-parse", "--git-common-dir"],
            cwd=repo_root,
            text=True,
        ).strip()
        cand2 = pathlib.Path(common).resolve().parent.parent / "guimo-decomp-5th"
        if cand2.is_dir():
            return cand2.resolve()
    except Exception:
        pass
    return None


def parse_djgpp_djl(djl_path: pathlib.Path) -> dict[str, int]:
    """Parse COFF absolute symbol assignments `_sym = 0xADDR;` -> {sym: addr}."""
    djl_syms: dict[str, int] = {}
    if not djl_path.is_file():
        return djl_syms
    rx = re.compile(r"\b_([A-Za-z_][A-Za-z0-9_]*)\s*=\s*0x([0-9a-fA-F]+)\s*;")
    for line in djl_path.read_text(errors="replace").splitlines():
        for m in rx.finditer(line):
            sym, hex_s = m.group(1), m.group(2)
            # Strip linker internal symbols
            if sym in ("etext", "edata", "end", "__builtin_delete"):
                continue
            if sym.startswith("__go32_"):
                continue
            djl_syms[sym] = int(hex_s, 16)
    return djl_syms


def collect_nm_symbols(obj_files: list[pathlib.Path]) -> tuple[set[str], set[str]]:
    defined: set[str] = set()
    undef: set[str] = set()
    if not obj_files:
        return defined, undef

    str_objs = [str(p) for p in obj_files]
    # Batch nm calls in chunks to avoid ARG_MAX
    chunk = 200
    for i in range(0, len(str_objs), chunk):
        part = str_objs[i : i + chunk]
        p_def = subprocess.run(
            [NM, "-g", "--defined-only", *part],
            capture_output=True,
            text=True,
            check=True,
        )
        for line in p_def.stdout.splitlines():
            cols = line.split()
            if len(cols) >= 3 and cols[1] in ("T", "D", "B", "R", "W", "V", "C", "S", "t", "d", "b", "r"):
                defined.add(cols[2])

        p_und = subprocess.run(
            [NM, "-u", *part],
            capture_output=True,
            text=True,
            check=True,
        )
        for line in p_und.stdout.splitlines():
            s = line.strip()
            if not s or s.endswith(":"):
                continue
            cols = s.split()
            if cols:
                undef.add(cols[-1])
    return defined, undef


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--upstream", default=None)
    ap.add_argument("--djl", default=None)
    ap.add_argument("--obj-dir", default=None, help="Directory to recursively scan for .o/.a")
    ap.add_argument("--out-ld", required=True)
    ap.add_argument("--out-tramp", default=None)
    ap.add_argument("objects", nargs="*", help="Explicit .o/.a paths")
    ap.add_argument("--nm", default="nm", help="nm of the target toolchain")
    ap.add_argument("--arch", choices=("i386", "arm"), default="i386", help="trampoline flavour")
    args = ap.parse_args()
    global NM
    NM = args.nm

    repo_root = pathlib.Path(__file__).resolve().parent.parent.parent
    upstream = resolve_upstream(repo_root, args.upstream)
    djl_path = pathlib.Path(args.djl) if args.djl else (upstream / "src/link/djgpp.djl" if upstream else None)

    obj_files: list[pathlib.Path] = [pathlib.Path(x) for x in args.objects if pathlib.Path(x).is_file()]
    if args.obj_dir:
        od = pathlib.Path(args.obj_dir)
        if od.is_dir():
            obj_files.extend(sorted(p for p in od.rglob("*.o") if p.is_file()))
    # Deduplicate preserving order
    obj_files = list(dict.fromkeys(p.resolve() for p in obj_files))

    defined, undef = collect_nm_symbols(obj_files)
    djl_syms = parse_djgpp_djl(djl_path) if djl_path else {}

    # Build address -> best defined symbol table
    def_by_addr: dict[int, str] = {}
    def_rx = re.compile(r"^(?:t|g_t|pre|fio2|g\d+|g|l|n|vtbl|vtbls|c|h|f)_0*([0-9a-fA-F]{3,6})$")
    for sym in sorted(defined):
        m = def_rx.match(sym)
        if m:
            addr = int(m.group(1), 16)
            if addr not in def_by_addr or symbol_priority(sym) < symbol_priority(def_by_addr[addr]):
                def_by_addr[addr] = sym

    for addr, fsym in FIO_ADDR_MAP.items():
        if fsym in defined and addr not in def_by_addr:
            def_by_addr[addr] = fsym

    for addr, ssym in SPECIAL_OFFSET_MAP.items():
        if ssym in defined and addr not in def_by_addr:
            def_by_addr[addr] = ssym

    # Symbols we must resolve: all undefined symbols + djgpp.djl symbols
    provide_aliases: dict[str, str] = {}
    trampolines: dict[str, str] = {}
    unresolved_game: list[str] = []
    unresolved_other: list[str] = []

    def resolve_addr(sym: str, addr: int) -> str | None:
        if sym in defined:
            return None
        if addr in def_by_addr and def_by_addr[addr] != sym:
            return def_by_addr[addr]
        if 0x85135 <= addr <= 0x851B3 and "g_85134" in defined:
            return f"g_85134 + 0x{addr - 0x85134:x}"
        if 0x851B5 <= addr <= 0x85233 and "g_851b4" in defined:
            return f"g_851b4 + 0x{addr - 0x851b4:x}"
        return None

    # 1. Process all undefined symbols from compiled objects
    for sym in sorted(undef - defined):
        m_g = re.fullmatch(r"g_0*([0-9a-fA-F]+)", sym)
        if m_g:
            addr = int(m_g.group(1), 16)
            tgt = resolve_addr(sym, addr)
            if tgt:
                provide_aliases[sym] = tgt
            elif addr in DJGPP_LIBC_MAP:
                trampolines[sym] = DJGPP_LIBC_MAP[addr]
            else:
                unresolved_game.append(sym)
            continue

        m_fn = re.fullmatch(r"fn_0*([0-9a-fA-F]+)", sym)
        if m_fn:
            addr = int(m_fn.group(1), 16)
            tgt = resolve_addr(sym, addr)
            if tgt:
                provide_aliases[sym] = tgt
            elif addr in DJGPP_LIBC_MAP:
                trampolines[sym] = DJGPP_LIBC_MAP[addr]
            else:
                unresolved_game.append(sym)
            continue

        # Handle C++ mangled g_<hex> calls (e.g. _Z7g_108d0Pv, _Z7g_667b0i)
        m_cxx = re.match(r"^_Z(\d+)(g_0*([0-9a-fA-F]+))", sym)
        if m_cxx and len(m_cxx.group(2)) == int(m_cxx.group(1)):
            gsym = m_cxx.group(2)
            addr = int(m_cxx.group(3), 16)
            if gsym in defined:
                provide_aliases[sym] = gsym
            else:
                tgt = resolve_addr(gsym, addr)
                if tgt:
                    provide_aliases[sym] = tgt
                elif addr in DJGPP_LIBC_MAP:
                    trampolines[gsym] = DJGPP_LIBC_MAP[addr]
                    provide_aliases[sym] = gsym
                else:
                    unresolved_game.append(sym)
            continue

        if sym in djl_syms:
            tgt = resolve_addr(sym, djl_syms[sym])
            if tgt:
                provide_aliases[sym] = tgt
                continue

        unresolved_other.append(sym)

    # 2. Also emit PROVIDE aliases for all g_XXXXX / fn_XXXXX / m*_2A0 in djgpp.djl
    #    whose target exists in our compiled .o files (keeps zero drift with djgpp.djl).
    for sym, addr in sorted(djl_syms.items()):
        if sym in defined or sym in provide_aliases or sym in trampolines:
            continue
        if re.fullmatch(r"(?:g|fn)_0*[0-9a-fA-F]+", sym) or re.fullmatch(r"m\d+__2A0", sym) or sym == "fio2_wbmode":
            tgt = resolve_addr(sym, addr)
            if tgt:
                provide_aliases[sym] = tgt

    # Write sym_aliases_m32.ld
    out_ld = pathlib.Path(args.out_ld)
    out_ld.parent.mkdir(parents=True, exist_ok=True)
    ld_lines = [
        "/* Auto-generated by m32/tools/gen_syms.py -- DO NOT HAND-EDIT. */",
        f"/* Parsed {len(obj_files)} object(s) and {len(djl_syms)} djgpp.djl symbol(s). */",
        "",
    ]
    for sym, tgt in sorted(provide_aliases.items()):
        ld_lines.append(f"PROVIDE({sym} = {tgt});")
    out_ld.write_text("\n".join(ld_lines) + "\n")

    # Write libc_trampolines_m32.S if requested
    if args.out_tramp:
        out_tramp = pathlib.Path(args.out_tramp)
        out_tramp.parent.mkdir(parents=True, exist_ok=True)
        asm_lines = [
            "/* Auto-generated by m32/tools/gen_syms.py -- DO NOT HAND-EDIT.",
            " * Non-PIC 32-bit tail-jumps from DJGPP libc g_XXXXX addresses to glibc/libm.",
            " */",
            ".text",
        ]
        for sym, target_fn in sorted(trampolines.items()):
            asm_lines.append(f".globl {sym}")
            if args.arch == "arm":
                # Absolute literal instead of `b`: keeps the Thumb bit and gets a
                # real relocation (linker veneers are not relocated on the Vita).
                asm_lines += [".arm", ".balign 4", f".type {sym}, %function",
                              f"{sym}: ldr pc, [pc, #-4]", f".word {target_fn}"]
                continue
            asm_lines.append(f".type {sym}, @function")
            asm_lines.append(f"{sym}: jmp {target_fn}")
        if args.arch != "arm":
            asm_lines.append('.section .note.GNU-stack,"",@progbits')
        out_tramp.write_text("\n".join(asm_lines) + "\n")

    print(
        f"gen_syms.py: {len(provide_aliases)} PROVIDE aliases -> {out_ld}"
        + (f", {len(trampolines)} libc trampolines -> {args.out_tramp}" if args.out_tramp else "")
    )
    if unresolved_game:
        print(f"gen_syms.py: {len(unresolved_game)} unresolved g_/fn_ symbols (expected from compat/data/overrides if partial):", file=sys.stderr)
        print("  " + " ".join(unresolved_game[:30]) + (" ..." if len(unresolved_game) > 30 else ""), file=sys.stderr)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
