#!/usr/bin/env python3
# fuzz.py CXX SEED UNITS [families per unit]: random macro families, buster-cxx --tokens against clang -E and gcc -E.
import resource, random, re, subprocess, sys, os, tempfile, concurrent.futures as cf
CXX = sys.argv[1]; SEED = int(sys.argv[2]); UNITS = int(sys.argv[3]); FAM = int(sys.argv[4]) if len(sys.argv) > 4 else 60
MODE = os.environ.get("FZ_MODE", "all")   # all | nounbal (no unbalanced parentheses in object bodies)
STR = os.environ.get("FZ_STR") is not None
SUF = ["a", "b", "c", "1", "2"]
class Fam:
    def __init__(s, k, r):
        s.k = k; s.r = r; s.p = f"M{k}_"; s.lines = []
        s.funcs = {}   # name -> (kinds, variadic)
        s.gen()
    def plain(s):
        return s.r.choice(["1", "2", "3", "x", "y", "+", "-", s.p + "v", s.p + "w"])
    def tgt_body(s, i):
        r = s.r
        o = [",", "( 1 , 2 )", "( 3 )", "( 3 , 4 )", "", "v 1", "5", "6 , 7", "x", s.p + "N_" + r.choice(SUF), s.p + "Q_" + r.choice(SUF), "- 1"]
        if MODE != "nounbal": o += ["1 ) (", "1 ) , ( 2", ")", "("]
        for f in s.funcs: o += [f, f]
        for f, (kinds, va) in s.funcs.items():
            o.append(f + " ( " + " , ".join(s.arg(kinds[j], [], 0) for j in range(len(kinds))) + (" , 8" if va else "") + " )")
        return r.choice(o)
    def arg(s, kind, params, depth):
        r = s.r
        ps = [f"p{i}" for i, kd in enumerate(params) if kd == kind]
        if kind == "P":
            if ps and r.random() < 0.75: return r.choice(ps)
            return r.choice(SUF) if r.random() < 0.93 else ""
        return s.seq(params, r.choice([0, 1, 1, 1, 1, 2]), depth, False)
    def paste(s, params):
        r = s.r
        ps = [f"p{i}" for i, kd in enumerate(params) if kd == "P"]
        x = r.choice(ps) if ps and r.random() < 0.9 else r.choice(SUF)
        pre = s.p + r.choice(["N_", "Q_"])
        k = r.random()
        if k < 0.8: return f"{pre} ## {x}"
        if k < 0.9: return f"{pre} ## {x} ## {r.choice(SUF + ps)}"
        return f"{s.p}N ## _ ## {x}"
    def item(s, params, depth, top):
        r = s.r; k = r.random()
        gs = [f"p{i}" for i, kd in enumerate(params) if kd == "G"]
        ps = [f"p{i}" for i, kd in enumerate(params) if kd == "P"]
        if gs and STR and r.random() < 0.08: return "# " + r.choice(gs)
        if gs and k < 0.28: return r.choice(gs)
        if params and k < 0.50: return s.paste(params)
        if s.funcs and k < 0.78 and depth < 2:
            f = r.choice(list(s.funcs)); kinds, va = s.funcs[f]
            a = [s.arg(kd, params, depth + 1) for kd in kinds]
            if va:
                for _ in range(r.randrange(3)): a.append(s.arg("G", params, depth + 1))
            return f"{f} ( " + " , ".join(a) + " )" if r.random() < 0.95 else f
        if k < 0.84: return s.p + r.choice(["N_", "Q_"]) + r.choice(SUF)
        if k < 0.88 and ps: return r.choice(ps)
        if k < 0.93 and depth < 3: return "( " + s.seq(params, r.choice([1, 2]), depth + 1, True) + " )"
        return s.plain()
    def seq(s, params, n, depth, commas):
        out = []
        for i in range(n):
            if i and commas and s.r.random() < 0.3: out.append(",")
            out.append(s.item(params, depth, False))
        return " ".join(out)
    def gen(s):
        r = s.r
        L = s.lines
        nf = r.randrange(2, 5)
        order = []
        for i in range(nf):
            kinds = [r.choice("PGG") for _ in range(r.choice([1, 1, 2, 2, 3]))]
            va = r.random() < 0.2
            name = f"{s.p}F{i}"
            style = r.random()
            body = None
            if style < 0.12:
                kinds = ["G", "G"]; va = False; body = "p0 ## p1" if r.random() < 0.4 else "p0 p1"
            elif style < 0.2:
                kinds = ["G", "G"]; va = True; body = "p1"
            elif os.environ.get("FZ_WARM") and style < 0.5 and s.funcs:  # hands its arguments on to the one before
                f0 = list(s.funcs)[-1]; kinds, va = s.funcs[f0]; body = f"{f0} ( " + " , ".join([f"p{j}" for j in range(len(kinds))] + (["__VA_ARGS__"] if va else [])) + " )"
            elif style < 0.25 and s.funcs:
                kinds = ["G"]; va = False; body = f"{r.choice(list(s.funcs))} p0"
            else:
                body = s.seq(kinds, r.choice([1, 1, 1, 2, 2, 3]), 0, True)
                if va: body += r.choice([" __VA_ARGS__", " ( __VA_ARGS__ )", ""])
            ps = [f"p{j}" for j in range(len(kinds))] + (["..."] if va else [])
            order.append(f"#define {name}( " + " , ".join(ps) + f" ) {body}".rstrip())
            if style < 0.12 and "##" in body: s.funcs[name] = (["G", "G"], False)
            else: s.funcs[name] = (kinds, va)
        tg = []
        for pre in ("N_", "Q_"):
            for x in SUF:
                if r.random() < 0.6:
                    if r.random() < 0.8 or not s.funcs:
                        tg.append(f"#define {s.p}{pre}{x} {s.tgt_body(0)}")
                    else:
                        tg.append(f"#define {s.p}{pre}{x}( p0 , p1 ) {s.seq(['G', 'G'], 2, 1, True)}")
        if r.random() < 0.5: L += order + tg
        else: L += tg + order
        uses = r.choice([1, 2, 3])
        fn = list(s.funcs)
        n = 0
        if os.environ.get("FZ_WARM"):  # each macro once, the first ones first: later plans take over the plans that are there
            for f in fn:
                kinds, va = s.funcs[f]
                a = [s.arg(kd, [], 1) for kd in kinds] + ([s.arg("G", [], 1)] if va else [])
                L.append(f"T_{s.k}_{n}_B {f} ( " + " , ".join(a) + f" ) T_{s.k}_{n}_E"); n += 1
        for u in range(uses):
            f = r.choice(fn[-2:])
            for rep in range(r.choice([1, 1, 2])):
                kinds, va = s.funcs[f]
                a = [s.arg(kd, [], 1) for kd in kinds] + ([s.arg("G", [], 1)] if va else [])
                L.append(f"T_{s.k}_{n}_B {f} ( " + " , ".join(a) + f" ) T_{s.k}_{n}_E"); n += 1
            if r.random() < 0.4:
                nm = s.p + r.choice(["N_", "Q_"]) + r.choice(SUF)
                L.append(f"#undef {nm}")
                if r.random() < 0.7: L.append(f"#define {nm} {s.tgt_body(0)}")
        s.nuse = n
