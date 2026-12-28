#!/usr/bin/env python3
# cfuzz.py CC SEED UNITS [families]: fuzz.py's random macro families as C, with `#`, __COUNTER__ and every result as a string. Each unit is
# four files that define the same macros and use them in other orders. CC compiles them one by one and in one process, whose caches keep the
# parsed macros and plans from file to file. The two must give the same objects, and the strings must be clang's where gcc has them too.
import sys, os, re, random, subprocess, tempfile, concurrent.futures as cf
args = sys.argv
os.environ["FZ_STR"] = "1"
src = open(os.path.dirname(os.path.abspath(__file__)) + "/fuzz.py").read().replace("\nmain()\n", "\n")
sys.argv = ["fuzz.py", "none", "1", "1"]; exec(src)
CC = os.path.abspath(args[1]); SEED = int(args[2]); UNITS = int(args[3]); FAM = int(args[4]) if len(args) > 4 else 30
GENERAL = os.environ.get("FZ_GENERAL")  # the same driver without any plan: a family that is wrong there too isn't a plan's fault
class CFam(Fam):
    # Everything that is left is a string or a comma, so that the results are C and the calls stand where plans run, not in an argument of `#`.
    def plain(s):
        return s.r.choice(['"x"', '"y"', '"1"'] + ([] if os.environ.get("FZ_NOCOUNT") else ["Z_S ( __COUNTER__ )"] * 2))
    def tgt_body(s, i):
        r = s.r
        o = [",", '( "1" , "2" )', '( "3" )', '( "3" , "4" )', "", '"v" "1"', '"5"', '"6" , "7"', s.p + "N_" + r.choice(SUF), s.p + "Q_" + r.choice(SUF), '"1" ) ( "2"', '"1" ) , ( "2"', ")", "("]
        for f in s.funcs: o += [f, f]
        for f, (kinds, va) in s.funcs.items():
            o.append(f + " ( " + " , ".join(s.arg(kinds[j], [], 0) for j in range(len(kinds))) + (' , "8"' if va else "") + " )")
        return r.choice(o)
    def paste(s, params):
        r = s.r
        if r.random() < 0.06:
            # around 32 operands
            ps = [f"p{i}" for i, kd in enumerate(params) if kd == "P"] or ["a"]; n = r.randrange(29, 36); x = [r.choice(ps) for _ in range(r.choice([1, 2]))]
            return f"{s.p}L_ ## " + " ## ".join(x[i % len(x)] for i in range(n - 1))
        return Fam.paste(s, params)
    def item(s, params, depth, top):
        r = s.r; k = r.random()
        gs = [f"p{i}" for i, kd in enumerate(params) if kd == "G"]
        if params and r.random() < 0.06: return "# p" + str(r.randrange(len(params)))
        if gs and k < 0.28: return r.choice(gs)
        if params and k < 0.55: return s.paste(params)
        if s.funcs and k < 0.85 and depth < 3:
            f = r.choice(list(s.funcs)); kinds, va = s.funcs[f]
            a = [s.arg(kd, params, depth + 1) for kd in kinds]
            if va:
                for _ in range(r.randrange(3)): a.append(s.arg("G", params, depth + 1))
            return f"{f} ( " + " , ".join(a) + " )"
        if k < 0.9: return s.p + r.choice(["N_", "Q_"]) + r.choice(SUF)
        return s.plain()
    def gen(s):
        Fam.gen(s)
        have = {l.split()[1].split("(")[0] for l in s.lines if l.startswith("#define")}; extra = []
        for pre in ("N_", "Q_"):
            for x in SUF:
                if s.p + pre + x not in have and s.r.random() < 0.85: extra.append(f"#define {s.p}{pre}{x} " + s.r.choice(['"d"', "", '"e" "f"']))
        for n in range(28, 35):
            for x in "abc12":
                if s.r.random() < 0.8: extra.append(f"#define {s.p}L_{x * n} \"L{n}\"")
        s.lines = extra + s.lines
HEAD = "#define Z_S(x) Z_S_(x)\n#define Z_S_(x) #x\n#define Z_ROW 160\n"
USE = re.compile(r"T_(\d+)_(\d+)_B (.*) T_\d+_\d+_E")
def text(fams):
    out = HEAD.count("\n"); lines = [HEAD.rstrip("\n")]; owner = {}
    for f in fams:
        for l in f.lines:
            m = USE.fullmatch(l); l = f'const char s_{m[1]}_{m[2]}[][Z_ROW] __attribute__((section("strs"))) = {{ "#{m[1]}_{m[2]}", {m[3]} }};' if m else l
            lines.append(l); out += 1; owner[out] = f.k
        lines.append(f'const char c_{f.k}[][Z_ROW] __attribute__((section("strs"))) = {{ "#{f.k}_counter", Z_S(__COUNTER__) }};'); out += 1; owner[out] = f.k
    return "\n".join(lines) + "\n", owner
def limit(): resource.setrlimit(resource.RLIMIT_AS, (2 << 30, 2 << 30)); resource.setrlimit(resource.RLIMIT_CPU, (10, 10))
def strings(obj):
    raw = obj + ".strs"; subprocess.run(["objcopy", "--dump-section", "strs=" + raw, obj, "/dev/null"], check=True, stderr=subprocess.DEVNULL)
    d = {}; raw = open(raw, "rb").read() if os.path.exists(raw) else b""; cur = None
    for at in range(0, len(raw), 160):
        row = raw[at:at + 160].split(b"\0")[0].decode()
        if row.startswith("#"): cur = row[1:]; d[cur] = []
        elif cur is not None: d[cur].append(row)
    return {k: " | ".join(v) for k, v in d.items()}
