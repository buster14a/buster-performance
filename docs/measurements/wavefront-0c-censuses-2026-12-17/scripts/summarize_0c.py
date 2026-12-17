#!/usr/bin/env python3
"""
Parse and verify all raw outputs from Sub-Censuses 4A (#5313), 4B (#5215+#5220),
4C (#5270), and 4D (#5274) into exact summary TSVs and markdown tables.
"""
import collections, glob, math, os, re, statistics, sys

def parse_perf_stat(text):
    out = {}
    for line in text.splitlines():
        m = re.match(r"^\s*([0-9,]+)\s+([^\s#]+)", line)
        if m:
            val = int(m.group(1).replace(",", ""))
            ev = m.group(2)
            out[ev] = val
        m2 = re.match(r"^\s*([0-9.]+)\s+\+-\s+([0-9.]+)\s+seconds time elapsed", line)
        if m2:
            out["wall_s"] = float(m2.group(1))
    return out

def summarize_4c_tsv(pass1_path, pass2_path=None):
    summary = {}
    rej = {}
    entries = []
    sec = None
    hdr = None
    for line in open(pass1_path):
        line = line.rstrip("\n")
        if line.startswith("# "):
            sec = line[2:].strip()
            hdr = None
            continue
        if sec == "SUMMARY":
            k, v = line.split("\t")
            summary[k] = int(v)
        elif sec == "REJECT_REASONS":
            _, k, v = line.split("\t")
            rej[k] = int(v)
        elif sec == "COMPLEX_ENTRIES":
            if hdr is None:
                hdr = line.split("\t")
            else:
                cols = line.split("\t")
                if len(cols) == len(hdr):
                    entries.append(dict(zip(hdr, cols)))

    p2_by_key = {}
    if pass2_path and os.path.exists(pass2_path):
        sec2 = None
        hdr2 = None
        for line in open(pass2_path):
            line = line.rstrip("\n")
            if line.startswith("# "):
                sec2 = line[2:].strip()
                hdr2 = None
                continue
            if sec2 == "COMPLEX_ENTRIES":
                if hdr2 is None:
                    hdr2 = line.split("\t")
                else:
                    cols = line.split("\t")
                    if len(cols) == len(hdr2):
                        r = dict(zip(hdr2, cols))
                        p2_by_key[(r["name_h"], r["def_hash"])] = r

    # Histogram of U (uses_total) for distinct complex keys AND weighted by complex_compiles
    buckets_keys = {"1": 0, "2": 0, "3..7": 0, ">=8": 0}
    buckets_comp = {"1": 0, "2": 0, "3..7": 0, ">=8": 0}
    buckets_unit1 = 0  # keys whose max_uses_one_unit == 1 but uses_total >= 2 (batch cache saves!)
    tot_nested_scans = 0
    tot_nested_iters = 0
    tot_nested_phits = 0
    tot_nested_tsc = 0
    tot_compile_tsc = 0
    oneshot_C = []
    oneshot_E1 = []
    oneshot_s = []
    oneshot_pairs = []
    for e in entries:
        cc = int(e["complex_compiles"])
        if cc == 0:
            continue
        u = int(e["uses_total"])
        mu = int(e["max_uses_one_unit"])
        b = "1" if u <= 1 else ("2" if u == 2 else ("3..7" if u <= 7 else ">=8"))
        buckets_keys[b] += 1
        buckets_comp[b] += cc
        if mu == 1 and u >= 2:
            buckets_unit1 += 1
        tot_nested_scans += int(e["nested_scans"])
        tot_nested_iters += int(e["nested_zmm_iters"])
        tot_nested_phits += int(e["nested_param_hits"])
        tot_nested_tsc += int(e["nested_scan_tsc"])
        ct = int(e["compile_tsc"])
        tot_compile_tsc += ct
        if u == 1:
            oneshot_C.append(ct)
            e1 = int(e["first_exec_tsc"])
            oneshot_E1.append(e1)
            k = (e["name_h"], e["def_hash"])
            if k in p2_by_key and int(p2_by_key[k]["stream_count"]) > 0:
                st = int(p2_by_key[k]["stream_tsc"])
                oneshot_s.append(st)
                oneshot_pairs.append((e["name"], ct, e1, st))

    return {
        "summary": summary,
        "rej": rej,
        "n_keys": sum(buckets_keys.values()),
        "n_comp": sum(buckets_comp.values()),
        "buckets_keys": buckets_keys,
        "buckets_comp": buckets_comp,
        "batch_saved_unit1_keys": buckets_unit1,
        "nested_scans": tot_nested_scans,
        "nested_iters": tot_nested_iters,
        "nested_phits": tot_nested_phits,
        "nested_tsc": tot_nested_tsc,
        "compile_tsc": tot_compile_tsc,
        "oneshot_C": oneshot_C,
        "oneshot_E1": oneshot_E1,
        "oneshot_s": oneshot_s,
        "oneshot_pairs": oneshot_pairs,
    }

