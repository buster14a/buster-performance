#!/usr/bin/env python3
# byfile.py TAB TXT BIN FN_FILE.tsv: the census by source file (the stages' owners).
import collections
import os
import sys
import numpy as np
sys.path.insert(0, __file__.rsplit("/", 1)[0])
import analyze
tab, txt, binf, fnfile = sys.argv[1:5]
ins, funcs, texts, header, st, eng_ld, eng_st, age, age_all = analyze.load(tab, txt, binf)
file_of = dict(line.rstrip("\n").split("\t") for line in open(fnfile))
n = header[0]
size = os.path.getsize(binf)
have_x = (size - 64 - n * st.dtype.itemsize - 2 * 4 * header[2] - 2 * 288 - 128) == n * 40
x = np.fromfile(binf, dtype="<u8", offset=size - n * 40).reshape(n, 5).astype(np.int64) if have_x else np.zeros((n, 5), dtype=np.int64)
fl = ins["flags"]
cnt = st["count"].astype(np.int64)
cls = st["cls"].astype(np.int64)
load = (fl & ((1 << 8) | (1 << 5) | (1 << 2))) != 0
store = (fl & ((1 << 9) | (1 << 4) | (1 << 1))) != 0
rows = collections.defaultdict(lambda: np.zeros(12, dtype=np.int64))
mis = st["mis"].astype(np.int64)
for i in np.nonzero(cnt)[0]:
    f = file_of.get(funcs[i], "??")
    if not f.startswith(("c_wavefront", "wf_", "host")):
        f = "libc and start"
    r = rows[f]
    r[0] += cnt[i]
    if load[i]:
        r[1] += cls[i, 0]
        r[3] += cls[i, 1]
    if store[i]:
        r[2] += cls[i, 0]
        r[4] += cls[i, 1]
    if fl[i] & (1 << 4):
        r[5] += cnt[i]
    if fl[i] & (1 << 1):
        r[6] += cnt[i]
    r[7:12] += x[i]
    r[6] += 0
print("%-24s %10s %9s %9s %8s %8s %8s %7s | %8s %8s %8s %8s" % ("file", "insns", "stack ld", "stack st", "eng ld", "eng st", "pushes", "calls", "pops", "no call", "across", "other fn"))
tot = np.zeros(12, dtype=np.int64)
for f, r in sorted(rows.items(), key=lambda kv: -int(kv[1][0])):
    tot += r
    print("%-24s %10d %9d %9d %8d %8d %8d %7d | %8d %8d %8d %8d" % (f, r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9], r[10]))
print("%-24s %10d %9d %9d %8d %8d %8d %7d | %8d %8d %8d %8d" % ("all", tot[0], tot[1], tot[2], tot[3], tot[4], tot[5], tot[6], tot[7], tot[8], tot[9], tot[10]))
