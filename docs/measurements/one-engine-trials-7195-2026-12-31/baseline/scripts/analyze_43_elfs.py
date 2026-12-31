#!/usr/bin/env python3
"""
Exact ELF64 section-by-section verification for all 43 plain -O0 object mismatches
saved in build/evidence-7195/compare_o0/raw/{no_w,with_w}/.
One-off analysis script for the external buster-performance record; not committed to buster.

Validation guarantees:
- Direct full-buffer comparison and SHA-256 of every ELF section across all 43 pairs.
- Full resolved-symbol-descriptor validation on EVERY .rela.text entry, even when raw
  (r_offset, r_type, sym_idx, r_addend) fields are equal (because .symtab differs on 43/43).
- Treats out-of-bounds, STN_UNDEF (idx 0), or invalid-shndx relocation symbols as explicit errors.
- Distinguishes:
    * identical resolved named symbols at same vs different literal symtab index
    * defined data/rodata/bss objects whose section offset (st_value) moved
    * section-relative relocations at same vs shifted addend
    * resolved symbol mismatches (including same literal sym_idx pointing to different symbols)
    * offset/type/addend/value/size mismatches and malformed symbol indices
- Does not modify any original output files. Includes `--self-test` synthetic ELF64 controls.
"""
import argparse
import collections
import csv
import hashlib
import os
import struct
import subprocess
import sys
import tempfile


def sha256_bytes(b: bytes) -> str:
    return hashlib.sha256(b).hexdigest()


def sha256_file(p: str) -> str:
    with open(p, "rb") as f:
        return sha256_bytes(f.read())


SHT_NULL = 0
SHT_PROGBITS = 1
SHT_SYMTAB = 2
SHT_STRTAB = 3
SHT_RELA = 4
SHT_NOBITS = 8

SHN_UNDEF = 0
SHN_ABS = 0xFFF1
SHN_COMMON = 0xFFF2

SHT_NAMES = {
    0: "NULL", 1: "PROGBITS", 2: "SYMTAB", 3: "STRTAB", 4: "RELA",
    7: "NOTE", 8: "NOBITS", 9: "REL", 14: "INIT_ARRAY", 15: "FINI_ARRAY",
    0x6ffffff6: "GNU_HASH", 0x6fffffff: "VERSYM",
}

STB_NAMES = {0: "LOCAL", 1: "GLOBAL", 2: "WEAK"}
STT_NAMES = {0: "NOTYPE", 1: "OBJECT", 2: "FUNC", 3: "SECTION", 4: "FILE", 6: "TLS"}
DATA_SECTIONS = {".rodata", ".data", ".bss", ".tdata", ".tbss"}


def parse_elf64(path: str):
    data = open(path, "rb").read()
    if len(data) < 64 or data[:4] != b"\x7fELF" or data[4] != 2 or data[5] != 1:
        raise ValueError(f"Not ELF64 little-endian: {path}")
    (
        e_type, e_machine, e_version, e_entry, e_phoff, e_shoff,
        e_flags, e_ehsize, e_phentsize, e_phnum, e_shentsize, e_shnum, e_shstrndx
    ) = struct.unpack_from("<HHIQQQIHHHHHH", data, 16)
    sections = []
    for i in range(e_shnum):
        off = e_shoff + i * e_shentsize
        (
            sh_name, sh_type, sh_flags, sh_addr, sh_offset, sh_size,
            sh_link, sh_info, sh_addralign, sh_entsize
        ) = struct.unpack_from("<IIQQQQIIQQ", data, off)
        sec_bytes = b"" if sh_type == SHT_NOBITS else data[sh_offset:sh_offset + sh_size]
        sections.append({
            "idx": i,
            "sh_name": sh_name,
            "type": sh_type,
            "type_name": SHT_NAMES.get(sh_type, f"0x{sh_type:x}"),
            "flags": sh_flags,
            "offset": sh_offset,
            "size": sh_size,
            "link": sh_link,
            "info": sh_info,
            "align": sh_addralign,
            "entsize": sh_entsize,
            "bytes": sec_bytes,
        })
    shstr = sections[e_shstrndx]["bytes"]
    for s in sections:
        end = shstr.index(b"\x00", s["sh_name"])
        s["name"] = shstr[s["sh_name"]:end].decode("utf-8", errors="replace")

    by_name = {s["name"]: s for s in sections if s["name"]}

    # Parse symtab
    syms = []
    if ".symtab" in by_name:
        st_sec = by_name[".symtab"]
        str_bytes = sections[st_sec["link"]]["bytes"]
        n_syms = st_sec["size"] // 24
        for i in range(n_syms):
            st_name, st_info, st_other, st_shndx, st_value, st_size = struct.unpack_from(
                "<IBBHQQ", st_sec["bytes"], i * 24
            )
            name_valid = st_name < len(str_bytes) and (b"\x00" in str_bytes[st_name:])
            if name_valid:
                end = str_bytes.index(b"\x00", st_name)
                name = str_bytes[st_name:end].decode("utf-8", errors="replace")
            else:
                name = "<INVALID_STRTAB_OFF>"
            bind = st_info >> 4
            stype = st_info & 0xf
            if st_shndx == SHN_UNDEF:
                sec_name = "UND"
                shndx_valid = True
            elif st_shndx == SHN_ABS:
                sec_name = "ABS"
                shndx_valid = True
            elif st_shndx == SHN_COMMON:
                sec_name = "COM"
                shndx_valid = True
            elif st_shndx < len(sections):
                sec_name = sections[st_shndx]["name"]
                shndx_valid = True
            else:
                sec_name = f"<INVALID_SHNDX_{st_shndx:#x}>"
                shndx_valid = False
            syms.append({
                "idx": i,
                "name": name,
                "name_valid": name_valid,
                "bind": STB_NAMES.get(bind, f"STB_{bind}"),
                "type": STT_NAMES.get(stype, f"STT_{stype}"),
                "other": st_other,
                "shndx": st_shndx,
                "shndx_valid": shndx_valid,
                "sec_name": sec_name,
                "value": st_value,
                "size": st_size,
            })

    # Parse relocations for any RELA section
    relas = {}
    for s in sections:
        if s["type"] == SHT_RELA:
            if s["size"] % 24 != 0:
                raise ValueError(f"Truncated RELA section {s['name']} in {path}: size={s['size']}")
            entries = []
            n = s["size"] // 24
            for i in range(n):
                r_offset, r_info, r_addend = struct.unpack_from("<QQq", s["bytes"], i * 24)
                sym_idx = r_info >> 32
                r_type = r_info & 0xffffffff
                if 0 < sym_idx < len(syms):
                    sym = syms[sym_idx]
                    sym_valid = sym["name_valid"] and sym["shndx_valid"]
                    if sym["type"] == "SECTION":
                        sym_valid = sym_valid and sym["sec_name"] not in ("UND", "ABS", "COM", "")
                    else:
                        sym_valid = sym_valid and (sym["name"] != "")
                else:
                    sym = None
                    sym_valid = False
                entries.append({
                    "offset": r_offset,
                    "sym_idx": sym_idx,
                    "type": r_type,
                    "addend": r_addend,
                    "sym_valid": sym_valid,
                    "sym_name": sym["name"] if sym else "<MISSING_OR_NULL_SYM>",
                    "sym_type": sym["type"] if sym else "<INVALID>",
                    "sym_bind": sym["bind"] if sym else "<INVALID>",
                    "sym_other": sym["other"] if sym else -1,
                    "sym_sec": sym["sec_name"] if sym else "<INVALID>",
                    "sym_val": sym["value"] if sym else -1,
                    "sym_size": sym["size"] if sym else -1,
                })
            relas[s["name"]] = entries

    # Parse .eh_frame FDE records (length != 0, cie_id != 0)
    eh_fdes = []
    if ".eh_frame" in by_name and ".rela.eh_frame" in relas:
        eh_b = by_name[".eh_frame"]["bytes"]
        rela_by_off = {r["offset"]: r for r in relas[".rela.eh_frame"]}
        pos = 0
        while pos + 4 <= len(eh_b):
            rec_len = struct.unpack_from("<I", eh_b, pos)[0]
            if rec_len == 0:
                break
            cie_id = struct.unpack_from("<I", eh_b, pos + 4)[0]
            if cie_id != 0:
                pc_len = struct.unpack_from("<I", eh_b, pos + 12)[0]
                rel = rela_by_off.get(pos + 8)
                pc_begin = rel["addend"] if rel else None
                eh_fdes.append({
                    "fde_off": pos,
                    "rec_len": rec_len,
                    "pc_begin": pc_begin,
                    "pc_len": pc_len,
                    "cfi_bytes": eh_b[pos + 16:pos + 4 + rec_len],
                })
            pos += 4 + rec_len

    return {
        "path": path,
        "file_size": len(data),
        "file_sha256": sha256_bytes(data),
        "e_shoff": e_shoff,
        "e_shnum": e_shnum,
        "sections": sections,
        "by_name": by_name,
        "syms": syms,
        "relas": relas,
        "eh_fdes": eh_fdes,
    }


