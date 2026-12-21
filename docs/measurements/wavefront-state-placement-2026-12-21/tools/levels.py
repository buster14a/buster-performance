#!/usr/bin/env python3
# levels.py TAB TXT BIN: what the vector and mask registers and the first-level cache hold of the working state.
import sys
import numpy as np
sys.path.insert(0, __file__.rsplit("/", 1)[0])
import analyze
tab, txt, binf = sys.argv[1:4]
ins, funcs, texts, header, st, eng_ld, eng_st, age, age_all = analyze.load(tab, txt, binf)
cnt = st["count"].astype(np.int64)
total = int(cnt.sum())
fl = ins["flags"]
cls = st["cls"].astype(np.int64)
vec = np.array([("mm" in t) for t in texts])
kreg = np.array([("%k" in t) for t in texts])
pure = (fl & (1 << 15)) != 0
load = (fl & (1 << 8)) != 0
store = (fl & (1 << 9)) != 0
bro = np.array([t.startswith(("vpbroadcast", "vbroadcast", "vmovdq", "vmovap", "vmovup", "movdq", "movap", "movup")) for t in texts])
print("instructions", total)
print("vector instructions executed %d (%.1f%%), with a mask register %d" % (int(cnt[vec].sum()), 100.0 * cnt[vec].sum() / total, int(cnt[kreg].sum())))
ro = cls[:, 2]
print("read-only data loads %d: vector constant loads into a register %d, vector operands folded %d, scalar (tables) %d" % (int(ro[load].sum()), int(ro[load & vec & bro].sum()), int(ro[load & vec & ~bro].sum()), int(ro[load & ~vec].sum())))
stk = cls[:, 0]
print("vector registers to the stack %d, from the stack %d; mask registers to the stack %d, from the stack %d" % (int(stk[store & vec & ~kreg].sum()), int(stk[load & vec & ~kreg].sum()), int(stk[store & kreg & ~vec].sum()), int(stk[load & kreg & ~vec].sum())))
# the engine's footprint in 64-byte lines
e = (eng_ld.astype(np.int64) + eng_st.astype(np.int64))
lines = e[: len(e) // 64 * 64].reshape(-1, 64).sum(axis=1)
touched = int((lines > 0).sum())
order = np.sort(lines)[::-1]
cum = np.cumsum(order)
tot = int(cum[-1])
for share in (0.5, 0.9, 0.99):
    print("engine: %d lines carry %.0f%% of its %d accesses" % (int(np.searchsorted(cum, share * tot) + 1), 100 * share, tot))
print("engine lines touched %d of %d (%.0f KiB)" % (touched, len(lines), touched * 64 / 1024))
print("stack depth: %d bytes" % (header[6] - header[7]))
by = {}
for i in np.nonzero(ro * (load & vec & bro))[0]:
    by[funcs[i]] = by.get(funcs[i], 0) + int(ro[i])
print("vector constant loads by function:")
for k, v in sorted(by.items(), key=lambda kv: -kv[1])[:12]:
    print("  %-36s %9d" % (k, v))
