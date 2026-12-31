#!/usr/bin/env python3
"""summary.py OUT: the results of run.py as pairs/results.tsv, by the rules of PROTOCOL.md, B4.

Exact one-sided Clopper-Pearson bounds at 95%, and the number of contexts that find the defect with 95% probability at the lower bound of its rate.
No hits: insufficient evidence. For a third factor, Newcombe's interval of the difference between the two variants.
`depends on` is exploratory: the drawn choice that tells most about a hit, by a G test over its values with 20 contexts or more, if it is more than
three standard deviations from no effect. The types that a template draws aren't among the choices."""
import collections
import math
import pathlib
import re
import sys

here = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / "scripts"))
sys.dont_write_bytecode = True
import intervals

table = [l.split("\t") for l in (here / "pairs.tsv").read_text().splitlines()]
rows = {r[0]: dict(zip(table[0], r)) for r in table[1:]}
out = ["id\treport\trevision\tdriver\tvariant\tcontexts\tdrawn again\thits\twrong on H too\trate\tlower bound\tupper bound\tcontexts needed\tdepends on"]
hits_by = {}
for path in sorted(pathlib.Path(sys.argv[1]).glob("*.tsv")):
    lines = path.read_text().splitlines()
    identity, rev, on = re.match(r"# (\S+) on (\S+) (\w+)", lines[0]).groups()
    base = identity.split("@")[0]
    got = collections.defaultdict(list)
    for l in lines[2:]:
        variant, number, result, saw, want, choices = l.split("\t")
        got[variant].append((result, choices))
    for variant, runs in got.items():
        again = sum(r in ("refused", "differ") for r, _ in runs)
        kept = [(r, c) for r, c in runs if r not in ("refused", "differ")]
        hits = sum(r == "hit" for r, _ in kept)
        both = sum(r in ("wrong on H too", "only the revision") for r, _ in kept)
        n = len(kept)
        hits_by[(base, variant)] = (hits, n)
        low, high = intervals.rate_bounds(hits, n)
        need = intervals.contexts(hits, n) if hits else None
        best = ""
        if 0 < hits < n:
            by = collections.defaultdict(lambda: collections.defaultdict(lambda: [0, 0]))
            for r, c in kept:
                seen = collections.Counter(re.findall(r"(?:^|; )([a-z ]+)=", c))
                for label, value in re.findall(r"(?:^|; )([a-z ]+)=([^;]*(?:;(?! [a-z ]+=)[^;]*)*)", c):
                    if seen[label] == 1:
                        by[label][value.strip()][0] += r == "hit"
                        by[label][value.strip()][1] += 1
            told = []
            for label, values in by.items():
                values = {v: x for v, x in values.items() if x[1] >= 20}
                m, h = sum(x[1] for x in values.values()), sum(x[0] for x in values.values())
                if len(values) > 1 and 0 < h < m:
                    g = 2 * sum(o * math.log(o / e) for a, b in values.values() for o, e in ((a, b * h / m), (b - a, b * (m - h) / m)) if o > 0)
                    top, bottom = max(values, key=lambda v: values[v][0] / values[v][1]), min(values, key=lambda v: values[v][0] / values[v][1])
                    told.append(((g - len(values) + 1) / math.sqrt(2 * (len(values) - 1)), label, top, bottom, values))
            if told and max(told)[0] > 3:
                _, label, top, bottom, values = max(told)
                best = "%s: %s %d of %d, %s %d of %d" % ((label, top or "none") + tuple(values[top]) + (bottom or "none",) + tuple(values[bottom]))
        out.append("\t".join(str(x) for x in (identity, rows[base]["report"], rev, on, variant, n, again, hits, both, "%.1f%%" % (100 * hits / n), "%.2f%%" % (100 * low) if hits else "", "%.2f%%" % (100 * high), need if hits else "insufficient evidence", best)))
for base in sorted({b for b, v in hits_by if v}):
    (a, m), (b, n) = hits_by[(base, "with")], hits_by[(base, "without")]
    low, high = intervals.unpaired(a, m, b, n)
    out.append("# %s, third factor (%s): with it %d of %d, without %d of %d, difference %.1f points, 95%% interval %.1f to %.1f" % (base, rows[base]["third factor"], a, m, b, n, 100 * (a / m - b / n), 100 * low, 100 * high))
(here / "results.tsv").write_text("\n".join(out) + "\n")
if "--markdown" in sys.argv:
    print("| Defect | Report | First row | Second row | Hits | Lower bound | Contexts needed |\n| --- | --- | --- | --- | ---: | ---: | ---: |")
    for l in out[1:]:
        if l.startswith("D-"):
            c = l.split("\t")
            r = rows[c[0]]
            second = r["second row"] or "none"
            if c[4]:
                second += ". Third, %s: %s" % (c[4], r["third factor"])
            print("| %s | #%s | %s | %s | %s of %s | %s | %s |" % (c[0], c[1], r["first row"], second, c[7], c[5], c[10] or "none", c[12]))
else:
    print("\n".join(l.replace("\t", " | ") for l in out))
