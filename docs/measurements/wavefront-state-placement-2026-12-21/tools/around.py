#!/usr/bin/env python3
# around.py TAB TXT BIN FUNCTION OPERAND: executed code around a function's hottest use of one operand.
import sys
sys.path.insert(0, __file__.rsplit("/", 1)[0])
import analyze
ins, funcs, texts, header, st, *_ = analyze.load(sys.argv[1], sys.argv[2], sys.argv[3])
fn, operand = sys.argv[4], sys.argv[5]
cnt = st["count"]
idx = [i for i in range(len(ins)) if funcs[i] == fn and (" " + operand in texts[i] or "," + operand in texts[i])]
for i in sorted(idx, key=lambda i: -int(cnt[i]))[:12]:
    print("%8d  %x  %s" % (cnt[i], ins["addr"][i], texts[i]))
i = max(idx, key=lambda i: cnt[i])
print("--- around the hottest")
for j in range(i - 16, i + 12):
    print("%8d  %x  %s" % (cnt[j], ins["addr"][j], texts[j]))
