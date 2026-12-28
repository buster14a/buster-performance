import os, re, statistics, subprocess, sys

SCRATCH = "/home/antigravity/.gemini/jetski/brain/v1/default/jetski_remote_agents_3p_devbox/c2d51598-36cf-4589-a857-2c78d9682791/scratch"
CC = "/home/antigravity/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang"
BASE = os.path.join(SCRATCH, "enc_replay_base")
HEAD = os.path.join(SCRATCH, "enc_replay_head")
OUT = os.path.join(SCRATCH, "authoritative_part1.txt")

lines = []
def log(s=""):
    print(s, flush=True)
    lines.append(s)

# 1. Exact 1-pass dynamic instruction / memory census via bb_prof.py (--cold --no-verify = strictly 1 pass!)
log("=== PART 1A: Exact 1-Pass Dynamic Instruction & Memory Census (bb_prof.py --cold --no-verify) ===")
for stream in ["sqlite3.wfej", "shell.wfej", "lua32.wfej"]:
    spath = os.path.join(SCRATCH, stream)
    log(f"\n--- Stream: {stream} ---")
    for label, binp, sp in [("BASE@1c4e6c05", BASE, BASE + ".s"), ("HEAD@c4a704e4", HEAD, HEAD + ".s")]:
        r = subprocess.run([
            "python3", os.path.join(SCRATCH, "bb_prof.py"),
            sp, CC, f"{label}:{stream}", spath, "--mode", "func-reuse", "--cold", "--no-verify"
        ], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=True)
        for ln in r.stdout.splitlines():
            log("  " + ln)

# 2. Pinned stream replay modes (interleaved Base vs Head, CPU 0, --verify ON)
log("\n=== PART 1B: Pinned Stream Replay Modes (Base@1c4e6c05 vs Head@c4a704e4, CPU 0, --verify ON) ===")
rx = re.compile(r"([0-9.]+) ns/op \| tsc_med=([0-9.]+) M \(([0-9.]+) tsc/op, min=([0-9.]+)\) \| verify=(\w+)")
def run_replay(binp, spath, mode, iters, cold=False):
    cmd = [binp, spath, "--mode", mode, "--cpu", "0"]
    if cold:
        cmd.append("--cold")
    else:
        cmd += ["--iters", str(iters)]
    r = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=True)
    m = rx.search(r.stdout)
    assert m, f"Could not parse: {r.stdout}"
    assert m.group(5) == "PASS", f"Verify failed: {r.stdout}"
    return float(m.group(3)), float(m.group(4)), float(m.group(1)), float(m.group(2))

for stream in ["sqlite3.wfej", "shell.wfej", "lua32.wfej", "lvm.wfej"]:
    spath = os.path.join(SCRATCH, stream)
    log(f"\n--- Stream: {stream} ---")
    for mode, rounds, iters, cold in [
        ("func-reuse", 15, 11, False),
        ("func-init", 11, 7, False),
        ("func-arena-sim", 11, 7, False),
        ("func-reuse", 15, 1, True),
        ("func-arena-sim", 11, 1, True),
    ]:
        b_meds, b_mins, h_meds, h_mins = [], [], [], []
        for rd in range(rounds):
            order = [("B", BASE), ("H", HEAD)] if rd % 2 == 0 else [("H", HEAD), ("B", BASE)]
            for tag, bp in order:
                med, mn, ns, mtsc = run_replay(bp, spath, mode, iters, cold=cold)
                if tag == "B":
                    b_meds.append(med); b_mins.append(mn)
                else:
                    h_meds.append(med); h_mins.append(mn)
        bm = statistics.median(b_meds); bmn = min(b_mins)
        hm = statistics.median(h_meds); hmn = min(h_mins)
        pct = (hm - bm) / bm * 100.0
        pct_mn = (hmn - bmn) / bmn * 100.0
        label = f"{mode}{'+cold' if cold else ''}"
        log(f"  {label:<22s} | Base med={bm:6.2f} (min={bmn:5.2f}) | Head med={hm:6.2f} (min={hmn:5.2f}) | delta med={pct:+6.2f}% min={pct_mn:+6.2f}% [verify=PASS]")

with open(OUT, "w") as f:
    f.write("\n".join(lines) + "\n")
print(f"\nSaved to {OUT}")
