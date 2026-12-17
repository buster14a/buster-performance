#!/usr/bin/env python3
"""Analyze #5320 Step 0 7-corpus static constant-table census TSV files."""
import csv
import os
import sys
from collections import defaultdict

CORPORA = ["raddbg", "radbin", "lnk", "sqlite3", "shell", "lua33", "musl1336"]

def load_tsv(path):
    units = []
    tables = []
    with open(path, "r", encoding="utf-8") as f:
        r = csv.DictReader(f, delimiter="\t")
        for row in r:
            if row["rec_type"] == "UNIT_SUMMARY":
                units.append(row)
            elif row["rec_type"] == "TABLE":
                tables.append(row)
    return units, tables

def gi(row, k):
    return int(row[k])

def summarize_corpus(name, units, tables):
    print(f"\n==================== {name.upper()} ====================")
    n_units = len(units)
    tot_lex = sum(gi(u, "raw_toks") for u in units)
    tot_exp = sum(gi(u, "exp_toks") for u in units)
    tot_exp_mac = sum(gi(u, "exp_toks_macro") for u in units)
    tot_rb_toks = sum(gi(u, "rb_toks") for u in units)
    tot_rb_elems = sum(gi(u, "rb_elems") for u in units)
    tot_rb_bytes = sum(gi(u, "rb_src_bytes") for u in units)
    tot_fd = sum(gi(u, "toks_fast_decl") for u in units)
    tot_fi = sum(gi(u, "toks_flat_int") for u in units)
    tot_fs = sum(gi(u, "toks_flat_struct") for u in units)
    tot_f2 = sum(gi(u, "toks_flat_2d") for u in units)
    tot_gs = sum(gi(u, "toks_general_step") for u in units)
    print(f"Units: {n_units} | total_lex_toks={tot_lex:,} | total_exp_toks={tot_exp:,} (from_macro={tot_exp_mac:,}, {100.0*tot_exp_mac/max(1,tot_exp):.1f}%)")
    print(f"Existing RAW_BYTES: runs={tot_rb_toks:,} elems={tot_rb_elems:,} raw_src_bytes={tot_rb_bytes:,}")
    print(f"Existing FILE_SCOPE init paths (post-PP toks): fast_decl={tot_fd:,} flat_int={tot_fi:,} flat_struct={tot_fs:,} flat_2d={tot_f2:,} general_step={tot_gs:,}")

    # Tier A: scalar int arrays >= 32 elements
    scalar_32 = [t for t in tables if t["elem_class"].startswith("SCALAR_") and t["elem_class"] != "SCALAR_SINGLE" and gi(t, "n_elems") >= 32]
    ta_qual = [t for t in scalar_32 if gi(t, "tier_a_all") == 1]
    ta_rej = [t for t in scalar_32 if gi(t, "tier_a_all") == 0]

    ta_raw_b = sum(gi(t, "raw_src_bytes") for t in ta_qual)
    ta_rb_b = sum(gi(t, "rb_src_bytes") for t in ta_qual)
    ta_resid_b = sum(max(0, gi(t, "raw_src_bytes") - gi(t, "rb_src_bytes")) for t in ta_qual)
    ta_raw_toks = sum(gi(t, "raw_toks") for t in ta_qual)
    ta_exp_toks = sum(gi(t, "exp_toks") for t in ta_qual)
    ta_resid_toks = sum(gi(t, "tier_a_resid_toks") for t in ta_qual)
    ta_rb_elems = sum(gi(t, "rb_elems") for t in ta_qual)
    ta_elems = sum(gi(t, "n_elems") for t in ta_qual)
    ta_data_b = sum(gi(t, "data_bytes") for t in ta_qual)

    print(f"\n[TIER A — Pure Numeric/Hex/Signed-Int Static Arrays >= 32 elems]")
    print(f"  All scalar-int arrays >=32 elems: {len(scalar_32)} (qualifying macro-free={len(ta_qual)}, rejected={len(ta_rej)})")
    print(f"  Qualifying Tier A ALL: tables={len(ta_qual)} elems={ta_elems:,} data_B={ta_data_b:,} raw_src_B={ta_raw_b:,} raw_toks={ta_raw_toks:,} post_PP_toks={ta_exp_toks:,}")
    print(f"    Already in WF_TOK_RAW_BYTES: elems={ta_rb_elems:,} ({100.0*ta_rb_elems/max(1,ta_elems):.1f}%) raw_src_B={ta_rb_b:,} ({100.0*ta_rb_b/max(1,ta_raw_b):.1f}%)")
    print(f"    RESIDUAL (NOT in RAW_BYTES): resid_raw_src_B={ta_resid_b:,} resid_post_PP_toks={ta_resid_toks:,} ({100.0*ta_resid_toks/max(1,tot_exp):.2f}% of TU exp_toks)")
    if ta_qual:
        by_cls = defaultdict(lambda: [0, 0, 0, 0])
        for t in ta_qual:
            c = t["elem_class"]
            by_cls[c][0] += 1
            by_cls[c][1] += gi(t, "n_elems")
            by_cls[c][2] += gi(t, "tier_a_resid_toks")
            by_cls[c][3] += max(0, gi(t, "raw_src_bytes") - gi(t, "rb_src_bytes"))
        print("    By type:", ", ".join(f"{k}(n={v[0]},el={v[1]:,},res_toks={v[2]:,},res_B={v[3]:,})" for k, v in sorted(by_cls.items())))
    if ta_rej:
        rej_toks = sum(gi(t, "exp_toks") for t in ta_rej)
        reasons = defaultdict(int)
        for t in ta_rej:
            if gi(t, "lbrace_mac"): reasons["lbrace_from_macro"] += 1
            elif not gi(t, "same_file"): reasons["diff_file"] += 1
            elif gi(t, "has_hash"): reasons["has_hash_dir"] += 1
            elif gi(t, "has_splice"): reasons["has_splice"] += 1
            elif gi(t, "raw_macro_idents"): reasons["has_macro_idents"] += 1
            elif gi(t, "raw_enum_idents"): reasons["has_enum_idents"] += 1
            elif gi(t, "raw_idents"): reasons["has_other_idents"] += 1
            elif gi(t, "raw_expr_ops"): reasons["has_expr_ops"] += 1
            elif gi(t, "raw_designators"): reasons["has_designators"] += 1
            elif gi(t, "raw_str_char"): reasons["has_str_char"] += 1
            else: reasons["other"] += 1
        print(f"    Rejected scalar>=32 ({len(ta_rej)}, exp_toks={rej_toks:,}): {dict(reasons)}")

    # Tier B: struct arrays >= 32 elements
    flat_32 = [t for t in tables if t["elem_class"] in ("FLAT_STRUCT_1D", "FLAT_STRUCT_2D", "FLAT_STRUCT_2D_WIDE") and gi(t, "n_elems") >= 32]
    other_st_32 = [t for t in tables if t["elem_class"] in ("STRUCT_OTHER_1D", "STRUCT_OTHER_2D") and gi(t, "n_elems") >= 32]
    tb_mf = [t for t in flat_32 if gi(t, "tier_b_macrofree") == 1]
    tb_so = [t for t in flat_32 if gi(t, "tier_b_simple_objmac") == 1 and gi(t, "tier_b_macrofree") == 0]
    tb_mac = [t for t in flat_32 if gi(t, "exp_toks_macro") > 0]
    tb_fn = [t for t in flat_32 if gi(t, "raw_fn_macros") > 0 or (gi(t, "exp_toks_macro") > 0 and gi(t, "tier_b_simple_objmac") == 0)]

    print(f"\n[TIER B — Flat & Non-Flat Struct Tables >= 32 elems]")
    def fmt_group(label, grp):
        rb = sum(gi(t, "raw_src_bytes") for t in grp)
        rt = sum(gi(t, "raw_toks") for t in grp)
        et = sum(gi(t, "exp_toks") for t in grp)
        em = sum(gi(t, "exp_toks_macro") for t in grp)
        rid = sum(gi(t, "raw_idents") for t in grp)
        rmac = sum(gi(t, "raw_macro_idents") for t in grp)
        rfn = sum(gi(t, "raw_fn_macros") for t in grp)
        robj = sum(gi(t, "raw_obj_macros") for t in grp)
        renum = sum(gi(t, "raw_enum_idents") for t in grp)
        fsp = sum(gi(t, "toks_flat_struct") + gi(t, "toks_flat_2d") for t in grp)
        gsp = sum(gi(t, "toks_general_step") for t in grp)
        print(f"  {label}: n={len(grp)} raw_B={rb:,} raw_toks={rt:,} exp_toks={et:,} ({100.0*et/max(1,tot_exp):.2f}% TU) "
              f"from_macro={em:,} ({100.0*em/max(1,et):.1f}%) | idents={rid:,} (macro={rmac:,} [fn={rfn:,},obj={robj:,}], enum={renum:,}) | flat_toks={fsp:,} gen_toks={gsp:,}")
    fmt_group("ALL FLAT_STRUCT (1D+2D+2D_WIDE)", flat_32)
    fmt_group("  -> Tier B RAW MACRO-FREE (0 macros, 0 expr_ops)", tb_mf)
    fmt_group("  -> Tier B SIMPLE-INT-OBJMAC ONLY", tb_so)
    fmt_group("  -> Tier B ANY MACRO EXPANSION (macT>0)", tb_mac)
    fmt_group("  -> Tier B COMPLEX/FN-MACRO OR EXPR_OPS", tb_fn)
    fmt_group("ALL STRUCT_OTHER (nested/designator/ptr)", other_st_32)

    # Top 15 tables by (exp_toks + rb_elems)
    print(f"\n[TOP TABLES in {name}]")
    ranked = sorted(tables, key=lambda t: gi(t, "exp_toks") + gi(t, "rb_elems"), reverse=True)[:15]
    for t in ranked:
        if gi(t, "exp_toks") + gi(t, "rb_elems") < 200:
            break
        fn = os.path.basename(t["file"])
        print(f"  {t['name']:36s} {fn}:{t['line']:5s} {t['elem_class']:15s} rej={t['flat_reject']:11s} "
              f"el={gi(t,'n_elems'):7,d} rawB={gi(t,'raw_src_bytes'):9,d} expT={gi(t,'exp_toks'):7,d} "
              f"macT={gi(t,'exp_toks_macro'):7,d} rbEl={gi(t,'rb_elems'):7,d} "
              f"rMac={gi(t,'raw_macro_idents'):6,d}(fn={gi(t,'raw_fn_macros'):5,d},obj={gi(t,'raw_obj_macros'):5,d}) "
              f"rEnum={gi(t,'raw_enum_idents'):6,d} neg={gi(t,'raw_neg'):5,d} wide={gi(t,'raw_wide'):5,d} "
              f"TA={t['tier_a_all']} TAr={gi(t,'tier_a_resid_toks'):6,d} TBmf={t['tier_b_macrofree']} TBso={t['tier_b_simple_objmac']}")

def main():
    res_dir = sys.argv[1]
    for c in CORPORA:
        p = os.path.join(res_dir, f"{c}.tsv")
        if not os.path.exists(p):
            print(f"MISSING: {p}")
            continue
        units, tables = load_tsv(p)
        summarize_corpus(c, units, tables)

if __name__ == "__main__":
    main()
