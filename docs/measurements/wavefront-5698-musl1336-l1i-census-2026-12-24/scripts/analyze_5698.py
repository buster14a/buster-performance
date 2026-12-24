#!/usr/bin/env python3
"""
Step 0 statistical & microarchitectural analyzer for buster#5698:
Wavefront batch mode per-unit L1I miss census on musl1336 (9700X, Zen 5).
"""
import csv
import json
import math
import os
import statistics
import sys
from collections import defaultdict

RAW = sys.argv[1] if len(sys.argv) > 1 else os.path.expanduser("~/buster-fast-bench/5698-agy/raw")
OUT = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(RAW), "out")
os.makedirs(OUT, exist_ok=True)


def parse_perf_json(path):
    res = {}
    if not os.path.exists(path):
        return res
    with open(path) as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            o = json.loads(line)
            ev = o.get("event")
            if ev and "counter-value" in o:
                try:
                    val = float(o["counter-value"])
                except ValueError:
                    continue
                res[ev] = {
                    "val": val,
                    "var": float(o.get("variance", 0.0)),
                    "running": float(o.get("pcnt-running", 100.0)),
                    "runtime": float(o.get("event-runtime", 0.0)),
                }
    return res


def load_tsv(path):
    rows = []
    with open(path) as f:
        r = csv.DictReader(f, delimiter="\t")
        for row in r:
            rows.append(row)
    return rows


def ols_fit(xs, ys):
    """Exact OLS y = a + b*x with standard errors, 95% CIs, and R^2."""
    n = len(xs)
    assert n == len(ys) and n >= 3
    mx = sum(xs) / n
    my = sum(ys) / n
    sxx = sum((x - mx) ** 2 for x in xs)
    syy = sum((y - my) ** 2 for y in ys)
    sxy = sum((x - mx) * (y - my) for x, y in zip(xs, ys))
    if sxx == 0.0:
        return {"n": n, "a": my, "b": 0.0, "se_a": 0.0, "se_b": 0.0, "r2": 0.0, "rmse": 0.0}
    b = sxy / sxx
    a = my - b * mx
    sse = sum((y - (a + b * x)) ** 2 for x, y in zip(xs, ys))
    s2 = sse / (n - 2)
    se_b = math.sqrt(s2 / sxx)
    se_a = math.sqrt(s2 * (1.0 / n + (mx * mx) / sxx))
    r2 = 1.0 - (sse / syy) if syy > 0.0 else 0.0
    return {
        "n": n,
        "a": a,
        "b": b,
        "se_a": se_a,
        "se_b": se_b,
        "r2": r2,
        "rmse": math.sqrt(s2),
        "sum_x": sum(xs),
        "sum_y": sum(ys),
        "mean_x": mx,
        "mean_y": my,
    }


def theil_sen_sample(xs, ys):
    """Deterministic subsampled Theil-Sen median slope & intercept (all pairs if n<=300, else stride)."""
    n = len(xs)
    idxs = list(range(n))
    if n > 300:
        # Sort by x and pick 300 evenly spaced points for deterministic O(300^2) exact median
        order = sorted(idxs, key=lambda i: xs[i])
        idxs = [order[int(k * (n - 1) / 299)] for k in range(300)]
    slopes = []
    m = len(idxs)
    for i in range(m):
        xi, yi = xs[idxs[i]], ys[idxs[i]]
        for j in range(i + 1, m):
            dx = xs[idxs[j]] - xi
            if dx != 0.0:
                slopes.append((ys[idxs[j]] - yi) / dx)
    b = statistics.median(slopes)
    a = statistics.median(y - b * x for x, y in zip(xs, ys))
    return a, b


def huber_irls(xs, ys, iters=30):
    """IRLS Huber M-estimator (c=1.345 * MAD)."""
    fit = ols_fit(xs, ys)
    a, b = fit["a"], fit["b"]
    n = len(xs)
    for _ in range(iters):
        res = [y - (a + b * x) for x, y in zip(xs, ys)]
        med_r = statistics.median(res)
        mad = statistics.median(abs(r - med_r) for r in res) * 1.4826
        if mad <= 1e-9:
            break
        c = 1.345 * mad
        ws = [1.0 if abs(r) <= c else c / abs(r) for r in res]
        sw = sum(ws)
        mx = sum(w * x for w, x in zip(ws, xs)) / sw
        my = sum(w * y for w, y in zip(ws, ys)) / sw
        sxx = sum(w * (x - mx) ** 2 for w, x in zip(ws, xs))
        sxy = sum(w * (x - mx) * (y - my) for w, x, y in zip(ws, xs, ys))
        if sxx == 0.0:
            break
        b = sxy / sxx
        a = my - b * mx
    return a, b


