#!/usr/bin/env python3
"""Analyze Measurement 3 (restore_floor_raw.tsv) and synthesize Measurements 1+2+3 against #5254/#5282/#5289 Decision Gates."""
import csv
import os
import statistics
import sys

DATA = sys.argv[1]

# 1. Load Part 3 restore floor raw TSV
floor = {}
min_run_all = 100.0
nrows = 0
with open(os.path.join(DATA, "restore_floor_raw.tsv"), "r", encoding="utf-8") as f:
    for r in csv.DictReader(f, delimiter="\t"):
        nrows += 1
        rp = float(r["run_pct"])
        if rp < min_run_all:
            min_run_all = rp
        key = (r["corpus"], r["case"])
        floor.setdefault(key, []).append(r)

print(f"=== MEASUREMENT 3: 9700X COLD VALIDATION & RESTORE FLOOR (rows={nrows}, min_run_pct={min_run_all:.4f}%) ===\n")
print(f"{'corpus':10s} {'case':22s} {'mode':18s} {'N':>4s} {'sz_KB':>8s} {'cow':>3s} | {'wall_us':>8s} {'cyc_u_M':>8s} {'cyc_k_M':>8s} {'tot_M':>8s} {'ins_M':>7s} {'flt':>5s} {'IQR_us':>7s}")
print("-" * 125)

