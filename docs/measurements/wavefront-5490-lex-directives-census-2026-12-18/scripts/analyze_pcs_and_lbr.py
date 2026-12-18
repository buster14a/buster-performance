#!/usr/bin/env python3
import os, re, sys, json, glob
from collections import defaultdict

ROOT = sys.argv[1]
P1 = os.path.join(ROOT, "results", "part1")
CORPORA = ["sqlite3", "shell", "lua", "musl", "radbin", "lnk", "raddbg"]

# Load perf stat totals
stats = {}
for c in CORPORA:
    stats[c] = {}
    for jn in ["stat1.json", "stat2.json", "stat3.json"]:
        for line in open(os.path.join(P1, c, jn)):
            line = line.strip()
            if line.startswith("{"):
                d = json.loads(line)
                stats[c][d["event"]] = float(d["counter-value"])

# Load report percentages
def load_rep(c, ev):
    res = {}
    for line in open(os.path.join(P1, c, f"report_{ev}.txt")):
        m = re.match(r"^\s*([0-9.]+)%\s+(\d+)\s+\S+\s+\[\.\]\s+(\S+)", line)
        if m:
            res[m.group(3)] = float(m.group(1))
    return res

# Parse perf annotate --stdio -l output: uses the Sorted summary at top ("  pct file:line")
def parse_ann(path):
    rows = []
    if not os.path.exists(path):
        return rows
    in_sum = False
    for line in open(path):
        if line.startswith("Sorted summary for file"):
            in_sum = True
            continue
        if in_sum:
            if line.startswith("Percent |"):
                break
            m = re.match(r"^\s*([0-9.]+)\s+([^\s:]+:\d+)\s*$", line)
            if m:
                rows.append((float(m.group(1)), "", os.path.basename(m.group(2)), ""))
    return rows

def bucket_ann(c, sym, ev, buckets_fn):
    rep = load_rep(c, ev)
    sym_pct = rep.get(sym, 0.0)
    tot_base = stats[c]["cycles:u"] / 1e6 if ev in ("cycles", "ibs0") else (
        stats[c]["instructions:u"] / 1e6 if ev == "insns" else stats[c]["branch-misses:u"] / 1e3
    )
    sym_val = sym_pct * tot_base / 100.0
    rows = parse_ann(os.path.join(P1, c, f"ann_{ev}", f"{sym}.txt"))
    b_pct = defaultdict(float)
    for pct, addr, fl, insn in rows:
        b = buckets_fn(fl, insn)
        b_pct[b] += pct
    tot_p = sum(b_pct.values()) or 1.0
    return sym_val, {k: sym_val * v / tot_p for k, v in b_pct.items()}, rows

# Bucketizer for wf_handle_directive
def b_handle_dir(fl, insn):
    if ":" not in fl:
        return "other"
    f, ln = fl.split(":")[0], int(fl.split(":")[1])
    if f == "c_wavefront_lex.c":
        if ln <= 3467: return "prologue_lazy"
        if ln <= 3476: return "hash_leading_ws"
        if ln <= 3487: return "switch_d2_disp"
        if ln <= 3507: return "case_endif"
        if ln <= 3534: return "case_else_elif"
        if ln <= 3563: return "def_stop_or_pf"
        if ln <= 3589: return "def_simd_scan"
        if ln <= 3646: return "def_le64_class"
        if ln <= 3707: return "def_gt64_path"
        if ln <= 3785: return "case_ifdef_ndef"
        if ln <= 3838: return "case_if"
        if ln <= 3894: return "case_undef"
        if ln <= 3900: return "slow_cold_call"
        if ln <= 3950: return "inter_dir_loop"
        return "tail_other"
    return f"inlined:{f}"

# Bucketizer for wf_register_define
def b_reg_def(fl, insn):
    if ":" not in fl:
        return "other"
    f, ln = fl.split(":")[0], int(fl.split(":")[1])
    if f == "c_wavefront_intern.c":
        if 2055 <= ln <= 2135: return "intern_t1m"
        if 2136 <= ln <= 2160: return "intern_t1s"
        if 2161 <= ln <= 2170: return "intern_l2"
        if 2173 <= ln <= 2202: return "mid_alloc_lookup"
        if 2203 <= ln <= 2222: return "macro_simd_store"
        if 2223 <= ln <= 2234: return "batch_hash_rec"
        if 2235 <= ln <= 2245: return "mac_ver_bump"
        if 2246 <= ln <= 2251: return "bitsets_bloom"
        if 2252 <= ln <= 2267: return "t1_tag_update"
        if ln < 2055: return "hash_helper"
    return f"other:{fl}"

# Bucketizer for wf_pp_define_full_cold
def b_def_full(fl, insn):
    if ":" not in fl:
        return "other"
    f, ln = fl.split(":")[0], int(fl.split(":")[1])
    if f == "c_wavefront_intern.c":
        if 2055 <= ln <= 2135: return "intern_t1m"
        if 2136 <= ln <= 2160: return "intern_t1s"
        if 2161 <= ln <= 2170: return "intern_l2"
        return "intern_hash_util"
    if f == "c_wavefront_pp.c":
        if 549 <= ln <= 659: return "install_macro_hashed"
        if 9070 <= ln <= 9110: return "entry_empty"
        if 9111 <= ln <= 9143: return "line_macro_simd_scan"
        if 9144 <= ln <= 9286: return "const_int_empty_det"
        if 9287 <= ln <= 9310: return "batch_hash_hdr_rec"
        return f"pp_inlined:{ln}"
    if f == "c_wavefront_lex.c":
        return "inlined_tail_ws_or_int"
    return f"other:{f}"

