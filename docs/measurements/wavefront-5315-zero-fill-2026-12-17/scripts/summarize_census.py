#!/usr/bin/env python3
"""Summarize Phase A.2 zero-fill slot-size & initializer-form census across all targets."""
import collections, pathlib, sys

res_dir = pathlib.Path(sys.argv[1])
targets = [
    "sqlite3", "sqlite3_default", "shell", "raddbg", "radbin", "lnk",
    "lua33", "musl1336", "resources", "campaign",
]
buckets = [
    ("<=16", 0, 16),
    ("24-32", 17, 32),
    ("40-64", 33, 64),
    ("72-128", 65, 128),
    ("136-192", 129, 192),
    ("200-256", 193, 256),
    ("264-512", 257, 512),
    ("520-1024", 513, 1024),
    ("1032-4096", 1025, 4096),
    (">4096", 4097, 1 << 30),
]

print(f"{'Target':<16} {'Total':>6} {'Decl':>6} {'Clit':>6} {'MaxZsz':>8} {'TotQwords':>10} {'TotTextB':>10} | " +
      " ".join(f"{b[0]:>9}" for b in buckets))
print("-" * 175)

all_rows = []
for t in targets:
    p = res_dir / f"{t}.tsv"
    if not p.exists():
        continue
    rows = []
    for line in p.read_text().splitlines():
        if not line.strip():
            continue
        site, zsz, rsz, form = line.split("\t")
        rows.append((site, int(zsz), int(rsz), form))
    if t != "sqlite3_default":
        all_rows.extend((t, *r) for r in rows)
    decl_n = sum(1 for r in rows if r[0] == "decl")
    clit_n = sum(1 for r in rows if r[0] == "clit")
    max_z = max((r[1] for r in rows), default=0)
    tot_qw = sum(r[1] // 8 for r in rows)
    tot_tb = sum(3 + 7 * (r[1] // 8) for r in rows)
    bc = [sum(1 for r in rows if lo <= r[1] <= hi) for _, lo, hi in buckets]
    print(f"{t:<16} {len(rows):>6} {decl_n:>6} {clit_n:>6} {max_z:>8} {tot_qw:>10} {tot_tb:>10} | " +
          " ".join(f"{c:>9}" for c in bc))

print("\n=== Initializer form breakdown (shared with #5275) ===")
print(f"{'Target':<16} {'Total':>6} {'zero({0})':>10} {'empty({})':>10} {'str':>8} {'desig':>8} {'other':>8}")
for t in targets:
    p = res_dir / f"{t}.tsv"
    if not p.exists():
        continue
    fc = collections.Counter()
    n = 0
    for line in p.read_text().splitlines():
        if not line.strip():
            continue
        _, _, _, form = line.split("\t")
        fc[form] += 1
        n += 1
    print(f"{t:<16} {n:>6} {fc['zero']:>10} {fc['empty']:>10} {fc['str']:>8} {fc['desig']:>8} {fc['other']:>8}")

print("\n=== Threshold impact (text bytes saved & runs replaced per threshold T bytes) ===")
for thresh in [64, 128, 192, 256, 512, 1024]:
    print(f"\n--- Threshold >= {thresh} bytes ({thresh // 8} qwords) ---")
    for t in targets:
        p = res_dir / f"{t}.tsv"
        if not p.exists():
            continue
        rows = [line.split("\t") for line in p.read_text().splitlines() if line.strip()]
        hits = [int(r[1]) for r in rows if int(r[1]) >= thresh]
        clit_hits = sum(1 for r in rows if r[0] == "clit" and int(r[1]) >= thresh)
        # Old bytes: 3 (xor) + 7 * (zsz/8); New bytes: 20 (lea 7 + mov ecx 7 + xor 3 + rep stosq 3)
        saved = sum((3 + 7 * (z // 8)) - 20 for z in hits)
        mops_saved = sum((1 + (z // 8)) - 4 for z in hits)
        if hits or t in ("sqlite3", "sqlite3_default", "raddbg", "radbin", "lnk", "resources", "campaign"):
            print(f"  {t:<16}: hits={len(hits):>4} (clit={clit_hits:>3}), max={max(hits, default=0):>6} B, text_saved={saved:>7} B, mops_saved={mops_saved:>6}")
