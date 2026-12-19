import json, sys
raw, tag, a0, a1 = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
def lp(arm):
    m = {}
    for p in [f"{raw}/{tag}_perfA_{arm}.json", f"{raw}/{tag}_perfB_{arm}.json"]:
        for line in open(p):
            d = json.loads(line)
            m[d["event"]] = (float(d["counter-value"]), float(d.get("pcnt-running", 100.0)))
    return m
b, l = lp(a0), lp(a1)
minr = min(min(v[1] for v in b.values()), min(v[1] for v in l.values()))
cu0, cu1 = b["cycles:u"][0], l["cycles:u"][0]
in0, in1 = b["instructions:u"][0], l["instructions:u"][0]
bm0, bm1 = b["branch-misses:u"][0], l["branch-misses:u"][0]
ic0, ic1 = b["L1-icache-load-misses:u"][0], l["L1-icache-load-misses:u"][0]
oc0, oc1 = b["op_cache_hit_miss.op_cache_miss:u"][0], l["op_cache_hit_miss.op_cache_miss:u"][0]
fe0, fe1 = b["r1000001a0:u"][0], l["r1000001a0:u"][0]
print(f"  PMC(p0) cyc_u: {cu0/1e6:.2f}M -> {cu1/1e6:.2f}M ({(cu1-cu0)/1e6:+.2f}M) | ins: {(in1-in0)/1e6:+.2f}M | bmiss: {(bm1-bm0)/1e3:+.1f}K | L1I: {(ic1-ic0)/1e3:+.1f}K | OC: {(oc1-oc0)/1e6:+.2f}M | FE: {(fe1-fe0)/1e6:+.1f}M | minRun={minr:.1f}%")
