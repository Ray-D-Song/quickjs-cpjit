#!/usr/bin/env python3
"""
Compile qjs_jit_stencils.c with Clang (preserve_none + musttail)
and extract machine code + relocations into qjs_stencils_x86_64.h and qjs_stencils_aarch64.h.
Zero external Python dependencies (uses stdlib struct/subprocess/argparse only).
"""
import argparse
import os
import struct
import subprocess
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
QJS_DIR = os.path.normpath(os.path.join(SCRIPT_DIR, ".."))
SRC_C = os.path.join(QJS_DIR, "qjs_jit_stencils.c")

SYM_TO_KIND = {
    "_QJS_NEXT":     "QJS_PATCH_NEXT",
    "_QJS_TARGET":   "QJS_PATCH_TARGET",
    "_QJS_IMM32_0":  "QJS_PATCH_IMM32_0",
    "_QJS_IMM32_1":  "QJS_PATCH_IMM32_1",
    "_QJS_IMM64_0":  "QJS_PATCH_IMM64_0",
    "_QJS_IMM64_1":  "QJS_PATCH_IMM64_1",
    "_QJS_HELPER_0": "QJS_PATCH_HELPER_0",
    "_QJS_HELPER_1": "QJS_PATCH_HELPER_1",
}

# ELF64 x86_64 relocation types
R_X86_64_64    = 1
R_X86_64_PC32  = 2
R_X86_64_PLT32 = 4
R_X86_64_32    = 10
R_X86_64_32S   = 11

RELOC_MAP_X86_64 = {
    R_X86_64_64:    "QJS_RELOC_ABS64",
    R_X86_64_PC32:  "QJS_RELOC_PC32",
    R_X86_64_PLT32: "QJS_RELOC_PC32",
    R_X86_64_32:    "QJS_RELOC_ABS32",
    R_X86_64_32S:   "QJS_RELOC_ABS32",
}

# ELF64 AArch64 relocation types
R_AARCH64_MOVW_UABS_G0    = 263
R_AARCH64_MOVW_UABS_G0_NC = 264
R_AARCH64_MOVW_UABS_G1    = 265
R_AARCH64_MOVW_UABS_G1_NC = 266
R_AARCH64_MOVW_UABS_G2    = 267
R_AARCH64_MOVW_UABS_G2_NC = 268
R_AARCH64_MOVW_UABS_G3    = 269
R_AARCH64_JUMP26          = 282
R_AARCH64_CALL26          = 283

RELOC_MAP_AARCH64 = {
    R_AARCH64_JUMP26:          "QJS_RELOC_AARCH64_JUMP26",
    R_AARCH64_CALL26:          "QJS_RELOC_AARCH64_JUMP26",
    R_AARCH64_MOVW_UABS_G0:    "QJS_RELOC_AARCH64_MOVW_G0",
    R_AARCH64_MOVW_UABS_G0_NC: "QJS_RELOC_AARCH64_MOVW_G0",
    R_AARCH64_MOVW_UABS_G1:    "QJS_RELOC_AARCH64_MOVW_G1",
    R_AARCH64_MOVW_UABS_G1_NC: "QJS_RELOC_AARCH64_MOVW_G1",
    R_AARCH64_MOVW_UABS_G2:    "QJS_RELOC_AARCH64_MOVW_G2",
    R_AARCH64_MOVW_UABS_G2_NC: "QJS_RELOC_AARCH64_MOVW_G2",
    R_AARCH64_MOVW_UABS_G3:    "QJS_RELOC_AARCH64_MOVW_G3",
}


def read_cstr(buf, off):
    end = buf.index(b"\x00", off)
    return buf[off:end].decode("ascii")


