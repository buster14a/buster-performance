"""Jolt's own generator of random expressions (tests/differential.py) with other seeds, run under the emulator."""
import importlib.util, subprocess, sys, contextlib, io, os
sys.path.insert(0, "port")
import mac_run
spec = importlib.util.spec_from_file_location("differential", "../jolt-src/jolt/tests/differential.py")
d = importlib.util.module_from_spec(spec); spec.loader.exec_module(d)
first, last = int(sys.argv[1]), int(sys.argv[2])
total = bad = refused = 0
for seed in range(first, last):
    text, cases = d.expressions(seed)
    open(f"fuzz/{first}.jt", "w").write(text)
    p = subprocess.run(["bin/jolt", "build", f"fuzz/{first}.jt", "-o", f"fuzz/{first}.mac"], capture_output=True, text=True)
    if p.returncode:
        refused += 1
        print(f"seed {seed}: refused: {p.stderr.splitlines()[0][:150]}")
        continue
    m = mac_run.Mac(f"fuzz/{first}.mac", ["case"])
    out = io.StringIO()
    with contextlib.redirect_stdout(out):
        status = m.run()
    total += len(cases)
    if status:
        bad += 1
        n = int(out.getvalue().split()[-1])
        print(f"seed {seed}: case {n}: {cases[n - 1][0]} {cases[n - 1][1][:160]} should be {cases[n - 1][2]}")
print(f"seeds {first}..{last - 1}: {total} expressions, {bad} programs with a wrong one, {refused} refused")
