#!/usr/bin/env python3
"""Run a command under perf stat -C <cpus> -j with strict 100.00% running-share check."""
import json, os, subprocess, sys

def main():
    if len(sys.argv) < 5:
        sys.stderr.write("usage: perf_wrap.py CPUS LABEL OUT_JSON CMD [ARGS...]\n")
        return 2
    cpus = sys.argv[1]
    label = sys.argv[2]
    out_json = sys.argv[3]
    cmd = sys.argv[4:]

    events = "cycles:u,cycles:k,instructions:u,minor-faults"
    p_cmd = ["perf", "stat", "-C", cpus, "-j", "-o", out_json, "-e", events, "--"] + cmd
    p = subprocess.run(p_cmd)
    if p.returncode != 0:
        sys.stderr.write(f"perf_wrap: command failed rc={p.returncode}\n")
        return p.returncode

    vals = {}
    pcts = {}
    rts = {}
    with open(out_json, "r") as f:
        for line in f:
            line = line.strip()
            if not line or not line.startswith("{"):
                continue
            obj = json.loads(line)
            ev = obj.get("event")
            if not ev:
                continue
            v_str = obj.get("counter-value", "0")
            try:
                v = float(v_str)
            except ValueError:
                sys.stderr.write(f"perf_wrap: non-numeric counter for {ev}: {v_str}\n")
                return 3
            rt = float(obj.get("event-runtime", 0))
            pct = float(obj.get("pcnt-running", 0))
            vals[ev] = v
            pcts[ev] = pct
            rts[ev] = rt

    required = ["cycles:u", "cycles:k", "instructions:u", "minor-faults"]
    for ev in required:
        if ev not in vals:
            sys.stderr.write(f"perf_wrap: missing event {ev} in {out_json}\n")
            return 4
        if rts[ev] <= 0 or pcts[ev] < 99.99:
            sys.stderr.write(f"perf_wrap: FAILED hygiene on {label} {ev}: runtime={rts[ev]} pcnt={pcts[ev]}\n")
            return 5

    min_pct = min(pcts[ev] for ev in required)
    cu = vals["cycles:u"]
    ck = vals["cycles:k"]
    iu = vals["instructions:u"]
    mf = vals["minor-faults"]
    print(f"PERF\t{label}\tcpus={cpus}\tcycles_u={cu:.0f}\tcycles_k={ck:.0f}\tcycles_tot={cu+ck:.0f}\tinstr_u={iu:.0f}\tminflt={mf:.0f}\trunning_pct={min_pct:.2f}")
    sys.stdout.flush()
    return 0

if __name__ == "__main__":
    sys.exit(main())
