#!/usr/bin/env python3
# prov.py TAB TXT BIN: where the values that stack loads read came from, overall and by function.
import collections
import os
import sys
import numpy as np
sys.path.insert(0, __file__.rsplit("/", 1)[0])
import analyze
tab, txt, binf = sys.argv[1:4]
ins, funcs, texts, header, st, eng_ld, eng_st, age, age_all = analyze.load(tab, txt, binf)
n = header[0]
size = os.path.getsize(binf)
x = np.fromfile(binf, dtype="<u8", offset=size - n * 5 * 8).reshape(n, 5)
names = ["pop of a push (save and restore)", "same function, no call since", "same function, across a call", "another function stored it", "unknown"]
total = x.sum(axis=0)
fl = ins["flags"]
cnt = st["count"]
print("instructions %d; stack loads classified %d" % (int(cnt.sum()), int(total.sum())))
for k in range(5):
    print("  %-36s %10d  %5.1f%% of stack loads  %5.2f%% of instructions" % (names[k], total[k], 100.0 * total[k] / total.sum(), 100.0 * total[k] / cnt.sum()))
pure = (fl & (1 << 15)) != 0
for k in (1, 2, 3):
    print("  %-36s of which pure moves (reloads) %d, folded into another instruction %d" % (names[k], int(x[pure, k].sum()), int(x[~pure, k].sum())))
by = collections.defaultdict(lambda: np.zeros(6, dtype=np.int64))
for i in np.nonzero(x.sum(axis=1))[0]:
    by[funcs[i]][:5] += x[i].astype(np.int64)
for i in np.nonzero(cnt)[0]:
    by[funcs[i]][5] += int(cnt[i])
rows = sorted(by.items(), key=lambda kv: -int(kv[1][2]))
print("%-36s %9s %9s %9s %9s %9s" % ("function", "insns", "pop", "no call", "across", "other fn"))
for name, v in rows[:26]:
    print("%-36s %9d %9d %9d %9d %9d" % (name, v[5], v[0], v[1], v[2], v[3]))
