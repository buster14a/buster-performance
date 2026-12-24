# gen.py SEED LEVEL(3|4) OUT: two files of functions that pass vectors by value and call each other, and a main
import random, sys
seed, level, out = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
r = random.Random(seed)
VT = ["V32", "V32f"] + (["V64", "V64f"] if level == 4 else [])
ST = ["int", "long", "double", "float", "char", "S"]  # S: a struct of one vector
head = "typedef int V32 __attribute__((vector_size(32)));\ntypedef float V32f __attribute__((vector_size(32)));\ntypedef int V16 __attribute__((vector_size(16)));\n"
if level == 4: head += "typedef int V64 __attribute__((vector_size(64)));\ntypedef float V64f __attribute__((vector_size(64)));\n"
head += "typedef struct { V32 v; } S;\nint printf(const char*, ...);\nvoid* memcpy(void*, const void*, unsigned long);\nvoid* memset(void*, int, unsigned long);\nextern long sink[64];\n"
head += "static inline __attribute__((unused)) V32 mix32(V32 a, long k) { V32 r = a; for (int i = 0; i < 8; i++) r[i] = r[i] * 3 + (int)k + i; return r; }\n"
types = VT + ST
fns = []
def const(t):
    if t == "S": return "(S){ %s }" % const("V32")
    if t in ("V32", "V64"):
        n = 8 if t == "V32" else 16
        return "(%s){ %s }" % (t, ", ".join(str(r.randrange(-1000, 1000)) for _ in range(n)))
    if t in ("V32f", "V64f"):
        n = 8 if t == "V32f" else 16
        return "(%s){ %s }" % (t, ", ".join("%d.5f" % r.randrange(-99, 99) for _ in range(n)))
    return str(r.randrange(-100, 100)) + (".25" if t in ("double", "float") else "")
def same(t, vs): return [v for v, vt in vs if vt == t]
def expr(t, vs):
    c = same(t, vs)
    if not c or r.random() < 0.15: return const(t)
    a = r.choice(c)
    if t == "S": return a
    b = r.choice(c)
    if t in ("V32", "V64", "int", "long", "char"):
        o = r.choice("+-^&")
        if t in ("int", "long", "char"): return "(%s)((unsigned long)%s %s (unsigned long)%s)" % (t, a, o, b)
        u = t + "u"
        return "(%s)((%s)%s %s (%s)%s)" % (t, u, a, o, u, b)
    return "(%s %s %s)" % (a, r.choice("+-"), b)
head += "typedef unsigned V32u __attribute__((vector_size(32)));\n" + ("typedef unsigned V64u __attribute__((vector_size(64)));\n" if level == 4 else "")
protos = []
nf = 14
for k in range(nf):
    ret = r.choice(types + VT)
    params = [(f"p{i}", r.choice(types + VT)) for i in range(r.choice([0, 1, 2, 3, 5, 8, 11]))]
    protos.append("%s f%d(%s);\n" % (ret, k, ", ".join(t for _, t in params) or "void"))
    vs = list(params); body = []; n = 0
    def new(t, e):
        global n
        v = f"v{n}"; n += 1
        body.append(f"    {t} {v} = {e};\n"); vs.append((v, t)); return v
    for _ in range(r.randrange(2, 5)): t = r.choice(types); new(t, expr(t, vs))
    if r.random() < 0.3: body.append("    long len = (sink[%d] & 63) + 1;\n    char* room = __builtin_alloca(len);\n    memset(room, 7, len);\n    sink[1] += room[len - 1];\n" % r.randrange(64))
    for _ in range(r.randrange(2, 7)):
        w = r.random()
        if w < 0.5 and k:
            c = r.randrange(k); fr, fp = fns[c]
            call = "f%d(%s)" % (c, ", ".join(expr(t, vs) for _, t in fp))
            new(fr, call)
        elif w < 0.7:
            t = r.choice(types); a = same(t, vs)
            if a and t != "S" and t not in ("char", "V32f", "V64f", "float", "double"):
                v = new(t, expr(t, vs))
                body.append("    for (int i = 0; i < %d; i++) { %s = %s; sink[i] += %d; }\n" % (r.randrange(1, 5), v, expr(t, vs), r.randrange(9)))
        elif w < 0.85:
            t = r.choice(["int", "long", "double"]); new(t, expr(t, vs))
        else:
            t = r.choice(VT); v = new(t, expr(t, vs)); body.append("    memcpy(sink + %d, &%s, sizeof(%s));\n" % (r.randrange(0, 40), v, t))
    text = "%s f%d(%s)\n{\n%s    return %s;\n}\n" % (ret, k, ", ".join("%s %s" % (t, v) for v, t in params) or "void", "".join(body), expr(ret, vs))
    fns.append((ret, params)); protos[k] = (protos[k], text)
allp = "".join(p for p, _ in protos)
for side in (0, 1):
    with open(f"{out}_{side}.c", "w") as f:
        f.write(head + allp + ("long sink[64];\n" if side == 0 else ""))
        for k, (_, text) in enumerate(protos):
            if k % 2 == side: f.write(text)
with open(f"{out}_main.c", "w") as f:
    f.write(head + allp + "static void show(const void* p, unsigned long n) { const unsigned char* b = p; unsigned long h = 1469598103934665603ul; for (unsigned long i = 0; i < n; i++) h = (h ^ b[i]) * 1099511628211ul; printf(\"%016lx\\n\", h); }\nint main(void)\n{\n    for (int i = 0; i < 64; i++) sink[i] = i * 77;\n")
    for k, (ret, params) in enumerate(fns):
        for turn in range(2):
            f.write("    { %s x = f%d(%s); show(&x, sizeof(x)); show(sink, sizeof(sink)); }\n" % (ret, k, ", ".join(const(t) for _, t in params)))
    f.write("    return 0;\n}\n")