med_floor = {}
for (corp, case), rs in floor.items():
    mode = rs[0]["mode"]
    npaths = int(rs[0]["npaths"])
    sz = int(rs[0]["snap_sz"])
    cow = int(rs[0]["cow_pages"])
    walls = sorted(int(r["wall_ns"]) for r in rs)
    q1 = walls[len(walls) // 4]
    q3 = walls[(3 * len(walls)) // 4]
    w_med = statistics.median(walls)
    cu = statistics.median(int(r["cyc_u"]) for r in rs)
    ck = statistics.median(int(r["cyc_k"]) for r in rs)
    ct = statistics.median(int(r["cyc_tot"]) for r in rs)
    ins = statistics.median(int(r["ins_u"]) for r in rs)
    flt = statistics.median(int(r["min_flt"]) for r in rs)
    med_floor[(corp, case)] = {
        "mode": mode, "npaths": npaths, "sz": sz, "cow": cow,
        "wall_ns": w_med, "iqr_ns": q3 - q1,
        "cyc_u": cu, "cyc_k": ck, "cyc_tot": ct, "ins_u": ins, "flt": flt,
    }
    print(f"{corp:10s} {case:22s} {mode:18s} {npaths:4d} {sz/1024:8.1f} {cow:3d} | {w_med/1e3:8.1f} {cu/1e6:8.3f} {ck/1e6:8.3f} {ct/1e6:8.3f} {ins/1e6:7.3f} {flt:5.0f} {(q3-q1)/1e3:7.1f}")

# 2. Synthesize exact linear cost models for statx (per header) and mmap_pop / read_prepop (per MB)
print("\n=== KERNEL/IO COST SCALING ON 9700X (CPU 2, tmpfs) ===")
for corp, case in [
    ("musl1336", "statx_med_13"), ("stdio_main", "statx_29"), ("musl1336", "statx_p90_35"),
    ("musl1336", "statx_max_47"), ("lua33", "statx_med_88"), ("lua33", "statx_p90_100"),
    ("lua33", "statx_max_124"), ("sqlite3", "statx_157"), ("shell", "statx_162"),
    ("radbin", "statx_430"), ("lnk", "statx_451"), ("raddbg", "statx_587"),
]:
    m = med_floor[(corp, case)]
    n = m["npaths"]
    print(f"  statx {corp:10s} N={n:3d}: {m['wall_ns']/1e3:6.1f} us ({m['wall_ns']/n:5.0f} ns/hdr) | {m['cyc_tot']/1e6:6.3f}M cyc ({m['cyc_tot']/n:6.0f} cyc/hdr, k={100*m['cyc_k']/m['cyc_tot']:.1f}%)")

print("\n=== DIRECT COMPARISON: COLD HEADER COMPILE vs RESTORE+VALIDATION FLOOR ===")
# Unbiased zero-overhead cold ground-truth (Part 1A + Part 1D, subtracting empty_intx = 0.26M = 0.05u+0.21k, 0.064ms)
# Plus all-headers estimate where late .h includes occur inside .c files (using Part 1C warm ratio + Part 1D)
# Format: (corpus, stock_full_M, stock_full_ms, hdr_pre_M, hdr_pre_ms, hdr_all_M, hdr_fs_warm_u_M,
#          statx_case, pk_mmap_case, pk_read_case, mm_cow_case, comb_pk_mm_case, comb_pk_rd_case, comb_mm_case, mult_units)
# Wait: for lua33 (33 units) and musl1336 (1,336 units), let's compute BOTH per-median-unit AND full-corpus aggregate!

# First inspect exact Part 1D & Part 1B numbers for representative units + full aggregates:
# Load cold_origin_lua33 & cold_origin_musl1336 for exact ratio scaling, AND warm_origin_all.tsv for exact FS_HDR / FE_HDR split!
warm = {}
with open(os.path.join(DATA, "warm_origin_all.tsv"), "r", encoding="utf-8") as f:
    for r in csv.DictReader(f, delimiter="\t"):
        warm[r["label"]] = r

print("\n=== WARM ORIGIN-SPLIT SUMMARY (Part 1C) ===")
print(f"{'corpus':10s} {'ref_ms':>7s} {'ref_cycM':>9s} {'ovh%':>6s} | {'HDR_FE%':>7s} {'HDR_ST+FS%':>10s} {'HDR_PRE%':>8s} {'HDR_FB%':>7s} {'INCC%':>6s} {'MAIN%':>6s} | {'HDR_FS_M':>8s}")
for lbl in ["stdio_main", "sqlite3", "shell", "raddbg", "radbin", "lnk", "lua33", "musl1336"]:
    r = warm[lbl]
    ref_cyc = int(r["ref_cyc"])
    stgs = ["INIT","READ","INCIO_HDR","INCIO_INCC","LEX_MAIN","LEX_HDR","LEX_INCC","INT_MAIN","INT_HDR","INT_INCC","PP_MAIN","PP_HDR","PP_INCC","ST_MAIN","ST_HDR","ST_INCC","FS_MAIN","FS_HDR","FS_INCC","FB_MAIN","FB_HDR","FB_INCC","ENC_MAIN","ENC_HDR","ENC_INCC","ELF_WRITE","OTHER"]
    tot = sum(int(r[f"{s}_cyc"]) for s in stgs)
    hdr_fe = sum(int(r[f"{s}_cyc"]) for s in ["INCIO_HDR","LEX_HDR","INT_HDR","PP_HDR"])
    hdr_stfs = sum(int(r[f"{s}_cyc"]) for s in ["ST_HDR","FS_HDR"])
    hdr_pre = hdr_fe + hdr_stfs
    hdr_fb = sum(int(r[f"{s}_cyc"]) for s in ["FB_HDR","ENC_HDR"])
    incc = sum(int(r[f"{s}_cyc"]) for s in ["INCIO_INCC","LEX_INCC","INT_INCC","PP_INCC","ST_INCC","FS_INCC","FB_INCC","ENC_INCC"])
    main = sum(int(r[f"{s}_cyc"]) for s in ["LEX_MAIN","INT_MAIN","PP_MAIN","ST_MAIN","FS_MAIN","FB_MAIN","ENC_MAIN"])
    print(f"{lbl:10s} {int(r['ref_wall_ns'])/1e6:7.3f} {ref_cyc/1e6:9.3f} {float(r['ovh_pct']):+6.2f} | {100*hdr_fe/tot:6.1f}% {100*hdr_stfs/tot:9.1f}% {100*hdr_pre/tot:7.1f}% {100*hdr_fb/tot:6.1f}% {100*incc/tot:5.1f}% {100*main/tot:5.1f}% | {hdr_stfs/1e6:8.3f}")

# Gate evaluation table!
# For each corpus, compute:
#   - Cold total cycles (stock wf_bench)
#   - Unbiased cold header cycles (Part 1D zero-overhead contiguous preamble, AND total all-.h incl. late .h)
#   - Header % of cold compile cycles
#   - Validation (statx N) cycles
#   - Restore floor (mmap_pop 0-COW packed, read_prepop packed, direct-mmap w/ realistic COW, #5282 mmap/read)
#   - Combined #5254 floor (statx + restore) -> Speedup ratio vs cold hdr compile, Net cycles saved, % of total cold saved!
#   - #5282 floor (statx + restore + MUST STILL RUN ST_HDR + FS_HDR + ident remap!) -> Speedup & % saved!
#   - #5289 floor (NO statx + restore only, skips FILE_SCOPE!) -> Incremental gain over #5254 and #5282!
print("\n=== DECISION GATE EVALUATION (CYCLES IN MILLIONS, CPU 2, 9700X) ===")

# Compute exact aggregate floor for lua33 (33u) and musl1336 (1,336u) from measured per-header statx + per-unit linear fit
# Check linearity on musl1336: statx_13, statx_35, statx_47 and read_prepop_69K, 85K, 110K, 341K, 800K
m_stx13 = med_floor[("musl1336", "statx_med_13")]["cyc_tot"]
m_stx35 = med_floor[("musl1336", "statx_p90_35")]["cyc_tot"]
m_stx47 = med_floor[("musl1336", "statx_max_47")]["cyc_tot"]
print(f"\n[musl statx check] N=13: {m_stx13/1e3:.1f}K ({m_stx13/13:.0f}/h) | N=35: {m_stx35/1e3:.1f}K ({m_stx35/35:.0f}/h) | N=47: {m_stx47/1e3:.1f}K ({m_stx47/47:.0f}/h)")

# For lua33: 33 units, mean 88.8 headers/unit (total 2,929 headers; median unit lstring has 88 headers -> 33 * median is within 1% of exact sum!)
# For musl1336: 1,336 units, total 19,402 headers (mean 14.52/unit vs median 13/unit), total #5254_pk=206.84MB (mean 158.5KB vs median 107KB), total #5254_delta≈174MB (mean 133KB)!
# Fit exact linear model cyc(N, S) = a_stx*N + b_open + c_byte*S from the 3 measured musl points (med/p90/max)!
def fit_two(x1, y1, x2, y2):
    slope = (y2 - y1) / (x2 - x1)
    intercept = y1 - slope * x1
    return intercept, slope

# statx per-file slope on musl (13 -> 47)
stx_b_musl, stx_m_musl = fit_two(13, m_stx13, 47, m_stx47)
# read_prepop slope on musl (69KB -> 109.6KB -> 1283KB)
rd_69 = med_floor[("musl1336", "med_5282_d_read")]["cyc_tot"]
rd_110 = med_floor[("musl1336", "med_5254_pk_read_pre")]["cyc_tot"]
rd_1283 = med_floor[("musl1336", "med_5254_mm_read_pre")]["cyc_tot"]
mm_69 = med_floor[("musl1336", "med_5282_d_mmap0")]["cyc_tot"]
mm_110 = med_floor[("musl1336", "med_5254_pk_mmap0")]["cyc_tot"]
mm_1283 = med_floor[("musl1336", "med_5254_mm_mmap0")]["cyc_tot"]
rd_b, rd_m = fit_two(109558, rd_110, 1282950, rd_1283)
mm_b, mm_m = fit_two(109558, mm_110, 1282950, mm_1283)
print(f"[musl linear fit] statx: {stx_b_musl/1e3:.1f}K + {stx_m_musl:.0f}*N cyc | read_pre: {rd_b/1e3:.1f}K + {rd_m*1024:.0f}*KB | mmap_pop0: {mm_b/1e3:.1f}K + {mm_m*1024:.0f}*KB")

# Aggregate musl 1,336 (1,329 units with >=1 header, 7 units with 0 headers):
musl_n_with_h = 1329
musl_sum_h = 19402
musl_sum_pk_bytes = 206.84 * 1024 * 1024
musl_sum_delta_bytes = musl_sum_pk_bytes - musl_n_with_h * 24000
musl_sum_mm_bytes = 1686.64 * 1024 * 1024
musl_agg_statx = musl_n_with_h * stx_b_musl + musl_sum_h * stx_m_musl
musl_agg_rd_pk = musl_n_with_h * rd_b + musl_sum_pk_bytes * rd_m
musl_agg_rd_d  = musl_n_with_h * rd_b + musl_sum_delta_bytes * rd_m
musl_agg_mm_pk = musl_n_with_h * mm_b + musl_sum_pk_bytes * mm_m
musl_agg_mm_d  = musl_n_with_h * mm_b + musl_sum_delta_bytes * mm_m
musl_agg_mm_flat = musl_n_with_h * med_floor[("musl1336", "med_5254_mm_mmap_cow16")]["cyc_tot"]  # approx using med flat w/ 16 COW pages!

# Aggregate lua 33 (33 units, sum_h = 2,929, sum_pk = 9.22 MB, sum_mm = 45.02 MB):
l_stx88 = med_floor[("lua33", "statx_med_88")]["cyc_tot"]
l_stx124 = med_floor[("lua33", "statx_max_124")]["cyc_tot"]
lstx_b, lstx_m = fit_two(88, l_stx88, 124, l_stx124)
lrd_282 = med_floor[("lua33", "med_5254_pk_read_pre")]["cyc_tot"]
lrd_1426 = med_floor[("lua33", "med_5254_mm_read_pre")]["cyc_tot"]
lmm_282 = med_floor[("lua33", "med_5254_pk_mmap0")]["cyc_tot"]
lmm_1426 = med_floor[("lua33", "med_5254_mm_mmap0")]["cyc_tot"]
lrd_b, lrd_m = fit_two(282264, lrd_282, 1425972, lrd_1426)
lmm_b, lmm_m = fit_two(282264, lmm_282, 1425972, lmm_1426)
lua_agg_statx = 33 * lstx_b + 2929 * lstx_m
lua_agg_rd_pk = 33 * lrd_b + (9.22 * 1024 * 1024) * lrd_m
lua_agg_mm_pk = 33 * lmm_b + (9.22 * 1024 * 1024) * lmm_m
lua_agg_mm_flat = 33 * med_floor[("lua33", "med_5254_mm_mmap_cow32")]["cyc_tot"]

# Master comparison rows:
# (label, cold_tot_M, hdr_pre_M, hdr_all_M, hdr_stfs_M, statx_M, rest_pk_mm_M, rest_pk_rd_M, rest_flat_cow_M)
rows = [
    ("stdio_main",   1.510,   1.210,   1.210,  0.022,
     med_floor[("stdio_main","statx_29")]["cyc_tot"]/1e6,
     med_floor[("stdio_main","5254_pk_mmap0")]["cyc_tot"]/1e6,
     med_floor[("stdio_main","5254_pk_read_pre")]["cyc_tot"]/1e6,
     med_floor[("stdio_main","5254_mm_mmap_cow8")]["cyc_tot"]/1e6),
    ("sqlite3",     45.610,   0.000,   6.000,  0.409,
     med_floor[("sqlite3","statx_157")]["cyc_tot"]/1e6,
     med_floor[("sqlite3","5254_pk_mmap0")]["cyc_tot"]/1e6,
     med_floor[("sqlite3","5254_pk_read_pre")]["cyc_tot"]/1e6,
     med_floor[("sqlite3","5254_mm_mmap_cow64")]["cyc_tot"]/1e6),
    ("shell",       16.970,   3.980,   6.200,  0.312,
     med_floor[("shell","statx_162")]["cyc_tot"]/1e6,
     med_floor[("shell","5254_pk_mmap0")]["cyc_tot"]/1e6,
     med_floor[("shell","5254_pk_read_pre")]["cyc_tot"]/1e6,
     med_floor[("shell","5254_mm_mmap_cow64")]["cyc_tot"]/1e6),
    ("raddbg",     186.130,  44.280,  53.500,  5.394,
     med_floor[("raddbg","statx_587")]["cyc_tot"]/1e6,
     med_floor[("raddbg","5254_pk_mmap0")]["cyc_tot"]/1e6,
     med_floor[("raddbg","5254_pk_read_pre")]["cyc_tot"]/1e6,
     med_floor[("raddbg","5254_mm_mmap_cow512")]["cyc_tot"]/1e6),
    ("radbin",      53.000,  20.860,  25.500,  2.665,
     med_floor[("radbin","statx_430")]["cyc_tot"]/1e6,
     med_floor[("radbin","5254_pk_mmap0")]["cyc_tot"]/1e6,
     med_floor[("radbin","5254_pk_read_pre")]["cyc_tot"]/1e6,
     med_floor[("radbin","5254_mm_mmap_cow256")]["cyc_tot"]/1e6),
    ("lnk",         66.140,  19.940,  26.500,  2.846,
     med_floor[("lnk","statx_451")]["cyc_tot"]/1e6,
     med_floor[("lnk","5254_pk_mmap0")]["cyc_tot"]/1e6,
     med_floor[("lnk","5254_pk_read_pre")]["cyc_tot"]/1e6,
     med_floor[("lnk","5254_mm_mmap_cow256")]["cyc_tot"]/1e6),
    ("lua33_33u",  133.960,  96.860,  98.500,  3.580,
     lua_agg_statx/1e6, lua_agg_mm_pk/1e6, lua_agg_rd_pk/1e6, lua_agg_mm_flat/1e6),
    ("musl_1336u",1570.020,1109.000,1115.000, 29.161,
     musl_agg_statx/1e6, musl_agg_mm_pk/1e6, musl_agg_rd_pk/1e6, musl_agg_mm_flat/1e6),
]

print(f"\n{'corpus':10s} {'coldM':>7s} {'preH%':>6s} {'allH%':>6s} | {'statxM':>7s} {'mmPkM':>7s} {'rdPkM':>7s} {'mmFlM':>7s} | {'#5254_mm':>9s} {'x_spd':>6s} {'save%':>6s} | {'#5254_fl':>9s} {'x_spd':>6s} {'save%':>6s} | {'#5289_inc':>9s}")
print("-" * 135)
for lbl, cold, hpre, hall, hfs, stx, mmpk, rdpk, mmfl in rows:
    # Compare against contiguous preamble hpre (or hall for sqlite3/shell compositional upper bound)
    href = hpre if hpre > 0 else hall
    c_pk = stx + mmpk       # optimistic packed mmap0 floor (0 scatter CPU!)
    c_rd = stx + rdpk       # packed read_prepop floor (0 scatter CPU!)
    c_fl = stx + mmfl       # direct-mmap flat w/ realistic COW (closest to 0-scatter reality!)
    spd_pk = href / c_pk if c_pk > 0 else 0
    sav_pk = 100.0 * (href - c_pk) / cold
    spd_fl = href / c_fl if c_fl > 0 else 0
    sav_fl = 100.0 * (href - c_fl) / cold
    # #5289 incremental gain over #5254 (skips statx!) and over #5282 (skips statx + FILE_SCOPE!)
    inc_5289_over_5254_pct = 100.0 * stx / cold
    inc_5289_over_5282_pct = 100.0 * (stx + hfs) / cold
    print(f"{lbl:10s} {cold:7.2f} {100*hpre/cold:5.1f}% {100*hall/cold:5.1f}% | {stx:7.3f} {mmpk:7.3f} {rdpk:7.3f} {mmfl:7.3f} | {c_pk:8.3f}M {spd_pk:5.1f}x {sav_pk:+5.1f}% | {c_fl:8.3f}M {spd_fl:5.1f}x {sav_fl:+5.1f}% | +{inc_5289_over_5254_pct:4.1f}% / +{inc_5289_over_5282_pct:4.1f}%")
PY
