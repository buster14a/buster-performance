#!/usr/bin/env python3
"""Analyze Measurement 1B cold fresh-process origin-split 4-event PMU across all 8 corpora."""
import csv
import os
import statistics
import sys

DATA = sys.argv[1]

STAGES = [
    "INIT", "READ", "INCIO_HDR", "INCIO_INCC",
    "LEX_MAIN", "LEX_HDR", "LEX_INCC",
    "INT_MAIN", "INT_HDR", "INT_INCC",
    "PP_MAIN", "PP_HDR", "PP_INCC",
    "ST_MAIN", "ST_HDR", "ST_INCC",
    "FS_MAIN", "FS_HDR", "FS_INCC",
    "FB_MAIN", "FB_HDR", "FB_INCC",
    "ENC_MAIN", "ENC_HDR", "ENC_INCC",
    "ELF_WRITE", "OTHER",
]

def load_perf(path):
    rows = []
    with open(path, "r", encoding="utf-8") as f:
        for r in csv.DictReader(f, delimiter="\t"):
            rows.append(r)
    return rows

def summarize_rows(rows, agg="median"):
    """agg='median' for repeated reps of 1 unit; agg='sum' for multi-unit sweep."""
    min_run = min(float(r["min_run_pct"]) for r in rows)
    max_mixed_lex = max(int(r["mixed_lex_chk"]) for r in rows)
    pure_st = sum(int(r["pure_st_tiles"]) for r in rows)
    mixed_st = sum(int(r["mixed_st_tiles"]) for r in rows)
    fn = statistics.median if agg == "median" else sum
    wall_ns = fn(int(r["wall_ns"]) for r in rows)
    trans = fn(int(r["transitions"]) for r in rows)
    # e0=cyc_u, e1=cyc_k, e2=ins_u, e3=min_flt
    s = {}
    for st in STAGES:
        s[st] = tuple(fn(int(r[f"{st}_e{e}"]) for r in rows) for e in range(4))
    return {
        "n": len(rows),
        "min_run": min_run,
        "max_mixed_lex": max_mixed_lex,
        "pure_st": pure_st,
        "mixed_st": mixed_st,
        "wall_ns": wall_ns,
        "trans": trans,
        "s": s,
    }

def grp_sum(s, keys, ev=None):
    if ev is None:  # total cycles = cyc_u + cyc_k
        return sum(s[k][0] + s[k][1] for k in keys)
    return sum(s[k][ev] for k in keys)

