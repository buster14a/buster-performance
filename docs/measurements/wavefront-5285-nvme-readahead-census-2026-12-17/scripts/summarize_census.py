#!/usr/bin/env python3
"""Aggregate and strictly validate all #5285 NVMe readahead census measurements."""
import glob
import json
import os
import re
import statistics
import sys


def parse_kv(line):
    d = {}
    for tok in line.strip().split()[1:]:
        if "=" in tok:
            k, v = tok.split("=", 1)
            d[k] = v
    return d


def parse_perf_json(path):
    events = {}
    rows = 0
    bad_share = []
    with open(path) as fp:
        for line in fp:
            line = line.strip()
            if not line or not line.startswith("{"):
                continue
            obj = json.loads(line)
            ev = obj.get("event")
            if not ev:
                continue
            rows += 1
            pcnt = obj.get("pcnt-running")
            if pcnt is None or abs(float(pcnt) - 100.0) > 1e-6:
                bad_share.append((ev, pcnt))
            val_s = obj.get("counter-value", "0")
            val = float(val_s) if val_s not in ("<not counted>", "<not supported>") else -1.0
            events[ev] = val
    return events, rows, bad_share


def quantiles(vals):
    s = sorted(vals)
    n = len(s)
    med = statistics.median(s)
    mean = statistics.fmean(s)
    p25 = s[n // 4]
    p75 = s[(3 * n) // 4]
    return med, mean, p25, p75, s[0], s[-1]


def main():
    base = sys.argv[1]
    out_dir = sys.argv[2]
    os.makedirs(out_dir, exist_ok=True)
    raw_runs = os.path.join(base, "raw", "runs")
    raw_perf = os.path.join(base, "raw", "perf")

    records = []
    total_perf_files = 0
    total_perf_rows = 0
    bad_perf_rows = 0
    cold_checks = 0
    cold_zero_ok = 0
    warm_checks = 0
    warm_full_ok = 0
    sha_checks = 0
    sha_ok = 0

    for path in sorted(glob.glob(os.path.join(raw_runs, "*.txt"))):
        bn = os.path.basename(path)
        m = re.match(r"^([^_]+)__(.+)__rep(\d+)\.txt$", bn)
        if not m:
            continue
        corpus, variant, rep = m.group(1), m.group(2), int(m.group(3))
        evict_kv = None
        warm_kv = None
        run_kv = None
        sha_kv = None
        with open(path) as fp:
            for line in fp:
                if line.startswith("EVICT_VERIFY "):
                    evict_kv = parse_kv(line)
                elif line.startswith("WARM_VERIFY "):
                    warm_kv = parse_kv(line)
                elif line.startswith("RUN_RESULT "):
                    run_kv = parse_kv(line)
                elif line.startswith("SHA256_VERIFY "):
                    sha_kv = parse_kv(line)

        assert run_kv is not None, f"Missing RUN_RESULT in {path}"
        assert int(run_kv["rc"]) == 0, f"Non-zero rc in {path}: {run_kv}"
        assert sha_kv is not None and sha_kv.get("ok") == "1", f"SHA256 failed in {path}"
        sha_checks += 1
        sha_ok += 1

        if variant.startswith("cold_"):
            assert evict_kv is not None, f"Missing EVICT_VERIFY in {path}"
            cold_checks += 1
            if int(evict_kv["resident"]) == 0 and evict_kv["status"] == "OK":
                cold_zero_ok += 1
            else:
                raise AssertionError(f"Cold rep not zero resident in {path}: {evict_kv}")
        else:
            assert warm_kv is not None, f"Missing WARM_VERIFY in {path}"
            warm_checks += 1
            if warm_kv["status"] == "OK" and warm_kv["resident"] == warm_kv["pages"]:
                warm_full_ok += 1
            else:
                raise AssertionError(f"Warm rep not 100% resident in {path}: {warm_kv}")

        pjson = os.path.join(raw_perf, f"{corpus}__{variant}__rep{rep}.json")
        events, nrows, bad = parse_perf_json(pjson)
        total_perf_files += 1
        total_perf_rows += nrows
        bad_perf_rows += len(bad)
        if bad:
            raise AssertionError(f"Non-100% perf running share in {pjson}: {bad}")

        rec = {
            "corpus": corpus,
            "variant": variant,
            "rep": rep,
            "wall_ms": float(run_kv["wall_ms"]),
            "compile_ms": float(run_kv["compile_ms"]),
            "prefetch_ms": float(run_kv["prefetch_ms"]),
            "parse_ms": float(run_kv["parse_ms"]),
            "gate_us": float(run_kv["gate_us"]),
            "user_ms": float(run_kv["user_ms"]),
            "sys_ms": float(run_kv["sys_ms"]),
            "iowait_ms": float(run_kv["iowait_ms"]),
            "child_user_ms": float(run_kv["child_user_ms"]),
            "child_sys_ms": float(run_kv["child_sys_ms"]),
            "child_iowait_ms": float(run_kv["child_iowait_ms"]),
            "ru_majflt": int(run_kv["majflt"]),
            "ru_minflt": int(run_kv["minflt"]),
            "ru_inblock": int(run_kv["inblock"]),
            "ru_nvcsw": int(run_kv["nvcsw"]),
            "ok_files": int(run_kv["ok_files"]),
            "err_files": int(run_kv["err_files"]),
            "eagain_open": int(run_kv["eagain_open"]),
            "eagain_read": int(run_kv["eagain_read"]),
            "cycles_u": events.get("cycles:u", 0.0),
            "cycles_k": events.get("cycles:k", 0.0),
            "perf_majflt": events.get("major-faults", 0.0),
            "perf_minflt": events.get("minor-faults", 0.0),
            "evict_files": int(evict_kv["files"]) if evict_kv else int(warm_kv["files"]),
            "evict_pages": int(evict_kv["pages"]) if evict_kv else int(warm_kv["pages"]),
            "evict_resident": int(evict_kv["resident"]) if evict_kv else int(warm_kv["resident"]),
        }
        records.append(rec)

    # Write per-rep raw TSV
    rep_tsv = os.path.join(out_dir, "all_reps.tsv")
    cols = list(records[0].keys()) if records else []
    with open(rep_tsv, "w") as fp:
        fp.write("\t".join(cols) + "\n")
        for r in records:
            fp.write("\t".join(str(r[c]) for c in cols) + "\n")

    # Group by (corpus, variant)
    groups = {}
    for r in records:
        groups.setdefault((r["corpus"], r["variant"]), []).append(r)

    order = [
        "warm_stock", "cold_stock",
        "cold_stock_b", "cold_serial_ra", "cold_serial_fadv",
        "cold_thr1_cpu2_ra", "cold_thr1_cpu3_ra", "cold_thr1_cpu3_fadv",
        "cold_thr4_ra", "cold_thr4_fadv",
        "warm_gate_ctrl", "warm_gate_1", "warm_gate_4",
    ]

    summary_rows = []
    for corpus in ("raddbg", "musl"):
        for var in order:
            rs = groups.get((corpus, var))
            if not rs:
                continue
            w_med, w_mean, w_p25, w_p75, w_min, w_max = quantiles([x["wall_ms"] for x in rs])
            c_med = statistics.median([x["compile_ms"] for x in rs])
            pf_med = statistics.median([x["prefetch_ms"] for x in rs])
            pa_med = statistics.median([x["parse_ms"] for x in rs])
            gu_med = statistics.median([x["gate_us"] for x in rs])
            u_med = statistics.median([x["user_ms"] for x in rs])
            s_med = statistics.median([x["sys_ms"] for x in rs])
            io_med = statistics.median([x["iowait_ms"] for x in rs])
            cu_med = statistics.median([x["child_user_ms"] for x in rs])
            cs_med = statistics.median([x["child_sys_ms"] for x in rs])
            cio_med = statistics.median([x["child_iowait_ms"] for x in rs])
            cyu_med = statistics.median([x["cycles_u"] for x in rs]) / 1e6
            cyk_med = statistics.median([x["cycles_k"] for x in rs]) / 1e6
            maj_med = statistics.median([x["perf_majflt"] for x in rs])
            min_med = statistics.median([x["perf_minflt"] for x in rs])
            inb_med = statistics.median([x["ru_inblock"] for x in rs])
            nvc_med = statistics.median([x["ru_nvcsw"] for x in rs])
            okf_med = statistics.median([x["ok_files"] for x in rs])
            errf_sum = sum(x["err_files"] for x in rs)
            summary_rows.append({
                "corpus": corpus, "variant": var, "n": len(rs),
                "wall_med_ms": f"{w_med:.3f}", "wall_iqr_ms": f"{w_p25:.3f}-{w_p75:.3f}",
                "wall_mean_ms": f"{w_mean:.3f}", "wall_min_ms": f"{w_min:.3f}", "wall_max_ms": f"{w_max:.3f}",
                "compile_med_ms": f"{c_med:.3f}", "prefetch_med_ms": f"{pf_med:.3f}", "parse_med_ms": f"{pa_med:.3f}",
                "gate_med_us": f"{gu_med:.2f}",
                "user_med_ms": f"{u_med:.3f}", "sys_med_ms": f"{s_med:.3f}", "iowait_med_ms": f"{io_med:.3f}",
                "child_user_ms": f"{cu_med:.3f}", "child_sys_ms": f"{cs_med:.3f}", "child_iowait_ms": f"{cio_med:.3f}",
                "cycles_u_M": f"{cyu_med:.3f}", "cycles_k_M": f"{cyk_med:.3f}",
                "majflt_med": f"{maj_med:.1f}", "minflt_med": f"{min_med:.1f}",
                "inblock_med": f"{inb_med:.0f}", "nvcsw_med": f"{nvc_med:.0f}",
                "ok_files_med": f"{okf_med:.0f}", "err_files_sum": errf_sum,
            })

    sum_tsv = os.path.join(out_dir, "summary_all.tsv")
    scols = list(summary_rows[0].keys()) if summary_rows else []
    with open(sum_tsv, "w") as fp:
        fp.write("\t".join(scols) + "\n")
        for r in summary_rows:
            fp.write("\t".join(str(r[c]) for c in scols) + "\n")

    print(f"VALIDATION: perf_files={total_perf_files} perf_rows={total_perf_rows} bad_share={bad_perf_rows} "
          f"cold_zero={cold_zero_ok}/{cold_checks} warm_full={warm_full_ok}/{warm_checks} sha256_ok={sha_ok}/{sha_checks}")
    print("\n--- SUMMARY TABLE ---")
    hdr = f"{'corpus':7s} {'variant':20s} {'n':>2s} {'wall_ms':>8s} {'IQR':>15s} {'user':>7s} {'sys':>7s} {'iowait':>7s} {'c_iow':>7s} {'cyc_uM':>8s} {'cyc_kM':>7s} {'maj':>5s} {'min':>6s} {'inblk':>7s} {'pf_ms':>7s}"
    print(hdr)
    for r in summary_rows:
        print(f"{r['corpus']:7s} {r['variant']:20s} {r['n']:2d} {r['wall_med_ms']:>8s} {r['wall_iqr_ms']:>15s} "
              f"{r['user_med_ms']:>7s} {r['sys_med_ms']:>7s} {r['iowait_med_ms']:>7s} {r['child_iowait_ms']:>7s} "
              f"{r['cycles_u_M']:>8s} {r['cycles_k_M']:>7s} {r['majflt_med']:>5s} {r['minflt_med']:>6s} "
              f"{r['inblock_med']:>7s} {r['prefetch_med_ms']:>7s}")


if __name__ == "__main__":
    main()
