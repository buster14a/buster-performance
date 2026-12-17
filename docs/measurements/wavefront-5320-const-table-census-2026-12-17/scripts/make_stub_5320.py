#!/usr/bin/env python3
"""Create table-stubbed copies of corpus source files for #5320 Step 0 hardware cycle attribution.

Replaces `{ ... }` of selected static constant-table initializers with `{0}` while
preserving explicit outer array bounds (`[]` -> `[n_elems]`) so `sizeof(...)`,
all function bodies, and all symbols compile identically.
"""
import csv
import os
import re
import shutil
import sys


def find_matching_rbrace(text, lbrace_idx):
    """Find matching '}' for '{' at lbrace_idx, skipping comments and string/char literals."""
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
    """specs: list of (name, line_1based, n_elems)."""
    with open(src_path, "r", encoding="latin-1") as f:
        text = f.read()
    loffs = line_start_offsets(text)

    edits = []
    for name, line_1b, n_elems in specs:
        lstart = loffs[line_1b - 1]
        # Find '{' on or right after line_1b (handle '= {0,' on same line as well)
        lend = loffs[line_1b] if line_1b < len(loffs) else len(text)
        lb = text.find("{", lstart, lend)
        if lb < 0:
            # Look slightly earlier/later if line drifted by 1
            lb = text.find("{", max(0, lstart - 80), min(len(text), lend + 80))
        if lb < 0:
            raise RuntimeError(f"Could not find '{{' for {name} at {src_path}:{line_1b}")
        rb = find_matching_rbrace(text, lb)

        # Look backwards before '{' for '=' and optional empty '[]'
        eq = text.rfind("=", max(0, lb - 120), lb)
        if eq < 0:
            raise RuntimeError(f"Could not find '=' before '{{' for {name} at {src_path}:{line_1b}")

        # Search for empty '[]' on the declarator (before '=', up to 80 chars back, stopping at ';')
        decl_start = max(0, eq - 120)
        semi = text.rfind(";", decl_start, eq)
        if semi >= 0:
            decl_start = semi + 1
        decl_seg = text[decl_start:eq]
        # Replace the FIRST '[]' in decl_seg (handles both `foo[] =` and `foo[][2] =`)
        m = re.search(r"\[\s*\]", decl_seg)
        if m:
            b_start = decl_start + m.start()
            b_end = decl_start + m.end()
            edits.append((b_start, b_end, f"[{n_elems}]"))

        edits.append((lb, rb + 1, "{0}"))

    # Apply edits from right to left (check non-overlapping)
    edits.sort(key=lambda e: e[0], reverse=True)
    prev_s = len(text) + 1
    out = text
    for s, e, rep in edits:
        if e > prev_s:
            raise RuntimeError(f"Overlapping edit in {src_path}: ({s},{e}) vs prev {prev_s}")
        out = out[:s] + rep + out[e:]
        prev_s = s

    os.makedirs(os.path.dirname(dst_path), exist_ok=True)
    with open(dst_path, "w", encoding="latin-1") as f:
        f.write(out)
    return len(specs), len(text) - len(out)


def make_symlink_tree(src_root, dst_root, modified_relpaths):
    """Create lightweight symlink tree of src_root at dst_root, materializing directories
    that contain any path in modified_relpaths."""
    if os.path.exists(dst_root):
        shutil.rmtree(dst_root)
    os.makedirs(dst_root, exist_ok=True)

    # Collect all ancestor dirs that must be real directories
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
                continue  # caller writes modified file here
            if os.path.isdir(s) and child_rel in real_dirs:
                populate(child_rel)
            else:
                os.symlink(s, d)

    populate("")


def load_tables(tsv_path):
    rows = []
    with open(tsv_path, "r", encoding="utf-8") as f:
        for r in csv.DictReader(f, delimiter="\t"):
            if r["rec_type"] == "TABLE":
                rows.append(r)
    return rows