def load_merged_units(subdir, prefix, reps=(1, 2, 3)):
    """Load 3 passes x N reps and compute per-unit medians across reps."""
    pass_cols = {
        1: ("cycles_u", "insns_u", "l1i_0x81_u", "bmiss_u"),
        2: ("insns_u_p2", "ic_tag_miss_u", "ic_fill_l2_u", "ic_fill_sys_u"),
        3: ("cycles_u_p3", "op_cache_miss_u", "fe_no_ops_u", "l2_ic_access_u"),
    }
    raw_cols = {
        1: ("cycles_u", "insns_u", "l1i_0x81_u", "bmiss_u"),
        2: ("insns_u", "ic_tag_miss_u", "ic_fill_l2_u", "ic_fill_sys_u"),
        3: ("cycles_u", "op_cache_miss_u", "fe_no_ops_u", "l2_ic_access_u"),
    }
    # idx -> col -> list of values
    per_idx = defaultdict(lambda: defaultdict(list))
    meta = {}
    min_run_pct = 100.0
    for p in (1, 2, 3):
        for r in reps:
            fp = os.path.join(RAW, subdir, f"{prefix}_p{p}_r{r}.tsv") if r is not None else os.path.join(RAW, subdir, f"{prefix}_p{p}.tsv")
            if not os.path.exists(fp):
                continue
            rows = load_tsv(fp)
            for row in rows:
                idx = int(row["idx"])
                en = int(row["enabled_ns"])
                rn = int(row["running_ns"])
                if en > 0:
                    rp = 100.0 * rn / en
                    if rp < min_run_pct:
                        min_run_pct = rp
                if p == 1 and (idx not in meta):
                    meta[idx] = {
                        "idx": idx,
                        "file": row["file"],
                        "pre_mode": row["pre_mode"],
                        "src_bytes": int(row["src_bytes"]),
                        "tokens": int(row["tokens"]),
                        "funcs": int(row["funcs"]),
                        "mops": int(row["mops"]),
                        "elf_bytes": int(row["elf_bytes"]),
                        "transitions": int(row["transitions"]),
                    }
                for dst_c, src_c in zip(pass_cols[p], raw_cols[p]):
                    per_idx[idx][dst_c].append(int(row[src_c]))

    init_row = None
    units = []
    for idx in sorted(meta.keys()):
        d = dict(meta[idx])
        for c, vals in per_idx[idx].items():
            d[c] = statistics.median(vals)
            d[c + "_vals"] = vals
        d["ic_fill_total_u"] = d.get("ic_fill_l2_u", 0.0) + d.get("ic_fill_sys_u", 0.0)
        if idx == -1:
            init_row = d
        else:
            units.append(d)
    return init_row, units, min_run_pct