# Bucketizer for wf_pp_handle_include_impl_cold
def b_inc_impl(fl, insn):
    if ":" not in fl:
        return "other"
    f, ln = fl.split(":")[0], int(fl.split(":")[1])
    if f == "c_wavefront_pp.c":
        if 12348 <= ln <= 12454: return "parse_hdr_name_hash"
        if 12455 <= ln <= 12464: return "ang_cache_lookup"
        if 12465 <= ln <= 12543: return "vfs_inline_ht_lookup"
        if 12544 <= ln <= 12554: return "vfs_miss_open_call"
        if 12555 <= ln <= 12573: return "hdr_ino_cache_check"
        if 12574 <= ln <= 12597: return "vfs_guard_check"
        if 12598 <= ln <= 12622: return "replay_cond_var_match"
        if 12623 <= ln <= 12698: return "vfs_hdr_cache_stack_push"
        if 12700 <= ln <= 12834: return "fd_push_vfs_put"
        return f"pp_helper:{ln}"
    return f"other:{f}"

# Bucketizer for wf_try_eval_if_flat
def b_if_flat(fl, insn):
    if ":" not in fl:
        return "other"
    f, ln = fl.split(":")[0], int(fl.split(":")[1])
    if f == "c_wavefront_lex.c":
        if 2550 <= ln <= 2610: return "skip_ws_ident_end"
        if 2882 <= ln <= 2912: return "init_ws"
        if 2913 <= ln <= 2972: return "prefix_not_paren"
        if 2973 <= ln <= 3000: return "defined_op"
        if 3001 <= ln <= 3111: return "val_and_cmp"
        if 3112 <= ln <= 3163: return "close_parens_acc"
        if 3164 <= ln <= 3219: return "logic_and_or_shortcirc"
        return f"lex_helper:{ln}"
    return f"other:{f}"

def print_buckets(title, sym, ev, fn, corpora_list):
    print(f"\n=== {title} ({sym}, {ev}) ===")
    all_b = set()
    res = {}
    for c in corpora_list:
        sv, bm, _ = bucket_ann(c, sym, ev, fn)
        res[c] = (sv, bm)
        all_b.update(bm.keys())
    order = sorted(all_b, key=lambda k: -max(res[c][1].get(k, 0.0) for c in corpora_list))
    print(f"{'sub-region':<26s}" + "".join(f"{c:>10s}" for c in corpora_list))
    for b in order:
        if max(res[c][1].get(b, 0.0) for c in corpora_list) < 0.005:
            continue
        print(f"{b:<26s}" + "".join(f"{res[c][1].get(b, 0.0):10.3f}" for c in corpora_list))
    print(f"{'TOTAL':<26s}" + "".join(f"{res[c][0]:10.3f}" for c in corpora_list))

print_buckets("wf_handle_directive IBS0 (M cyc)", "wf_handle_directive", "ibs0", b_handle_dir, CORPORA)
print_buckets("wf_handle_directive cycles:u (M cyc)", "wf_handle_directive", "cycles", b_handle_dir, CORPORA)
print_buckets("wf_register_define IBS0 (M cyc)", "wf_register_define", "ibs0", b_reg_def, CORPORA)
print_buckets("wf_register_define cycles:u (M cyc)", "wf_register_define", "cycles", b_reg_def, CORPORA)
print_buckets("wf_pp_define_full_cold IBS0 (M cyc)", "wf_pp_define_full_cold", "ibs0", b_def_full, CORPORA)
print_buckets("wf_pp_define_full_cold cycles:u (M cyc)", "wf_pp_define_full_cold", "cycles", b_def_full, CORPORA)
print_buckets("wf_pp_handle_include_impl_cold IBS0 (M cyc)", "wf_pp_handle_include_impl_cold", "ibs0", b_inc_impl, ["lua", "musl", "radbin", "lnk", "raddbg"])
print_buckets("wf_pp_handle_include_impl_cold cycles:u (M cyc)", "wf_pp_handle_include_impl_cold", "cycles", b_inc_impl, ["lua", "musl", "radbin", "lnk", "raddbg"])
print_buckets("wf_try_eval_if_flat IBS0 (M cyc)", "wf_try_eval_if_flat", "ibs0", b_if_flat, CORPORA)

