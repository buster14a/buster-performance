#!/usr/bin/env python3
"""Parse and reconcile #6506 9700X FILE_SCOPE census outputs."""
import sys
import statistics
from collections import defaultdict

if len(sys.argv) != 4:
    sys.exit("Usage: analyze_census6506.py <perf_stages.txt> <cold_perf.txt> <census_raw.txt>")

perf_stages_path, cold_perf_path, census_raw_path = sys.argv[1:4]

# 1. Parse --perf-stages
stages = {}
cur = None
with open(perf_stages_path) as f:
    for line in f:
        s = line.strip()
        if s.startswith("=== STAGE "):
            cur = s.split()[2]
            stages[cur] = {}
        elif cur and (s.startswith("FILE_SCOPE ") or s.startswith("SUM_STAGES ") or s.startswith("STRUCT ")):
            parts = s.split()
            if len(parts) >= 6 and parts[0] not in stages[cur]:
                stages[cur][parts[0]] = {
                    "cyc_m": float(parts[1]),
                    "ins_m": float(parts[2]),
                    "ipc": float(parts[3]),
                    "br_m": float(parts[4]),
                    "bm_k": float(parts[5]),
                }

# 2. Parse cold perf stat (median across reps)
cold = defaultdict(lambda: defaultdict(list))
cur = None
with open(cold_perf_path) as f:
    for line in f:
        s = line.strip()
        if s.startswith("=== CORPUS "):
            cur = s.split()[2]
        elif cur and "," in s and not s.startswith("---"):
            parts = s.split(",")
            if len(parts) >= 3:
                try:
                    val = float(parts[0])
                except ValueError:
                    continue
                ev = parts[2]
                cold[cur][ev].append(val)

# 3. Parse census_raw (median per bucket across reps)
reps = defaultdict(list)
cur = None
cur_rep = None
with open(census_raw_path) as f:
    for line in f:
        s = line.strip()
        if s.startswith("=== CORPUS "):
            cur = s.split()[2]
        elif s.startswith("--- CENSUS_REP "):
            cur_rep = {"buckets": {}, "sub": {}, "meta": {}}
            reps[cur].append(cur_rep)
        elif cur_rep is not None and s.startswith("FS6506"):
            p = s.split("\t")
            tag, name = p[0], p[1]
            vals = [int(x) for x in p[2:]]
            if tag == "FS6506":
                cur_rep["buckets"][name] = vals  # n, toks, ins, cyc, bm
            elif tag == "FS6506_SUB":
                cur_rep["sub"][name] = vals
            elif tag == "FS6506_META":
                cur_rep["meta"][name] = vals

UNREF_DEFERRABLE = {
    "phrase_proto_unref",
    "listed_inline_unref",
    "listed_proto_unref",
    "listed_ext_obj_unref",
    "lower_proto_lazy_unref",
    "lower_proto_eager_unref",
    "lower_inline_unref",
    "struct_lazy_unref",
    "obj_extern_unref",
}
UNREF_STATIC_DEFS = {
    "fn_def_hdr_unref",
    "obj_def_static_unref",
    "stream_init_static_unref",
}
REQUIRED_EAGER = {
    "phrase_typedef_req",
    "td_struct_fast_req",
    "td_other_req",
    "enum_def_req",
    "td_enum_def_req",
    "misc_req",
    "td_struct_lazy_unref",
    "td_struct_lazy_mat",
    "td_struct_eager",
}
LIVE_DATA_AND_CODE = {
    "phrase_proto_ref",
    "listed_inline_ref",
    "listed_proto_ref",
    "listed_ext_obj_ref",
    "lower_proto_lazy_ref",
    "lower_proto_eager_ref",
    "lower_inline_ref",
    "fn_def_hdr_ref",
    "struct_lazy_mat",
    "struct_eager",
    "obj_extern_ref",
    "obj_def_static_ref",
    "obj_def_extern_req",
    "stream_init_static_ref",
    "stream_init_extern_req",
}
OVERHEAD = {
    "phrase_reject_ovh",
    "phrase_listed_ovh",
    "listed_reject_ovh",
    "tile_overhead",
}

def med_vals(rep_list, section, key):
    arr = [r[section].get(key, [0, 0, 0, 0, 0]) for r in rep_list]
    return [statistics.median([x[i] for x in arr]) for i in range(5)]