def main():
    lines = []
    def log(s=""):
        print(s)
        lines.append(s)

    # ------------------------------------------------------------------
    # 1. Stock perf stat summary (sqlite3 vs musl1336 across 3 copies)
    # ------------------------------------------------------------------
    log("=== 1. STOCK buster-wf-cc PERF STAT (9700X, cold, 5 reps/group) ===")
    stat_data = {}
    min_stat_run = 100.0
    for corpus in ("sqlite", "musl"):
        for tag in ("orig", "c1", "c2"):
            ev = {}
            for g in ("G1", "G2", "G3", "G4"):
                d = parse_perf_json(os.path.join(RAW, "stat", f"{corpus}_{tag}_{g}.json"))
                for k, v in d.items():
                    if v["running"] < min_stat_run and v["runtime"] > 0:
                        min_stat_run = v["running"]
                    # Keep first occurrence (G1 for cycles:u/instructions:u)
                    if k not in ev:
                        ev[k] = v["val"]
            ev["ic_fill_total:u"] = ev.get("ic_cache_fill_l2:u", 0.0) + ev.get("ic_cache_fill_sys:u", 0.0)
            stat_data[(corpus, tag)] = ev
    for tag in ("unit_plain", "stages_plain"):
        ev = {}
        for g in ("G1", "G2", "G3"):
            d = parse_perf_json(os.path.join(RAW, "stat", f"musl_{tag}_{g}.json"))
            for k, v in d.items():
                if v["running"] < min_stat_run and v["runtime"] > 0:
                    min_stat_run = v["running"]
                if k not in ev:
                    ev[k] = v["val"]
        ev["ic_fill_total:u"] = ev.get("ic_cache_fill_l2:u", 0.0) + ev.get("ic_cache_fill_sys:u", 0.0)
        stat_data[("musl", tag)] = ev

    log(f"min perf stat running share: {min_stat_run:.2f}%")
    log(f"{'corpus/copy':<18} {'cyc:u(M)':>9} {'insns(M)':>9} {'IPC':>5} {'0x81(K)':>9} {'/1k':>6} {'icTagM(K)':>10} {'/1k':>6} {'icL2(K)':>9} {'/1k':>6} {'icSys(K)':>9} {'opCM(K)':>9} {'feNoOp(M)':>10}")
    for corpus in ("sqlite", "musl"):
        tags = ("orig", "c1", "c2") if corpus == "sqlite" else ("orig", "c1", "c2", "unit_plain", "stages_plain")
        for tag in tags:
            e = stat_data[(corpus, tag)]
            ins = e.get("instructions:u", 1.0)
            cyc = e.get("cycles:u", 1.0)
            x81 = e.get("L1-icache-load-misses:u", 0.0)
            tagm = e.get("ic_tag_hit_miss.instruction_cache_miss:u", 0.0)
            l2 = e.get("ic_cache_fill_l2:u", 0.0)
            sysf = e.get("ic_cache_fill_sys:u", 0.0)
            opm = e.get("op_cache_hit_miss.op_cache_miss:u", 0.0)
            fe = e.get("r1000001a0:u", 0.0)
            log(f"{corpus+'/'+tag:<18} {cyc/1e6:9.3f} {ins/1e6:9.3f} {ins/cyc:5.2f} {x81/1e3:9.1f} {1e3*x81/ins:6.2f} {tagm/1e3:10.1f} {1e3*tagm/ins:6.2f} {l2/1e3:9.1f} {1e3*l2/ins:6.2f} {sysf/1e3:9.1f} {opm/1e3:9.1f} {fe/1e6:10.2f}")

    # Compute mean of 3 copies (orig, c1, c2) for sqlite and musl to compute current-main excess over sqlite3
    def mean3(corpus, key):
        return statistics.mean(stat_data[(corpus, t)].get(key, 0.0) for t in ("orig", "c1", "c2"))

    sq_ins_m = mean3("sqlite", "instructions:u")
    mu_ins_m = mean3("musl", "instructions:u")
    log("\n=== 2. CURRENT MAIN (b1cd5177) EXCESS OVER sqlite3.c RATE (3-copy mean, stock buster-wf-cc) ===")
    metric_map = [
        ("l1i_0x81_u", "L1-icache-load-misses:u", "L1-icache-load-misses (0x81, legacy)"),
        ("ic_tag_miss_u", "ic_tag_hit_miss.instruction_cache_miss:u", "ic_tag_hit_miss.instruction_cache_miss (Zen 5 doc)"),
        ("ic_fill_l2_u", "ic_cache_fill_l2:u", "ic_cache_fill_l2 (Zen 5 doc 64B fills from L2)"),
        ("ic_fill_sys_u", "ic_cache_fill_sys:u", "ic_cache_fill_sys (Zen 5 doc 64B fills from L3/sys)"),
        ("ic_fill_total_u", "ic_fill_total:u", "ic_cache_fill_l2 + ic_cache_fill_sys (total 64B fills)"),
        ("l2_ic_access_u", "l2_cache_req_stat.ic_access_in_l2:u", "l2_cache_req_stat.ic_access_in_l2"),
        ("op_cache_miss_u", "op_cache_hit_miss.op_cache_miss:u", "op_cache_hit_miss.op_cache_miss"),
        ("fe_no_ops_u", "r1000001a0:u", "de_no_dispatch_per_slot.no_ops_from_frontend"),
        ("cycles_u", "cycles:u", "cycles:u"),
        ("bmiss_u", "branch-misses:u", "branch-misses:u"),
    ]
    excess_by_col = {}
    sq_rate_by_col = {}
    mu_tot_by_col = {}
    log(f"{'metric':<20} {'sq/1k':>8} {'musl/1k':>8} {'ratio':>6} {'musl_tot(K)':>12} {'excess(K)':>11} {'half_ex/u':>10}")
    for col, pkey, _ in metric_map:
        sq_v = mean3("sqlite", pkey)
        mu_v = mean3("musl", pkey)
        sq_r = 1e3 * sq_v / sq_ins_m
        mu_r = 1e3 * mu_v / mu_ins_m
        excess = mu_v - (mu_ins_m * sq_v / sq_ins_m)
        excess_by_col[col] = excess
        sq_rate_by_col[col] = sq_r
        mu_tot_by_col[col] = mu_v
        log(f"{col:<20} {sq_r:8.3f} {mu_r:8.3f} {mu_r/sq_r if sq_r else 0:6.2f}x {mu_v/1e3:12.1f} {excess/1e3:11.1f} {(0.5*excess/1336):10.1f}")

    # ------------------------------------------------------------------
    # 3. Load unit-level (TRACE=0) and stage-level (TRACE=1) censuses
    # ------------------------------------------------------------------
    init_u, units_u, min_run_u = load_merged_units("unit", "musl", reps=(1, 2, 3))
    init_s, units_s, min_run_s = load_merged_units("stages", "musl", reps=(1, 2, 3))
    init_np, units_np, min_run_np = load_merged_units("unit", "musl_nopre", reps=(None,))
    init_squ, units_squ, _ = load_merged_units("unit", "sqlite", reps=(1, 2, 3))

    assert len(units_u) == 1336, f"units_u={len(units_u)}"
    assert len(units_s) == 1336, f"units_s={len(units_s)}"

    log("\n=== 3. INSTRUMENTATION OVERHEAD & INTEGRITY CHECK ===")
    log(f"buster-wf-cc-unit   (TRACE=0): n={len(units_u)}, min_running={min_run_u:.2f}%")
    log(f"buster-wf-cc-stages (TRACE=1): n={len(units_s)}, min_running={min_run_s:.2f}%, total transitions={sum(u['transitions'] for u in units_s)}")
    # Check insns_u pass1 vs pass2 exact agreement
    max_ins_diff_u = max(abs(u["insns_u"] - u["insns_u_p2"]) for u in units_u)
    max_ins_diff_s = max(abs(u["insns_u"] - u["insns_u_p2"]) for u in units_s)
    log(f"max |insns(p1) - insns(p2)| across 1336 units: unit={max_ins_diff_u:.1f}, stages={max_ins_diff_s:.1f}")

    # Compare totals: stock_orig vs unit_plain vs unit_probe (init+sum) vs stages_plain vs stages_probe (init+sum)
    log(f"{'metric':<18} {'stock_orig':>12} {'unit_plain':>12} {'unit_sum':>12} {'u/stk':>7} {'stg_plain':>12} {'stg_sum':>12} {'s/stk':>7}")
    for col, pkey, _ in metric_map:
        st_o = stat_data[("musl", "orig")].get(pkey, 0.0)
        up = stat_data[("musl", "unit_plain")].get(pkey, 0.0)
        sp = stat_data[("musl", "stages_plain")].get(pkey, 0.0)
        us = (init_u[col] if init_u else 0.0) + sum(u[col] for u in units_u)
        ss = (init_s[col] if init_s else 0.0) + sum(u[col] for u in units_s)
        log(f"{col:<18} {st_o:12.0f} {up:12.0f} {us:12.0f} {us/st_o if st_o else 0:7.4f} {sp:12.0f} {ss:12.0f} {ss/st_o if st_o else 0:7.4f}")

    # Check sqlite3.c on buster-wf-cc-unit vs stock
    if units_squ:
        sq_u_ins = init_squ["insns_u"] + units_squ[0]["insns_u"]
        sq_u_x81 = init_squ["l1i_0x81_u"] + units_squ[0]["l1i_0x81_u"]
        sq_u_tag = init_squ["ic_tag_miss_u"] + units_squ[0]["ic_tag_miss_u"]
        sq_u_l2 = init_squ["ic_fill_l2_u"] + units_squ[0]["ic_fill_l2_u"]
        log(f"sqlite3 on unit probe: insns={sq_u_ins:.0f}, 0x81={sq_u_x81:.0f} ({1e3*sq_u_x81/sq_u_ins:.2f}/1k), ic_tag={sq_u_tag:.0f} ({1e3*sq_u_tag/sq_u_ins:.2f}/1k), ic_l2={sq_u_l2:.0f} ({1e3*sq_u_l2/sq_u_ins:.2f}/1k)")

    # ------------------------------------------------------------------
    # 4. PRIMARY OLS FITS: misses = a + b * instructions (1,336 units)
    # ------------------------------------------------------------------
    for label, units in [("TRACE=0 (unit-boundary only, production engine code)", units_u),
                         ("TRACE=1 (--perf-stages active, per-stage reads)", units_s),
                         ("TRACE=0 (--no-preamble-pool control)", units_np)]:
        log(f"\n=== 4. OLS FIT misses = a + b * insns [{label}] ===")
        xs = [u["insns_u"] for u in units]
        log(f"insns_u per unit: min={min(xs):.0f}, p10={statistics.quantiles(xs, n=10)[0]:.0f}, median={statistics.median(xs):.0f}, mean={statistics.mean(xs):.0f}, p90={statistics.quantiles(xs, n=10)[8]:.0f}, max={max(xs):.0f}")
        log(f"{'metric':<16} {'a/unit':>9} {'+-SE_a':>7} {'b(/1k)':>8} {'sq/1k':>7} {'R2':>7} {'a*1336(K)':>10} {'%tot':>6} {'%ex_main':>9} {'TheilSen_a':>10} {'Huber_a':>9}")
        for col, _, _ in metric_map:
            ys = [u[col] for u in units]
            f = ols_fit(xs, ys)
            ts_a, ts_b = theil_sen_sample(xs, ys)
            hb_a, hb_b = huber_irls(xs, ys)
            a_tot = f["a"] * len(units)
            pct_tot = 100.0 * a_tot / f["sum_y"] if f["sum_y"] > 0 else 0.0
            ex = excess_by_col.get(col, 0.0)
            pct_ex = 100.0 * a_tot / ex if ex > 0 else float("nan")
            sq_r = sq_rate_by_col.get(col, 0.0)
            log(f"{col:<16} {f['a']:9.1f} {f['se_a']:7.1f} {1e3*f['b']:8.3f} {sq_r:7.3f} {f['r2']:7.4f} {a_tot/1e3:10.1f} {pct_tot:5.1f}% {pct_ex:8.1f}% {ts_a:10.1f} {hb_a:9.1f}")

    # ------------------------------------------------------------------
    # 5. ROBUSTNESS & OUTLIER SENSITIVITY ON TRACE=0 (units_u)
    # ------------------------------------------------------------------
    log("\n=== 5. ROBUSTNESS / SUBSET SENSITIVITY (TRACE=0, units_u) ===")
    xs_all = [u["insns_u"] for u in units_u]
    order = sorted(range(len(units_u)), key=lambda i: xs_all[i])
    subsets = [
        ("all 1,336 units", list(range(len(units_u)))),
        ("excl fi==0 (n=1,335)", list(range(1, len(units_u)))),
        ("excl top 1% largest (n=1,322)", order[:1322]),
        ("excl top 5% largest (n=1,269)", order[:1269]),
        ("bottom 50% smallest (n=668)", order[:668]),
        ("top 50% largest (n=668)", order[668:]),
    ]
    for col in ("l1i_0x81_u", "ic_tag_miss_u", "ic_fill_l2_u", "ic_fill_total_u", "op_cache_miss_u", "fe_no_ops_u", "cycles_u"):
        log(f"--- {col} ---")
        log(f"  {'subset':<32} {'n':>5} {'a/unit':>9} {'+-SE_a':>7} {'b(/1k)':>8} {'R2':>7} {'a*1336(K)':>10}")
        for name, idxs in subsets:
            f = ols_fit([units_u[i]["insns_u"] for i in idxs], [units_u[i][col] for i in idxs])
            log(f"  {name:<32} {f['n']:5d} {f['a']:9.1f} {f['se_a']:7.1f} {1e3*f['b']:8.3f} {f['r2']:7.4f} {f['a']*1336/1e3:10.1f}")

    # ------------------------------------------------------------------
    # 6. SIZE DECILES (Visualizing miss rate vs unit size)
    # ------------------------------------------------------------------
    log("\n=== 6. SIZE DECILES BY insns_u (TRACE=0, units_u) ===")
    log(f"{'dec':>3} {'n':>4} {'insns_med':>10} {'0x81_med':>9} {'0x81/1k':>8} {'tagM_med':>9} {'tagM/1k':>8} {'icL2_med':>9} {'icL2/1k':>8} {'opCM/1k':>8} {'cyc/ins':>8}")
    for d in range(10):
        lo = d * len(order) // 10
        hi = (d + 1) * len(order) // 10
        sub = [units_u[i] for i in order[lo:hi]]
        s_ins = sum(u["insns_u"] for u in sub)
        log(f"{d+1:3d} {len(sub):4d} {statistics.median(u['insns_u'] for u in sub):10.0f} "
            f"{statistics.median(u['l1i_0x81_u'] for u in sub):9.1f} {1e3*sum(u['l1i_0x81_u'] for u in sub)/s_ins:8.2f} "
            f"{statistics.median(u['ic_tag_miss_u'] for u in sub):9.1f} {1e3*sum(u['ic_tag_miss_u'] for u in sub)/s_ins:8.2f} "
            f"{statistics.median(u['ic_fill_l2_u'] for u in sub):9.1f} {1e3*sum(u['ic_fill_l2_u'] for u in sub)/s_ins:8.2f} "
            f"{1e3*sum(u['op_cache_miss_u'] for u in sub)/s_ins:8.2f} "
            f"{sum(u['cycles_u'] for u in sub)/s_ins:8.3f}")

    # ------------------------------------------------------------------
    # 7. STRATIFICATION BY PREAMBLE MODE (TRACE=0, units_u)
    # ------------------------------------------------------------------
    log("\n=== 7. STRATIFICATION BY PREAMBLE MODE (TRACE=0, units_u) ===")
    by_mode = defaultdict(list)
    for u in units_u:
        by_mode[u["pre_mode"]].append(u)
    log(f"{'mode':<13} {'n':>5} {'ins_med':>9} {'0x81_a':>8} {'0x81_b/1k':>9} {'0x81/1k':>8} {'tag_a':>8} {'tag_b/1k':>9} {'tag/1k':>8} {'l2_a':>8} {'l2_b/1k':>9} {'l2/1k':>8}")
    for mode, grp in sorted(by_mode.items(), key=lambda kv: -len(kv[1])):
        s_ins = sum(u["insns_u"] for u in grp)
        if len(grp) >= 5:
            gx = [u["insns_u"] for u in grp]
            f81 = ols_fit(gx, [u["l1i_0x81_u"] for u in grp])
            ftg = ols_fit(gx, [u["ic_tag_miss_u"] for u in grp])
            fl2 = ols_fit(gx, [u["ic_fill_l2_u"] for u in grp])
            log(f"{mode:<13} {len(grp):5d} {statistics.median(gx):9.0f} "
                f"{f81['a']:8.1f} {1e3*f81['b']:9.2f} {1e3*sum(u['l1i_0x81_u'] for u in grp)/s_ins:8.2f} "
                f"{ftg['a']:8.1f} {1e3*ftg['b']:9.2f} {1e3*sum(u['ic_tag_miss_u'] for u in grp)/s_ins:8.2f} "
                f"{fl2['a']:8.1f} {1e3*fl2['b']:9.2f} {1e3*sum(u['ic_fill_l2_u'] for u in grp)/s_ins:8.2f}")
        else:
            log(f"{mode:<13} {len(grp):5d} {statistics.median(u['insns_u'] for u in grp):9.0f} (too few for OLS)")

    # ------------------------------------------------------------------
    # 8. REPEAT-20x CONTROL (Same unit 20 times in a row vs in batch)
    # ------------------------------------------------------------------
    log("\n=== 8. REPEAT-20x IDENTICAL-UNIT CONTROL (TRACE=0) ===")
    unit_by_base = {os.path.basename(u["file"]): u for u in units_u}
    for utag in ("tiny", "med", "large"):
        _, rep_u, _ = load_merged_units("unit", f"rep20_{utag}", reps=(None,))
        if not rep_u:
            continue
        bn = os.path.basename(rep_u[0]["file"])
        in_batch = unit_by_base.get(bn)
        warm = rep_u[2:]  # skip fi=0 (first_sight) and fi=1 (capture)
        log(f"--- {utag} ({bn}) ---")
        log(f"  fi=0 (first):  mode={rep_u[0]['pre_mode']:<11} insns={rep_u[0]['insns_u']:9.0f} cyc={rep_u[0]['cycles_u']:9.0f} 0x81={rep_u[0]['l1i_0x81_u']:6.0f} tagM={rep_u[0]['ic_tag_miss_u']:6.0f} icL2={rep_u[0]['ic_fill_l2_u']:6.0f}")
        log(f"  fi=1 (second): mode={rep_u[1]['pre_mode']:<11} insns={rep_u[1]['insns_u']:9.0f} cyc={rep_u[1]['cycles_u']:9.0f} 0x81={rep_u[1]['l1i_0x81_u']:6.0f} tagM={rep_u[1]['ic_tag_miss_u']:6.0f} icL2={rep_u[1]['ic_fill_l2_u']:6.0f}")
        log(f"  fi=2..19 med:  mode={warm[0]['pre_mode']:<11} insns={statistics.median(u['insns_u'] for u in warm):9.0f} cyc={statistics.median(u['cycles_u'] for u in warm):9.0f} 0x81={statistics.median(u['l1i_0x81_u'] for u in warm):6.1f} tagM={statistics.median(u['ic_tag_miss_u'] for u in warm):6.1f} icL2={statistics.median(u['ic_fill_l2_u'] for u in warm):6.1f}")
        if in_batch:
            log(f"  in musl1336:   mode={in_batch['pre_mode']:<11} insns={in_batch['insns_u']:9.0f} cyc={in_batch['cycles_u']:9.0f} 0x81={in_batch['l1i_0x81_u']:6.1f} tagM={in_batch['ic_tag_miss_u']:6.1f} icL2={in_batch['ic_fill_l2_u']:6.1f}")

    # ------------------------------------------------------------------
    # 9. PER-STAGE BREAKDOWN & PER-STAGE INTERCEPTS (TRACE=1)
    # ------------------------------------------------------------------
    log("\n=== 9. PER-STAGE BREAKDOWN & PER-STAGE OLS (TRACE=1, musl1336, median of 3 reps) ===")
    stages = ["READ", "LEX", "INTERN", "PP", "STRUCT", "FILE_SCOPE", "FUNC_BODY", "ENCODE", "ELF_WRITE", "OTHER"]
    stg_data = {s: defaultdict(lambda: defaultdict(list)) for s in stages}
    pass_s_cols = {
        1: ("cycles_u", "insns_u", "l1i_0x81_u", "bmiss_u"),
        2: ("insns_u_p2", "ic_tag_miss_u", "ic_fill_l2_u", "ic_fill_sys_u"),
        3: ("cycles_u_p3", "op_cache_miss_u", "fe_no_ops_u", "l2_ic_access_u"),
    }
    raw_s_cols = {
        1: ("cycles_u", "insns_u", "l1i_0x81_u", "bmiss_u"),
        2: ("insns_u", "ic_tag_miss_u", "ic_fill_l2_u", "ic_fill_sys_u"),
        3: ("cycles_u", "op_cache_miss_u", "fe_no_ops_u", "l2_ic_access_u"),
    }
    min_stg_run = 100.0
    for p in (1, 2, 3):
        for r in (1, 2, 3):
            fp = os.path.join(RAW, "stages", f"musl_stg_p{p}_r{r}.tsv")
            if not os.path.exists(fp):
                continue
            for row in load_tsv(fp):
                s = row["stage"]
                idx = int(row["idx"])
                en = int(row["enabled_ns"])
                rn = int(row["running_ns"])
                if en > 0:
                    rp = 100.0 * rn / en
                    if rp < min_stg_run:
                        min_stg_run = rp
                for dc, sc in zip(pass_s_cols[p], raw_s_cols[p]):
                    stg_data[s][idx][dc].append(int(row[sc]))

    log(f"min per-stage running share: {min_stg_run:.2f}%")
    # Compute stage medians per unit
    stg_med = {s: [] for s in stages}
    for s in stages:
        for idx in range(1336):
            d = {c: statistics.median(vs) for c, vs in stg_data[s][idx].items()}
            d["ic_fill_total_u"] = d.get("ic_fill_l2_u", 0.0) + d.get("ic_fill_sys_u", 0.0)
            stg_med[s].append(d)

    tot_cyc_s = sum(d["cycles_u"] for s in stages for d in stg_med[s])
    tot_ins_s = sum(d["insns_u"] for s in stages for d in stg_med[s])
    tot_81_s = sum(d["l1i_0x81_u"] for s in stages for d in stg_med[s])
    tot_tag_s = sum(d["ic_tag_miss_u"] for s in stages for d in stg_med[s])
    tot_l2_s = sum(d["ic_fill_l2_u"] for s in stages for d in stg_med[s])

    log(f"{'STAGE':<11} {'cyc(M)':>7} {'ins(M)':>7} {'0x81(K)':>8} {'%81':>5} {'a_81':>6} {'b81/1k':>7} {'tagM(K)':>8} {'%tag':>5} {'a_tag':>7} {'btag/1k':>8} {'icL2(K)':>8} {'a_l2':>7} {'bl2/1k':>7} {'n_act':>5}")
    sum_a81 = sum_atag = sum_al2 = 0.0
    for s in stages:
        rows = stg_med[s]
        scyc = sum(d["cycles_u"] for d in rows)
        sins = sum(d["insns_u"] for d in rows)
        s81 = sum(d["l1i_0x81_u"] for d in rows)
        stag = sum(d["ic_tag_miss_u"] for d in rows)
        sl2 = sum(d["ic_fill_l2_u"] for d in rows)
        act = [d for d in rows if d["insns_u"] > 0]
        # Fit across all 1336 units (so sum of a_s over stages is additive with unit-level a when regressed on unit insns, or stage insns)
        f81 = ols_fit([d["insns_u"] for d in rows], [d["l1i_0x81_u"] for d in rows])
        ftg = ols_fit([d["insns_u"] for d in rows], [d["ic_tag_miss_u"] for d in rows])
        fl2 = ols_fit([d["insns_u"] for d in rows], [d["ic_fill_l2_u"] for d in rows])
        sum_a81 += f81["a"]
        sum_atag += ftg["a"]
        sum_al2 += fl2["a"]
        log(f"{s:<11} {scyc/1e6:7.2f} {sins/1e6:7.2f} {s81/1e3:8.1f} {100*s81/tot_81_s:4.1f}% {f81['a']:6.1f} {1e3*f81['b']:7.2f} "
            f"{stag/1e3:8.1f} {100*stag/tot_tag_s:4.1f}% {ftg['a']:7.1f} {1e3*ftg['b']:8.2f} "
            f"{sl2/1e3:8.1f} {fl2['a']:7.1f} {1e3*fl2['b']:7.2f} {len(act):5d}")
    log(f"{'SUM':<11} {tot_cyc_s/1e6:7.2f} {tot_ins_s/1e6:7.2f} {tot_81_s/1e3:8.1f} 100.0 {sum_a81:6.1f} {'':7} {tot_tag_s/1e3:8.1f} 100.0 {sum_atag:7.1f} {'':8} {tot_l2_s/1e3:8.1f} {sum_al2:7.1f}")

    # Also check sqlite3.c stage totals on TRACE=1
    log("\n--- sqlite3.c per-stage (TRACE=1) ---")
    sq_stg = defaultdict(dict)
    for p in (1, 2, 3):
        fp = os.path.join(RAW, "stages", f"sqlite_stg_p{p}.tsv")
        if not os.path.exists(fp):
            continue
        for row in load_tsv(fp):
            s = row["stage"]
            for dc, sc in zip(pass_s_cols[p], raw_s_cols[p]):
                sq_stg[s][dc] = int(row[sc])
    log(f"{'STAGE':<11} {'cyc(M)':>7} {'ins(M)':>7} {'0x81(K)':>8} {'81/1k':>7} {'tagM(K)':>8} {'tag/1k':>7} {'icL2(K)':>8} {'l2/1k':>7}")
    for s in stages:
        d = sq_stg[s]
        ins = d.get("insns_u", 0)
        if ins == 0 and d.get("cycles_u", 0) == 0:
            continue
        r81 = 1e3 * d.get("l1i_0x81_u", 0) / ins if ins else 0
        rtg = 1e3 * d.get("ic_tag_miss_u", 0) / ins if ins else 0
        rl2 = 1e3 * d.get("ic_fill_l2_u", 0) / ins if ins else 0
        log(f"{s:<11} {d.get('cycles_u',0)/1e6:7.2f} {ins/1e6:7.2f} {d.get('l1i_0x81_u',0)/1e3:8.1f} {r81:7.2f} {d.get('ic_tag_miss_u',0)/1e3:8.1f} {rtg:7.2f} {d.get('ic_fill_l2_u',0)/1e3:8.1f} {rl2:7.2f}")

    # ------------------------------------------------------------------
    # 10. Save clean merged per-unit TSV for buster-performance record
    # ------------------------------------------------------------------
    out_unit_tsv = os.path.join(OUT, "musl1336_per_unit_trace0.tsv")
    cols_out = [
        "idx", "file", "pre_mode", "src_bytes", "tokens", "funcs", "mops", "elf_bytes",
        "cycles_u", "insns_u", "l1i_0x81_u", "bmiss_u",
        "ic_tag_miss_u", "ic_fill_l2_u", "ic_fill_sys_u", "ic_fill_total_u",
        "op_cache_miss_u", "fe_no_ops_u", "l2_ic_access_u",
    ]
    with open(out_unit_tsv, "w", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        w.writerow(cols_out)
        for u in units_u:
            rel = u["file"].split("/libc/musl/")[-1] if "/libc/musl/" in u["file"] else u["file"]
            row = [u[c] if c != "file" else rel for c in cols_out]
            w.writerow([f"{v:.0f}" if isinstance(v, float) else v for v in row])

    with open(os.path.join(OUT, "summary.txt"), "w") as f:
        f.write("\n".join(lines) + "\n")
    log(f"\nWrote {out_unit_tsv} and {os.path.join(OUT, 'summary.txt')}")


if __name__ == "__main__":
    main()
