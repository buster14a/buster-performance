#!/usr/bin/env python3
# reduce.py CXX FILE.txt [max]: shrinks each failing family of fuzz.py's FZ_OUT report
import sys, re, subprocess, os, tempfile
sys.argv_saved = sys.argv; CXX = sys.argv[1]; F = sys.argv[2]; MAX = int(sys.argv[3]) if len(sys.argv) > 3 else 10
src = open(os.path.dirname(os.path.abspath(__file__)) + "/fuzz.py").read().replace("\nmain()\n", "\n")
g = {"__file__": "fuzz.py"}; sys.argv = ["fuzz.py", CXX, "1", "1"]; exec(src, g)
def bad(lines, path):
    open(path, "w").write("\n".join(lines) + "\n")
    rc, sec, b = g["ref"]("clang", path)
    if rc: return False
    if not sec or any(not g["balanced"](v) or len(v) > 300 for v in sec.values()): return False
    rc2, o, err = g["ours"](path)
    if rc2 == 0 and o == sec: return False
    n = sum(1 for l in lines if l.startswith("T_"))
    if len(sec) != n: return False
    if any(not re.fullmatch(r'\d+|[A-Za-z_]\w*|\D|".*"', t) for v in sec.values() for t in v): return False
    rc, sg, b = g["ref"]("gcc", path)
    return rc == 0 and sg == sec
d = tempfile.mkdtemp(); path = d + "/r.cpp"
import concurrent.futures as cf
def shrink(lines, path):
    changed = True
    while changed:
        changed = False
        i = 0
        while i < len(lines):
            t = lines[:i] + lines[i+1:]
            if any(l.startswith("T_") for l in t) and bad(t, path): lines = t; changed = True
            else: i += 1
        for i in range(len(lines)):
            w = lines[i].split(" "); lo = 1 if lines[i].startswith("T_") else 2
            for n in (8, 4, 3, 2, 1):
                j = lo
                while j + n <= len(w):
                    t = w[:j] + w[j+n:]
                    c = lines[:i] + [" ".join(t)] + lines[i+1:]
                    if bad(c, path): w = t; lines = c; changed = True
                    else: j += 1
    return lines
blocks = open(F).read().split("\n\n"); seen = 0
def one(k_b):
    k, b = k_b; p = f"{d}/r{k}.cpp"
    ls = [l for l in b.split("\n") if l.startswith("#") or l.startswith("T_")]
    if not ls or not bad(ls, p): return None
    ls = shrink(ls, p); open(p, "w").write("\n".join(ls) + "\n")
    _, s, _ = g["ref"]("clang", p); rc, o, e = g["ours"](p)
    return "\n".join(ls) + "\nREF  " + " | ".join(" ".join(v) for v in s.values()) + "\nOURS " + (" | ".join(" ".join(v) for v in o.values()) if rc == 0 else "REFUSED " + e.strip()) + "\n"
with cf.ThreadPoolExecutor(4) as ex:
    for r in ex.map(one, list(enumerate(blocks))[:MAX]):
        if r: print(r, flush=True)