def parse_elf64(data, arch):
    reloc_map = RELOC_MAP_X86_64 if arch == "x86_64" else RELOC_MAP_AARCH64

    e_shoff = struct.unpack_from("<Q", data, 40)[0]
    e_shentsize, e_shnum, e_shstrndx = struct.unpack_from("<HHH", data, 58)

    sections = []
    for i in range(e_shnum):
        off = e_shoff + i * e_shentsize
        sh_name, sh_type, sh_flags, sh_addr, sh_offset, sh_size, sh_link, sh_info, sh_addralign, sh_entsize = (
            struct.unpack_from("<IIQQQQIIQQ", data, off)
        )
        sections.append({
            "idx": i, "name_off": sh_name, "type": sh_type, "flags": sh_flags,
            "offset": sh_offset, "size": sh_size, "link": sh_link, "info": sh_info,
            "entsize": sh_entsize,
        })

    shstr = data[sections[e_shstrndx]["offset"] : sections[e_shstrndx]["offset"] + sections[e_shstrndx]["size"]]
    for s in sections:
        s["name"] = read_cstr(shstr, s["name_off"])

    # Symbol table
    symtab = next(s for s in sections if s["type"] == 2)  # SHT_SYMTAB
    strtab = sections[symtab["link"]]
    str_data = data[strtab["offset"] : strtab["offset"] + strtab["size"]]

    symbols = []
    n_syms = symtab["size"] // symtab["entsize"]
    for i in range(n_syms):
        off = symtab["offset"] + i * symtab["entsize"]
        st_name, st_info, st_other, st_shndx, st_value, st_size = struct.unpack_from("<IBBHQQ", data, off)
        symbols.append({
            "name": read_cstr(str_data, st_name),
            "shndx": st_shndx,
            "value": st_value,
            "size": st_size,
        })

    # Collect .text.* stencils and their .rela.text.* relocations
    rela_by_target = {}
    for s in sections:
        if s["type"] == 4:  # SHT_RELA
            relas = []
            n = s["size"] // s["entsize"]
            for i in range(n):
                off = s["offset"] + i * s["entsize"]
                r_offset, r_info, r_addend = struct.unpack_from("<QQq", data, off)
                r_sym = r_info >> 32
                r_type = r_info & 0xffffffff
                relas.append((r_offset, r_type, r_addend, symbols[r_sym]["name"]))
            rela_by_target[s["info"]] = relas

    stencils = []
    for s in sections:
        if s["name"].startswith(".text.stencil_") or s["name"] == ".text.qjs_jit_trampoline":
            fn_name = s["name"][len(".text."):]
            code = data[s["offset"] : s["offset"] + s["size"]]
            relas = rela_by_target.get(s["idx"], [])
            patches = []
            for r_off, r_type, r_add, sym_name in relas:
                if sym_name not in SYM_TO_KIND:
                    raise RuntimeError(f"[{arch}] Unexpected relocation symbol '{sym_name}' in {fn_name} (type={r_type})")
                if r_type not in reloc_map:
                    raise RuntimeError(f"[{arch}] Unsupported relocation type {r_type} for {sym_name} in {fn_name}")
                patches.append((r_off, SYM_TO_KIND[sym_name], reloc_map[r_type], r_add))

            # Detect trailing unconditional branch to _QJS_NEXT so sequential stencils can fall through
            fallthrough_size = len(code)
            if arch == "x86_64":
                if len(code) >= 5 and code[-5] == 0xE9:
                    for p in patches:
                        if p[0] == len(code) - 4 and p[1] == "QJS_PATCH_NEXT" and p[2] == "QJS_RELOC_PC32":
                            fallthrough_size = len(code) - 5
                            break
            else:  # aarch64: trailing 4-byte `b _QJS_NEXT` (0x14xxxxxx)
                if len(code) >= 4:
                    tail_insn = struct.unpack_from("<I", code, len(code) - 4)[0]
                    if (tail_insn & 0xFC000000) == 0x14000000:
                        for p in patches:
                            if p[0] == len(code) - 4 and p[1] == "QJS_PATCH_NEXT" and p[2] == "QJS_RELOC_AARCH64_JUMP26":
                                fallthrough_size = len(code) - 4
                                break

            stencils.append((fn_name, code, fallthrough_size, patches))

    return stencils


def generate_arch(clang, arch):
    obj_o = os.path.join(QJS_DIR, f"qjs_jit_stencils_{arch}.o")
    out_h = os.path.join(QJS_DIR, f"qjs_stencils_{arch}.h")
    guard = f"QJS_STENCILS_{arch.upper()}_H"

    if arch == "x86_64":
        target_flags = ["--target=x86_64-unknown-linux-gnu", "-mno-red-zone"]
    elif arch == "aarch64":
        # -ffixed-x18 keeps generated code ABI-safe on both Linux ARM64 and macOS Apple Silicon
        target_flags = ["--target=aarch64-unknown-linux-gnu", "-ffixed-x18"]
    else:
        raise ValueError(f"Unsupported arch: {arch}")

    cmd = [
        clang, *target_flags,
        "-O3", "-ffp-contract=off", "-fno-pic", "-fno-pie", "-fno-stack-protector",
        "-fomit-frame-pointer", "-ffunction-sections", "-fno-asynchronous-unwind-tables",
        "-fno-jump-tables",
        "-c", SRC_C, "-o", obj_o,
    ]
    print("Running:", " ".join(cmd))
    subprocess.run(cmd, check=True)

    with open(obj_o, "rb") as f:
        data = f.read()
    os.remove(obj_o)

    stencils = parse_elf64(data, arch)
    total_bytes = sum(len(c) for _, c, _, _ in stencils)
    print(f"[{arch}] Extracted {len(stencils)} stencils, total machine code: {total_bytes} bytes ({total_bytes / 1024:.2f} KiB)")

    lines = [
        f"/* Auto-generated by scripts/gen_stencils.py ({arch}) — DO NOT EDIT MANUALLY */",
        f"#ifndef {guard}",
        f"#define {guard}",
        '#include "qjs_jit_abi.h"',
        "",
    ]

    for fn_name, code, ft_size, patches in stencils:
        hex_bytes = ", ".join(f"0x{b:02x}" for b in code)
        lines.append(f"static const uint8_t {fn_name}_code[{len(code)}] = {{ {hex_bytes} }};")
        if patches:
            p_items = ", ".join(f"{{ {off}, {kind}, {rtype}, {add} }}" for off, kind, rtype, add in patches)
            lines.append(f"static const QjsStencilPatch {fn_name}_patches[{len(patches)}] = {{ {p_items} }};")
            lines.append(
                f"static const QjsStencilDesc desc_{fn_name} = {{ {fn_name}_code, {len(code)}, {ft_size}, {fn_name}_patches, {len(patches)} }};"
            )
        else:
            lines.append(
                f"static const QjsStencilDesc desc_{fn_name} = {{ {fn_name}_code, {len(code)}, {ft_size}, NULL, 0 }};"
            )
        lines.append("")

    lines.append(f"#endif /* {guard} */")

    with open(out_h, "w") as f:
        f.write("\n".join(lines) + "\n")
    print(f"Wrote {out_h}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--arch", choices=["x86_64", "aarch64", "all"], default="all")
    args = ap.parse_args()
    clang = os.environ.get("CLANG", "clang")
    arches = ["x86_64", "aarch64"] if args.arch == "all" else [args.arch]
    for arch in arches:
        generate_arch(clang, arch)


if __name__ == "__main__":
    main()
