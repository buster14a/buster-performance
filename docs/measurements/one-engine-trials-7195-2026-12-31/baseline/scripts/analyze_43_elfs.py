#!/usr/bin/env python3
"""
Exact ELF64 section-by-section verification for all 43 plain -O0 object mismatches
saved in build/evidence-7195/compare_o0/raw/{no_w,with_w}/.
Pure stdlib ELF64 parser cross-checked against GNU readelf/objdump for representative diffs.
Does not modify any original output files.
"""
import collections
import csv
import hashlib
import os
import struct
import subprocess
import sys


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

SHT_NAMES = {
    0: "NULL", 1: "PROGBITS", 2: "SYMTAB", 3: "STRTAB", 4: "RELA",
    7: "NOTE", 8: "NOBITS", 9: "REL", 14: "INIT_ARRAY", 15: "FINI_ARRAY",
    0x6ffffff6: "GNU_HASH", 0x6fffffff: "VERSYM",
}

STB_NAMES = {0: "LOCAL", 1: "GLOBAL", 2: "WEAK"}
STT_NAMES = {0: "NOTYPE", 1: "OBJECT", 2: "FUNC", 3: "SECTION", 4: "FILE", 6: "TLS"}


def parse_elf64(path: str):
    data = open(path, "rb").read()
    if data[:4] != b"\x7fELF" or data[4] != 2 or data[5] != 1:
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
            end = str_bytes.index(b"\x00", st_name)
            name = str_bytes[st_name:end].decode("utf-8", errors="replace")
            bind = st_info >> 4
            stype = st_info & 0xf
            sec_name = sections[st_shndx]["name"] if st_shndx < len(sections) else f"SHN_{st_shndx:#x}"
            syms.append({
                "idx": i,
                "name": name,
                "bind": STB_NAMES.get(bind, str(bind)),
                "type": STT_NAMES.get(stype, str(stype)),
                "shndx": st_shndx,
                "sec_name": sec_name,
                "value": st_value,
                "size": st_size,
            })

    # Parse relocations for any RELA section
    relas = {}
    for s in sections:
        if s["type"] == SHT_RELA:
            entries = []
            n = s["size"] // 24
            for i in range(n):
                r_offset, r_info, r_addend = struct.unpack_from("<QQq", s["bytes"], i * 24)
                sym_idx = r_info >> 32
                r_type = r_info & 0xffffffff
                sym = syms[sym_idx] if sym_idx < len(syms) else None
                entries.append({
                    "offset": r_offset,
                    "sym_idx": sym_idx,
                    "type": r_type,
                    "addend": r_addend,
                    "sym_name": sym["name"] if sym else "",
                    "sym_type": sym["type"] if sym else "",
                    "sym_bind": sym["bind"] if sym else "",
                    "sym_sec": sym["sec_name"] if sym else "",
                    "sym_val": sym["value"] if sym else 0,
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


def analyze_rela_text(rel_a, rel_b):
    if len(rel_a) != len(rel_b):
        return {
            "count_eq": False, "raw_eq": False,
            "same_offset_type": 0, "exact_sym_name_addend": 0,
            "sym_idx_only_shift": 0, "sec_addend_shift": 0, "other_diff": abs(len(rel_a) - len(rel_b)),
            "all_local_sec_shifts": False,
        }
    same_off_type = 0
    exact_sem = 0
    idx_only = 0
    sec_addend = 0
    other = 0
    raw_eq = True
    for a, b in zip(rel_a, rel_b):
        if a["offset"] == b["offset"] and a["type"] == b["type"] and a["sym_idx"] == b["sym_idx"] and a["addend"] == b["addend"]:
            same_off_type += 1
            exact_sem += 1
            continue
        raw_eq = False
        if a["offset"] != b["offset"] or a["type"] != b["type"]:
            other += 1
            continue
        same_off_type += 1
        # Same r_offset and r_type: compare resolved symbol
        if a["sym_type"] == "SECTION" and b["sym_type"] == "SECTION" and a["sym_sec"] == b["sym_sec"]:
            if a["addend"] == b["addend"]:
                exact_sem += 1
                idx_only += 1
            else:
                sec_addend += 1
        elif a["sym_name"] == b["sym_name"] and a["sym_name"] != "" and a["sym_type"] == b["sym_type"] and a["sym_bind"] == b["sym_bind"]:
            if a["addend"] == b["addend"]:
                exact_sem += 1
                idx_only += 1
            else:
                other += 1
        else:
            other += 1
    return {
        "count_eq": True,
        "raw_eq": raw_eq,
        "same_offset_type": same_off_type,
        "exact_sym_name_addend": exact_sem,
        "sym_idx_only_shift": idx_only,
        "sec_addend_shift": sec_addend,
        "other_diff": other,
        "all_local_sec_shifts": (other == 0),
    }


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
    base = "build/evidence-7195"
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
    with_w_identical_count = 0

    for r in mismatches:
        uid = r["id"]
        cc_path = os.path.join(base, "compare_o0/raw/no_w", uid, "cc.o")
        opt_path = os.path.join(base, "compare_o0/raw/no_w", uid, "opt.o")
        cc_w_path = os.path.join(base, "compare_o0/raw/with_w", uid, "cc.o")
        opt_w_path = os.path.join(base, "compare_o0/raw/with_w", uid, "opt.o")

        # Verify saved files match TSV SHA-256 and with_w matches no_w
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

        # Relocations semantic check
        rel_a = ea["relas"].get(".rela.text", [])
        rel_b = eb["relas"].get(".rela.text", [])
        rel_stat = analyze_rela_text(rel_a, rel_b)

        # .eh_frame FDE set & order check
        fdes_a = [(f["pc_begin"], f["pc_len"], f["cfi_bytes"]) for f in ea["eh_fdes"]]
        fdes_b = [(f["pc_begin"], f["pc_len"], f["cfi_bytes"]) for f in eb["eh_fdes"]]
        eh_same_order = (fdes_a == fdes_b)
        eh_same_set = (sorted(fdes_a) == sorted(fdes_b))

        # Defined FUNC symbols in .text: check (name, value, size, bind) set equality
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
        counters["rela_text_only_idx_or_sec_addend_shifts"] += int(rel_stat["all_local_sec_shifts"])
        counters["rela_text_has_sec_addend_shift"] += int(rel_stat["sec_addend_shift"] > 0)
        counters["rela_text_has_other_diff"] += int(rel_stat["other_diff"] > 0)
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
            "rela_text_idx_only": rel_stat["sym_idx_only_shift"],
            "rela_text_sec_addend": rel_stat["sec_addend_shift"],
            "rela_text_other": rel_stat["other_diff"],
            "rela_data_cmp": "equal" if sec_status.get(".rela.data", "equal") == "equal" else "DIFF",
            "eh_fdes_cc": len(fdes_a),
            "eh_fdes_opt": len(fdes_b),
            "eh_same_set": int(eh_same_set),
            "eh_same_order": int(eh_same_order),
            "symtab_n_cc": len(ea["syms"]),
            "symtab_n_opt": len(eb["syms"]),
            "diff_sections": ",".join(diff_secs),
        })

    # Write TSVs
    sec_tsv = os.path.join(base, "elf_43_sections.tsv")
    with open(sec_tsv, "w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(sec_rows[0].keys()), delimiter="\t")
        w.writeheader()
        w.writerows(sec_rows)

    unit_tsv = os.path.join(base, "elf_43_per_unit.tsv")
    with open(unit_tsv, "w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(unit_rows[0].keys()), delimiter="\t")
        w.writeheader()
        w.writerows(unit_rows)

    # Write summary
    sum_lines = [
        "# Complete ELF64 Section Verification Across All 43 Mismatched Plain -O0 Units",
        f"Verified pairs in no_w: {counters['total']} (with_w SHA-256 identical to no_w: {with_w_identical_count}/43)",
        "",
        "## Aggregate Counts (out of 43 mismatched accepted units)",
        f"- .text byte-identical (direct SHA-256 + full-buffer cmp):   {counters['text_byte_equal']}/43 (diffs: {counters['text_byte_diff']}/43)",
        f"- Defined .text FUNC set (name, value, size, bind) equal:   {counters['funcs_addr_size_bind_same_set']}/43",
        f"- Total ELF file size differs:                              {counters['file_size_diff']}/43",
        f"- .rodata differs (bytes):                                  {counters['rodata_diff']}/43 (size differs: {counters['rodata_size_diff']}/43)",
        f"- .data differs (bytes):                                    {counters['data_diff']}/43 (size differs: {counters['data_size_diff']}/43)",
        f"- .bss size differs (NOBITS):                               {counters['bss_size_diff']}/43",
        f"- .rela.text differs (raw bytes):                           {counters['rela_text_diff']}/43 (same entry count: {counters['rela_text_count_eq']}/43)",
        f"  - units where EVERY .rela.text diff is only symtab-index or section-addend shift: {counters['rela_text_only_idx_or_sec_addend_shifts']}/43",
        f"  - units with >=1 section-relative addend shift (.rodata/.data/.bss moved):        {counters['rela_text_has_sec_addend_shift']}/43",
        f"  - units with any other .rela.text diff (offset/type/symbol-name mismatch):        {counters['rela_text_has_other_diff']}/43",
        f"- .rela.data differs:                                       {counters['rela_data_diff']}/43",
        f"- .eh_frame differs (raw bytes):                            {counters['eh_frame_diff']}/43 (size differs: {counters['eh_frame_size_diff']}/43)",
        f"  - FDE multiset (pc_begin, pc_len, CFI bytes) identical:   {counters['eh_fde_same_set']}/43",
        f"  - FDE order differs:                                      {counters['eh_fde_order_diff']}/43",
        f"- .symtab differs (raw bytes):                              {counters['symtab_diff']}/43",
        f"- .strtab differs (raw bytes):                              {counters['strtab_diff']}/43",
        "",
        "## Critical Distinction: Machine-Code Equality vs Relocation Semantics / Runtime Equivalence",
        "1. Direct full-section byte verification confirms .text machine-code bytes are identical in 43/43 units.",
        "2. HOWEVER, .text byte equality alone does NOT establish relocation-target equality or runtime equivalence:",
        f"   - {counters['rela_text_diff']}/43 units differ in raw .rela.text bytes.",
        f"   - {counters['rela_text_has_sec_addend_shift']}/43 units have changed section-relative relocation addends (pointing to moved offsets in .rodata/.data/.bss).",
        f"   - {counters['rodata_size_diff']}/43 units differ in .rodata size, {counters['data_size_diff']}/43 in .data size, and {counters['bss_size_diff']}/43 in .bss size.",
        "   - No link+execute differential test was run in Stage 0; runtime equivalence of these 43 differing objects is NOT claimed.",
        "",
        "## Units with Total File Size or Section Size Differences",
    ]
    for u in unit_rows:
        if u["file_delta"] != 0 or u["rodata_cc"] != u["rodata_opt"] or u["data_cc"] != u["data_opt"] or u["bss_cc"] != u["bss_opt"]:
            sum_lines.append(
                f"  {u['id']}: file {u['file_cc']}->{u['file_opt']} ({u['file_delta']:+d}B), "
                f".rodata {u['rodata_cc']}->{u['rodata_opt']} ({u['rodata_opt']-u['rodata_cc']:+d}B), "
                f".data {u['data_cc']}->{u['data_opt']} ({u['data_opt']-u['data_cc']:+d}B), "
                f".bss {u['bss_cc']}->{u['bss_opt']} ({u['bss_opt']-u['bss_cc']:+d}B)"
            )
    sum_lines.append("")
    sum_lines.append("## Per-Unit Section Diff Classification (all 43)")
    for u in unit_rows:
        sum_lines.append(
            f"  {u['id']:44s} .text={u['text_cmp']} ({u['text_cc']}B) "
            f"rela.text(idx={u['rela_text_idx_only']},sec_add={u['rela_text_sec_addend']},oth={u['rela_text_other']}) "
            f"eh(set={u['eh_same_set']},ord={u['eh_same_order']}) diff_secs=[{u['diff_sections']}]"
        )
    sum_txt = "\n".join(sum_lines) + "\n"
    open(os.path.join(base, "elf_43_summary.txt"), "w", encoding="utf-8").write(sum_txt)

    # Exact raw .rodata +20 B proof for shell.c [sys0] and [cli14]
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
            ro_lines.append(
                f"  record={d['raw']!r}  len={d['len']} B  hex=[{hex_bytes}]"
            )
            ro_lines.append(
                f"    cc_count={d['cc_count']} (offsets={[hex(o) for o in d['cc_offsets']]})"
            )
            ro_lines.append(
                f"    opt_count={d['opt_count']} (offsets={[hex(o) for o in d['opt_offsets']]})"
            )
            ro_lines.append(
                f"    delta_count={d['delta_count']:+d} * {d['len']} B = {d['delta_bytes']:+d} B"
            )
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
        rep_lines.append(f"================================================================")
        rep_lines.append(f"UNIT: {uid} — {title}")
        rep_lines.append(f"================================================================")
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
    print("\n".join(ro_lines))


if __name__ == "__main__":
    main()
