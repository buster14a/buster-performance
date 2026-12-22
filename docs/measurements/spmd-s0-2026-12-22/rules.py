#!/usr/bin/env python3
"""The rules of S0, written before any timing. rules.py DIR reads DIR/{v4,znver5}-PAD-SHIFT-REP.tsv and DIR/sizes-*.tsv.

A number is the median of 9 rounds in one process. Processes that differ only in the pad or the repeat are combined by the
geometric mean. Ratios are reference cycles / candidate cycles. SHIFT 0 decides, SHIFT 4 is reported; znver5 decides, and where
v4 disagrees the answer is given for each target.
rules.py --self-test runs every rule on made-up numbers that must pass and on ones that must not.
"""
import collections
import glob
import math
import os
import re
import sys

SWEEP = range(1, 257)


def gmean(values):
    values = list(values)
    return math.exp(sum(math.log(v) for v in values) / len(values))


class Data:
    """cycles[question][kernel][input][arm][n], combined over pads and repeats; busy[kernel][input] = shares of 16, 32, 64 lanes."""

    def __init__(self):
        self.raw = collections.defaultdict(list)
        self.misses = collections.defaultdict(list)
        self.instructions = collections.defaultdict(list)
        self.busy = {}
        self.sizes = {}

    def add(self, path):
        for line in open(path):
            f = line.rstrip("\n").split("\t")
            if f[0] == "busy":
                self.busy[(f[1], f[2])] = [float(x) for x in f[5:8]]
            else:
                key = (f[0], f[1], f[2], f[3], int(f[4]))
                self.raw[key].append(float(f[5]))
                self.instructions[key].append(float(f[6]))
                self.misses[key].append(float(f[7]))

    def get(self, question, kernel, given, arm, n):
        return gmean(self.raw[(question, kernel, given, arm, n)])

    def at(self, kernel, arm, n):
        return self.get("length", kernel, "fixed", arm, n)

    def mixed(self, kernel, arm):
        return self.get("length", kernel, "mixed", arm, 0)

    def mean(self, kernel, arm):
        return gmean(self.at(kernel, arm, n) for n in SWEEP)


BASE = {"axpy": 16, "dot": 16, "dot2": 16, "sum": 16, "blend": 16, "clamp": 16, "classify": 64, "keep": 64, "poly": 8}
FOUR = {"axpy": 64, "dot": 64, "dot2": 64, "sum": 64, "blend": 64, "clamp": 64, "classify": 64, "keep": 64, "poly": 32}
TAIL_KERNELS = ["axpy", "dot", "dot2", "classify"]
HELD_OUT = ["clamp", "poly", "keep"]
CLASSES = {"reduction": ["dot", "sum"], "none": ["axpy", "blend"], "inner loop": ["row", "pixels"]}


def arm_of(kernel, form, lanes):
    return f"{kernel}_{form}_{lanes}"


def rule_tail(d, out):
    """The lowest geometric mean over lengths 1 to 256 and the four kernels; within 2%, the smaller code. Shuffled lengths decide
    instead if they rank another form first by more than 2%."""
    forms = ["mc", "fm", "sr"]
    fixed = {f: gmean(d.mean(k, arm_of(k, f, BASE[k])) for k in TAIL_KERNELS) for f in forms}
    mixed = {f: gmean(d.mixed(k, arm_of(k, f, BASE[k])) for k in TAIL_KERNELS) for f in forms}
    size = {f: sum(d.sizes.get(arm_of(k, f, BASE[k]), 0) for k in TAIL_KERNELS) for f in forms}
    best_each = gmean(min(d.at(k, arm_of(k, f, BASE[k]), n) for f in forms) for k in TAIL_KERNELS for n in SWEEP)

    def winner(table):
        low = min(table.values())
        near = [f for f in forms if table[f] <= low * 1.02]
        return min(near, key=lambda f: (size[f], table[f]))

    first = winner(fixed)
    second = winner(mixed)
    choice = second if mixed[first] > mixed[second] * 1.02 else first
    for f in forms:
        zero = gmean(d.at(k, arm_of(k, f, BASE[k]), 0) for k in TAIL_KERNELS)
        out(f"  {f}: fixed {fixed[f]:.2f} cycles, against the best at each length {best_each / fixed[f]:.3f}; shuffled {mixed[f]:.2f}; n = 0 {zero:.2f}; {size[f]} bytes")
    out(f"  -> {choice} (fixed lengths say {first}, shuffled lengths {second})")
    return choice


