#!/usr/bin/env python3
"""Fit the pricing layer on construction rows and score it on validation rows.

Model: dC = a[cls] * dI + P * dM, plus L1I_PRIOR * dL1I and L2_PRIOR * dL2 where a record has those columns (the two
priors are hardware figures, not fitted). dI is in M instructions, dM, dL1I and dL2 in K events, dC in M cycles: a is
cycles an instruction and P cycles a mispredict.

Fit: least absolute deviation of (prediction - measured) / scale, scale = max(sigma, 0.15 * |measured|), over rows
with split == C and chain == 0, by exhaustive grid (a in 0.005 steps to 0.6, P in 0.5 steps from 10 to 60). Three
construction sets are fitted and all three are scored: every row, the engine A/B rows, the standalone kernel rows.
usage: fit.py [--bootstrap N]
"""
import random
import sys

L1I_PRIOR = 10.0  # cycles an L1I miss: an L2 fill (14 cycles) less overlap; not fitted
L2_PRIOR = 50.0   # cycles an L2 data miss served by L3 (about 50 cycles on Zen 5); not fitted


def number(text):
    return float(text) if text not in ("", "-") else None


def load():
    rows = []
    lines = [line.rstrip("\n") for line in open("deltas.tsv") if not line.startswith("#") and line.strip()]
    head = lines[0].split("\t")
    for line in lines[1:]:
        f = dict(zip(head, line.split("\t")))
        rows.append({"id": f["id"], "split": f["split"], "record": f["record"], "arm": f["arm"], "corpus": f["corpus"],
                     "cls": f["cls"], "chain": 0, "dI": float(f["dI"]), "dM": float(f["dM"]),
                     "dL1I": number(f["dL1I"]), "dL2": number(f["dL2"]), "dC": float(f["dC"]),
                     "sigma": float(f["sigma"]), "verdict": f["verdict"], "kind": "ab"})
    lines = [line.rstrip("\n") for line in open("arms.tsv") if not line.startswith("#") and line.strip()]
    head = lines[0].split("\t")
    arms = [dict(zip(head, line.split("\t"))) for line in lines[1:]]
    index = {(a["record"], a["corpus"], a["arm"]): a for a in arms}
    count = 0
    for a in arms:
        if a["base"] == "-":
            continue
        b = index[(a["record"], a["corpus"], a["base"])]
        n = float(a["n"])
        count += 1
        rows.append({"id": "k%02d" % count, "split": a["split"], "record": a["record"],
                     "arm": a["arm"] + " vs " + a["base"], "corpus": a["corpus"], "cls": a["cls"],
                     "chain": int(a["chain"]), "dI": (float(a["ins"]) - float(b["ins"])) * n,
                     "dM": float(a["bm"]) - float(b["bm"]), "dL1I": None, "dL2": None,
                     "dC": (float(a["cyc"]) - float(b["cyc"])) * n, "sigma": 0.02 * float(b["cyc"]) * n,
                     "verdict": "kernel", "kind": "kernel"})
    return rows


def scale(row):
    return max(row["sigma"], 0.15 * abs(row["dC"]))


def predict(row, a_bf, a_mix, p, extras=False):
    a = a_bf if row["cls"] == "bf" else a_mix
    value = a * row["dI"] + p * row["dM"] / 1000.0
    if extras:
        if row["dL1I"] is not None:
            value += L1I_PRIOR * row["dL1I"] / 1000.0
        if row["dL2"] is not None:
            value += L2_PRIOR * row["dL2"] / 1000.0
    return value


GRID_A = [i * 0.005 for i in range(0, 121)]
GRID_P = [10.0 + i * 0.5 for i in range(0, 101)]


def fit(rows, one_a=False):
    bf = [r for r in rows if r["cls"] == "bf"]
    mix = [r for r in rows if r["cls"] != "bf"]
    best = None
    for p in GRID_P:
        def loss(group, a):
            return sum(abs(a * r["dI"] + p * r["dM"] / 1000.0 - r["dC"]) / scale(r) for r in group)
        if one_a:
            a_all, l_all = min(((a, loss(rows, a)) for a in GRID_A), key=lambda t: t[1])
            cand = (l_all, a_all, a_all, p)
        else:
            a_bf, l_bf = min(((a, loss(bf, a)) for a in GRID_A), key=lambda t: t[1])
            a_mix, l_mix = min(((a, loss(mix, a)) for a in GRID_A), key=lambda t: t[1])
            cand = (l_bf + l_mix, a_bf, a_mix, p)
        if best is None or cand[0] < best[0]:
            best = cand
    return best[1], best[2], best[3]


