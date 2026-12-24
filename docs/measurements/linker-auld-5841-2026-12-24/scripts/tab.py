#!/usr/bin/env python3
# tab.py DIR [STATE]: medians in ms by input, mode and linker, over the holds; auld over buster with a bootstrap interval of the paired rounds.
import sys, glob, collections, statistics as st, random
D = sys.argv[1]; state = sys.argv[2] if len(sys.argv) > 2 else "warm"
R = collections.defaultdict(dict); T = collections.defaultdict(list); bad = 0
for f in glob.glob("%s/*.%s.h*.tsv" % (D, state)):
    inp, _, h, _ = f.split("/")[-1].split(".")
    for l in open(f).read().splitlines()[1:]:
        w = l.split("\t"); bad += w[8] != "0"
        R[inp, w[0]][h, int(w[1])] = float(w[2]) / 1e3; T[inp, w[0]].append(float(w[13]) / 1e3)
print(state, "runs", sum(len(v) for v in R.values()), "failed", bad)
order = ["hello_pie", "hello_static", "sqlite_o", "sqlite_g", "auld_o", "synth_o", "synth_g", "synthcpp_o", "synthcpp_g"]
random.seed(1)
for mode in ("1t", "mt"):
    print("\n%s | %s" % (mode, " | ".join(["input", "buster", "auld", "auld --no-fork", "wild", "mold", "lld", "auld/buster [95%]", "wild/buster", "tail: buster, auld"])))
    g = []
    for i in order:
        if (i, "buster_" + mode) not in R: continue
        b = {k: (v + R[i, "buster_b_" + mode][k]) / 2 for k, v in R[i, "buster_" + mode].items() if k in R[i, "buster_b_" + mode]}
        a = R[i, "auld_" + mode]; keys = [k for k in b if k in a]
        q = st.median([a[k] for k in keys]) / st.median([b[k] for k in keys]); boot = []
        for _ in range(2000):
            s = [random.choice(keys) for _ in keys]; boot.append(st.median([a[k] for k in s]) / st.median([b[k] for k in s]))
        boot.sort(); g.append(q); m = lambda n: st.median(R[i, n + "_" + mode].values())
        print("%-12s %8.3f %8.3f %8.3f %8.3f %8.3f %8.3f   %.2fx [%.2f, %.2f]  %.2fx   %.2f, %.2f  (n=%d)" % (i, st.median(b.values()), m("auld"), m("auldnf"), m("wild"), m("mold"), m("lld"), q, boot[50], boot[1949], m("wild") / st.median(b.values()), st.median(T[i, "buster_" + mode]), st.median(T[i, "auld_" + mode]), len(keys)))
    if g: print("geomean auld/buster %.2fx over %d inputs" % (st.geometric_mean(g), len(g)))