def rule_width(d, tail, out):
    """Four registers for a class of loops if at least 1.1 times as fast at 4,096 elements on both of its kernels, and at least 0.97 in
    the mean over lengths 1 to 256."""
    answer = {}
    for name, kernels in CLASSES.items():
        def one(k):
            return {"row": "row_mc_16", "pixels": "escape_fm_16"}.get(k) or arm_of(k, tail, 16)

        def four(k, form):
            return {"row": "row_mc_64", "pixels": "escape_fm_64"}.get(k) or arm_of(k, form, 64)

        forms = ["mc"] if name == "inner loop" else ["mc", "nt", "sk"]
        form = min(forms, key=lambda f: gmean(d.mean(k, four(k, f)) for k in kernels))
        ok = True
        for k in kernels:
            long = d.at(k, one(k), 4096) / d.at(k, four(k, form), 4096)
            mean = d.mean(k, one(k)) / d.mean(k, four(k, form))
            shuffled = d.mixed(k, one(k)) / d.mixed(k, four(k, form))
            ok = ok and long >= 1.1 and mean >= 0.97
            out(f"  {name}: {k}: {four(k, form)} against {one(k)}: {long:.2f} at 4,096, {mean:.2f} in the mean to 256, {shuffled:.2f} shuffled")
        answer[name] = form if ok else None
        out(f"  -> {name}: {'four registers, last turns ' + form if ok else 'the widest element decides'}")
    return answer


def rule_cutoff(d, tail, width, out):
    """The smallest k, in eighths of a gang, from which the vector form is never under 0.98 of the serial loop at any length to
    256, on all four kernels. It holds only if it does on the held-out kernels too."""
    cls = {"dot": "reduction", "dot2": "reduction", "sum": "reduction"}

    def form(k):
        four = width[cls.get(k, "none")]
        wide = four is not None and FOUR[k] != BASE[k]
        return (arm_of(k, four, FOUR[k]), FOUR[k]) if wide else (arm_of(k, tail, BASE[k]), BASE[k])

    def ratio(k, n):
        return d.at(k, "serial_" + k, n) / d.at(k, form(k)[0], n)

    def holds(k, eighths):
        first = max(1, math.ceil(eighths * form(k)[1] / 8))
        return all(ratio(k, n) >= 0.98 for n in range(first, 257))

    choice = next((e for e in range(0, 8 * 257) if all(holds(k, e) for k in TAIL_KERNELS)), None)
    for k in TAIL_KERNELS + HELD_OUT:
        bad = [n for n in SWEEP if ratio(k, n) < 0.98]
        worst = min(SWEEP, key=lambda n: ratio(k, n))
        out(f"  {k}: {form(k)[0]} against serial: worst {ratio(k, worst):.2f} at {worst}; under 0.98 at {bad if len(bad) < 24 else str(len(bad)) + ' lengths to ' + str(bad[-1])}; "
            f"mean to 256 {d.mean(k, 'serial_' + k) / d.mean(k, form(k)[0]):.2f}")
    if choice is None:
        out("  -> no k: no cutoff is adopted")
        return None
    failed = [k for k in HELD_OUT if not holds(k, choice)]
    out(f"  -> k = {choice}/8 of a gang on the four kernels" + (f"; it fails on {', '.join(failed)}: no cutoff is adopted" if failed else ", and on the held-out ones"))
    return None if failed else choice


def rule_moves(d, out):
    """Moves in place of the instruction, for each operation and mask, where at least 1.1 times as fast at all three sizes."""
    answer = {}
    sizes = ["4KB", "256KB", "16MB"]
    for op, kernel, forms in (("ga", "gather", ["move"]), ("gq", "gather", ["scan", "safe"]), ("sa", "scatter", ["move"]), ("sq", "scatter", ["scan", "safe"])):
        def cycles(form, z):
            return next(gmean(v) for key, v in d.raw.items() if key[:4] == ("moves", kernel, z, f"{op}_{form}"))

        ratios = {f: [cycles("inst", z) / cycles(f, z) for z in sizes] for f in forms}
        best = max(forms, key=lambda f: min(ratios[f]))
        answer[op] = best if min(ratios[best]) >= 1.1 else None
        inst = " ".join(f"{cycles('inst', z):.1f}" for z in sizes)
        text = "; ".join(f"{f} " + " ".join(f"{cycles(f, z):.1f}" for z in sizes) + " = " + " ".join(f"{r:.2f}" for r in ratios[f]) for f in forms)
        what = {"ga": "gather, every lane", "gq": "gather, a quarter", "sa": "scatter, every lane", "sq": "scatter, a quarter"}[op]
        out(f"  {what}: instruction {inst}; {text} -> {'moves: ' + best if answer[op] else 'the instruction'}")
    return answer