TOK = re.compile(r'"(?:\\.|[^"\\])*"|[A-Za-z_]\w*|\.?\d[\w.]*|\S')
def sections(text):
    toks = TOK.findall(text); d = {}; cur = None; buf = []
    for t in toks:
        m = re.fullmatch(r"T_(\d+)_(\d+)_([BE])", t)
        if m:
            key = (int(m[1]), int(m[2]))
            if m[3] == "B": cur = key; buf = []
            else:
                if cur == key: d[key] = buf
                cur = None
        elif cur is not None: buf.append(t)
    return d
def limit():
    resource.setrlimit(resource.RLIMIT_AS, (1 << 30, 1 << 30)); resource.setrlimit(resource.RLIMIT_CPU, (4, 4))
def ref(cc, path):
    p = subprocess.run([cc, "-std=gnu++17", "-w", "-E", "-P", "-x", "c++", path], capture_output=True, text=True, preexec_fn=limit)
    bad = {int(m[1]) for m in re.finditer(r":(\d+):\d+: (?:fatal )?error:", p.stderr)}
    # gcc names the definition's line and the call's in "note: in expansion": every line it names counts when it failed
    if p.returncode: bad |= {int(m[1]) for m in re.finditer(r":(\d+):\d+:", p.stderr)}
    return p.returncode, sections(p.stdout), bad
