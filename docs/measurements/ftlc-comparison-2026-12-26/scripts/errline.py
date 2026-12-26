# errline.py: finds the line of an error that buster-wf-cc reports without one, by compiling prefixes of the file (bisection over
# its line ends). Units: buster's tests/wavefront/diag/errors.txt, each between valid lines. The reference is clang's first error.
import os, re, subprocess, sys, random, time
from concurrent.futures import ThreadPoolExecutor
S = "/tmp/claude-0/s/848372609276/scratchpad"; CC = [S + "/buster-build/buster-wf-cc", "-w", "-c"]
W = "/dev/shm/errline"; os.makedirs(W, exist_ok=True)
runs = 0
def compile_text(name, text):
    global runs
    runs += 1
    p = f"{W}/{name}.c"; open(p, "w", errors="surrogateescape").write(text)
    r = subprocess.run(CC + [p, "-o", f"{W}/{name}.o"], capture_output=True, timeout=30)
    if r.returncode == 0: return None
    m = r.stderr.decode(errors="replace").strip().split("\n")[0]
    m = m.split("): ", 1)[-1]
    return re.sub(r"^line \d+: ", "", m)
def find(name, text, want):
    ends = [m.end() for m in re.finditer("\n", text)]
    lo, hi = 0, len(ends)          # lines 1..lo don't show it, 1..hi do
    while hi - lo > 1:
        mid = (lo + hi) // 2
        if compile_text(name, text[:ends[mid - 1]]) == want: hi = mid
        else: lo = mid
    return hi
def one(unit):
    name, src = unit
    r = random.Random(name); a, b = r.randint(3, 40), r.randint(3, 40)
    text = "".join(f"static int before_{i}(int x) {{ return x + {i}; }} int use_{i}(int x) {{ return before_{i}(x); }}\n" for i in range(a)) + src + "".join(f"int behind_{i}(int x) {{ return x * {i}; }}\n" for i in range(b))
    p = f"{W}/{name}.ref.c"; open(p, "w", errors="surrogateescape").write(text)
    c = subprocess.run(["clang", "-std=c17", "-w", "-ferror-limit=0", "-fsyntax-only", p], capture_output=True)
    ref = [int(x) for x in re.findall(r"\.ref\.c:(\d+):\d+: (?:fatal )?error", c.stderr.decode(errors="replace"))]
    want = compile_text(name, text)
    if want is None: return name, "accepted", None, ref, "", a
    if not ref: return name, "no clang error", None, ref, want, a
    return name, "found", find(name, text, want), ref, want, a
if __name__ == "__main__":
    units = []
    for line in open("/home/user/buster/tests/wavefront/diag/errors.txt", encoding="utf-8", errors="surrogateescape"):
        if line.startswith("#") or line.count("|") < 3: continue
        n, msg, known, u = line.rstrip("\n").split("|", 3); units.append((n, u.replace("\\n", "\n") + "\n"))
    if len(sys.argv) > 1: units = [u for u in units if u[0] in sys.argv[1:]]
    t = time.time()
    with ThreadPoolExecutor(4) as ex: res = list(ex.map(one, units))
    kinds = {}
    for n, k, l, ref, want, a in res:
        if k == "found": k = "same line as clang's first error" if l == ref[0] else "line of another clang error" if l in ref else "another line"
        kinds.setdefault(k, []).append((n, l, ref, want, a))
    for k, v in kinds.items(): print(f"{len(v):4d} {k}")
    print(f"{runs} compiles, {time.time() - t:.1f} s")
    for k in ("another line", "line of another clang error"):
        for n, l, ref, want, a in kinds.get(k, [])[:40]: print(f"  {k}: {n}: found {l - a}, clang {[x - a for x in ref[:3]]} ({want[:70]})")
