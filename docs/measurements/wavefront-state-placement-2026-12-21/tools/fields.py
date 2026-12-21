#!/usr/bin/env python3
# fields.py TAB TXT BIN LAYOUT [ENG_BASE_HEX]: loads and stores of the engine's fields, and which functions make them.
import collections
import re
import sys
import numpy as np
sys.path.insert(0, __file__.rsplit("/", 1)[0])
import analyze
tab, txt, binf, layout = sys.argv[1:5]
base = int(sys.argv[5], 16) if len(sys.argv) > 5 else 0x5dfe00
ins, funcs, texts, header, st, eng_ld, eng_st, age, age_all = analyze.load(tab, txt, binf)
fields = []
for line in open(layout):
    m = re.match(r"/\*\s+(\d+)\s+\|\s+(\d+) \*/    (\S.*);$", line)
    if m:
        fields.append((int(m.group(1)), int(m.group(2)), m.group(3)))
fields.sort()
cnt = st["count"]
total = int(cnt.sum())
ld = eng_ld.astype(np.int64)
sd = eng_st.astype(np.int64)
rows = []
for (off, size, decl) in fields:
    rows.append((int(ld[off:off + size].sum()), int(sd[off:off + size].sum()), off, size, decl))
scalars = [r for r in rows if r[3] <= 8]
arrays = [r for r in rows if r[3] > 8]
print("instructions %d; engine loads %d stores %d; in fields of 8 bytes or less: loads %d stores %d" % (total, int(ld.sum()), int(sd.sum()), sum(r[0] for r in scalars), sum(r[1] for r in scalars)))
print("%-44s %7s %9s %9s %8s" % ("scalar field", "offset", "loads", "stores", "per 1000 insns"))
for r in sorted(scalars, key=lambda r: -(r[0] + r[1]))[:32]:
    print("%-44s %7d %9d %9d %8.2f" % (r[4][:44], r[2], r[0], r[1], 1000.0 * (r[0] + r[1]) / total))
print("%-44s %7s %9s %9s" % ("array or struct", "offset", "loads", "stores"))
for r in sorted(arrays, key=lambda r: -(r[0] + r[1]))[:12]:
    print("%-44s %7d %9d %9d" % (r[4][:44], r[2], r[0], r[1]))
# per function and scalar field, for operands with a fixed address
starts = [f[0] for f in fields]
import bisect
pair = collections.Counter()
fl = ins["flags"]
for i in np.nonzero(st["cls"][:, 1])[0]:
    if st["ea_varies"][i]:
        continue
    off = int(st["ea_first"][i]) - base
    if off < 0:
        continue
    j = bisect.bisect_right(starts, off) - 1
    if j < 0 or fields[j][1] > 8:
        continue
    kind = "store" if (fl[i] & (1 << 9)) and not (fl[i] & (1 << 8)) else ("load" if not (fl[i] & (1 << 9)) else "update")
    pair[(funcs[i], fields[j][2].split()[-1].lstrip("*"), kind)] += int(st["cls"][i, 1])
print("largest (function, field) pairs:")
for (k, v) in pair.most_common(30):
    print("  %-34s %-22s %-6s %9d" % (k[0], k[1], k[2], v))
