#!/usr/bin/env python3
# creduce.py CC REPORT [max]: shrinks the families of cfuzz.py's report that are wrong alone, line by line and then token by token
__file__ = "./cfuzz.py"
import sys; argz = sys.argv; sys.argv = ["cfuzz.py", "none", "1", "1"]
exec(open("cfuzz.py").read().split("if __name__")[0])
CC1 = os.path.abspath(argz[1]); MAX = int(argz[3]) if len(argz) > 3 else 10
class F: k = 0
d = tempfile.mkdtemp(dir="/dev/shm")
def res(cc, lines):
    f = F(); f.lines = lines; open(d + "/r.c", "w").write(text([f])[0]); q = run(cc, d + "/r.c", d + "/r.o")
    return None if q.returncode else strings(d + "/r.o")
def bad(lines):
    a = res("clang", lines)
    if not a or res("gcc", lines) != a: return False
    return res(CC1, lines) != a
seen = set(); n = 0
def shrink(ls):
    ch = True
    while ch:
        ch = False; i = 0
        while i < len(ls):
            t = ls[:i] + ls[i + 1:]
            if bad(t): ls = t; ch = True
            else: i += 1
        for i in range(len(ls)):
            w = ls[i].split(" "); lo = 2 if w[0] == "#define" else 1; j = lo
            while j < len(w):
                for m in (8, 4, 3, 2, 1):
                    if j + m <= len(w):
                        t = ls[:i] + [" ".join(w[:j] + w[j + m:])] + ls[i + 1:]
                        if bad(t): w = w[:j] + w[j + m:]; ls = t; ch = True; break
                else: j += 1
    return ls
blocks = [b.split("\n", 1) for b in open(argz[2]).read().split("\n== ")]
fams = {}
for h, b in blocks:
    ls = [l for l in b.strip().split("\n") if l.strip()]
    if len(ls) > 1: fams.setdefault("\n".join(ls), h)
for t, h in sorted(fams.items(), key=lambda x: len(x[0])):
    ls = t.split("\n")
    if not bad(ls): continue
    ls = shrink(ls); key = re.sub(r"M\d+_", "", "\n".join(ls))
    if key in seen: continue
    seen.add(key); n += 1
    print(h[:60]); print("\n".join(ls)); print(" clang", res("clang", ls)); print(" ours ", res(CC1, ls)); print(flush=True)
    if n >= MAX: break
