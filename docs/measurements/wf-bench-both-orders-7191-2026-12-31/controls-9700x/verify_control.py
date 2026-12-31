#!/usr/bin/env python3
"""Exact-precision validator for wf_bench --pair --both-orders plain controls (n=8, R=25)."""
import math
import statistics
import sys

T_TABLE = {
    7: 2.3646242510102993,
    14: 2.1447866879169273,
}

def parse_kv(tok):
    k, v = tok.split("=", 1)
    return k, v

def analyze(raw_path):
    counts = {"header": 0, "first": 0, "warmup": 0, "sample": 0, "self": 0, "other": 0, "footer": 0}
    arm_idx = {"A1": 0, "B1": 1, "B2": 2, "A2": 3}
    ord_idx = {"F": 0, "R": 1}
    # vals[metric][o][i][f][r0]
    vals = {
        "time": [[[[None] * 25 for _ in range(4)] for _ in range(8)] for _ in range(2)],
        "cycles": [[[[None] * 25 for _ in range(4)] for _ in range(8)] for _ in range(2)],
    }
    with open(raw_path, "r") as fh:
        for ln in fh:
            toks = ln.rstrip("\n").split(" ")
            kind = toks[0]
            if kind == "both-orders":
                counts["header"] += 1
            elif kind == "first":
                counts["first"] += 1
            elif kind == "warmup":
                counts["warmup"] += 1
            elif kind == "sample":
                counts["sample"] += 1
                kv = dict(parse_kv(t) for t in toks[1:])
                st = kv["state"]
                counts[st] += 1
                if st == "self":
                    r0 = int(kv["round"]) - 1
                    o = ord_idx[kv["order"]]
                    i = int(kv["set"])
                    f = arm_idx[kv["arm"]]
                    vals["time"][o][i][f][r0] = int(kv["wall_ns"])
                    vals["cycles"][o][i][f][r0] = int(kv["cycles"])
            elif kind == "both-orders-end":
                counts["footer"] += 1
            else:
                raise ValueError(f"unexpected line kind: {kind}")

    assert counts == {"header": 1, "first": 32, "warmup": 128, "sample": 3200, "self": 1600, "other": 1600, "footer": 1}, counts
    print(f"raw_file={raw_path}")
    print(f"counts={counts}")

    all_ok = True
    over_1pct = False
    for metric in ("time", "cycles"):
        m = vals[metric]
        # Between-files (n=8 sets, df=7)
        z = []
        for i in range(8):
            y_ord = []
            for o in range(2):
                meds = [statistics.median(m[o][i][f]) for f in range(4)]
                y = 0.5 * (math.log(meds[1]) + math.log(meds[2]) - math.log(meds[0]) - math.log(meds[3]))
                y_ord.append(y)
            z.append(0.5 * (y_ord[0] + y_ord[1]))
        zbar = sum(z) / 8.0
        ss_f = sum((zi - zbar) ** 2 for zi in z)
        rad_f = T_TABLE[7] * math.sqrt(ss_f / (8.0 * 7.0))
        f_ratio, f_lo, f_hi = math.exp(zbar), math.exp(zbar - rad_f), math.exp(zbar + rad_f)

        # Between-rounds (R=25, k=5, h=15, df=14)
        d = []
        for r0 in range(25):
            ys = []
            for o in range(2):
                for i in range(8):
                    a1, b1, b2, a2 = (m[o][i][f][r0] for f in range(4))
                    ys.append(0.5 * (math.log(b1) + math.log(b2) - math.log(a1) - math.log(a2)))
            d.append(sum(ys) / 16.0)
        ds = sorted(d)
        k = 25 // 5
        h = 25 - 2 * k
        ret = ds[k : 25 - k]
        a = sum(ret) / h
        lo_clamp, hi_clamp = ret[0], ret[-1]
        W = [min(max(x, lo_clamp), hi_clamp) for x in d]
        wbar = sum(W) / 25.0
        ss_w = sum((w - wbar) ** 2 for w in W)
        rad_r = T_TABLE[14] * math.sqrt(ss_w / 24.0) * math.sqrt(25.0) / h
        r_ratio, r_lo, r_hi = math.exp(a), math.exp(a - rad_r), math.exp(a + rad_r)

        for iv_name, ratio, lo, hi in (("between-files", f_ratio, f_lo, f_hi), ("between-rounds", r_ratio, r_lo, r_hi)):
            holds_1 = (lo <= 1.0 <= hi)
            dl = ratio - lo
            dh = hi - ratio
            within_half = (dl <= 0.005 and dh <= 0.005)
            within_1pct_est = (abs(ratio - 1.0) <= 0.01)
            if not within_1pct_est:
                over_1pct = True
            iv_ok = holds_1 and within_half
            if not iv_ok:
                all_ok = False
            print(
                f"  {metric:6s} {iv_name:14s} | ratio={ratio:.12f} lo={lo:.12f} hi={hi:.12f} "
                f"| ratio-lo={dl:.12f} hi-ratio={dh:.12f} | holds_1.0={holds_1} half_pt_ok={within_half} | PASS={iv_ok}"
            )
    print(f"OVERALL_CONTROL_PASS={all_ok} OVER_1PCT={over_1pct}")
    return 0 if all_ok else 1

if __name__ == "__main__":
    sys.exit(analyze(sys.argv[1]))
