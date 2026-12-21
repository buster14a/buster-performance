#!/usr/bin/env python3
import argparse, csv, os, re, statistics, subprocess, sys

# Exactly 6 events -> fits AMD Zen 5's 6 core PMCs with ZERO time-multiplexing (asserted below!).
EVENTS = [
    "cycles:u",
    "instructions:u",
    "branch-misses:u",
    "L1-icache-load-misses:u",
]

def run_one(bin_path, wfir, kernel, iters, only_fn, load_only=False):
    cmd = ["taskset", "-c", "2", "perf", "stat", "-x,", "-e", ",".join(EVENTS), bin_path, "--dump", wfir]
    if load_only:
        cmd.append("--load-only")
    else:
        cmd += ["--kernel", kernel, "--iters", str(iters)]
        if only_fn:
            cmd += ["--only-fn", only_fn]
    p = subprocess.run(cmd, capture_output=True, text=True, check=True)
    wall_ms = 0.0
    if not load_only:
        m = re.search(r"avg=([0-9.]+)ms", p.stdout)
        if not m:
            raise RuntimeError(f"missing avg= in stdout: {p.stdout!r}")
        wall_ms = float(m.group(1))
    vals = {}
    for line in p.stderr.splitlines():
        parts = line.split(",")
        if len(parts) >= 5:
            ev = parts[2].strip()
            v = parts[0].strip()
            pct = parts[4].strip()
            if v.isdigit():
                if pct and float(pct) < 99.9:
                    raise RuntimeError(f"PMU multiplexing detected on {ev}: {pct}% ({line})")
                vals[ev] = int(v)
    return wall_ms, vals

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--wl", required=True)
    ap.add_argument("--wfir", required=True)
    ap.add_argument("--iters", type=int, required=True)
    ap.add_argument("--rounds", type=int, default=5)
    ap.add_argument("--only-fn", default=None)
    ap.add_argument("--arms", default="base,head")
    ap.add_argument("--bdir", required=True)
    ap.add_argument("--pads", default="0,512,1024")
    ap.add_argument("--out-csv", required=True)
    args = ap.parse_args()

    bdir = os.path.expanduser(args.bdir)
    arms = args.arms.split(",")
    pads = [int(x) for x in args.pads.split(",")]

    print("--- START HOST STATE ---")
    subprocess.run("ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8; cat /proc/loadavg", shell=True)

    subprocess.run(["taskset", "-c", "2", f"{bdir}/b2_{arms[0]}_p{pads[0]}", "--dump", args.wfir, "--load-only"], check=True)

    rows = []
    modes = [("load", True), ("match", False), ("all", False)]
    for mode, is_load in modes:
        n_rounds = max(3, args.rounds // 2) if is_load else args.rounds
        for r in range(n_rounds):
            for pi, pad in enumerate(pads):
                rot = (r + pi) % len(arms)
                order = arms[rot:] + arms[:rot]
                for arm in order:
                    binp = f"{bdir}/b2_{arm}_p{pad}"
                    wall_ms, vals = run_one(binp, args.wfir, mode, args.iters, args.only_fn, load_only=is_load)
                    row = {
                        "wl": args.wl, "mode": mode, "round": r, "pad": pad, "arm": arm,
                        "iters": 1 if is_load else args.iters, "wall_ms": wall_ms,
                    }
                    for ev in EVENTS:
                        row[ev] = vals.get(ev, 0)
                    rows.append(row)

    print("--- END HOST STATE ---")
    subprocess.run("ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8; cat /proc/loadavg", shell=True)

    with open(args.out_csv, "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=["wl", "mode", "round", "pad", "arm", "iters", "wall_ms"] + EVENTS)
        w.writeheader()
        w.writerows(rows)

    def agg(arm, mode, key):
        per_pad = []
        for pad in pads:
            xs = [r[key] for r in rows if r["arm"] == arm and r["mode"] == mode and r["pad"] == pad]
            per_pad.append(statistics.median(xs))
        return statistics.median(per_pad), per_pad

    print(f"\n=== 9700X Summary (0% mux): {args.wl} (iters={args.iters}, {len(pads)} pads x {args.rounds} rounds) ===")
    summary = {}
    for arm in arms:
        s = {}
        for mode in ("load", "match", "all"):
            s[mode] = {k: agg(arm, mode, k) for k in ["wall_ms"] + EVENTS}
        s["b2_pure"] = {}
        s["match_pure"] = {}
        s["kra"] = {}
        for k in ["wall_ms"] + EVENTS:
            if k == "wall_ms":
                b2_pp = s["all"][k][1]
                mp_pp = s["match"][k][1]
                kr_pp = [a - m for a, m in zip(s["all"][k][1], s["match"][k][1])]
            else:
                b2_pp = [(a - l) / args.iters for a, l in zip(s["all"][k][1], s["load"][k][1])]
                mp_pp = [(m - l) / args.iters for m, l in zip(s["match"][k][1], s["load"][k][1])]
                kr_pp = [(a - m) / args.iters for a, m in zip(s["all"][k][1], s["match"][k][1])]
            s["b2_pure"][k] = (statistics.median(b2_pp), b2_pp)
            s["match_pure"][k] = (statistics.median(mp_pp), mp_pp)
            s["kra"][k] = (statistics.median(kr_pp), kr_pp)
        summary[arm] = s

    for stage_label, skey in [("ALL B2 (pure/iter)", "b2_pure"), ("MATCH (live+match/iter)", "match_pure"), ("K-RA (all - match/iter)", "kra")]:
        print(f"\n-- {stage_label} --")
        base_s = summary[arms[0]][skey]
        for arm in arms:
            st = summary[arm][skey]
            w_m, w_pp = st["wall_ms"]
            c_m, c_pp = st["cycles:u"]
            i_m, _ = st["instructions:u"]
            bm_m, _ = st["branch-misses:u"]
            l1i_m, _ = st["L1-icache-load-misses:u"]
            oc_m = 0
            dec_m = 0
            bw_m = base_s["wall_ms"][0]
            bc_m = base_s["cycles:u"][0]
            bl1i_m = base_s["L1-icache-load-misses:u"][0]
            dw = (w_m / bw_m - 1.0) * 100.0 if bw_m else 0.0
            dc = (c_m / bc_m - 1.0) * 100.0 if bc_m else 0.0
            dl1i = (l1i_m / bl1i_m - 1.0) * 100.0 if bl1i_m else 0.0
            ipc = i_m / c_m if c_m else 0.0
            oc_pct = 100.0 * oc_m / (oc_m + dec_m) if (oc_m + dec_m) > 0 else 0.0
            dp_c = [(a / b - 1.0) * 100.0 for a, b in zip(c_pp, base_s["cycles:u"][1])]
            dp_w = [(a / b - 1.0) * 100.0 for a, b in zip(w_pp, base_s["wall_ms"][1])]
            print(f"  {arm:7s}: wall={w_m:7.3f}ms ({dw:+6.2f}%)  cyc={c_m/1e6:7.3f}M ({dc:+6.2f}%)  "
                  f"insn={i_m/1e6:7.3f}M  IPC={ipc:.2f}  bmiss={bm_m/1e3:6.1f}K  "
                  f"L1I={l1i_m/1e3:6.1f}K ({dl1i:+6.1f}%)  OC={oc_pct:4.1f}%  "
                  f"pads_cyc=[{dp_c[0]:+.2f}%, {dp_c[1]:+.2f}%, {dp_c[2]:+.2f}%] "
                  f"pads_wall=[{dp_w[0]:+.2f}%, {dp_w[1]:+.2f}%, {dp_w[2]:+.2f}%]")

if __name__ == "__main__":
    main()