def ours(path):
    p = subprocess.run([CXX, "-std=gnu++17", "--text", "--tokens", path], capture_output=True, text=True)
    out = []
    for l in p.stdout.splitlines():
        w = l.split(" ")
        out.append(l.split(" ", 1)[1].replace("\\\\", "\\") if w[0] == "string" else w[1])
    return p.returncode, sections(" ".join(out)), p.stderr
def balanced(ts):
    d = 0
    for t in ts:
        d += (t == "(") - (t == ")")
        if d < 0: return False
    return d == 0
def write(fams, path):
    lines = []; owner = {}
    for f in fams:
        for l in f.lines:
            lines.append(l); owner[len(lines)] = f.k
    open(path, "w").write("\n".join(lines) + "\n")
    return owner
def unit(u):
    r = random.Random(SEED * 1000003 + u)
    fams = [Fam(k, r) for k in range(FAM)]
    d = tempfile.mkdtemp(); path = d + "/u.cpp"; res = []; n = 0
    try:
        for cc in ("clang", "gcc", "clang", "gcc"):
            for _ in range(6):
                owner = write(fams, path); rc, sec, bad = ref(cc, path)
                drop = {owner[b] for b in bad if b in owner}
                for f in fams:
                    if any((f.k, i) not in sec or len(sec[f.k, i]) > 400 or not balanced(sec[f.k, i]) for i in range(f.nuse)): drop.add(f.k)
                if not drop: break
                fams = [f for f in fams if f.k not in drop]
            if cc == "clang": cs = sec
            else: gs = sec
            if rc: return ("ref", u, 0, [])
        fams = [f for f in fams if all(cs.get((f.k, i)) == gs.get((f.k, i)) for i in range(f.nuse))]
        # A result with a token that isn't valid as C++ text (a pp-number such as 1x) is refused by us only.
        fams = [f for f in fams if all(re.fullmatch(r'\d+|[A-Za-z_]\w*|\D|".*"', t) for i in range(f.nuse) for t in cs[f.k, i])]
        write(fams, path); rc, sec, err = ours(path); n = sum(f.nuse for f in fams)
        if rc or any(sec.get((f.k, i)) != cs[f.k, i] for f in fams for i in range(f.nuse)):
            for f in fams:
                write([f], path); rc, sec, err = ours(path)
                for i in range(f.nuse):
                    if rc or sec.get((f.k, i)) != cs[f.k, i]:
                        res.append((u, f.k, i, "\n".join(f.lines), " ".join(cs[f.k, i]), "REFUSED " + err.strip().split("\n")[0] if rc else " ".join(sec.get((f.k, i), ["?"])))); break
            if not res: res.append((u, -1, 0, "only together", "", err))
    finally:
        subprocess.run(["rm", "-rf", d])
    return ("ok", u, n, res)
def main():
    tot = 0; bad = []; skipped = 0
    with cf.ThreadPoolExecutor(4) as ex:
        for st, u, n, res in ex.map(unit, range(UNITS)):
            tot += n; bad += res; skipped += st != "ok"
    print(f"{tot} expansions compared in {UNITS} units ({skipped} skipped), {len(bad)} families wrong")
    out = os.environ.get("FZ_OUT")
    if out:
        with open(out, "w") as f:
            for u, k, i, t, c, o in sorted(bad, key=lambda b: len(b[3])): f.write(f"== unit {u} family {k} use {i}\n{t}\nREF  {c}\nOURS {o}\n\n")
main()
