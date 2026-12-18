#!/usr/bin/env python3
"""Parse Part 2 3-placement 7-arm 4-PMC perf stat JSONs (with base=0 subtraction and 100.00% running-share check)."""
import json, os, statistics, sys

base = os.path.expanduser("~/buster-fast-bench/census-5484-v4c-direct-lut/out/part2")
rdir = os.path.join(base, "replay")
sdir = os.path.join(base, "summary")
os.makedirs(sdir, exist_ok=True)

MOPS = {"sqlite3": 292944, "raddbg": 869322}
REPS = {"sqlite3": 500, "raddbg": 200}
ARMS = ["stock", "stock_unpacked", "direct_opt", "direct_branchless", "direct_notrim", "direct_fixed_floor", "direct_call"]
PADS = [0, 1040, 2096]

def read_json(path):
    res = {}
    min_run = 100.0
    for line in open(path):
        line = line.strip()
        if not line: continue
        d = json.loads(line)
        ev = d.get("event", "")
        val = float(d.get("counter-value", 0.0))
        pct = float(d.get("pcnt-running", 100.0))
        min_run = min(min_run, pct)
        res[ev] = val
    return res, min_run

all_min_run = 100.0
per_pad_rows = []
med_rows = []

for corpus in ["sqlite3", "raddbg"]:
    mops = MOPS[corpus]
    reps = REPS[corpus]
    arm_data = {a: [] for a in ARMS}
    for pad in PADS:
        for arm in ARMS:
            merged = {}
            for ptag in ("p1", "p2", "p3"):
                jb, mr1 = read_json(os.path.join(rdir, f"{corpus}_p{pad}_{arm}_base_{ptag}.json"))
                jr, mr2 = read_json(os.path.join(rdir, f"{corpus}_p{pad}_{arm}_run_{ptag}.json"))
                all_min_run = min(all_min_run, mr1, mr2)
                for k, v in jr.items():
                    merged[k] = (v - jb.get(k, 0.0)) / reps
            out_txt = open(os.path.join(rdir, f"{corpus}_p{pad}_{arm}_run_p1.out")).read().strip()
            ms = 0.0
            for tok in out_txt.split():
                if tok.startswith("ms_per_iter="):
                    ms = float(tok.split("=")[1])
            merged["ms_per_iter"] = ms
            merged["pad"] = pad
            arm_data[arm].append(merged)
            per_pad_rows.append((corpus, pad, arm, merged))

    print(f"\n=== PART 2 TRACE-REPLAY 3-PLACEMENT MEDIAN ({corpus}, {mops} mops, {reps} reps/pass, min_run={all_min_run:.2f}%) ===")
    print(f"{'arm':18s} {'cyc(M)':>7s} {'cyc/m':>6s} {'ΔvsUnpk':>8s} {'ins(M)':>7s} {'ins/m':>6s} {'IPC':>5s} {'bmissK':>7s} {'L1DmK':>7s} {'L2DCK':>7s} {'rdxK':>6s} {'L1ImK':>6s} {'OCmK':>7s} {'ms':>6s}")
    stk_u_cyc = statistics.median([x["cycles:u"] for x in arm_data["stock_unpacked"]])
    stk_p_cyc = statistics.median([x["cycles:u"] for x in arm_data["stock"]])
    for arm in ARMS:
        med = lambda k: statistics.median([x.get(k, 0.0) for x in arm_data[arm]])
        cyc = med("cycles:u")
        ins = med("instructions:u")
        bm = med("branch-misses:u")
        l1d = med("L1-dcache-load-misses:u")
        l2dc = med("l2_cache_req_stat.ls_rd_blk_c:u")
        rdx = med("l2_request_g1.rd_blk_x:u")
        l1i = med("L1-icache-load-misses:u")
        ocm = med("op_cache_hit_miss.op_cache_miss:u")
        ms = med("ms_per_iter")
        dcyc_u = (cyc - stk_u_cyc) / 1e6
        dcyc_p = (cyc - stk_p_cyc) / 1e6
        ipc = ins / cyc if cyc > 0 else 0.0
        print(f"{arm:18s} {cyc/1e6:7.3f} {cyc/mops:6.2f} {dcyc_u:+7.3f}M {ins/1e6:7.3f} {ins/mops:6.2f} {ipc:5.2f} {bm/1e3:7.2f} {l1d/1e3:7.2f} {l2dc/1e3:7.2f} {rdx/1e3:6.2f} {l1i/1e3:6.2f} {ocm/1e3:7.2f} {ms:6.3f}")
        med_rows.append((corpus, arm, cyc, ins, bm, l1d, l2dc, rdx, l1i, ocm, ms, cyc - stk_u_cyc, cyc - stk_p_cyc))

    print(f"  Placement spread (cycles:u in M) for {corpus}:")
    for arm in ARMS:
        vals = [f"p{x['pad']}={x['cycles:u']/1e6:.3f}" for x in arm_data[arm]]
        print(f"    {arm:18s}: " + "  ".join(vals))

