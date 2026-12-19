import json, sys

raw, tag, a0, a1 = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]

def lp(arm):
    m = {}
    for p in [f"{raw}/{tag}_perfA_{arm}.json", f"{raw}/{tag}_perfB_{arm}.json"]:
        with open(p) as f:
            for line in f:
                line = line.strip()
                if not line:
                    continue
                d = json.loads(line)
                if "event" in d and "counter-value" in d:
                    m[d["event"]] = (float(d["counter-value"]), float(d.get("pcnt-running", 100.0)))
    return m

b, h = lp(a0), lp(a1)
minr = min(min(v[1] for v in b.values()), min(v[1] for v in h.values()))
cu0, cu1 = b["cycles:u"][0], h["cycles:u"][0]
ck0, ck1 = b["cycles:k"][0], h["cycles:k"][0]
tot0, tot1 = cu0 + ck0, cu1 + ck1
in0, in1 = b["instructions:u"][0], h["instructions:u"][0]
bm0, bm1 = b["branch-misses:u"][0], h["branch-misses:u"][0]
ic0, ic1 = b["L1-icache-load-misses:u"][0], h["L1-icache-load-misses:u"][0]
oc0, oc1 = b["op_cache_hit_miss.op_cache_miss:u"][0], h["op_cache_hit_miss.op_cache_miss:u"][0]
ld0, ld1 = b["L1-dcache-load-misses:u"][0], h["L1-dcache-load-misses:u"][0]

print(
    f"  PMC(p0) {tag}: cyc_u {cu0/1e6:.3f}M->{cu1/1e6:.3f}M ({(cu1-cu0)/1e6:+.3f}M) | "
    f"cyc_k {(ck1-ck0)/1e6:+.3f}M | tot {tot0/1e6:.3f}M->{tot1/1e6:.3f}M ({(tot1-tot0)/1e6:+.3f}M, {(tot1-tot0)/tot0*100:+.2f}%) | "
    f"ins {in0/1e6:.3f}M->{in1/1e6:.3f}M ({(in1-in0)/1e6:+.3f}M) | "
    f"bmiss {(bm1-bm0)/1e3:+.1f}K | L1D {(ld1-ld0)/1e3:+.1f}K | L1I {(ic1-ic0)/1e3:+.1f}K | "
    f"OC {(oc1-oc0)/1e6:+.2f}M | minRun={minr:.2f}%"
)
