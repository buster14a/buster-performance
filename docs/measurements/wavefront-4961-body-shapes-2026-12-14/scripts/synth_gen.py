# Generates two C files with the same statements: one with each function's statements grouped by shape, one shuffled.
import random, sys
random.seed(7)
NF = int(sys.argv[1]) if len(sys.argv) > 1 else 400      # functions
NS = int(sys.argv[2]) if len(sys.argv) > 2 else 120      # statements per function
members_i = ["i%d" % k for k in range(24)]
members_p = ["p%d" % k for k in range(8)]
hdr = ["typedef struct S S;", "struct S {"] + ["  int %s;" % m for m in members_i] + ["  S *%s;" % m for m in members_p] + ["};"]
hdr += ["int f1(S *a);", "int f2(S *a, int b);", "int f3(S *a, int b, int c);", "void g1(S *a);", "void g2(S *a, S *b);"]
def stmts(rng):
    # locals: a,b (register homes: first locals), then stack ones
    ptrs = ["a", "b", "c", "d", "e", "f"]
    ints = ["x", "y", "z", "u", "v", "w"]
    P = lambda: rng.choice(ptrs); I = lambda: rng.choice(ints)
    M = lambda: rng.choice(members_i); MP = lambda: rng.choice(members_p)
    K = lambda: str(rng.choice([0, 1, 2, 3, 4, 8, 16, 100]))
    shapes = [
        lambda: "%s->%s = %s;" % (P(), M(), K()),
        lambda: "%s->%s = %s;" % (P(), M(), I()),
        lambda: "%s = %s->%s;" % (I(), P(), M()),
        lambda: "%s = %s->%s;" % (P(), P(), MP()),
        lambda: "%s->%s = %s->%s;" % (P(), M(), P(), M()),
        lambda: "%s = %s;" % (I(), K()),
        lambda: "%s = %s + %s;" % (I(), I(), K()),
        lambda: "%s = %s + %s;" % (I(), I(), I()),
        lambda: "%s->%s |= %s;" % (P(), M(), K()),
        lambda: "%s++;" % I(),
        lambda: "g1(%s);" % P(),
        lambda: "g2(%s, %s);" % (P(), P()),
        lambda: "%s = f1(%s);" % (I(), P()),
        lambda: "%s = f2(%s, %s);" % (I(), P(), I()),
        lambda: "%s = f3(%s, %s, %s);" % (I(), P(), I(), K()),
        lambda: "if( %s ){ %s = %s; }" % (I(), I(), K()),
        lambda: "if( %s==%s ){ %s = %s; }" % (I(), K(), I(), K()),
        lambda: "if( %s->%s ){ %s = %s; }" % (P(), M(), I(), K()),
        lambda: "if( %s->%s==%s ){ %s = %s; }" % (P(), M(), K(), I(), K()),
        lambda: "if( %s<%s ){ %s = %s; }" % (I(), I(), I(), K()),
    ]
    out = []
    per = NS // len(shapes)
    for si, sh in enumerate(shapes):
        for _ in range(per):
            out.append((si, sh()))
    return out
def emit(path, grouped):
    rng = random.Random(11)
    with open(path, "w") as f:
        f.write("\n".join(hdr) + "\n")
        for fi in range(NF):
            st = stmts(rng)
            order = list(range(len(st)))
            if not grouped:
                random.Random(1000 + fi).shuffle(order)
            f.write("int fn%d(S *a, S *b, S *c, S *d, S *e, S *f){\n  int x = 0, y = 1, z = 2, u = 3, v = 4, w = 5;\n" % fi)
            for i in order:
                f.write("  " + st[i][1] + "\n")
            f.write("  return x + y + z + u + v + w;\n}\n")
emit(sys.argv[3] + "_grouped.c", True)
emit(sys.argv[3] + "_shuffled.c", False)
def emit_sorted(path):
    # every function holds statements of one shape only; shapes cycle over the functions
    rng = random.Random(11)
    with open(path, "w") as f:
        f.write("\n".join(hdr) + "\n")
        pools = {}
        for fi in range(NF):
            for si, text in stmts(rng):
                pools.setdefault(si, []).append(text)
        shapes = sorted(pools)
        per_fn = NS - NS % len(shapes)
        fi = 0
        for si in shapes:
            pool = pools[si]
            for k in range(0, len(pool), per_fn):
                f.write("int fn%d(S *a, S *b, S *c, S *d, S *e, S *f){\n  int x = 0, y = 1, z = 2, u = 3, v = 4, w = 5;\n" % fi)
                for text in pool[k:k + per_fn]:
                    f.write("  " + text + "\n")
                f.write("  return x + y + z + u + v + w;\n}\n")
                fi += 1
emit_sorted(sys.argv[3] + "_sorted.c")