def summarize_4d_tsv(path):
    ov = {}
    marg = []
    cov = {}
    combos = []
    nargs = {}
    nonleaf = {}
    sec = None
    hdr = None
    for line in open(path):
        line = line.rstrip("\n")
        if line.startswith("# "):
            sec = line[2:].strip()
            hdr = None
            continue
        if sec == "CALL_OVERVIEW":
            k, v = line.split("\t")
            ov[k] = int(v)
        elif sec == "NARGS_HIST":
            k, v = line.split("\t")
            nargs[k] = int(v)
        elif sec == "NONLEAF_CNT_HIST":
            k, v = line.split("\t")
            nonleaf[k] = int(v)
        elif sec == "LANE_COVERAGE":
            k, v = line.split("\t")
            cov[k] = int(v)
        elif sec == "MARGINAL_REASONS":
            if hdr is None: hdr = line.split("\t")
            else: marg.append(dict(zip(hdr, line.split("\t"))))
        elif sec == "EXACT_COMBINATIONS":
            if hdr is None: hdr = line.split("\t")
            else: combos.append(dict(zip(hdr, line.split("\t"))))
    combos.sort(key=lambda r: -int(r["calls"]))
    return {"ov": ov, "nargs": nargs, "nonleaf": nonleaf, "cov": cov, "marg": marg, "combos": combos}

if __name__ == "__main__":
    mode = sys.argv[1]
    if mode == "4c":
        for name in sys.argv[2:]:
            p1, p2 = name.split(":")
            r = summarize_4c_tsv(p1, p2 if p2 else None)
            print(f"=== 4C {os.path.basename(p1)} ===")
            print("  summary:", r["summary"])
            print("  keys by U:", r["buckets_keys"], "total_keys=", r["n_keys"], "batch_saved(max_unit=1,U>=2)=", r["batch_saved_unit1_keys"])
            print("  compiles by U:", r["buckets_comp"], "total_comp=", r["n_comp"])
            print("  rejects:", {k: v for k, v in r["rej"].items() if v > 0})
            print(f"  nested_scans={r['nested_scans']} zmm_iters={r['nested_iters']} param_hits={r['nested_phits']} scan_tsc={r['nested_tsc']} ({100.0*r['nested_tsc']/max(1,r['compile_tsc']):.2f}% of compile_tsc={r['compile_tsc']})")
            if r["oneshot_pairs"]:
                Cs = [x[1] for x in r["oneshot_pairs"]]
                E1s = [x[2] for x in r["oneshot_pairs"]]
                ss = [x[3] for x in r["oneshot_pairs"]]
                print(f"  1-shot matched pairs n={len(r['oneshot_pairs'])}: "
                      f"C med={statistics.median(Cs):.0f} mean={statistics.mean(Cs):.0f} sum={sum(Cs)} | "
                      f"E1 med={statistics.median(E1s):.0f} mean={statistics.mean(E1s):.0f} | "
                      f"s med={statistics.median(ss):.0f} mean={statistics.mean(ss):.0f} sum={sum(ss)} | "
                      f"s/C (mean)={sum(ss)/max(1,sum(Cs)):.3f} (med ratio)={statistics.median(ss)/max(1,statistics.median(Cs)):.3f}")
    elif mode == "4d":
        for p in sys.argv[2:]:
            r = summarize_4d_tsv(p)
            ov = r["ov"]
            ft = max(1, ov.get("full_cold_total", 0))
            print(f"=== 4D {os.path.basename(p)} ===")
            print(f"  direct_hot={ov['direct_hot_total']} (fast={ov['direct_hot_fast']}, slow_entered={ov['slow_cold_entered']}: "
                  f"lane1_var={ov['slow_lane1_var_leaf']}, lane2_stfp={ov['slow_lane2_st_fp_leaf']}) | "
                  f"full_cold={ov['full_cold_total']} (slow_dir={ov['full_entry_slow_direct']}, slow_ind={ov['full_entry_slow_indirect']}, post_ind={ov['full_entry_postfix_indirect']}) | "
                  f"scan_slow={ov['scan_args_slow_calls']}")
            print(f"  lane_cov: gp_st={r['cov']['cov_direct_gp_struct_only']} ({100*r['cov']['cov_direct_gp_struct_only']/ft:.1f}%), "
                  f"+sse={r['cov']['cov_direct_gp_struct_plus_sse']} ({100*r['cov']['cov_direct_gp_struct_plus_sse']/ft:.1f}%), "
                  f"+bool={r['cov']['cov_direct_gp_struct_plus_sse_bool']} ({100*r['cov']['cov_direct_gp_struct_plus_sse_bool']/ft:.1f}%), "
                  f"ind={r['cov']['cov_indirect_all']} ({100*r['cov']['cov_indirect_all']/ft:.1f}%), "
                  f"var={r['cov']['cov_variadic_all']} ({100*r['cov']['cov_variadic_all']/ft:.1f}%)")
            print("  top 10 combos:")
            for c in r["combos"][:10]:
                print(f"    {int(c['calls']):6d} ({float(c['pct_full']):5.2f}%, slow_scan={int(c['slow_scan_calls']):5d})  {c['combo_name']}")