def score(rows, a_bf, a_mix, p, extras=False):
    decided = [r for r in rows if abs(r["dC"]) > r["sigma"]]
    sign = sum(1 for r in decided if (predict(r, a_bf, a_mix, p, extras) > 0) == (r["dC"] > 0))
    errors = sorted(abs(predict(r, a_bf, a_mix, p, extras) - r["dC"]) / scale(r) for r in rows)
    within = sum(1 for r in rows if abs(predict(r, a_bf, a_mix, p, extras) - r["dC"]) <= max(2 * r["sigma"], 0.3 * abs(r["dC"])))
    absolute = sorted(abs(predict(r, a_bf, a_mix, p, extras) - r["dC"]) for r in rows)
    return {"rows": len(rows), "decided": len(decided), "sign_ok": sign, "within": within,
            "median_scaled_error": errors[len(errors) // 2], "median_abs_error_M": absolute[len(absolute) // 2]}


def show(name, s):
    print("%-58s rows %2d  sign %2d/%2d  within max(2 sigma, 30%%) %2d/%2d  median |err| %.3f M (%.2f scaled)" % (
        name, s["rows"], s["sign_ok"], s["decided"], s["within"], s["rows"], s["median_abs_error_M"], s["median_scaled_error"]))


def main():
    rows = load()
    construction = [r for r in rows if r["split"] == "C" and r["chain"] == 0]
    validation = [r for r in rows if r["split"] == "V"]
    chain = [r for r in rows if r["chain"] == 1]
    boots = int(sys.argv[sys.argv.index("--bootstrap") + 1]) if "--bootstrap" in sys.argv else 0
    print("construction rows %d (records %d), validation rows %d (records %d), latency-bound rows set aside %d" % (
        len(construction), len({r["record"] for r in construction}), len(validation),
        len({r["record"] for r in validation}), len(chain)))
    sets = (("pooled", construction), ("engine", [r for r in construction if r["kind"] == "ab"]),
            ("kernels", [r for r in construction if r["kind"] == "kernel"]))
    fits = {}
    for name, subset in sets:
        a_bf, a_mix, p = fit(subset)
        fits[name] = (a_bf, a_mix, p)
        print("fit %-8s rows %2d records %d: a_bf %.3f  a_mix %.3f  P %.1f  (one mispredict = %.0f bf instructions)" % (
            name, len(subset), len({r["record"] for r in subset}), a_bf, a_mix, p, p / a_bf))
        if boots:
            random.seed(5697)
            records = sorted({r["record"] for r in subset})
            samples = []
            for _ in range(boots):
                pick = [random.choice(records) for _ in records]
                sample = [r for record in pick for r in subset if r["record"] == record]
                if any(r["cls"] == "bf" for r in sample) and any(r["cls"] != "bf" for r in sample):
                    samples.append(fit(sample))
            for i, label in enumerate(("a_bf", "a_mix", "P")):
                values = sorted(s[i] for s in samples)
                print("    bootstrap by record (%d resamples): %s 10%%..90%% = %.3f..%.3f" % (
                    len(values), label, values[len(values) // 10], values[len(values) * 9 // 10]))
    print()
    for name, _ in sets:
        a_bf, a_mix, p = fits[name]
        show("construction rows, fit " + name, score(construction, a_bf, a_mix, p))
    print()
    for name, _ in sets:
        a_bf, a_mix, p = fits[name]
        show("VALIDATION, fit %s, a and P only" % name, score(validation, a_bf, a_mix, p))
        show("VALIDATION, fit %s, + L1I/L2 priors where recorded" % name, score(validation, a_bf, a_mix, p, True))
    show("VALIDATION, baseline: every instruction at IPC 2.32", score(validation, 1 / 2.32, 1 / 2.32, 0.0, True))
    show("VALIDATION, baseline: 0.20 an instruction, 25.6 floor", score(validation, 0.20, 0.20, 25.6, True))
    show("VALIDATION, baseline: mispredicts only, 35 each", score(validation, 0.0, 0.0, 35.0, True))
    show("VALIDATION, baseline: predict no change", score(validation, 0.0, 0.0, 0.0))
    print()
    print("leave one record out (pooled construction rows):")
    for name in sorted({r["record"] for r in construction}):
        rest = [r for r in construction if r["record"] != name]
        held = [r for r in construction if r["record"] == name]
        fa, fm, fp = fit(rest)
        s = score(held, fa, fm, fp)
        print("  without %-52s a_bf %.3f a_mix %.3f P %4.1f | held rows %2d sign %2d/%2d within %2d/%2d" % (
            name, fa, fm, fp, s["rows"], s["sign_ok"], s["decided"], s["within"], s["rows"]))
    a_bf, a_mix, p = fits["engine"]
    with open("predictions.tsv", "w") as out:
        out.write("# fit engine: a_bf %.3f a_mix %.3f P %.1f; pred = a * dI + P * dM; pred_priors adds %.0f * dL1I + %.0f * dL2 where recorded\n" % (
            a_bf, a_mix, p, L1I_PRIOR, L2_PRIOR))
        out.write("# split C* = latency-bound row set aside from the fit; ok = |pred_priors - dC| <= max(2 sigma, 30%)\n")
        out.write("id\tsplit\trecord\tarm\tcorpus\tcls\tdI\tdM\tdC\tpred\tpred_priors\terror\tok\tverdict\n")
        for r in rows:
            pr = predict(r, a_bf, a_mix, p)
            pe = predict(r, a_bf, a_mix, p, True)
            ok = abs(pe - r["dC"]) <= max(2 * r["sigma"], 0.3 * abs(r["dC"]))
            out.write("%s\t%s\t%s\t%s\t%s\t%s\t%.3f\t%.2f\t%.3f\t%.3f\t%.3f\t%+.3f\t%d\t%s\n" % (
                r["id"], r["split"] + ("*" if r["chain"] else ""), r["record"], r["arm"], r["corpus"], r["cls"],
                r["dI"], r["dM"], r["dC"], pr, pe, pe - r["dC"], ok, r["verdict"]))


if __name__ == "__main__":
    main()
