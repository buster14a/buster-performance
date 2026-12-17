import sys, re
def summarize(path):
    loc = {}
    agg = 0
    par_fast = {}
    par_slow_reg = par_slow_stack = 0
    fns = {}
    extra = []
    for line in open(path):
        if not line.startswith("loccensus "):
            continue
        w = line.split()[1:]
        if w[0] in ("local_cold", "local_warm"):
            if w[1] == "aggregate":
                agg += int(w[2])
            else:
                key = frozenset(w[1:-1])
                loc[key] = loc.get(key, 0) + int(w[-1])
        elif w[0] == "param_fast":
            key = frozenset(w[1:-1])
            par_fast[key] = par_fast.get(key, 0) + int(w[-1])
        elif w[0] == "param_slow":
            par_slow_reg += int(w[2]); par_slow_stack += int(w[4])
        elif w[0] == "fn":
            fns[(int(w[2]), int(w[4]))] = int(w[6])
        else:
            extra.append(" ".join(w))
    scal = sum(loc.values())
    reg = loc.get(frozenset(["reg"]), 0)
    addr = sum(v for k, v in loc.items() if "addr" in k)
    struct = sum(v for k, v in loc.items() if "addr" not in k and ("nested" in k or "paren" in k))
    struct_free = sum(v for k, v in loc.items() if "addr" not in k and ("nested" in k or "paren" in k) and "full" not in k and "ptr" not in k)
    paren = sum(v for k, v in loc.items() if "addr" not in k and "paren" in k)
    full = sum(v for k, v in loc.items() if k & {"addr", "nested", "paren"} == set() and "full" in k)
    ptr = sum(v for k, v in loc.items() if k & {"addr", "nested", "paren", "full"} == set() and "ptr" in k)
    pf = sum(par_fast.values())
    preg = par_fast.get(frozenset(["reg"]), 0) + par_slow_reg
    ptot = pf + par_slow_reg + par_slow_stack
    nfn = sum(fns.values())
    saved = sum(s * c for (s, a), c in fns.items())
    unused = sum((s - a) * c for (s, a), c in fns.items())
    fn_unused = sum(c for (s, a), c in fns.items() if a < s)
    unused_rbx = sum(c for (s, a), c in fns.items() if a == 0 and s > 0)
    print("%s" % path)
    print("  scalar locals %d: in registers %d (%.1f%%), frame %d" % (scal, reg, 100.0 * reg / scal if scal else 0, scal - reg))
    print("    frame because address taken %d" % addr)
    print("    frame because nested block or parentheses %d (inside parentheses %d), of which a register was free %d" % (struct, paren, struct_free))
    print("    frame because no register left %d" % full)
    print("    frame because pointer and only r12 left %d" % ptr)
    print("  aggregate locals %d" % agg)
    print("  parameters %d: in registers %d (%.1f%%)" % (ptot, preg, 100.0 * preg / ptot if ptot else 0))
    print("  functions %d, saved callee registers %d, never given to a local or parameter %d (%.1f%%) in %d functions; of those rbx %d" % (nfn, saved, unused, 100.0 * unused / saved if saved else 0, fn_unused, unused_rbx))
    print("  bytes of unused pushes and reloads %d" % (unused_rbx * 5 + (unused - unused_rbx) * 6))
    for e in extra:
        print("  " + e)
for p in sys.argv[1:]:
    summarize(p)
