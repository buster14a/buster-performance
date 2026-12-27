#!/usr/bin/env python3
"""Emit the input with no arguments, or summarize the two probe files."""
from pathlib import Path
from statistics import median
import sys
import re
cases = ["axpy", "clamp", "dot", "dot2", "sum", "mask"]
reps = 240
if len(sys.argv) == 1:
    src = Path("src/loops.c").read_text().split("void FN(axpy)", 1)[1]
    src = "void FN(axpy)" + src + """
void FN(mask)(int* out, const int* a, const int* b, size_t n)
{
    _Foreach (size_t i = 0; i < n; ++i)
    {
        if (a[i] <= 0) continue;
        if (b[i] < 9)
        {
            if (a[i] < 200) out[i] = b[i] * 2;
        }
        else
        {
            out[i] = a[i] + 1;
        }
    }
}
"""
    print("typedef unsigned long size_t; typedef int int32_t; typedef unsigned uint32_t; typedef unsigned char uint8_t;")
    for j in range(reps):
        print(re.sub(r"FN\((\w+)\)", r"\1_" + str(j), src))
else:
    def read(name):
        data = [list(map(int, row.split())) for row in open(name)]
        assert len(data) == reps * len(cases)
        return data
    whole, split = map(read, sys.argv[1:])
    assert all(a[:3] == b[:3] and a[5] == 0 and b[5] >= 5 for a, b in zip(whole, split))
    print("case blocks parts ticks empty order entry edges combined %whole")
    for i, case in enumerate(cases):
        w = whole[i::len(cases)]
        s = split[i::len(cases)]
        z = median(r[3] for r in s)
        total = median(r[4] for r in w) - median(r[3] for r in w)
        sub = [median(r[j] - z * (1 if j == 6 else 2 if j == 7 else r[5] - 3) for r in s) for j in range(6, 9)]
        both = median(sum(r[6:]) - z * r[5] for r in s)
        print(case, *s[0][1:3], total, z, *sub, both, round(both * 100 / total, 2))
