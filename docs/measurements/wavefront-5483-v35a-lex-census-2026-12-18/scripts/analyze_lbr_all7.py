#!/usr/bin/env python3
import os, re, json

ROOT = os.path.expanduser("~/buster-fast-bench/census-5483-v35a-lex/results/part1")
CORPORA = ["sqlite3", "shell", "lua", "musl", "radbin", "lnk", "raddbg"]

def classify_lbr_row(func, fl, inline_chain):
    # Categorize every LEX LBR branch into exact semantic buckets
    m = re.search(r":(\d+)$", fl)
    ln = int(m.group(1)) if m else 0
    if "wf_warp_line" in inline_chain or (func == "wf_consume_special_rare" and ln in (4568, 4569, 4570)):
        return "line_cmt_//"
    if func == "wf_lex_tile_core":
        if ln == 5216: return "core_hi_mask_chk"
        if 5217 <= ln <= 5276: return "core_inblock_cmt"
        if 5443 <= ln <= 5496: return "core_bc_warp"
        if ln in (5310, 5313, 5316, 5325, 5326, 5515, 5517, 5525): return "core_str_char"
        if 5277 <= ln <= 5347: return "core_spec_disp"
        if 5350 <= ln <= 5438: return "core_emit_op"
        return "core_other"
    if func == "wf_warp_inactive_if" or func in ("wf_skip_hash_after_splice_cold", "wf_warp_eval_elif_cold"):
        if 1814 <= ln <= 1836: return "inact_bc_loop"
        if 1838 <= ln <= 1853: return "inact_fast64_chk"
        if 1860 <= ln <= 1910: return "inact_ev_cmt_qt"
        return "inact_hash_dir"
    if func in ("wf_handle_directive", "wf_handle_directive_slow_cold", "wf_warp_directive_line", "wf_line_has_unclosed_bc", "wf_pp_tail_is_ws_or_comment"):
        return "dir_dispatch"
    if func in ("wf_register_define", "wf_register_define_empty", "wf_pp_define_full_cold", "wf_pp_parse_macro_body_cold", "wf_prefetch_define_burst_leaf", "wf_define_intern_fast", "wf_unregister_define"):
        return "define_reg_body"
    if func in ("wf_try_eval_if_flat", "wf_pp_eval_if_cold", "wf_is_macro_defined_src"):
        return "if_eval"
    if "include" in func or "guard" in func:
        return "include_hdr"
    if func in ("wf_consume_special_rare", "wf_lex_char_warm", "wf_scan_char_cold"):
        return "rare_str_char_oth"
    if "hex_bytes" in func or "raw_bytes" in func or "decimal_bytes" in func:
        return "raw_hex_num"
    return "lex_other"

CATS = ["core_hi_mask_chk", "core_inblock_cmt", "core_bc_warp", "core_spec_disp", "core_str_char", "core_emit_op",
        "inact_fast64_chk", "inact_bc_loop", "inact_ev_cmt_qt", "inact_hash_dir",
        "line_cmt_//", "dir_dispatch", "define_reg_body", "if_eval", "include_hdr", "rare_str_char_oth", "raw_hex_num", "core_other", "lex_other"]

print("=== ZERO-SKID LBR LEX BRANCH-MISS DECOMPOSITION (% of LEX LBR mispredicts) ===")
SHORT = ["hi_nz", "inCmt", "bcWrp", "spDsp", "strCh", "emitOp", "skFst", "skBC", "skEv", "skHsh", "//_ln", "dirDp", "defRg", "ifEvl", "incl"]
print(f"{'corpus':8s} {'totM':5s} {'lexM':5s} {'lex%':5s} | " + " ".join(f"{s:>5s}" for s in SHORT))
for c in CORPORA:
    p = os.path.join(ROOT, c, "lbr_lex.tsv")
    hdr = open(p).readline()
    m1 = re.search(r"total_lbr_misp=(\d+)", hdr)
    m2 = re.search(r"lex_lbr_misp=(\d+)", hdr)
    totM = int(m1.group(1)); lexM = int(m2.group(1))
    b = {}
    with open(p) as f:
        next(f); next(f)
        for line in f:
            cols = line.rstrip("\n").split("\t")
            if len(cols) < 11: continue
            cat = classify_lbr_row(cols[0], cols[8], cols[10])
            b[cat] = b.get(cat, 0) + int(cols[4])
    keys = CATS[:15]
    print(f"{c:8s} {totM:5d} {lexM:5d} {100*lexM/totM:4.1f}% | " + " ".join(f"{100*b.get(k,0)/lexM:5.1f}" for k in keys))
