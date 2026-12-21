#!/usr/bin/env python3
# Cross-check of the machine-code cost rule on the Wavefront -O0 builds, where IR functions and machine functions
# are one to one (no inlining): the dynamic lower bound summed over functions whose IR split (split_static, strict)
# passes Forge's rule.  usage: join_ir.py AN_DIR STATIC_DIR
import glob
import os
import sys

an, st = sys.argv[1], sys.argv[2]


def verdicts(files):
    v = {}
    for f in files:
        for line in open(f):
            p = line.rstrip("\n").split("\t")
            if p[0] == "CAND":
                v[p[1]] = v.get(p[1], False) or p[-1] == "PASS"
    return v


lua = verdicts(glob.glob(os.path.join(st, "lua_l*_strict.txt")))
sq = verdicts([os.path.join(st, "sqlite3_st_strict.txt"), os.path.join(st, "speedtest1_strict.txt")])
print("benchmark\tlower%\tlower_ir_cand%\tlower_ir_cost8%\tlower_machine_cost8%")
for b in ("speedtest1", "lua_arithmetic", "lua_calls", "lua_closures", "lua_strings", "lua_tables"):
    v = sq if b == "speedtest1" else lua
    total = 0
    lower = cand = passed = mpass = 0.0
    for line in open(os.path.join(an, "wf_O0_%s.txt" % b)):
        p = line.rstrip("\n").split("\t")
        if p[0] == "total_Ir":
            total = int(p[1])
        if p[0] == "row":
            lo = float(p[1])
            lower += lo
            if p[2] in v:
                cand += lo
                if v[p[2]]:
                    passed += lo
            if p[-1] == "PASS":
                mpass += lo
    print("%s\t%.3f\t%.3f\t%.3f\t%.3f" % (b, 100 * lower / total, 100 * cand / total, 100 * passed / total, 100 * mpass / total))