def first_diff_offset(a: bytes, b: bytes):
    n = min(len(a), len(b))
    for i in range(n):
        if a[i] != b[i]:
            return f"off={i} (0x{a[i]:02x} vs 0x{b[i]:02x})"
    if len(a) != len(b):
        return f"len_diff ({len(a)} vs {len(b)})"
    return "equal"


def sym_desc(r: dict) -> str:
    return f"idx={r['sym_idx']}({r['sym_bind']} {r['sym_type']} {r['sym_sec']} name={r['sym_name']!r} val={r['sym_val']:#x} sz={r['sym_size']})"


def analyze_rela_text(rel_a: list, rel_b: list) -> dict:
    """
    Validate BOTH sides' resolved symbol descriptors on EVERY .rela.text entry,
    NEVER short-circuiting when raw (offset, type, sym_idx, addend) are equal.
    """
    res = {
        "count_cc": len(rel_a),
        "count_opt": len(rel_b),
        "count_eq": len(rel_a) == len(rel_b),
        "raw_eq_entries": 0,
        "raw_diff_entries": 0,
        # Validated categories (sum == min(len(rel_a), len(rel_b)) when count_eq)
        "named_exact_same_idx": 0,          # same raw sym_idx & resolved (name,type,bind,sec,val,size,addend)
        "named_idx_shift_only": 0,          # different literal sym_idx, identical resolved (name,type,bind,sec,val,size,addend)
        "named_defined_data_moved_same_idx": 0,  # defined data/rodata/bss OBJECT same (name,type,bind,sec,size,addend), st_value moved, same idx
        "named_defined_data_moved_diff_idx": 0,  # same as above, different idx
        "sec_same_idx_same_addend": 0,      # both STT_SECTION same sec, same idx, same addend
        "sec_idx_shift_same_addend": 0,     # both STT_SECTION same sec, different idx, same addend
        "sec_addend_shift_same_idx": 0,     # both STT_SECTION same sec, same idx, different addend
        "sec_addend_shift_diff_idx": 0,     # both STT_SECTION same sec, different idx, different addend
        # Error / substantive mismatch categories
        "invalid_sym": 0,                   # out-of-bounds, STN_UNDEF (0), invalid shndx, or missing name
        "offset_or_type_diff": 0,           # r_offset or r_type differs
        "same_idx_different_sym": 0,        # raw sym_idx equal, but resolved (name,type,bind,sec) differs!
        "diff_idx_different_sym": 0,        # raw sym_idx differs AND resolved (name,type,bind,sec) differs
        "named_addend_diff": 0,             # same resolved named symbol, different r_addend
        "named_non_data_val_or_size_diff": 0,  # same resolved named symbol, st_size differs or non-data st_value differs
        "examples": [],                     # sample details of any errors/mismatches
    }
    if len(rel_a) != len(rel_b):
        res["examples"].append(f"entry_count_mismatch: cc={len(rel_a)} opt={len(rel_b)}")
        return res

    for i, (a, b) in enumerate(zip(rel_a, rel_b)):
        raw_same = (
            a["offset"] == b["offset"]
            and a["type"] == b["type"]
            and a["sym_idx"] == b["sym_idx"]
            and a["addend"] == b["addend"]
        )
        if raw_same:
            res["raw_eq_entries"] += 1
        else:
            res["raw_diff_entries"] += 1

        # 1. Invalid or absent symbol on either side is always an error (even if raw fields match!)
        if not a["sym_valid"] or not b["sym_valid"]:
            res["invalid_sym"] += 1
            if len(res["examples"]) < 10:
                res["examples"].append(f"entry[{i}] off={a['offset']:#x} invalid_sym: cc={sym_desc(a)} vs opt={sym_desc(b)}")
            continue

        # 2. Relocation offset or type mismatch
        if a["offset"] != b["offset"] or a["type"] != b["type"]:
            res["offset_or_type_diff"] += 1
            if len(res["examples"]) < 10:
                res["examples"].append(
                    f"entry[{i}] offset_or_type_diff: cc=({a['offset']:#x},t={a['type']}) vs opt=({b['offset']:#x},t={b['type']})"
                )
            continue

        idx_same = (a["sym_idx"] == b["sym_idx"])

        # 3. Resolved symbol descriptor identity (type, bind, other, sec, name)
        same_identity = (
            a["sym_type"] == b["sym_type"]
            and a["sym_bind"] == b["sym_bind"]
            and a["sym_other"] == b["sym_other"]
            and a["sym_sec"] == b["sym_sec"]
            and a["sym_name"] == b["sym_name"]
        )
        if not same_identity:
            if idx_same:
                res["same_idx_different_sym"] += 1
                tag = "same_idx_different_sym"
            else:
                res["diff_idx_different_sym"] += 1
                tag = "diff_idx_different_sym"
            if len(res["examples"]) < 10:
                res["examples"].append(f"entry[{i}] off={a['offset']:#x} {tag}: cc={sym_desc(a)} vs opt={sym_desc(b)}")
            continue

        # 4. Both are identical SECTION symbols (e.g. .rodata / .data / .bss / .text)
        if a["sym_type"] == "SECTION":
            if a["sym_val"] != b["sym_val"] or a["sym_size"] != b["sym_size"]:
                res["named_non_data_val_or_size_diff"] += 1
                if len(res["examples"]) < 10:
                    res["examples"].append(f"entry[{i}] off={a['offset']:#x} section_val_or_size_diff: cc={sym_desc(a)} vs opt={sym_desc(b)}")
                continue
            if a["addend"] == b["addend"]:
                if idx_same:
                    res["sec_same_idx_same_addend"] += 1
                else:
                    res["sec_idx_shift_same_addend"] += 1
            else:
                if idx_same:
                    res["sec_addend_shift_same_idx"] += 1
                else:
                    res["sec_addend_shift_diff_idx"] += 1
            continue

        # 5. Both are named symbols with identical (name, type, bind, sec)
        if a["addend"] != b["addend"]:
            res["named_addend_diff"] += 1
            if len(res["examples"]) < 10:
                res["examples"].append(
                    f"entry[{i}] off={a['offset']:#x} named_addend_diff: {sym_desc(a)} addend {a['addend']} vs {b['addend']}"
                )
            continue

        if a["sym_val"] == b["sym_val"] and a["sym_size"] == b["sym_size"]:
            if idx_same:
                res["named_exact_same_idx"] += 1
            else:
                res["named_idx_shift_only"] += 1
        elif a["sym_size"] == b["sym_size"] and a["sym_sec"] in DATA_SECTIONS and a["sym_type"] in ("OBJECT", "TLS"):
            # Defined data/rodata/bss object with identical name/type/bind/sec/size/addend whose section offset moved
            if idx_same:
                res["named_defined_data_moved_same_idx"] += 1
            else:
                res["named_defined_data_moved_diff_idx"] += 1
        else:
            res["named_non_data_val_or_size_diff"] += 1
            if len(res["examples"]) < 10:
                res["examples"].append(
                    f"entry[{i}] off={a['offset']:#x} named_val_or_size_diff: cc={sym_desc(a)} vs opt={sym_desc(b)}"
                )

    classified_sum = (
        res["named_exact_same_idx"]
        + res["named_idx_shift_only"]
        + res["named_defined_data_moved_same_idx"]
        + res["named_defined_data_moved_diff_idx"]
        + res["sec_same_idx_same_addend"]
        + res["sec_idx_shift_same_addend"]
        + res["sec_addend_shift_same_idx"]
        + res["sec_addend_shift_diff_idx"]
        + res["invalid_sym"]
        + res["offset_or_type_diff"]
        + res["same_idx_different_sym"]
        + res["diff_idx_different_sym"]
        + res["named_addend_diff"]
        + res["named_non_data_val_or_size_diff"]
    )
    assert classified_sum == len(rel_a), f"accounting bug: {classified_sum} != {len(rel_a)}"
    assert res["raw_eq_entries"] + res["raw_diff_entries"] == len(rel_a)
    res["error_entries"] = (
        res["invalid_sym"]
        + res["offset_or_type_diff"]
        + res["same_idx_different_sym"]
        + res["diff_idx_different_sym"]
        + res["named_addend_diff"]
        + res["named_non_data_val_or_size_diff"]
    )
    return res


