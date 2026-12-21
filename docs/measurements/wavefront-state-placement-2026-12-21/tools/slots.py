#!/usr/bin/env python3
# slots.py TAB TXT BIN FUNCTION [DWARFDUMP_TEXT]: one function's stack slots by executed loads and stores.
import collections
import os
import re
import sys
import numpy as np
sys.path.insert(0, __file__.rsplit("/", 1)[0])
import analyze
tab, txt, binf, fn = sys.argv[1:5]
ins, funcs, texts, header, st, *_ = analyze.load(tab, txt, binf)
n = header[0]
size = os.path.getsize(binf)
x = np.fromfile(binf, dtype="<u8", offset=size - n * 40).reshape(n, 5).astype(np.int64)
names = collections.defaultdict(set)
if len(sys.argv) > 5:
    cur = None
    for line in open(sys.argv[5]):
        m = re.search(r'DW_AT_name\s+\("([^"]+)"\)', line)
        if m:
            cur = m.group(1)
        for d in re.findall(r"DW_OP_breg7 RSP([+-]\d+)", line):
            pending = int(d)
            names[pending].add("?")
            names[pending].discard("?")
            names[pending].add("@")
    # names follow their locations in the dump: a second pass pairs them
    loc = []
    for line in open(sys.argv[5]):
        ds = re.findall(r"DW_OP_breg7 RSP([+-]\d+)", line)
        if ds:
            loc.extend(int(d) for d in ds)
        m = re.search(r'DW_AT_name\s+\("([^"]+)"\)', line)
        if m:
            for d in loc:
                names[d].discard("@")
                names[d].add(m.group(1))
            loc = []
fl = ins["flags"]
cnt = st["count"].astype(np.int64)
slot = collections.defaultdict(lambda: np.zeros(7, dtype=np.int64))
total = 0
for i in range(n):
    if funcs[i] != fn or cnt[i] == 0:
        continue
    total += int(cnt[i])
    if ins["base"][i] != 4 or ins["index"][i] < 16 or not (fl[i] & ((1 << 8) | (1 << 9))):
        continue
    d = int(ins["disp"][i])
    s = slot[d]
    if fl[i] & (1 << 8):
        s[0] += cnt[i]
        s[2:7] += x[i]
    if fl[i] & (1 << 9):
        s[1] += cnt[i]
print("%s: %d instructions; slots addressed off rsp: loads %d stores %d" % (fn, total, sum(int(s[0]) for s in slot.values()), sum(int(s[1]) for s in slot.values())))
print("%8s %9s %9s %9s %9s %9s  %s" % ("rsp+", "loads", "stores", "no call", "across", "other fn", "variables (DWARF, where a location names the slot)"))
for d, s in sorted(slot.items(), key=lambda kv: -int(kv[1][0] + kv[1][1]))[:28]:
    print("%8d %9d %9d %9d %9d %9d  %s" % (d, s[0], s[1], s[3], s[4], s[5], ",".join(sorted(names.get(d, [])))[:60]))