# LBR per-branch aggregation inside wf_handle_directive across all 7 corpora!
print("\n=== ZERO-SKID LBR: wf_handle_directive MISPREDICT BUCKETS (scaled K bmiss & % of LEX LBR misp) ===")
def b_lbr_hd(fl):
    if ":" not in fl: return "other"
    f, ln = fl.split(":")[0], int(fl.split(":")[1])
    if f != "c_wavefront_lex.c": return f"inl:{f}"
    if ln <= 3476: return "L3469_hash_ws"
    if ln == 3486 or ln <= 3487: return "L3486_switch_d2"
    if ln <= 3507: return "L3489_endif_eol_guard"
    if ln <= 3534: return "L3510_else_elif"
    if ln <= 3545: return "L3539_def_stop_lex"
    if ln <= 3563: return "L3548_def_streak_pf"
    if ln <= 3589: return "L3582_def_nl_bs"
    if ln <= 3646: return "L3590_def_le64_kind"
    if ln <= 3707: return "L3647_def_gt64"
    if ln <= 3726: return "L3712_if_vs_ifdef_ndef"
    if ln <= 3785: return "L3737_ifdef_taken_or_tail"
    if ln <= 3838: return "L3788_if_01_or_cond"
    if ln <= 3894: return "L3841_undef"
    if ln <= 3900: return "L3895_slow_cold"
    if ln <= 3947: return "L3905_inter_dir_cont"
    return "L3948_ret"

hd_lbr_k = defaultdict(lambda: defaultdict(float))
hd_lbr_pct_lex = defaultdict(lambda: defaultdict(float))
dir_fn_lbr_k = defaultdict(lambda: defaultdict(float))
for c in CORPORA:
    tot_bm_k = stats[c]["branch-misses:u"] / 1e3
    with open(os.path.join(P1, c, "lbr_dir.tsv")) as f:
        hdr = f.readline()
        m_tot = re.search(r"total_lbr_misp=(\d+)", hdr)
        m_lex = re.search(r"lex_lbr_misp=(\d+)", hdr)
        tot_m = int(m_tot.group(1))
        lex_m = int(m_lex.group(1))
        next(f) # header
        for line in f:
            parts = line.rstrip("\n").split("\t")
            fn, fip, tip, tk, ms, pa, pl, pd, rate, fl, insn, ich = parts
            ms_i = int(ms)
            scaled_k = tot_bm_k * ms_i / tot_m if tot_m else 0.0
            dir_fn_lbr_k[fn][c] += scaled_k
            if fn == "wf_handle_directive":
                b = b_lbr_hd(fl)
                hd_lbr_k[b][c] += scaled_k
                hd_lbr_pct_lex[b][c] += 100.0 * ms_i / lex_m if lex_m else 0.0

print(f"{'wf_handle_directive LBR bucket':<30s}" + "".join(f"{c:>10s}" for c in CORPORA))
for b in sorted(hd_lbr_k, key=lambda x: -max(hd_lbr_k[x].values())):
    if max(hd_lbr_k[b].values()) < 0.2: continue
    print(f"{b:<30s}" + "".join(f"{hd_lbr_k[b].get(c, 0.0):10.2f}" for c in CORPORA))
print(f"{'SUM wf_handle_directive (K)':<30s}" + "".join(f"{sum(hd_lbr_k[b].get(c,0.0) for b in hd_lbr_k):10.2f}" for c in CORPORA))
print(f"{'SUM wf_handle_dir @25.6c (M)':<30s}" + "".join(f"{sum(hd_lbr_k[b].get(c,0.0) for b in hd_lbr_k)*25.6/1e3:10.3f}" for c in CORPORA))
print(f"{'SUM wf_handle_dir %LEX LBR':<30s}" + "".join(f"{sum(hd_lbr_pct_lex[b].get(c,0.0) for b in hd_lbr_pct_lex):9.1f}%" for c in CORPORA))

print("\n=== ZERO-SKID LBR BY DIRECTIVE FUNCTION (scaled K bmiss) ===")
print(f"{'function':<34s}" + "".join(f"{c:>10s}" for c in CORPORA))
for fn in sorted(dir_fn_lbr_k, key=lambda x: -max(dir_fn_lbr_k[x].values())):
    if max(dir_fn_lbr_k[fn].values()) < 0.3: continue
    print(f"{fn:<34s}" + "".join(f"{dir_fn_lbr_k[fn].get(c, 0.0):10.2f}" for c in CORPORA))

# Print top 12 individual LBR mispredicted branches in musl, lua, raddbg, sqlite3 (directive funcs)
for c in ["sqlite3", "lua", "musl", "raddbg"]:
    print(f"\n=== TOP 15 LBR DIRECTIVE BRANCHES ({c}) ===")
    tot_bm_k = stats[c]["branch-misses:u"] / 1e3
    with open(os.path.join(P1, c, "lbr_dir.tsv")) as f:
        hdr = f.readline()
        tot_m = int(re.search(r"total_lbr_misp=(\d+)", hdr).group(1))
        next(f)
        for idx, line in enumerate(f):
            if idx >= 15: break
            parts = line.rstrip("\n").split("\t")
            fn, fip, tip, tk, ms, pa, pl, pd, rate, fl, insn, ich = parts
            sk = tot_bm_k * int(ms) / tot_m
            print(f"  {sk:5.2f}K ({sk*25.6/1e3:5.3f}M) {float(rate):5.1f}%  {fn:<30s} {fl:<28s} {insn[:34]:<34s} {ich[:55]}")
