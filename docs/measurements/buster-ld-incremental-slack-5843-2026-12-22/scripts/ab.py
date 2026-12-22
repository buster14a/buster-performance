#!/usr/bin/env python3
# The plain A/B: each round's mean over the copies of each binary, head over base, the median over the rounds and a
# bootstrap's 95% interval of it. usage: ab.py results/ab/*.tsv
import random, statistics, sys, collections, re
random.seed(1)
rows = collections.OrderedDict()
for path in sys.argv[1:]:
    name = re.sub(r"\.[^.]*\.tsv$", "", path.split("/")[-1])
    rounds = collections.defaultdict(lambda: collections.defaultdict(list))
    for line in open(path):
        c = line.split("\t")
        if c[0][:4] in ("base", "head"):
            assert c[-1].strip() == "0", line
            rounds[int(c[1])][c[0][:4]].append(float(c[2]))
    rows.setdefault(name, []).extend(r for r in rounds.values())
print("| Input, mode | rounds | main ms | head ms | head/main | 95% interval |\n| --- | ---: | ---: | ---: | ---: | --- |")
for name, rs in rows.items():
    m = lambda r, a: statistics.fmean(r[a])
    ratios = [m(r, "head") / m(r, "base") for r in rs]
    boot = sorted(statistics.median(random.choices(ratios, k=len(ratios))) for _ in range(2000))
    b, h = (statistics.median(x for r in rs for x in r[a]) / 1000 for a in ("base", "head"))
    print(f"| {name} | {len(rs)} | {b:.3f} | {h:.3f} | {statistics.median(ratios):.4f} | {(boot[50]-1)*100:+.2f}% to {(boot[1949]-1)*100:+.2f}% |")