print(f"\nGLOBAL min_pcnt_running across all Part 2 JSONs = {all_min_run:.2f}%")

with open(os.path.join(sdir, "part2_replay_per_pad.tsv"), "w") as f:
    f.write("corpus\tpad\tarm\tcycles_M\tcyc_per_mop\tinsns_M\tins_per_mop\tbranches_M\tbmiss_K\tl1d_miss_K\tl2dc_miss_K\trd_blk_x_K\tl1i_miss_K\toc_miss_K\tfe_noop_M\tbe_stal_M\tms_per_iter\n")
    for c, pad, arm, m in per_pad_rows:
        mp = MOPS[c]
        f.write(f"{c}\t{pad}\t{arm}\t{m['cycles:u']/1e6:.4f}\t{m['cycles:u']/mp:.3f}\t{m['instructions:u']/1e6:.4f}\t{m['instructions:u']/mp:.3f}\t{m['branches:u']/1e6:.4f}\t{m['branch-misses:u']/1e3:.3f}\t{m['L1-dcache-load-misses:u']/1e3:.3f}\t{m['l2_cache_req_stat.ls_rd_blk_c:u']/1e3:.3f}\t{m['l2_request_g1.rd_blk_x:u']/1e3:.3f}\t{m['L1-icache-load-misses:u']/1e3:.3f}\t{m['op_cache_hit_miss.op_cache_miss:u']/1e3:.3f}\t{m['de_no_dispatch_per_slot.no_ops_from_frontend:u']/1e6:.4f}\t{m['de_no_dispatch_per_slot.backend_stalls:u']/1e6:.4f}\t{m['ms_per_iter']:.4f}\n")

with open(os.path.join(sdir, "part2_replay_med3.tsv"), "w") as f:
    f.write("corpus\tarm\tcycles_M\tcyc_per_mop\tdelta_vs_stock_unpacked_M\tdelta_vs_stock_packed_M\tinsns_M\tins_per_mop\tbmiss_K\tl1d_miss_K\tl2dc_miss_K\trd_blk_x_K\tl1i_miss_K\toc_miss_K\tms_per_iter\n")
    for c, arm, cyc, ins, bm, l1d, l2dc, rdx, l1i, ocm, ms, dcyc_u, dcyc_p in med_rows:
        mp = MOPS[c]
        f.write(f"{c}\t{arm}\t{cyc/1e6:.4f}\t{cyc/mp:.3f}\t{dcyc_u/1e6:+.4f}\t{dcyc_p/1e6:+.4f}\t{ins/1e6:.4f}\t{ins/mp:.3f}\t{bm/1e3:.3f}\t{l1d/1e3:.3f}\t{l2dc/1e3:.3f}\t{rdx/1e3:.3f}\t{l1i/1e3:.3f}\t{ocm/1e3:.3f}\t{ms:.4f}\n")