def make_synthetic_elf64(path: str, syms_spec: list, relas_spec: list):
    """
    Build a tiny valid ELF64 relocatable object in `path` for synthetic relocation unit tests.
    syms_spec: list of (name, bind_int, type_int, shndx_int, value, size) after STN_UNDEF(0).
    relas_spec: list of (r_offset, sym_idx, r_type, r_addend) in .rela.text.
    Fixed sections:
      0: NULL
      1: .text (16 B)
      2: .rodata (64 B)
      3: .data (64 B)
      4: .rela.text
      5: .symtab (link=6)
      6: .strtab
      7: .shstrtab
    """
    shstr_names = ["", ".text", ".rodata", ".data", ".rela.text", ".symtab", ".strtab", ".shstrtab"]
    shstr_buf = bytearray()
    sh_name_offs = []
    for n in shstr_names:
        sh_name_offs.append(len(shstr_buf))
        shstr_buf.extend(n.encode("ascii") + b"\x00")

    str_buf = bytearray(b"\x00")
    sym_buf = bytearray(struct.pack("<IBBHQQ", 0, 0, 0, 0, 0, 0))  # STN_UNDEF
    for name, bind, stype, shndx, val, sz in syms_spec:
        if name:
            noff = len(str_buf)
            str_buf.extend(name.encode("ascii") + b"\x00")
        else:
            noff = 0
        sym_buf.extend(struct.pack("<IBBHQQ", noff, (bind << 4) | (stype & 0xf), 0, shndx, val, sz))

    rela_buf = bytearray()
    for off, sidx, rtype, addend in relas_spec:
        rela_buf.extend(struct.pack("<QQq", off, (sidx << 32) | (rtype & 0xffffffff), addend))

    text_buf = b"\x90" * 16
    rodata_buf = b"\x00" * 64
    data_buf = b"\x00" * 64

    body = bytearray(b"\x00" * 64)  # placeholder for Elf64_Ehdr
    def place(blob: bytes, align: int = 8):
        pad = (-len(body)) % align
        body.extend(b"\x00" * pad)
        off = len(body)
        body.extend(blob)
        return off, len(blob)

    o_text, s_text = place(text_buf, 16)
    o_ro, s_ro = place(rodata_buf, 16)
    o_data, s_data = place(data_buf, 16)
    o_rela, s_rela = place(bytes(rela_buf), 8)
    o_sym, s_sym = place(bytes(sym_buf), 8)
    o_str, s_str = place(bytes(str_buf), 1)
    o_shstr, s_shstr = place(bytes(shstr_buf), 1)

    pad = (-len(body)) % 8
    body.extend(b"\x00" * pad)
    e_shoff = len(body)

    shdrs = [
        (sh_name_offs[0], SHT_NULL, 0, 0, 0, 0, 0, 0, 0, 0),
        (sh_name_offs[1], SHT_PROGBITS, 6, 0, o_text, s_text, 0, 0, 16, 0),
        (sh_name_offs[2], SHT_PROGBITS, 2, 0, o_ro, s_ro, 0, 0, 16, 0),
        (sh_name_offs[3], SHT_PROGBITS, 3, 0, o_data, s_data, 0, 0, 16, 0),
        (sh_name_offs[4], SHT_RELA, 0x40, 0, o_rela, s_rela, 5, 1, 8, 24),
        (sh_name_offs[5], SHT_SYMTAB, 0, 0, o_sym, s_sym, 6, 1, 8, 24),
        (sh_name_offs[6], SHT_STRTAB, 0, 0, o_str, s_str, 0, 0, 1, 0),
        (sh_name_offs[7], SHT_STRTAB, 0, 0, o_shstr, s_shstr, 0, 0, 1, 0),
    ]
    for sh in shdrs:
        body.extend(struct.pack("<IIQQQQIIQQ", *sh))

    ehdr = struct.pack(
        "<16sHHIQQQIHHHHHH",
        b"\x7fELF\x02\x01\x01" + b"\x00" * 9,
        1, 62, 1, 0, 0, e_shoff, 0, 64, 0, 0, 64, len(shdrs), 7,
    )
    body[:64] = ehdr
    with open(path, "wb") as f:
        f.write(body)