print("=== #6506 9700X FILE_SCOPE CENSUS SUMMARY ===\n")
for corpus in ["raddbg", "radbin", "lnk", "musl1336", "musl1336_nocache", "lua33", "sqlite3", "shell"]:
    rl = reps.get(corpus, [])
    if not rl:
        continue
    fs_tot = med_vals(rl, "meta", "FS_TOTAL")
    sum_b = med_vals(rl, "meta", "SUM_BUCKETS")
    all_u = med_vals(rl, "meta", "ALL_USER")
    mat_c = med_vals(rl, "meta", "MAT_COUNTS")
    sub_inl = med_vals(rl, "sub", "inl_store_in_listed")

    cold_cyc = statistics.median(cold[corpus].get("cycles:u", [0]))
    cold_ins = statistics.median(cold[corpus].get("instructions:u", [0]))
    st = stages.get(corpus, {}).get("FILE_SCOPE")
    st_sum = stages.get(corpus, {}).get("SUM_STAGES")

    print(f"## CORPUS: {corpus} (reps={len(rl)}, units={int(fs_tot[0])})")
    print(f"  Uninstr cold cycles:u = {cold_cyc/1e6:.3f} M, insns:u = {cold_ins/1e6:.3f} M")
    if st:
        print(f"  Uninstr --perf-stages FILE_SCOPE = {st['cyc_m']:.3f} M cyc ({100*st['cyc_m']/st_sum['cyc_m']:.2f}% of {st_sum['cyc_m']:.3f} M), {st['ins_m']:.3f} M insns, {st['bm_k']:.1f} K bmiss")
    print(f"  Census ALL_USER = {all_u[3]/1e6:.3f} M cyc ({100*(all_u[3]/cold_cyc - 1):+.1f}% vs cold), FS_TOTAL = {fs_tot[3]/1e6:.3f} M cyc ({fs_tot[2]/1e6:.3f} M insns, {fs_tot[4]/1e3:.1f} K bmiss)")
    print(f"  SUM_BUCKETS = {sum_b[3]/1e6:.3f} M cyc ({100*sum_b[3]/max(1,fs_tot[3]):.1f}% of FS_TOTAL), unattributed = {(fs_tot[3]-sum_b[3])/1e6:.3f} M cyc")
    print(f"  Materializations: protos={int(mat_c[0])}, structs={int(mat_c[1])} | Sub: inl_store_in_listed = {int(sub_inl[0])} calls, {sub_inl[3]/1e6:.3f} M cyc, {sub_inl[2]/1e6:.3f} M insns")

    # Group totals
    g_cyc = defaultdict(float)
    g_ins = defaultdict(float)
    g_cnt = defaultdict(int)
    all_keys = sorted({k for r in rl for k in r["buckets"].keys()})
    rows = []
    for k in all_keys:
        v = med_vals(rl, "buckets", k)
        rows.append((v[3], k, v))
        if k in UNREF_DEFERRABLE:
            g = "A_unref_header_deferrable"
        elif k in UNREF_STATIC_DEFS:
            g = "B_unref_static_defs"
        elif k in REQUIRED_EAGER:
            g = "C_required_typedef_enum_misc"
        elif k in LIVE_DATA_AND_CODE:
            g = "D_live_ref_decls_and_inits"
        else:
            g = "E_reject_and_overhead"
        g_cyc[g] += v[3]
        g_ins[g] += v[2]
        g_cnt[g] += int(v[0])

    denom = max(1.0, sum_b[3])
    uninstr_fs = (st["cyc_m"] * 1e6) if st else sum_b[3]
    print(f"  --- Group Rollup (% of SUM_BUCKETS={sum_b[3]/1e6:.3f} M cyc; uninstr FILE_SCOPE={uninstr_fs/1e6:.3f} M cyc) ---")
    for g in ["A_unref_header_deferrable", "B_unref_static_defs", "C_required_typedef_enum_misc", "D_live_ref_decls_and_inits", "E_reject_and_overhead"]:
        print(f"    {g:30s}: {g_cnt[g]:7d} decls | {g_cyc[g]/1e6:7.3f} M cyc ({100*g_cyc[g]/denom:5.1f}% sum) | {g_ins[g]/1e6:7.3f} M insns ({100*g_ins[g]/max(1,sum_b[2]):5.1f}% ins)")
    ab_cyc = g_cyc["A_unref_header_deferrable"] + g_cyc["B_unref_static_defs"]
    print(f"    ==> A ONLY (unref hdr decls): {100*g_cyc['A_unref_header_deferrable']/denom:5.1f}% of SUM_BUCKETS ({g_cyc['A_unref_header_deferrable']/1e6:.3f} M cyc)")
    print(f"    ==> A + B (all unref decls) : {100*ab_cyc/denom:5.1f}% of SUM_BUCKETS ({ab_cyc/1e6:.3f} M cyc)")
    print(f"    ==> A + E (unref + ovh)     : {100*(g_cyc['A_unref_header_deferrable']+g_cyc['E_reject_and_overhead'])/denom:5.1f}% of SUM_BUCKETS")
    print(f"    ==> A + B + E (upper bound) : {100*(ab_cyc+g_cyc['E_reject_and_overhead'])/denom:5.1f}% of SUM_BUCKETS")

    print("  --- Top Buckets (sorted by cycles) ---")
    rows.sort(reverse=True)
    for _, k, v in rows:
        if v[3] / denom >= 0.005 or v[0] >= 50:
            cyc_per = v[3] / max(1, v[0])
            ins_per = v[2] / max(1, v[0])
            print(f"    {k:26s}: {int(v[0]):7d} | {int(v[1]):8d} toks | {v[3]/1e6:6.3f} M cyc ({100*v[3]/denom:5.1f}%) | {cyc_per:6.0f} c/d | {ins_per:6.0f} i/d | {v[4]/1e3:5.1f} K bm")
    print()