def main():
    tsv_dir = sys.argv[1]
    out_dir = sys.argv[2]
    rad_src = sys.argv[3]
    sqlite_c = sys.argv[4]
    shell_c = sys.argv[5]
    musl_root = sys.argv[6]

    os.makedirs(out_dir, exist_ok=True)

    # 1. sqlite3: base + no_tierA
    sq_rows = load_tables(os.path.join(tsv_dir, "sqlite3.tsv"))
    sq_ta = [(r["name"], int(r["line"]), int(r["n_elems"])) for r in sq_rows if r["tier_a_all"] == "1"]
    shutil.copy2(sqlite_c, os.path.join(out_dir, "sqlite3_base.c"))
    n, saved = stub_file(sqlite_c, os.path.join(out_dir, "sqlite3_no_tierA.c"), sq_ta)
    print(f"[sqlite3_no_tierA] stubbed {n} tables, removed {saved:,} source bytes")

    # 2. shell: base + no_tierA + no_tierB
    sh_rows = load_tables(os.path.join(tsv_dir, "shell.tsv"))
    sh_ta = [(r["name"], int(r["line"]), int(r["n_elems"])) for r in sh_rows if r["tier_a_all"] == "1"]
    sh_tb = [(r["name"], int(r["line"]), int(r["n_elems"])) for r in sh_rows if r["tier_b_macrofree"] == "1"]
    shutil.copy2(shell_c, os.path.join(out_dir, "shell_base.c"))
    n, saved = stub_file(shell_c, os.path.join(out_dir, "shell_no_tierA.c"), sh_ta)
    print(f"[shell_no_tierA] stubbed {n} tables, removed {saved:,} source bytes")
    n, saved = stub_file(shell_c, os.path.join(out_dir, "shell_no_tierB.c"), sh_tb)
    print(f"[shell_no_tierB] stubbed {n} tables, removed {saved:,} source bytes")

    # 3. raddbg variants
    rad_rows = load_tables(os.path.join(tsv_dir, "raddbg.tsv"))
    rad_variants = {
        "raddbg_base": [],
        "raddbg_no_tierA_all29": [r for r in rad_rows if r["tier_a_all"] == "1"],
        "raddbg_no_tierA_rawbytes6": [r for r in rad_rows if r["tier_a_all"] == "1" and int(r["rb_elems"]) > 0],
        "raddbg_no_tierA_resid23": [r for r in rad_rows if r["tier_a_all"] == "1" and int(r["rb_elems"]) == 0],
        "raddbg_no_tierB_raw_macrofree": [r for r in rad_rows if r["tier_b_macrofree"] == "1"],
        "raddbg_no_zydis_flat20": [
            r for r in rad_rows
            if r["elem_class"].startswith("FLAT_STRUCT") and int(r["n_elems"]) >= 32
            and r["tier_b_macrofree"] == "0" and r["file"].endswith("zydis.c")
        ],
        "raddbg_no_zydis_enc_instr": [r for r in rad_rows if r["name"] == "encoder_instructions"],
        "raddbg_no_zydis_istr_defs": [r for r in rad_rows if r["name"].startswith("ISTR_DEFINITIONS_")],
        "raddbg_no_zydis_filters": [
            r for r in rad_rows
            if r["name"].startswith("FILTERS_") and r["elem_class"].startswith("FLAT_STRUCT") and int(r["n_elems"]) >= 32
        ],
        "raddbg_no_zydis_operand_defs": [r for r in rad_rows if r["name"] == "OPERAND_DEFINITIONS"],
    }

    rad_prefix = os.path.realpath(rad_src) + os.sep
    for vname, vrows in rad_variants.items():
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

    # 4. musl: (a) iconv.c #include-body tables (standalone --perf-stages), (b) full musl1336 Tier A 25 tables
    musl_rows = load_tables(os.path.join(tsv_dir, "musl1336.tsv"))
    musl_ta = [r for r in musl_rows if r["tier_a_all"] == "1"]
    musl_prefix = os.path.realpath(musl_root) + os.sep
    by_rel_musl = {}
    seen_musl = set()
    for r in musl_ta:
        rp = os.path.realpath(r["file"])
        assert rp.startswith(musl_prefix), f"{rp} not under {musl_prefix}"
        rel = rp[len(musl_prefix):]
        key = (rel, int(r["line"]))
        if key in seen_musl:
            continue
        seen_musl.add(key)
        by_rel_musl.setdefault(rel, []).append((r["name"], int(r["line"]), int(r["n_elems"])))

    make_symlink_tree(musl_root, os.path.join(out_dir, "musl_base"), set())
    make_symlink_tree(musl_root, os.path.join(out_dir, "musl_no_tierA"), set(by_rel_musl.keys()))
    tot_n = 0
    tot_saved = 0
    for rel, specs in by_rel_musl.items():
        n, saved = stub_file(os.path.join(musl_root, rel), os.path.join(out_dir, "musl_no_tierA", rel), specs)
        tot_n += n
        tot_saved += saved
    print(f"[musl_no_tierA] stubbed {tot_n} tables across {len(by_rel_musl)} files, removed {tot_saved:,} source bytes")

    # Also build iconv_no_inc_tables (stubbing the 7 #include-body numeric tables in src/locale/iconv.c)
    iconv_rel = "src/locale/iconv.c"
    iconv_tables = [
        r for r in musl_rows
        if r["file"].endswith("/src/locale/iconv.c")
        and r["name"] in ("legacy_chars", "jis0208", "gb18030", "big5", "hkscs", "ksc", "rev_jis")
    ]
    make_symlink_tree(musl_root, os.path.join(out_dir, "musl_iconv_stub"), {iconv_rel})
    specs = [(r["name"], int(r["line"]), int(r["n_elems"])) for r in iconv_tables]
    n, saved = stub_file(
        os.path.join(musl_root, iconv_rel),
        os.path.join(out_dir, "musl_iconv_stub", iconv_rel),
        specs,
    )
    print(f"[musl_iconv_stub] stubbed {n} #include-body tables in iconv.c")


if __name__ == "__main__":
    main()