def run(cc, path, obj): return subprocess.run([cc, "-w", "-std=gnu17", "-c", path, "-o", obj], capture_output=True, text=True, preexec_fn=limit)
HITS = {}
def norm(s): return s
def unit(u):
    r = random.Random(SEED * 1000003 + u); fams = [CFam(k, r) for k in range(FAM)]; d = tempfile.mkdtemp(dir="/dev/shm"); bad = []; n = space = old = 0
    try:
        p = d + "/x.c"
        for rnd in range(12):
            drop = set(); refs = []
            for cc in ("clang", "gcc"):
                t, owner = text(fams); open(p, "w").write(t); q = run(cc, p, d + "/x.o")
                if q.returncode:
                    drop |= {owner[int(m[1])] for m in re.finditer(r"x\.c:(\d+):\d+:", q.stderr) if int(m[1]) in owner}
                    if not drop: return u, 0, old, [("reference failed", q.stderr[:300])]
                    break
                refs.append(strings(d + "/x.o"))
            if not drop: break
            fams = [f for f in fams if f.k not in drop]
        else: return u, 0, old, []
        same = {k for k in refs[0] if norm(refs[0][k]) == norm(refs[1].get(k, "?"))}
        files = []
        orders = [fams, fams[::-1], r.sample(fams, len(fams)), fams]
        # The first file has no macro whose parentheses don't match, if there are such families.
        whole = [f for f in fams if not any(l.count("(") != l.count(")") or re.search(r"\) \(( 2)?$|^#define \S+ [)(]$", l) for l in f.lines)]
        orders[0] = whole or fams
        want = []
        for j, o in enumerate(orders):
            t, _ = text(o); f = f"{d}/f{j}.c"; files.append(f); h = [HEAD.rstrip("\n")]; c = ['#include "h.h"']
            for fam in fams: h += [l for l in fam.lines[:next(i for i, l in enumerate(fam.lines) if USE.fullmatch(l))]]
            defs = set(h)
            for l in t.split("\n"): c.append(l) if l not in defs and l + "\n" not in HEAD else None
            open(d + "/h.h", "w").write("\n".join(h) + "\n"); open(f, "w").write("\n".join(c) + "\n")
            q = run("clang", f, f + ".ref.o"); want.append(strings(f + ".ref.o") if q.returncode == 0 else None)
            q = run(CC, f, f + ".one.o")
            if q.returncode:
                # one family at a time
                for fam in o:
                    open(d + "/y.c", "w").write(text([fam])[0]); q2 = run(CC, d + "/y.c", d + "/y.o")
                    if q2.returncode: bad.append(("REFUSED " + q2.stderr.strip()[:150], text([fam])[0]))
                return u, n, old, bad
            got = strings(f + ".one.o"); general = f + ".gen.o"
            if GENERAL: run(GENERAL, f, general)
            for k in want[-1]:
                if k in same or "COUNTER" in text(o)[0]:
                    n += 1
                    if k not in same: continue
                    if norm(got.get(k, "?")) != norm(want[-1][k]) and GENERAL and strings(general).get(k) == got.get(k): old += 1
                    elif norm(got.get(k, "?")) != norm(want[-1][k]):
                        if j == 0 or True: bad.append((f"file {j} {k}: want {want[-1][k]!r} got {got.get(k)!r}", "\n".join(l for l in next(x for x in fams if x.k == int(k.split("_")[0])).lines if "L_" not in l or "##" in l)))
                    elif got[k] != want[-1][k]: space += 1
        q = subprocess.run([CC, "-w", "-std=gnu17", "-c"] + files, cwd=d, capture_output=True, text=True, preexec_fn=limit)
        for l in q.stderr.splitlines():
            if l.startswith("BATCHHIT"): HITS[u] = [int(x, 16) for x in l.split()[1:]]
        if q.returncode: bad.append(("BATCH refused " + q.stderr[:200], ""))
        else:
            for j, f in enumerate(files):
                if open(f"{d}/f{j}.o", "rb").read() != open(f + ".one.o", "rb").read():
                    a = strings(f"{d}/f{j}.o"); b = strings(f + ".one.o"); bad.append((f"BATCH file {j} differs: " + "; ".join(f"{k}: one {b[k]!r} batch {a.get(k)!r}" for k in b if a.get(k) != b[k])[:600], ""))
    finally: subprocess.run(["rm", "-rf", d])
    return u, n, old, bad
if __name__ == "__main__":
    tot = sp = 0; allbad = []
    with cf.ThreadPoolExecutor(4) as ex:
        for u, n, s, b in ex.map(unit, range(UNITS)): tot += n; sp += s; allbad += [(u,) + x for x in b]
    batch = [b for b in allbad if b[1].startswith("BATCH")]
    keys = {(b[0], b[2]) for b in allbad if not b[1].startswith("BATCH")}
    print(f"{tot} strings in {UNITS} units, {sp} wrong without plans too, {len(keys)} families wrong, {len(batch)} batch differences")
    if HITS: print("plans taken from the batch cache, with a marked paste, with hidden names:", [sum(h[i] for h in HITS.values()) for i in range(3)])
    if os.environ.get("FZ_OUT"):
        with open(os.environ["FZ_OUT"], "w") as o:
            for b in sorted(allbad, key=lambda b: len(b[2])): o.write(f"== unit {b[0]}: {b[1]}\n{b[2]}\n\n")
