# Summarize cold.sh logs: medians per arm of ns, cycles, instructions, branches and misses of the single cold call,
# each arm's against base.
import re, statistics, sys
for path in sys.argv[1:]:
    rows = {}
    for line in open(path):
        m = re.match(r'(\w+) link_check-cold: (.*)', line)
        if m:
            f = m.group(2).split()
            rows.setdefault(m.group(1), []).append(dict(zip(f[0::2], f[1::2])))
    print(path, {t: len(r) for t, r in rows.items()})
    for key in ('ns', 'cycles', 'instructions', 'branches', 'misses'):
        meds = {t: statistics.median(int(r[key]) for r in rs) for t, rs in rows.items()}
        line = f"  {key:12}"
        for t in rows:
            line += f"  {t} {meds[t]:>10,.0f}"
            if t != 'base' and 'base' in meds:
                line += f" ({meds[t] / meds['base']:.4f})"
        print(line)