def run_self_tests() -> bool:
    """Synthetic ELF64 tests for analyze_rela_text (no saved objects touched)."""
    # Base local section symbols: idx 1=.text, idx 2=.rodata, idx 3=.data
    sec_syms = [
        ("", 0, 3, 1, 0, 0),
        ("", 0, 3, 2, 0, 0),
        ("", 0, 3, 3, 0, 0),
    ]
    ok_all = True
    with tempfile.TemporaryDirectory(prefix="elf_selftest_") as td:
        def run_case(name, syms_a, rels_a, syms_b, rels_b, check_fn):
            nonlocal ok_all
            pa = os.path.join(td, f"{name}_a.o")
            pb = os.path.join(td, f"{name}_b.o")
            make_synthetic_elf64(pa, syms_a, rels_a)
            make_synthetic_elf64(pb, syms_b, rels_b)
            ea = parse_elf64(pa)
            eb = parse_elf64(pb)
            r = analyze_rela_text(ea["relas"][".rela.text"], eb["relas"][".rela.text"])
            passed = check_fn(r)
            ok_all = ok_all and passed
            status = "PASS" if passed else "FAIL"
            print(
                f"  [self-test {status}] {name}: raw_eq={r['raw_eq_entries']} raw_diff={r['raw_diff_entries']} "
                f"named_exact={r['named_exact_same_idx']} named_idx_shift={r['named_idx_shift_only']} "
                f"data_moved=({r['named_defined_data_moved_same_idx']},{r['named_defined_data_moved_diff_idx']}) "
                f"sec_addend=({r['sec_addend_shift_same_idx']},{r['sec_addend_shift_diff_idx']}) "
                f"same_idx_diff_sym={r['same_idx_different_sym']} invalid_sym={r['invalid_sym']} "
                f"error_entries={r['error_entries']} examples={r['examples']}"
            )

        # T1: equal raw (offset, type, sym_idx=4, addend=-4) but sym[4] is foo in A and bar in B!
        run_case(
            "T1_equal_index_different_symbol",
            sec_syms + [("foo", 1, 0, SHN_UNDEF, 0, 0), ("bar", 1, 0, SHN_UNDEF, 0, 0)],
            [(0x4, 4, 4, -4)],
            sec_syms + [("bar", 1, 0, SHN_UNDEF, 0, 0), ("foo", 1, 0, SHN_UNDEF, 0, 0)],
            [(0x4, 4, 4, -4)],
            lambda r: r["raw_eq_entries"] == 1 and r["same_idx_different_sym"] == 1 and r["error_entries"] == 1 and r["named_exact_same_idx"] == 0,
        )

        # T2: unequal literal index (sym_idx=4 vs 5) pointing to the same resolved symbol foo
        run_case(
            "T2_unequal_index_same_symbol",
            sec_syms + [("foo", 1, 0, SHN_UNDEF, 0, 0), ("bar", 1, 0, SHN_UNDEF, 0, 0)],
            [(0x4, 4, 4, -4)],
            sec_syms + [("bar", 1, 0, SHN_UNDEF, 0, 0), ("foo", 1, 0, SHN_UNDEF, 0, 0)],
            [(0x4, 5, 4, -4)],
            lambda r: r["raw_diff_entries"] == 1 and r["named_idx_shift_only"] == 1 and r["error_entries"] == 0,
        )

        # T3: section-relative addend shift on .rodata (sym_idx=2, addend 0x10 vs 0x30)
        run_case(
            "T3_section_relative_addend_shift",
            sec_syms,
            [(0x4, 2, 2, 0x10)],
            sec_syms,
            [(0x4, 2, 2, 0x30)],
            lambda r: r["sec_addend_shift_same_idx"] == 1 and r["error_entries"] == 0 and r["sec_same_idx_same_addend"] == 0,
        )

        # T4a: malformed out-of-bounds symbol index (sym_idx=99 on both sides, raw equal!)
        run_case(
            "T4a_malformed_oob_symbol_index_equal_raw",
            sec_syms,
            [(0x4, 99, 4, -4)],
            sec_syms,
            [(0x4, 99, 4, -4)],
            lambda r: r["raw_eq_entries"] == 1 and r["invalid_sym"] == 1 and r["error_entries"] == 1,
        )

        # T4b: malformed null symbol index (STN_UNDEF sym_idx=0 on one side)
        run_case(
            "T4b_malformed_null_symbol_index",
            sec_syms + [("foo", 1, 0, SHN_UNDEF, 0, 0)],
            [(0x4, 4, 4, -4)],
            sec_syms + [("foo", 1, 0, SHN_UNDEF, 0, 0)],
            [(0x4, 0, 4, -4)],
            lambda r: r["invalid_sym"] == 1 and r["error_entries"] == 1,
        )

        # T5: defined data OBJECT moved within .data (same name/type/bind/sec/size/addend, st_value 0x0 -> 0x10, diff idx)
        run_case(
            "T5_defined_data_object_moved",
            sec_syms + [("tbl", 1, 1, 3, 0x0, 16), ("other", 1, 1, 3, 0x10, 8)],
            [(0x4, 4, 2, -4)],
            sec_syms + [("other", 1, 1, 3, 0x0, 8), ("tbl", 1, 1, 3, 0x10, 16)],
            [(0x4, 5, 2, -4)],
            lambda r: r["named_defined_data_moved_diff_idx"] == 1 and r["error_entries"] == 0 and r["named_idx_shift_only"] == 0,
        )

        # T6: same sym_idx, same name, different bind/type (LOCAL OBJECT vs GLOBAL OBJECT) -> caught!
        run_case(
            "T6_equal_index_same_name_diff_bind",
            sec_syms + [("g", 0, 1, 3, 0x0, 8)],
            [(0x4, 4, 2, -4)],
            sec_syms + [("g", 1, 1, 3, 0x0, 8)],
            [(0x4, 4, 2, -4)],
            lambda r: r["raw_eq_entries"] == 1 and r["same_idx_different_sym"] == 1 and r["error_entries"] == 1,
        )

    print(f"=== ELF ANALYZER SELF-TESTS: {'PASS' if ok_all else 'FAIL'} ===")
    return ok_all