def rule_refill(d, out):
    """One policy (the gang's width, how many lanes wait, how results are stored), tuned on seed A. Kept if at least 1.25 on every
    divergent input (at most 80% of 16 lanes busy) of two kernels, and at least 0.97 on every other input. The reference is the
    fastest of the serial loop, clang's and the masked loops."""
    policies = [f"{idle}_{store}_{lanes}" for idle in ("rq", "rh", "rt") for store in ("i", "m") for lanes in (16, 32, 64)]
    references = ["serial", "plain", "fm_16", "fm_32", "fm_64"]

    def cycles(kernel, name, arm):
        return next(gmean(v) for key, v in d.raw.items() if key[:4] == ("refill", kernel, name, arm))

    def ratio(kernel, name, policy):
        return min(cycles(kernel, name, r) for r in references) / cycles(kernel, name, policy)

    divergent = [i for i in d.busy if d.busy[i][0] <= 0.80]
    tuned = [i for i in divergent if i[1].endswith(":A")]
    policy = max(policies, key=lambda p: gmean(ratio(k, n, p) for k, n in tuned))
    judged = [i for i in d.busy if not i[1].endswith(":A")]
    good = {}
    for i in judged:
        r = ratio(*i, policy)
        best = min(references, key=lambda x: cycles(*i, x))
        masked = min(cycles(*i, x) for x in references[2:]) / cycles(*i, policy)
        if i in divergent:
            good.setdefault(i[0], []).append(r >= 1.25)
        out(f"  {i[0]}, {i[1][:-2]}: {100 * d.busy[i][0]:.0f}% busy: {r:.2f} against {best} ({masked:.2f} against the best masked loop)")
    kernels = [k for k, v in good.items() if all(v)]
    rest = [i for i in judged if i not in divergent or i[0] not in kernels]
    bad = [i for i in rest if ratio(*i, policy) < 0.97]
    keep = len(kernels) >= 2 and not bad
    out(f"  -> policy {policy}: {'kept' if keep else 'dropped'}; at least 1.25 on {kernels or 'no kernel'}; under 0.97 on {[' '.join(i) for i in bad] or 'nothing'}")
    return policy if keep else None


def ceilings(d, out):
    rows = collections.defaultdict(dict)
    for key, v in d.raw.items():
        if key[0] == "ceiling":
            rows[(key[1], int(key[2]))][key[3]] = gmean(v)
    for (kernel, size), arms in sorted(rows.items()):
        groups = {
            "clang": [a for a in arms if a.startswith("plain")],
            "model": [a for a in arms if re.search(r"_(mc|fm)_", a)],
            "hand": [a for a in arms if a.startswith("hand")],
            "ispc": [a for a in arms if a.startswith("ispc")],
        }
        best = {g: min(names, key=lambda a: arms[a]) for g, names in groups.items()}
        base = arms[best["clang"]]
        flops = 2.0 * size**3 if kernel == "matrix" else 0.0
        text = "; ".join(f"{g} {arms[best[g]]:.4g} ({best[g]}, {base / arms[best[g]]:.2f}x" + (f", {flops / arms[best[g]]:.1f} flops/cycle" if flops else "") + ")" for g in groups)
        out(f"  {kernel} {size}: {text}")
        out("    all: " + ", ".join(f"{a} {c:.4g}" for a, c in sorted(arms.items(), key=lambda x: x[1])))


def judge(d, out):
    out("Tail")
    tail = rule_tail(d, out)
    out("Default width")
    width = rule_width(d, tail, out)
    out("Serial cutoff")
    cutoff = rule_cutoff(d, tail, width, out)
    out("Gather and scatter")
    moves = rule_moves(d, out)
    out("Refill")
    refill = rule_refill(d, out)
    out("Ceilings")
    ceilings(d, out)
    return {"tail": tail, "width": width, "cutoff": cutoff, "moves": moves, "refill": refill}