def print_breakdown(name, d, stock_u=None, stock_k=None, stock_ms=None):
    s = d["s"]
    tot_u = grp_sum(s, STAGES, 0)
    tot_k = grp_sum(s, STAGES, 1)
    tot_c = tot_u + tot_k
    tot_ins = grp_sum(s, STAGES, 2)
    tot_flt = grp_sum(s, STAGES, 3)

    # Header groups
    hdr_io  = grp_sum(s, ["INCIO_HDR"])
    hdr_lex = grp_sum(s, ["LEX_HDR"])
    hdr_int = grp_sum(s, ["INT_HDR"])
    hdr_pp  = grp_sum(s, ["PP_HDR"])
    hdr_st  = grp_sum(s, ["ST_HDR"])
    hdr_fs  = grp_sum(s, ["FS_HDR"])
    hdr_fb  = grp_sum(s, ["FB_HDR", "ENC_HDR"])
    hdr_fe  = hdr_io + hdr_lex + hdr_int + hdr_pp          # #5282 skips this (and keeps ST/FS!)
    hdr_pre = hdr_fe + hdr_st + hdr_fs                     # #5254 / #5289 skips this!
    hdr_all = hdr_pre + hdr_fb                             # incl. emitted header static-inline bodies

    # Included .c groups (for unity files)
    incc_fe = grp_sum(s, ["INCIO_INCC", "LEX_INCC", "INT_INCC", "PP_INCC"])
    incc_st_fs = grp_sum(s, ["ST_INCC", "FS_INCC"])
    incc_fb_enc = grp_sum(s, ["FB_INCC", "ENC_INCC"])
    incc_all = incc_fe + incc_st_fs + incc_fb_enc

    # Main .c groups
    main_fe = grp_sum(s, ["LEX_MAIN", "INT_MAIN", "PP_MAIN"])
    main_st_fs = grp_sum(s, ["ST_MAIN", "FS_MAIN"])
    main_fb_enc = grp_sum(s, ["FB_MAIN", "ENC_MAIN"])
    main_all = main_fe + main_st_fs + main_fb_enc

    fixed_io = grp_sum(s, ["INIT", "READ", "ELF_WRITE", "OTHER"])

    # Also compute pure user-cycles header share
    hdr_pre_u = grp_sum(s, ["INCIO_HDR", "LEX_HDR", "INT_HDR", "PP_HDR", "ST_HDR", "FS_HDR"], 0)
    hdr_pre_k = grp_sum(s, ["INCIO_HDR", "LEX_HDR", "INT_HDR", "PP_HDR", "ST_HDR", "FS_HDR"], 1)
    hdr_fe_u  = grp_sum(s, ["INCIO_HDR", "LEX_HDR", "INT_HDR", "PP_HDR"], 0)
    hdr_fe_k  = grp_sum(s, ["INCIO_HDR", "LEX_HDR", "INT_HDR", "PP_HDR"], 1)

    pct = lambda x, den: 100.0 * x / den if den > 0 else 0.0
    stock_tot = (stock_u + stock_k) * 1e6 if stock_u is not None else tot_c
    proc_ovh = stock_tot - tot_c if stock_u is not None else 0.0

    print(f"\n=== [{name}] (n={d['n']}, run={d['min_run']:.2f}%, mixed_lex={d['max_mixed_lex']}, trans={d['trans']:.0f}) ===")
    if stock_u is not None:
        print(f"  Stock wf_bench: {stock_ms:.3f} ms | tot={stock_u+stock_k:.2f}M (u={stock_u:.2f}M k={stock_k:.2f}M) | In-proc probe: {d['wall_ns']/1e6:.3f} ms, tot={tot_c/1e6:.2f}M (u={tot_u/1e6:.2f}M k={tot_k/1e6:.2f}M, ins={tot_ins/1e6:.2f}M, flt={tot_flt:.0f})")
    else:
        print(f"  In-proc probe : {d['wall_ns']/1e6:.3f} ms | tot={tot_c/1e6:.2f}M (u={tot_u/1e6:.2f}M k={tot_k/1e6:.2f}M, ins={tot_ins/1e6:.2f}M, flt={tot_flt:.0f})")
    print(f"  HDR (.h)      : pre(FE+ST+FS)={hdr_pre/1e6:7.3f}M ({pct(hdr_pre, tot_c):5.1f}% in-proc | {pct(hdr_pre, stock_tot):5.1f}% total cold) [u={hdr_pre_u/1e6:.3f}M k={hdr_pre_k/1e6:.3f}M]")
    print(f"                  FE_only(#5282)={hdr_fe/1e6:6.3f}M ({pct(hdr_fe, tot_c):5.1f}% in-proc | {pct(hdr_fe, stock_tot):5.1f}% total cold) [u={hdr_fe_u/1e6:.3f}M k={hdr_fe_k/1e6:.3f}M]")
    print(f"                  split: INCIO={hdr_io/1e6:.3f}M LEX={hdr_lex/1e6:.3f}M INT={hdr_int/1e6:.3f}M PP={hdr_pp/1e6:.3f}M ST={hdr_st/1e6:.3f}M FS={hdr_fs/1e6:.3f}M | FB+ENC_hdr={hdr_fb/1e6:.3f}M")
    if incc_all > 0:
        print(f"  INC_C (.c)    : total={incc_all/1e6:7.3f}M ({pct(incc_all, tot_c):5.1f}% in-proc | {pct(incc_all, stock_tot):5.1f}% total cold) [FE={incc_fe/1e6:.3f}M ST+FS={incc_st_fs/1e6:.3f}M FB+ENC={incc_fb_enc/1e6:.3f}M]")
    print(f"  MAIN (.c)     : total={main_all/1e6:7.3f}M ({pct(main_all, tot_c):5.1f}% in-proc | {pct(main_all, stock_tot):5.1f}% total cold) [FE={main_fe/1e6:.3f}M ST+FS={main_st_fs/1e6:.3f}M FB+ENC={main_fb_enc/1e6:.3f}M]")
    print(f"  FIXED/IO      : total={fixed_io/1e6:7.3f}M ({pct(fixed_io, tot_c):5.1f}% in-proc | {pct(fixed_io, stock_tot):5.1f}% total cold) [INIT={grp_sum(s,['INIT'])/1e6:.3f}M READ={grp_sum(s,['READ'])/1e6:.3f}M ELF={grp_sum(s,['ELF_WRITE'])/1e6:.3f}M OTH={grp_sum(s,['OTHER'])/1e6:.3f}M]")
    # Per-stage header fraction (% of LEX, INTERN, PP, STRUCT, FILE_SCOPE spent in .h)
    for st_lbl, h_k, c_k, m_k in [
        ("LEX+INCIO", ["INCIO_HDR", "LEX_HDR"], ["INCIO_INCC", "LEX_INCC"], ["LEX_MAIN"]),
        ("LEX_PURE",  ["LEX_HDR"], ["LEX_INCC"], ["LEX_MAIN"]),
        ("INTERN",    ["INT_HDR"], ["INT_INCC"], ["INT_MAIN"]),
        ("PP",        ["PP_HDR"],  ["PP_INCC"],  ["PP_MAIN"]),
        ("STRUCT",    ["ST_HDR"],  ["ST_INCC"],  ["ST_MAIN"]),
        ("FILE_SCOPE",["FS_HDR"],  ["FS_INCC"],  ["FS_MAIN"]),
    ]:
        vh, vc, vm = grp_sum(s, h_k), grp_sum(s, c_k), grp_sum(s, m_k)
        vt = vh + vc + vm
        print(f"    stage {st_lbl:10s}: tot={vt/1e6:6.3f}M | HDR={pct(vh,vt):5.1f}% ({vh/1e6:6.3f}M) | INCC={pct(vc,vt):5.1f}% ({vc/1e6:6.3f}M) | MAIN={pct(vm,vt):5.1f}% ({vm/1e6:6.3f}M)")

