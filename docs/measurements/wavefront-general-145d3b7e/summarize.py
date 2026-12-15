#!/usr/bin/env python3
"""Verify the interleaved pairs in raw/ and print the summary as Markdown."""
from pathlib import Path
import re
from statistics import median

root = Path(__file__).resolve().parent / "raw"
inputs = {
    "expr8": "Integer expressions in groups of eight",
    "expr1": "Unique expressions with hash collisions",
    "expr0": "Mixed bindings and collisions",
    "hex": "Hex bytes",
    "assets": "RAD fonts and icons",
    "tables": "Mixed tables",
    "comments_ifdef": "Comments and inactive code",
    "sqlite": "SQLite amalgamation",
    "shell": "SQLite shell",
    "dense_arith": "Dense arithmetic",
    "macros_heavy": "Macro expansion",
    "fp_struct_abi": "FP and struct ABI",
    "rad": "RAD raddbg_main",
    "lua": "Lua batch (33)",
    "musl": "musl batch (1,336)",
}
print("| Input | Rounds per pad | Base ms | New ms | Base GB/s | New GB/s | Paired time change | Range across pads |")
print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
for name, title in inputs.items():
    text = (root / f"{name}.final.txt").read_text()
    n = int(re.search(r"--reps (\d+)", text)[1])
    byte_arg = re.search(r"--bytes (\d+)", text)
    if byte_arg:
        size = int(byte_arg[1])
    elif "--bytes" in text:
        env = (root / "envcmd.final.txt").read_text()
        fname = "shell.c" if name == "shell" else f"syn_{name}.c"
        if name.startswith("expr"):
            fname = name + ".c"
        size = int(re.search(r"^ *(\d+) .*/" + re.escape(fname) + r"$", env, re.M)[1])
    else:
        size = 0

    groups = []
    for line in text.splitlines():
        if line.startswith("sample "):
            cols = dict(s.split("=", 1) for s in line.split()[1:])
            rnd, slot = int(cols["round"]), int(cols["slot"])
            if rnd == 0 and slot == 0:
                groups.append([{}, {}])
            idx = ["base", "final"].index(cols["label"])
            assert idx == (rnd + slot) % 2 and rnd == len(groups[-1][idx])
            groups[-1][idx][rnd] = int(cols["wall_ns"])

    assert len(groups) == 3
    for a, b in groups:
        assert len(a) == len(b) == n
    base = median(median(a.values()) for a, b in groups)
    head = median(median(b.values()) for a, b in groups)
    paired = [median(b[i] / a[i] for i in a) for a, b in groups]
    reported = [float(t) for t in re.findall(r"per-round ratio to base: median ([0-9.]+)", text)]
    assert len(reported) == 3 and all(abs(x-y) < 0.00006 for x,y in zip(paired,reported))

    def rate(ns):
        return f"{size/ns:.3f}" if size else "—"

    def delta(r):
        return f"{100 * (r - 1):+.2f}%"

    print(f"| {title} | {n} | {base/1e6:.3f} | {head/1e6:.3f} | {rate(base)} | {rate(head)} | "
          f"{delta(median(paired))} | {delta(min(paired))} to {delta(max(paired))} |")
