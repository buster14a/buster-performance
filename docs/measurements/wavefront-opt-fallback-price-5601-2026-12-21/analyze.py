import csv, sys, statistics as st, collections
rows = collections.defaultdict(dict)   # (pad, pass, round, arm) -> {event: value}
for pad in (0, 512, 1024):
    for p, ps, r, a, rc, ev, v in csv.reader(open(f"{sys.argv[1]}/raw/p{pad}.csv")):
        assert rc == "0"
        rows[(int(p), int(ps), int(r), a)][ev] = float(v)
events = [(1, "cycles:u"), (1, "instructions:u"), (1, "branch-misses:u"), (2, "cycles:k"), (2, "L1-icache-load-misses:u"), (2, "op_cache_hit_miss.op_cache_miss:u"), (2, "page-faults")]
arms = ["S2", "F", "L", "N", "V", "X"]
label = {"S2": "A/A control (skip - skip)", "F": "all 2,544 functions", "L": "115 with a label", "N": "2,429 without", "V": "sqlite3VdbeExec", "X": "114 with a label, not VdbeExec"}
out = {}
for ps, ev in events:
    print(f"\n== {ev}: arm minus skip-all, paired per round; per placement median [min..max], then median of placements")
    for a in arms:
        meds = []; cells = []
        for pad in (0, 512, 1024):
            d = [rows[(pad, ps, r, a)][ev] - rows[(pad, ps, r, "S")][ev] for r in range(15)]
            m = st.median(d); meds.append(m)
            q = st.quantiles(d, n=4)
            cells.append(f"{m/1e6:8.3f} [{q[0]/1e6:.3f}..{q[2]/1e6:.3f}]")
        out[(ev, a)] = st.median(meds)
        print(f"  {label[a]:32s} " + "  ".join(cells) + f"   => {st.median(meds)/1e6:8.3f} M")
    base = [st.median([rows[(pad, ps, r, 'S')][ev] for r in range(15)]) for pad in (0, 512, 1024)]
    print(f"  skip-all absolute medians: " + "  ".join(f"{b/1e6:.3f}" for b in base) + f"   => {st.median(base)/1e6:.3f} M")
print("\n== additivity (cycles:u, M)")
c = lambda a: out[("cycles:u", a)] / 1e6
print(f"  L + N = {c('L') + c('N'):.3f}   vs F = {c('F'):.3f}")
print(f"  V + X = {c('V') + c('X'):.3f}   vs L = {c('L'):.3f}")
for ev in ("instructions:u", "branch-misses:u"):
    c2 = lambda a: out[(ev, a)] / 1e6
    print(f"  {ev}: L + N = {c2('L') + c2('N'):.3f} vs F = {c2('F'):.3f};  V + X = {c2('V') + c2('X'):.3f} vs L = {c2('L'):.3f}")
