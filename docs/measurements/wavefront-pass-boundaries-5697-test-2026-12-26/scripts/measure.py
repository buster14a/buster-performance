"""One interleaved comparison on CPU 2. First five repeats follow B2 §3.
Repeat in the opposite order for sensitivity, with no arm selection."""
import csv
import os
from pathlib import Path
import re
import subprocess

events = ["cycles:u", "instructions:u", "branches:u", "branch-misses:u", "r02aa:u", "r01aa:u"]
pairs = [("stock", "load"), ("stock", "live"), ("stock", "match"), ("stock", "all"),
         ("control", "load"), ("stage", "load"), ("control", "all"), ("stage", "all")]
pads = [0, 512, 1024]


def run(arm, mode, pad, group):
    exe = "bin/" + ("stock" if arm == "stock" else "timed") + str(pad)
    cmd = ["perf", "stat", "--no-big-num", "-x,", "-e", ",".join(group),
           "--", exe, "--dump", "bin/sqlite3.wfir"]
    cmd += ["--load-only"] if mode == "load" else ["--kernel", mode, "--iters", "10"]
    p = subprocess.run(cmd, env=dict(os.environ, WF_ORDER=str(int(arm == "stage"))),
                       capture_output=True, text=True)
    if p.returncode:
        raise RuntimeError((cmd, p.stdout, p.stderr))
    vals = {}
    pct = []
    for line in p.stderr.splitlines():
        fields = line.split(",")
        if len(fields) >= 5 and fields[2] in events:
            vals[fields[2]] = int(fields[0])
            pct.append(float(fields[4]))
    if set(vals) != set(group) or min(pct) < 99.9:
        raise ValueError(p.stderr)
    ms, sink = "", ""
    if mode != "load":
        ms, sink = re.search(r"avg=([0-9.]+)ms sink=(\d+)", p.stdout).groups()
        # The sink includes every physical mop in the file header. The
        # verifier's block walk counts fewer than that for this input.
        assert int(sink) == (268460 + (242817 + 17253 if mode == "all" else 0)) * 10
    return [vals[e] for e in group] + [min(pct), ms, sink]


assert os.sched_getaffinity(0) == {2}
assert Path("/sys/devices/system/cpu/cpu2/cpufreq/scaling_governor").read_text().strip() == "performance"
assert int(Path("/sys/devices/system/cpu/cpu10/online").read_text()) == 0
with open("out/pmu.csv", "w") as f:
    writer = csv.writer(f, lineterminator="\n")
    writer.writerow(["block", "rep", "pad", "arm", "mode", *events[:4], "running_pct", "ms", "sink",
                     *events[4:], "oc_running_pct", "oc_ms", "oc_sink"])
    for block in (1, 2):
        for rep in range(5):
            order = pads[rep % 3:] + pads[:rep % 3]
            if block == 2:
                order.reverse()
            for pad in order:
                sequence = pairs if (block + rep) % 2 else pairs[::-1]
                # The host multiplexed a six-event group. Keep each group in
                # its own processes with the same arm order in both passes.
                core = {(arm, mode): run(arm, mode, pad, events[:4]) for arm, mode in sequence}
                for arm, mode in sequence:
                    oc = run(arm, mode, pad, events[4:])
                    writer.writerow([block, rep, pad, arm, mode, *core[arm, mode], *oc])
            f.flush()
            print("completed", block, rep, flush=True)