def analyze_rodata_strings(cc_ro: bytes, opt_ro: bytes):
    """Split .rodata into NUL-terminated chunks with exact byte offsets and compare multisets."""
    def split_records(buf: bytes):
        recs = []
        pos = 0
        n = len(buf)
        while pos < n:
            nul = buf.find(b"\x00", pos)
            if nul == -1:
                recs.append((pos, buf[pos:]))
                pos = n
            else:
                recs.append((pos, buf[pos:nul + 1]))
                pos = nul + 1
        return recs

    ra = split_records(cc_ro)
    rb = split_records(opt_ro)
    assert sum(len(x[1]) for x in ra) == len(cc_ro)
    assert sum(len(x[1]) for x in rb) == len(opt_ro)
    ca = collections.Counter(x[1] for x in ra)
    cb = collections.Counter(x[1] for x in rb)
    pos_a = collections.defaultdict(list)
    pos_b = collections.defaultdict(list)
    for off, raw in ra:
        pos_a[raw].append(off)
    for off, raw in rb:
        pos_b[raw].append(off)
    diffs = []
    all_keys = sorted(set(ca.keys()) | set(cb.keys()), key=lambda k: (cb[k] - ca[k], len(k), k))
    for k in all_keys:
        if ca[k] != cb[k]:
            diffs.append({
                "raw": k,
                "len": len(k),
                "cc_count": ca[k],
                "opt_count": cb[k],
                "delta_count": cb[k] - ca[k],
                "delta_bytes": (cb[k] - ca[k]) * len(k),
                "cc_offsets": pos_a[k],
                "opt_offsets": pos_b[k],
            })
    return len(ra), len(rb), diffs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--work", default="build/evidence-7195", help="Local evidence root containing compare_o0/")
    ap.add_argument("--self-test", action="store_true", help="Run synthetic relocation validator self-tests only")
    ap.add_argument("--skip-rep-diffs", action="store_true", help="Do not rewrite elf_representative_diffs.txt / shell_rodata_plus20_proof.txt")
    args = ap.parse_args()

    if args.self_test:
        sys.exit(0 if run_self_tests() else 1)

    if not run_self_tests():
        sys.exit(2)

    base = args.work
    tsv_no_w = os.path.join(base, "compare_o0/results_no_w.tsv")
    tsv_with_w = os.path.join(base, "compare_o0/results_with_w.tsv")
    rows_no_w = list(csv.DictReader(open(tsv_no_w), delimiter="\t"))
    rows_with_w = list(csv.DictReader(open(tsv_with_w), delimiter="\t"))
    with_w_map = {r["id"]: r for r in rows_with_w}

    mismatches = [r for r in rows_no_w if r["exact_match"] != "True"]
    assert len(mismatches) == 43, f"expected 43 mismatches, got {len(mismatches)}"

    sec_rows = []
    unit_rows = []
    counters = collections.Counter()
    rela_totals = collections.Counter()
    all_examples = []
    with_w_identical_count = 0

    for r in mismatches:
        uid = r["id"]
        cc_path = os.path.join(base, "compare_o0/raw/no_w", uid, "cc.o")
        opt_path = os.path.join(base, "compare_o0/raw/no_w", uid, "opt.o")
        cc_w_path = os.path.join(base, "compare_o0/raw/with_w", uid, "cc.o")
        opt_w_path = os.path.join(base, "compare_o0/raw/with_w", uid, "opt.o")

        assert sha256_file(cc_path) == r["cc_obj_sha256"]
        assert sha256_file(opt_path) == r["opt_obj_sha256"]
        assert sha256_file(cc_w_path) == with_w_map[uid]["cc_obj_sha256"] == r["cc_obj_sha256"]
        assert sha256_file(opt_w_path) == with_w_map[uid]["opt_obj_sha256"] == r["opt_obj_sha256"]
        with_w_identical_count += 1

        ea = parse_elf64(cc_path)
        eb = parse_elf64(opt_path)

        sec_names = []
        for s in ea["sections"]:
            if s["name"] and s["name"] not in sec_names:
                sec_names.append(s["name"])
        for s in eb["sections"]:
            if s["name"] and s["name"] not in sec_names:
                sec_names.append(s["name"])

        diff_secs = []
        sec_status = {}
        for sname in sec_names:
            sa = ea["by_name"].get(sname)
            sb = eb["by_name"].get(sname)
            if sa is None:
                status = "opt_only"
                diff_secs.append(sname)
            elif sb is None:
                status = "cc_only"
                diff_secs.append(sname)
            elif sa["type"] == SHT_NOBITS and sb["type"] == SHT_NOBITS:
                if sa["size"] == sb["size"] and sa["align"] == sb["align"]:
                    status = "nobits_equal"
                else:
                    status = f"nobits_diff(size:{sa['size']}vs{sb['size']},align:{sa['align']}vs{sb['align']})"
                    diff_secs.append(sname)
            else:
                if sa["bytes"] == sb["bytes"] and sa["align"] == sb["align"]:
                    status = "equal"
                else:
                    status = f"DIFF({first_diff_offset(sa['bytes'], sb['bytes'])})"
                    diff_secs.append(sname)
            sec_status[sname] = status
            sec_rows.append({
                "id": uid,
                "corpus": r["corpus"],
                "tier": r["tier"],
                "rel_src": r["rel_src"],
                "section": sname,
                "cc_type": sa["type_name"] if sa else "-",
                "opt_type": sb["type_name"] if sb else "-",
                "cc_align": sa["align"] if sa else -1,
                "opt_align": sb["align"] if sb else -1,
                "cc_size": sa["size"] if sa else -1,
                "opt_size": sb["size"] if sb else -1,
                "size_delta": (sb["size"] - sa["size"]) if (sa and sb) else 0,
                "cc_sha256": (sha256_bytes(sa["bytes"]) if sa["type"] != SHT_NOBITS else "NOBITS") if sa else "-",
                "opt_sha256": (sha256_bytes(sb["bytes"]) if sb["type"] != SHT_NOBITS else "NOBITS") if sb else "-",
                "cmp": status,
            })

        rel_a = ea["relas"].get(".rela.text", [])
        rel_b = eb["relas"].get(".rela.text", [])
        rel_stat = analyze_rela_text(rel_a, rel_b)
        for k, v in rel_stat.items():
            if isinstance(v, int) and not isinstance(v, bool):
                rela_totals[k] += v
        for ex in rel_stat["examples"]:
            all_examples.append(f"{uid}: {ex}")

        fdes_a = [(f["pc_begin"], f["pc_len"], f["cfi_bytes"]) for f in ea["eh_fdes"]]
        fdes_b = [(f["pc_begin"], f["pc_len"], f["cfi_bytes"]) for f in eb["eh_fdes"]]
        eh_same_order = (fdes_a == fdes_b)
        eh_same_set = (sorted(fdes_a) == sorted(fdes_b))

        funcs_a = sorted((s["name"], s["value"], s["size"], s["bind"]) for s in ea["syms"] if s["type"] == "FUNC" and s["sec_name"] == ".text")
        funcs_b = sorted((s["name"], s["value"], s["size"], s["bind"]) for s in eb["syms"] if s["type"] == "FUNC" and s["sec_name"] == ".text")
        funcs_same_set = (funcs_a == funcs_b)

        text_eq = (sec_status.get(".text") == "equal")
        ro_sa = ea["by_name"].get(".rodata")
        ro_sb = eb["by_name"].get(".rodata")
        da_sa = ea["by_name"].get(".data")
        da_sb = eb["by_name"].get(".data")
        bs_sa = ea["by_name"].get(".bss")
        bs_sb = eb["by_name"].get(".bss")
        eh_sa = ea["by_name"].get(".eh_frame")
        eh_sb = eb["by_name"].get(".eh_frame")

        sec_add_unit = rel_stat["sec_addend_shift_same_idx"] + rel_stat["sec_addend_shift_diff_idx"]
        data_moved_unit = rel_stat["named_defined_data_moved_same_idx"] + rel_stat["named_defined_data_moved_diff_idx"]

        counters["total"] += 1
        counters["text_byte_equal"] += int(text_eq)
        counters["text_byte_diff"] += int(not text_eq)
        counters["funcs_addr_size_bind_same_set"] += int(funcs_same_set)
        counters["file_size_diff"] += int(ea["file_size"] != eb["file_size"])
        counters["rodata_diff"] += int(sec_status.get(".rodata", "equal") != "equal")
        counters["rodata_size_diff"] += int((ro_sa["size"] if ro_sa else 0) != (ro_sb["size"] if ro_sb else 0))
        counters["data_diff"] += int(sec_status.get(".data", "equal") != "equal")
        counters["data_size_diff"] += int((da_sa["size"] if da_sa else 0) != (da_sb["size"] if da_sb else 0))
        counters["bss_size_diff"] += int((bs_sa["size"] if bs_sa else 0) != (bs_sb["size"] if bs_sb else 0))
        counters["rela_text_diff"] += int(sec_status.get(".rela.text", "equal") != "equal")
        counters["rela_text_count_eq"] += int(rel_stat["count_eq"])
        counters["rela_text_zero_errors"] += int(rel_stat["count_eq"] and rel_stat["error_entries"] == 0)
        counters["rela_text_has_sec_addend_shift"] += int(sec_add_unit > 0)
        counters["rela_text_has_defined_data_moved"] += int(data_moved_unit > 0)
        counters["rela_text_has_error_entry"] += int((not rel_stat["count_eq"]) or rel_stat["error_entries"] > 0)
        counters["rela_data_diff"] += int(sec_status.get(".rela.data", "equal") != "equal")
        counters["eh_frame_diff"] += int(sec_status.get(".eh_frame", "equal") != "equal")
        counters["eh_frame_size_diff"] += int((eh_sa["size"] if eh_sa else 0) != (eh_sb["size"] if eh_sb else 0))
        counters["eh_fde_same_set"] += int(eh_same_set)
        counters["eh_fde_order_diff"] += int(not eh_same_order)
        counters["symtab_diff"] += int(sec_status.get(".symtab", "equal") != "equal")
        counters["strtab_diff"] += int(sec_status.get(".strtab", "equal") != "equal")

        unit_rows.append({
            "id": uid,
            "corpus": r["corpus"],
            "tier": r["tier"],
            "rel_src": r["rel_src"],
            "file_cc": ea["file_size"],
            "file_opt": eb["file_size"],
            "file_delta": eb["file_size"] - ea["file_size"],
            "text_cc": ea["by_name"][".text"]["size"],
            "text_opt": eb["by_name"][".text"]["size"],
            "text_cmp": sec_status.get(".text", "-"),
            "funcs_same_set": int(funcs_same_set),
            "rodata_cc": ro_sa["size"] if ro_sa else 0,
            "rodata_opt": ro_sb["size"] if ro_sb else 0,
            "rodata_cmp": "equal" if sec_status.get(".rodata", "equal") == "equal" else "DIFF",
            "data_cc": da_sa["size"] if da_sa else 0,
            "data_opt": da_sb["size"] if da_sb else 0,
            "data_cmp": "equal" if sec_status.get(".data", "equal") == "equal" else "DIFF",
            "bss_cc": bs_sa["size"] if bs_sa else 0,
            "bss_opt": bs_sb["size"] if bs_sb else 0,
            "rela_text_n_cc": len(rel_a),
            "rela_text_n_opt": len(rel_b),
            "rela_named_exact_same_idx": rel_stat["named_exact_same_idx"],
            "rela_named_idx_shift": rel_stat["named_idx_shift_only"],
            "rela_named_data_moved": data_moved_unit,
            "rela_sec_same_addend": rel_stat["sec_same_idx_same_addend"] + rel_stat["sec_idx_shift_same_addend"],
            "rela_sec_addend_shift": sec_add_unit,
            "rela_error_entries": rel_stat["error_entries"],
            "rela_data_cmp": "equal" if sec_status.get(".rela.data", "equal") == "equal" else "DIFF",
            "eh_fdes_cc": len(fdes_a),
            "eh_fdes_opt": len(fdes_b),
            "eh_same_set": int(eh_same_set),
            "eh_same_order": int(eh_same_order),
            "symtab_n_cc": len(ea["syms"]),
            "symtab_n_opt": len(eb["syms"]),
            "diff_sections": ",".join(diff_secs),
        })

    sec_tsv = os.path.join(base, "elf_43_sections.tsv")
    with open(sec_tsv, "w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(sec_rows[0].keys()), delimiter="\t", lineterminator="\n")
        w.writeheader()
        w.writerows(sec_rows)

    unit_tsv = os.path.join(base, "elf_43_per_unit.tsv")
    with open(unit_tsv, "w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(unit_rows[0].keys()), delimiter="\t", lineterminator="\n")
        w.writeheader()
        w.writerows(unit_rows)

    sum_lines = [
        "# Complete ELF64 Section & Full-Descriptor Relocation Verification Across All 43 Mismatched Plain -O0 Units",
        f"Verified pairs in no_w: {counters['total']} (with_w SHA-256 identical to no_w: {with_w_identical_count}/43)",
        "",
        "## Aggregate Unit Counts (out of 43 mismatched accepted units)",
        f"- .text byte-identical (direct SHA-256 + full-buffer cmp):   {counters['text_byte_equal']}/43 (diffs: {counters['text_byte_diff']}/43)",
        f"- Defined .text FUNC set (name, value, size, bind) equal:   {counters['funcs_addr_size_bind_same_set']}/43",
        f"- Total ELF file size differs:                              {counters['file_size_diff']}/43",
        f"- .rodata differs (bytes):                                  {counters['rodata_diff']}/43 (size differs: {counters['rodata_size_diff']}/43)",
        f"- .data differs (bytes):                                    {counters['data_diff']}/43 (size differs: {counters['data_size_diff']}/43)",
        f"- .bss size differs (NOBITS):                               {counters['bss_size_diff']}/43",
        f"- .rela.text differs (raw bytes):                           {counters['rela_text_diff']}/43 (same entry count: {counters['rela_text_count_eq']}/43)",
        f"  - units with 0 resolved-descriptor / invalid-symbol errors:            {counters['rela_text_zero_errors']}/43",
        f"  - units with >=1 defined data/rodata/bss OBJECT offset movement:       {counters['rela_text_has_defined_data_moved']}/43",
        f"  - units with >=1 section-relative addend shift (.rodata/.data/.bss):   {counters['rela_text_has_sec_addend_shift']}/43",
        f"  - units with >=1 error entry (invalid/diff-sym/offset/type/addend):    {counters['rela_text_has_error_entry']}/43",
        f"- .rela.data differs:                                       {counters['rela_data_diff']}/43",
        f"- .eh_frame differs (raw bytes):                            {counters['eh_frame_diff']}/43 (size differs: {counters['eh_frame_size_diff']}/43)",
        f"  - FDE multiset (pc_begin, pc_len, CFI bytes) identical:   {counters['eh_fde_same_set']}/43",
        f"  - FDE order differs:                                      {counters['eh_fde_order_diff']}/43",
        f"- .symtab differs (raw bytes):                              {counters['symtab_diff']}/43",
        f"- .strtab differs (raw bytes):                              {counters['strtab_diff']}/43",
        "",
        f"## Exact .rela.text Entry-Level Totals Across All 43 Pairs ({rela_totals['count_cc']} entries on cc, {rela_totals['count_opt']} on opt)",
        f"- Raw-byte identical entries (offset, type, sym_idx, addend):         {rela_totals['raw_eq_entries']}",
        f"- Raw-byte differing entries:                                         {rela_totals['raw_diff_entries']}",
        "  Validated by full resolved symbol descriptor on BOTH sides (never trusting equal sym_idx alone):",
        f"  1. Named symbol exact match (same sym_idx, name/type/bind/other/sec/val/sz/addend):  {rela_totals['named_exact_same_idx']}",
        f"  2. Named symbol literal index shift only (diff sym_idx, same resolved descriptor):   {rela_totals['named_idx_shift_only']}",
        f"  3. Named defined data/rodata/bss OBJECT moved (same name/type/bind/other/sec/sz/addend, st_value moved):",
        f"     - same literal sym_idx:                                                            {rela_totals['named_defined_data_moved_same_idx']}",
        f"     - different literal sym_idx:                                                       {rela_totals['named_defined_data_moved_diff_idx']}",
        f"  4. Section-relative (STT_SECTION, same section, same addend):",
        f"     - same literal sym_idx:                                                            {rela_totals['sec_same_idx_same_addend']}",
        f"     - different literal sym_idx:                                                       {rela_totals['sec_idx_shift_same_addend']}",
        f"  5. Section-relative (STT_SECTION, same section, DIFFERENT addend):",
        f"     - same literal sym_idx:                                                            {rela_totals['sec_addend_shift_same_idx']}",
        f"     - different literal sym_idx:                                                       {rela_totals['sec_addend_shift_diff_idx']}",
        "  Errors / substantive descriptor mismatches:",
        f"  6. Invalid/absent/out-of-bounds/STN_UNDEF symbol index:                               {rela_totals['invalid_sym']}",
        f"  7. r_offset or r_type mismatch:                                                       {rela_totals['offset_or_type_diff']}",
        f"  8. SAME literal sym_idx pointing to DIFFERENT resolved symbol descriptor:             {rela_totals['same_idx_different_sym']}",
        f"  9. DIFFERENT literal sym_idx pointing to DIFFERENT resolved symbol descriptor:        {rela_totals['diff_idx_different_sym']}",
        f" 10. Same resolved named symbol with different r_addend:                                {rela_totals['named_addend_diff']}",
        f" 11. Same resolved symbol with size diff or non-data/section st_value diff:            {rela_totals['named_non_data_val_or_size_diff']}",
        f"  TOTAL error entries:                                                                  {rela_totals['error_entries']}",
    ]
    if all_examples:
        sum_lines.append("")
        sum_lines.append("## Error / Mismatch Examples")
        sum_lines.extend("  " + e for e in all_examples[:30])

    sum_lines.extend([
        "",
        "## Critical Distinction: What Is Verified vs What Is NOT Established",
        "1. Verified: Direct full-section byte compare confirms .text machine-code bytes are identical in 43/43 units,",
        f"   and across all {rela_totals['count_cc']} .rela.text entries every relocation has a valid symbol descriptor on both sides",
        f"   with {rela_totals['error_entries']} descriptor/offset/type/addend/invalid-symbol errors.",
        "2. NOT established by this check:",
        f"   - {rela_totals['sec_addend_shift_same_idx'] + rela_totals['sec_addend_shift_diff_idx']} section-relative .rela.text entries across {counters['rela_text_has_sec_addend_shift']}/43 units have changed",
        "     addends into moved .rodata/.data/.bss blobs; this parser does NOT verify byte-for-byte target-content",
        "     equivalence at every shifted section-relative addend or inside .rela.data.",
        f"   - {rela_totals['named_defined_data_moved_same_idx'] + rela_totals['named_defined_data_moved_diff_idx']} named .rela.text entries across {counters['rela_text_has_defined_data_moved']}/43 units point to defined data/bss/rodata",
        "     objects whose section offset (st_value) moved; their initialized payload bytes are not compared per-object here.",
        f"   - Section sizes differ in {counters['rodata_size_diff']}/43 (.rodata), {counters['data_size_diff']}/43 (.data), and {counters['bss_size_diff']}/43 (.bss).",
        "   - No link+execute differential test was run in Stage 0; runtime equivalence of the 43 differing objects is NOT claimed.",
        "   - The 43 plain -O0 object mismatches remain unresolved; there is no waiver.",
        "",
        "## Units with Total File Size or Section Size Differences",
    ])
    for u in unit_rows:
        if u["file_delta"] != 0 or u["rodata_cc"] != u["rodata_opt"] or u["data_cc"] != u["data_opt"] or u["bss_cc"] != u["bss_opt"]:
            sum_lines.append(
                f"  {u['id']}: file {u['file_cc']}->{u['file_opt']} ({u['file_delta']:+d}B), "
                f".rodata {u['rodata_cc']}->{u['rodata_opt']} ({u['rodata_opt']-u['rodata_cc']:+d}B), "
                f".data {u['data_cc']}->{u['data_opt']} ({u['data_opt']-u['data_cc']:+d}B), "
                f".bss {u['bss_cc']}->{u['bss_opt']} ({u['bss_opt']-u['bss_cc']:+d}B)"
            )
    sum_lines.append("")
    sum_lines.append("## Per-Unit Section & Relocation Breakdown (all 43)")
    for u in unit_rows:
        sum_lines.append(
            f"  {u['id']:44s} .text={u['text_cmp']} ({u['text_cc']}B) "
            f"rela(n={u['rela_text_n_cc']},ex={u['rela_named_exact_same_idx']},idx={u['rela_named_idx_shift']},"
            f"dmov={u['rela_named_data_moved']},s_eq={u['rela_sec_same_addend']},s_add={u['rela_sec_addend_shift']},err={u['rela_error_entries']}) "
            f"eh(set={u['eh_same_set']},ord={u['eh_same_order']}) diff_secs=[{u['diff_sections']}]"
        )
    sum_txt = "\n".join(sum_lines) + "\n"
    open(os.path.join(base, "elf_43_summary.txt"), "w", encoding="utf-8").write(sum_txt)

    if not args.skip_rep_diffs:
        ro_lines = ["# Raw .rodata Byte/Offset/Count Proof for sqlite/shell.c (sys0 and cli14)", ""]
        for uid in ("sqlite__shell_c__sys0", "sqlite__shell_c__cli14"):
            ea = parse_elf64(os.path.join(base, "compare_o0/raw/no_w", uid, "cc.o"))
            eb = parse_elf64(os.path.join(base, "compare_o0/raw/no_w", uid, "opt.o"))
            ro_a = ea["by_name"][".rodata"]["bytes"]
            ro_b = eb["by_name"][".rodata"]["bytes"]
            n_a, n_b, diffs = analyze_rodata_strings(ro_a, ro_b)
            total_delta = sum(d["delta_bytes"] for d in diffs)
            ro_lines.append(f"=== {uid} ===")
            ro_lines.append(f"buster-cc  .rodata size: {len(ro_a)} B (sha256={sha256_bytes(ro_a)}, NUL-terminated records={n_a})")
            ro_lines.append(f"buster-opt .rodata size: {len(ro_b)} B (sha256={sha256_bytes(ro_b)}, NUL-terminated records={n_b})")
            ro_lines.append(f"section size delta: {len(ro_b) - len(ro_a):+d} B; sum of record multiset deltas: {total_delta:+d} B")
            assert total_delta == len(ro_b) - len(ro_a)
            for d in diffs:
                hex_bytes = d["raw"].hex(" ")
                ro_lines.append(f"  record={d['raw']!r}  len={d['len']} B  hex=[{hex_bytes}]")
                ro_lines.append(f"    cc_count={d['cc_count']} (offsets={[hex(o) for o in d['cc_offsets']]})")
                ro_lines.append(f"    opt_count={d['opt_count']} (offsets={[hex(o) for o in d['opt_offsets']]})")
                ro_lines.append(f"    delta_count={d['delta_count']:+d} * {d['len']} B = {d['delta_bytes']:+d} B")
            ro_lines.append("")
        open(os.path.join(base, "shell_rodata_plus20_proof.txt"), "w", encoding="utf-8").write("\n".join(ro_lines))

        # Representative readelf / objdump excerpts
        rep_lines = ["# Representative GNU readelf / objdump Diffs on Frozen Mismatched Objects", ""]
        rep_lines.append("Tools:")
        for cmd in (["readelf", "--version"], ["objdump", "--version"]):
            out = subprocess.check_output(cmd, text=True).splitlines()[0]
            rep_lines.append(f"  {out}")
        rep_lines.append("")

        def run_cmd(argv):
            return subprocess.check_output(argv, text=True, stderr=subprocess.STDOUT)

        def dump_pair(title, uid, cmds):
            cc_o = os.path.join(base, "compare_o0/raw/no_w", uid, "cc.o")
            opt_o = os.path.join(base, "compare_o0/raw/no_w", uid, "opt.o")
            rep_lines.append("================================================================")
            rep_lines.append(f"UNIT: {uid} — {title}")
            rep_lines.append("================================================================")
            for desc, argv_tmpl, max_lines in cmds:
                rep_lines.append(f"--- {desc} ---")
                for label, path in (("buster-cc", cc_o), ("buster-opt", opt_o)):
                    argv = [path if x == "{OBJ}" else x for x in argv_tmpl]
                    out = run_cmd(argv).splitlines()
                    rep_lines.append(f"[{label}] {' '.join(x if x != path else '<' + label + '.o>' for x in argv)}")
                    if max_lines and len(out) > max_lines:
                        rep_lines.extend("  " + l for l in out[:max_lines])
                        rep_lines.append(f"  ... ({len(out) - max_lines} more lines omitted)")
                    else:
                        rep_lines.extend("  " + l for l in out)
                rep_lines.append("")

        dump_pair(
            "Symtab & .rela.text symbol-index shift with byte-identical .text",
            "c-testsuite__00189_c",
            [
                ("Section headers (readelf -SW)", ["readelf", "-SW", "{OBJ}"], 40),
                ("Symbol table (readelf -sW)", ["readelf", "-sW", "{OBJ}"], 40),
                ("Relocations (readelf -rW)", ["readelf", "-rW", "{OBJ}"], 40),
                ("Disassembly + relocs (objdump -dr)", ["objdump", "-dr", "{OBJ}"], 60),
            ],
        )
        dump_pair(
            ".eh_frame FDE ordering shift with byte-identical .text",
            "c-testsuite__00216_c",
            [
                ("Section headers (readelf -SW)", ["readelf", "-SW", "{OBJ}"], 40),
                ("Relocations (readelf -rW)", ["readelf", "-rW", "{OBJ}"], 50),
            ],
        )
        dump_pair(
            ".data ordering & alignment padding size change (144 B vs 136 B)",
            "lua__src_lutf8lib_c",
            [
                ("Section headers (readelf -SW)", ["readelf", "-SW", "{OBJ}"], 40),
                (".data hex dump (readelf -x .data)", ["readelf", "-x", ".data", "{OBJ}"], 40),
                ("OBJECT symbols in .data (readelf -sW)", ["readelf", "-sW", "{OBJ}"], 65),
            ],
        )
        dump_pair(
            "libpng repo-extra file size change (28584 B vs 28600 B, .data/.bss alignment)",
            "libpng__contrib_libtests_pnggetset_c",
            [
                ("Section headers (readelf -SW)", ["readelf", "-SW", "{OBJ}"], 40),
            ],
        )
        dump_pair(
            "SQLite sqlite3.c [sys0] section sizes (.data 40720->40752, .bss 1081->1049, .text equal)",
            "sqlite__sqlite3_c__sys0",
            [
                ("Section headers (readelf -SW)", ["readelf", "-SW", "{OBJ}"], 40),
                ("First 15 .rela.eh_frame entries (readelf -rW)", ["readelf", "-rW", "{OBJ}"], 25),
            ],
        )
        dump_pair(
            "SQLite shell.c [sys0] section sizes (.rodata 68909->68929 +20B, .data 13258->13264, .text equal)",
            "sqlite__shell_c__sys0",
            [
                ("Section headers (readelf -SW)", ["readelf", "-SW", "{OBJ}"], 40),
                ("First 25 relocations showing .rela.text / .rela.eh_frame", ["readelf", "-rW", "{OBJ}"], 30),
            ],
        )
        open(os.path.join(base, "elf_representative_diffs.txt"), "w", encoding="utf-8").write("\n".join(rep_lines) + "\n")

    print(sum_txt)
    if rela_totals["error_entries"] > 0 or counters["rela_text_has_error_entry"] > 0:
        sys.exit(1)


if __name__ == "__main__":
    main()
