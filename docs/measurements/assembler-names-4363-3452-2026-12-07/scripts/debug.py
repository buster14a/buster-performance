# debug.py DEBUG.txt: the median and the least of each compiler's rounds of `assemble --timing` on sqlite3 by gcc -O2 -g.
import re, statistics, sys
rows = {}
for line in open(sys.argv[1]):
    fields = dict(re.findall(r'([a-z_]+)_ns=(\d+)', line))
    if fields:
        rows.setdefault(line.split()[0], []).append(fields)
print('| Compiler | Rounds | Parse ms, median | Least | Layout ms | Encode and link ms | Total ms, median | Least |')
print('| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
for compiler, rounds in rows.items():
    median = lambda key: statistics.median(int(r[key]) for r in rounds) / 1e6
    least = lambda key: min(int(r[key]) for r in rounds) / 1e6
    print(f'| {compiler} | {len(rounds)} | {median("parse"):.0f} | {least("parse"):.0f} | {median("layout"):.0f} | {median("encode_link"):.0f} | {median("total"):.0f} | {least("total"):.0f} |')
