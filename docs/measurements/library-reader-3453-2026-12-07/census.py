# census.py CENSUS.txt: benchmark-import's library lines, vector against exact by cycles, in bands of symbol count.
import re, statistics, sys
rows = []
lines = open(sys.argv[1]).read().split('\n')
for i, line in enumerate(lines):
    m = re.match(r"(\S+): (\d+) bytes, (\d+) exports, (\d+) references, (\d+) versions", line)
    if m and i + 2 < len(lines):
        v = re.match(r"\s+vector\s+([\d.]+) µs\s+[\d.]+ ns/name\s+([\d.]+) cycles/name\s+([\d.]+) instructions", lines[i + 1])
        e = re.match(r"\s+exact\s+([\d.]+) µs\s+[\d.]+ ns/name\s+([\d.]+) cycles/name\s+([\d.]+) instructions", lines[i + 2])
        if v and e:
            names = int(m.group(3)) + int(m.group(4))
            scale = names if names else 1
            rows.append((names, float(v.group(2)) * scale, float(e.group(2)) * scale, float(v.group(1)), float(e.group(1)), m.group(1)))
bands = [(0, 0), (1, 3), (4, 7), (8, 15), (16, 31), (32, 63), (64, 127), (128, 255), (256, 1023), (1024, 4095), (4096, 10**9)]
print(f'{len(rows)} libraries')
print('| Exports and references | Libraries | Vector cycles, median | Exact cycles, median | Vector / exact: least | Median | Most | Slower on the vector path |')
print('| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
for low, high in bands:
    band = [r for r in rows if low <= r[0] <= high]
    if band:
        ratios = [r[1] / r[2] for r in band]
        label = f'{low}' if low == high else f'{low}–{high}' if high < 10**9 else f'{low} and more'
        print(f'| {label} | {len(band)} | {statistics.median(r[1] for r in band):,.0f} | {statistics.median(r[2] for r in band):,.0f} | {min(ratios):.3f} | {statistics.median(ratios):.3f} | {max(ratios):.3f} | {sum(1 for x in ratios if x > 1)} |')
