# wf_bench --copies' arm ratios from the raw samples: the mean over an arm's copies of the after-itself median, over base's.
import collections, re, statistics as st, sys
print("load pad base_ms head/base base-again/base base_spread%")
for load in "sqlite shell lua musl".split():
    heads = []
    for pad in (0, 528, 1056, 1584, 2112, 2640, 3168, 3696):
        d = collections.defaultdict(list)
        for l in open(f"{sys.argv[1]}/{load}-p{pad}.raw"):
            m = re.match(r"sample .* label=(\S+) .* state=self wall_ns=(\d+).* copy=(\d+) ", l)
            if m:
                d[m[1], m[3]].append(int(m[2]))
        arm = {a: [st.median(v) for (x, c), v in d.items() if x == a] for a in ("base", "head", "base-again")}
        b = st.mean(arm["base"])
        heads.append(st.mean(arm["head"]) / b)
        print(f"{load} {pad} {b/1e6:.3f} {heads[-1]:.4f} {st.mean(arm['base-again'])/b:.4f} {100*(max(arm['base'])/min(arm['base'])-1):.2f}")
    print(f"{load} mean head/base {st.mean(heads):.4f} max {max(heads):.4f}")