def self_test():
    """Made-up numbers: every rule must say yes to one set and no to the other."""

    def made(good):
        d = Data()
        for k in ["axpy", "dot", "dot2", "sum", "blend", "classify", "clamp", "poly", "keep", "row", "pixels"]:
            b = BASE.get(k, 16)
            w = FOUR.get(k, 64)
            for n in list(range(0, 257)) + [4096]:
                turns = n // b
                rest = n % b
                v = {f"serial_{k}": 2.0 + 2.0 * n, f"plain_{k}": 2.0 + n}
                v[f"{k}_mc_{b}"] = 6.0 + 2.0 * turns + (3.0 if rest else 0.0)
                v[f"{k}_fm_{b}"] = (6.0 + 2.4 * (turns + (rest != 0))) if good else (3.0 + 2.0 * (turns + (rest != 0)))
                v[f"{k}_sr_{b}"] = 6.0 + 2.0 * turns + 2.0 * rest
                for form in ("mc", "nt", "sk"):
                    v[f"{k}_{form}_{w}"] = v.get(f"{k}_{form}_{w}", 7.0 + (2.0 if good else 8.0) * (n // w) + (3.0 if n % w else 0.0))
                if k == "row":
                    v = {"serial_row": 9.0 * n + 1, "row_mc_16": 5.0 + 4.0 * turns, "row_mc_64": 5.0 + (4.0 if good else 16.0) * (n // 64 + 1)}
                if k == "pixels":
                    v = {"serial_escape": 9.0 * n + 1, "escape_fm_16": 5.0 + 4.0 * turns, "escape_fm_64": 5.0 + (4.0 if good else 16.0) * (n // 64 + 1)}
                for arm, c in v.items():
                    d.raw[("length", k, "fixed", arm, n)].append(c)
                    if n == 100:
                        d.raw[("length", k, "mixed", arm, 0)].append(c)
        for z in ("4KB", "256KB", "16MB"):
            for op, kernel, forms in (("ga", "gather", ["move"]), ("gq", "gather", ["scan", "safe"]), ("sa", "scatter", ["move"]), ("sq", "scatter", ["scan", "safe"])):
                d.raw[("moves", kernel, z, f"{op}_inst", 1)].append(13.0)
                for f in forms:
                    d.raw[("moves", kernel, z, f"{op}_{f}", 1)].append(11.0 if good or z == "4KB" else 12.0)
        for i, share in ((("escape", "random-points"), 0.3), (("gcd", "random-pairs"), 0.76), (("lookup", "random-hits-1"), 0.5), (("escape", "whole-set"), 0.9)):
            for seed in ("A", "B") if share < 0.8 else ("-",):
                name = f"{i[1]}:{seed}"
                d.busy[(i[0], name)] = [share] * 3
                for arm in ["serial", "plain", "fm_16", "fm_32", "fm_64"]:
                    d.raw[("refill", i[0], name, arm, 1)].append(10.0 if arm == "fm_16" else 20.0)
                for idle in ("rq", "rh", "rt"):
                    for store in ("i", "m"):
                        for lanes in (16, 32, 64):
                            gain = 1.4 if share < 0.8 and (good or i[0] == "escape") else 1.0
                            d.raw[("refill", i[0], name, f"{idle}_{store}_{lanes}", 1)].append(10.0 / gain * (1.0 if idle == "rh" else 1.05))
        d.raw[("ceiling", "matrix", "96", "plain_row", 96)].append(9.0)
        for a in ("row_mc_16", "hand_matmul_f32", "ispc_matmul_tile_16"):
            d.raw[("ceiling", "matrix", "96", a, 96)].append(3.0)
        d.sizes = {f"{k}_{f}_{BASE[k]}": {"mc": 130, "fm": 100, "sr": 110}[f] for k in TAIL_KERNELS for f in ("mc", "fm", "sr")}
        return d

    quiet = lambda text: None
    yes = judge(made(True), quiet)
    no = judge(made(False), quiet)
    problems = []
    if yes["tail"] != "mc" or no["tail"] != "fm":
        problems.append(f"tail {yes['tail']} {no['tail']}")
    if not all(yes["width"].values()) or any(no["width"].values()):
        problems.append(f"width {yes['width']} {no['width']}")
    if yes["cutoff"] is None:
        problems.append("cutoff")
    if not all(yes["moves"].values()) or any(no["moves"].values()):
        problems.append(f"moves {yes['moves']} {no['moves']}")
    if yes["refill"] is None or no["refill"] is not None:
        problems.append(f"refill {yes['refill']} {no['refill']}")
    # A held-out kernel that loses above the cutoff must undo it.
    d = made(True)
    d.raw[("length", "keep", "fixed", "keep_mc_64", 200)] = [1e6]
    if judge(d, quiet)["cutoff"] is not None:
        problems.append("held out")
    print("self-test:", "failed: " + "; ".join(problems) if problems else "every rule says yes and no where it must")
    return 1 if problems else 0


def main():
    if sys.argv[1:] == ["--self-test"]:
        return self_test()
    root = sys.argv[1]
    answers = {}
    for shift in ("0", "4"):
        for arch in ("znver5", "v4"):
            files = sorted(glob.glob(os.path.join(root, f"{arch}-*-{shift}-*.tsv")))
            if not files:
                continue
            d = Data()
            for f in files:
                d.add(f)
            sizes = os.path.join(root, f"sizes-{arch}.tsv")
            if os.path.exists(sizes):
                d.sizes = {a: int(b) for a, b in (l.split("\t") for l in open(sizes))}
            print(f"==== {arch}, buffers {shift} bytes past a multiple of 64, {len(files)} processes")
            answers[(arch, shift)] = judge(d, print)
            print()
    for key, a in answers.items():
        print(key, a)
    return 0


if __name__ == "__main__":
    sys.exit(main())