stock_ref = {
    "empty_intx": (0.05, 0.21, 0.064),
    "stdio_main": (0.79, 0.72, 0.241),
    "sqlite3":    (42.61, 3.00, 8.316),
    "shell":      (14.99, 1.98, 3.140),
    "raddbg":     (160.91, 25.22, 34.576),
    "radbin":     (44.27, 8.73, 9.702),
    "lnk":        (56.86, 9.28, 12.081),
    "lua33":      (91.62, 42.34, 25.087),
    "musl1336":   (634.97, 935.05, 313.674),
}

single_rows = load_perf(os.path.join(DATA, "cold_origin_single.tsv"))
by_u = {}
for r in single_rows:
    by_u.setdefault(r["unit"], []).append(r)

for name in ["empty_intx", "stdio_main", "sqlite3", "shell", "raddbg", "radbin", "lnk"]:
    d = summarize_rows(by_u[name], "median")
    print_breakdown(name, d, *stock_ref[name])

# Lua 33: 3 sweeps -> take per-unit median across the 3 sweeps, then sum across 33 units!
lua_rows = load_perf(os.path.join(DATA, "cold_origin_lua33.tsv"))
lua_by_u = {}
for r in lua_rows:
    lua_by_u.setdefault(r["unit"], []).append(r)
lua_med_rows = []
for u, ur in sorted(lua_by_u.items()):
    mr = dict(ur[0])
    mr["min_run_pct"] = str(min(float(x["min_run_pct"]) for x in ur))
    mr["mixed_lex_chk"] = str(max(int(x["mixed_lex_chk"]) for x in ur))
    mr["wall_ns"] = str(int(statistics.median(int(x["wall_ns"]) for x in ur)))
    mr["transitions"] = str(int(statistics.median(int(x["transitions"]) for x in ur)))
    for st in STAGES:
        for e in range(4):
            mr[f"{st}_e{e}"] = str(int(statistics.median(int(x[f"{st}_e{e}"]) for x in ur)))
    lua_med_rows.append(mr)
print_breakdown("lua33_perproc (33u sum of 3-sweep medians)", summarize_rows(lua_med_rows, "sum"), *stock_ref["lua33"])

# musl 1,336: 1 full sweep of all 1,336 units
musl_rows = load_perf(os.path.join(DATA, "cold_origin_musl1336.tsv"))
print_breakdown("musl1336_perproc (1,336u full sweep)", summarize_rows(musl_rows, "sum"), *stock_ref["musl1336"])

# Also print median single unit of lua33 (lstring) and musl1336 (conj) + p90/max
print("\n=== REPRESENTATIVE SINGLE UNITS (Lua33 & musl1336) ===")
for tag, row in [
    ("lua33_med(lstring)", next(r for r in lua_med_rows if r["unit"] == "lstring")),
    ("lua33_max(lvm)",     next(r for r in lua_med_rows if r["unit"] == "lvm")),
    ("musl_med(conj)",     next(r for r in musl_rows if r["unit"] == "conj")),
    ("musl_p90(pthread_setspecific)", next(r for r in musl_rows if r["unit"] == "pthread_setspecific")),
    ("musl_max(aio)",      next(r for r in musl_rows if r["unit"] == "aio")),
]:
    print_breakdown(tag, summarize_rows([row], "median"))
