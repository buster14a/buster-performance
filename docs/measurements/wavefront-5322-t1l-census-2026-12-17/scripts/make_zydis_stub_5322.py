#!/usr/bin/env python3
"""Create raddbg_base and raddbg_no_zydis_20 (19 Zydis flat tables + OPERAND_DEFINITIONS)
in out_dir using #5320's exact raddbg.tsv table coordinates."""
import csv
import os
import re
import shutil
import sys


def find_matching_rbrace(text, lbrace_idx):
    n = len(text)
    assert text[lbrace_idx] == "{"
    depth = 0
    i = lbrace_idx
    while i < n:
        c = text[i]
        if c == "/" and i + 1 < n and text[i + 1] == "/":
            nl = text.find("\n", i + 2)
            i = n if nl < 0 else nl + 1
            continue
        if c == "/" and i + 1 < n and text[i + 1] == "*":
            end = text.find("*/", i + 2)
            i = n if end < 0 else end + 2
            continue
        if c == '"' or c == "'":
            q = c
            i += 1
            while i < n:
                if text[i] == "\\":
                    i += 2
                elif text[i] == q:
                    i += 1
                    break
                else:
                    i += 1
            continue
        if c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                return i
        i += 1
    raise RuntimeError(f"Unmatched '{{' at offset {lbrace_idx}")


def line_start_offsets(text):
    offs = [0]
    pos = 0
    while True:
        nl = text.find("\n", pos)
        if nl < 0:
            break
        offs.append(nl + 1)
        pos = nl + 1
    return offs


def stub_file(src_path, dst_path, specs):
    with open(src_path, "r", encoding="latin-1") as f:
        text = f.read()
    loffs = line_start_offsets(text)
    edits = []
    for name, line_1b, n_elems in specs:
        lstart = loffs[line_1b - 1]
        lend = loffs[line_1b] if line_1b < len(loffs) else len(text)
        lb = text.find("{", lstart, lend)
        if lb < 0:
            lb = text.find("{", max(0, lstart - 80), min(len(text), lend + 80))
        if lb < 0:
            raise RuntimeError(f"Could not find '{{' for {name} at {src_path}:{line_1b}")
        rb = find_matching_rbrace(text, lb)
        eq = text.rfind("=", max(0, lb - 120), lb)
        if eq < 0:
            raise RuntimeError(f"Could not find '=' before '{{' for {name} at {src_path}:{line_1b}")
        decl_start = max(0, eq - 120)
        semi = text.rfind(";", decl_start, eq)
        if semi >= 0:
            decl_start = semi + 1
        decl_seg = text[decl_start:eq]
        m = re.search(r"\[\s*\]", decl_seg)
        if m:
            edits.append((decl_start + m.start(), decl_start + m.end(), f"[{n_elems}]"))
        edits.append((lb, rb + 1, "{0}"))
    edits.sort(key=lambda e: e[0], reverse=True)
    prev_s = len(text) + 1
    out = text
    for s, e, rep in edits:
        if e > prev_s:
            raise RuntimeError(f"Overlapping edit in {src_path}: ({s},{e}) vs {prev_s}")
        out = out[:s] + rep + out[e:]
        prev_s = s
    os.makedirs(os.path.dirname(dst_path), exist_ok=True)
    with open(dst_path, "w", encoding="latin-1") as f:
        f.write(out)
    return len(specs), len(text) - len(out)


def make_symlink_tree(src_root, dst_root, modified_relpaths):
    if os.path.exists(dst_root):
        shutil.rmtree(dst_root)
    os.makedirs(dst_root, exist_ok=True)
    real_dirs = {""}
    for rp in modified_relpaths:
        d = os.path.dirname(rp)
        while d:
            real_dirs.add(d)
            d = os.path.dirname(d)

    def populate(rel_dir):
        sdir = os.path.join(src_root, rel_dir) if rel_dir else src_root
        ddir = os.path.join(dst_root, rel_dir) if rel_dir else dst_root
        os.makedirs(ddir, exist_ok=True)
        for entry in os.listdir(sdir):
            s = os.path.join(sdir, entry)
            d = os.path.join(ddir, entry)
            child_rel = os.path.join(rel_dir, entry) if rel_dir else entry
            if child_rel in modified_relpaths:
                continue
            if os.path.isdir(s) and child_rel in real_dirs:
                populate(child_rel)
            else:
                os.symlink(s, d)

    populate("")


def main():
    raddbg_tsv = sys.argv[1]
    rad_src = sys.argv[2]
    out_dir = sys.argv[3]
    rows = []
    with open(raddbg_tsv, "r", encoding="utf-8") as f:
        for r in csv.DictReader(f, delimiter="\t"):
            if r["rec_type"] == "TABLE":
                rows.append(r)

    flat19 = [
        r for r in rows
        if r["elem_class"].startswith("FLAT_STRUCT") and int(r["n_elems"]) >= 32
        and r["tier_b_macrofree"] == "0" and r["file"].endswith("zydis.c")
    ]
    opdefs = [r for r in rows if r["name"] == "OPERAND_DEFINITIONS"]
    zydis20 = flat19 + opdefs

    variants = {
        "raddbg_base": [],
        "raddbg_no_zydis_flat19": flat19,
        "raddbg_no_zydis_opdefs": opdefs,
        "raddbg_no_zydis_20": zydis20,
    }
    rad_prefix = os.path.realpath(rad_src) + os.sep
    for vname, vrows in variants.items():
        by_rel = {}
        for r in vrows:
            rp = os.path.realpath(r["file"])
            assert rp.startswith(rad_prefix), f"{rp} not under {rad_prefix}"
            rel = rp[len(rad_prefix):]
            by_rel.setdefault(rel, []).append((r["name"], int(r["line"]), int(r["n_elems"])))
        vroot = os.path.join(out_dir, vname)
        make_symlink_tree(rad_src, vroot, set(by_rel.keys()))
        tot_n = 0
        tot_saved = 0
        for rel, specs in by_rel.items():
            n, saved = stub_file(os.path.join(rad_src, rel), os.path.join(vroot, rel), specs)
            tot_n += n
            tot_saved += saved
        print(f"[{vname}] stubbed {tot_n} tables across {len(by_rel)} files, removed {tot_saved:,} source bytes")


if __name__ == "__main__":
    main()
