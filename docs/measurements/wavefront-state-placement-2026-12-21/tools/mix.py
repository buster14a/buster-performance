#!/usr/bin/env python3
# mix.py FUNCTION TAB TXT BIN [TAB TXT BIN]: executed instructions of one function by mnemonic and operand kind.
import collections
import sys
sys.path.insert(0, __file__.rsplit("/", 1)[0])
import analyze
fn = sys.argv[1]
res = []
for a in range(2, len(sys.argv), 3):
    ins, funcs, texts, header, st, *_ = analyze.load(sys.argv[a], sys.argv[a + 1], sys.argv[a + 2])
    c = collections.Counter()
    for i in range(len(ins)):
        if funcs[i] == fn and st["count"][i]:
            t = texts[i]
            m = t.split()[0]
            ops = t[len(m):]
            kind = "mem" if "(" in ops else ("imm" if "$" in ops else "reg")
            if "zmm" in ops or "ymm" in ops or "xmm" in ops:
                kind += "-vec"
            if "%k" in ops:
                kind += "-k"
            c[(m, kind)] += int(st["count"][i])
    res.append(c)
keys = set().union(*res)
rows = sorted(keys, key=lambda k: -(abs(res[-1][k] - res[0][k]) if len(res) > 1 else res[0][k]))
for k in rows[:28]:
    print("%-14s %-10s " % k + " ".join("%9d" % r[k] for r in res) + ("  %+d" % (res[-1][k] - res[0][k]) if len(res) > 1 else ""))
print("total " + " ".join("%9d" % sum(r.values()) for r in res))
