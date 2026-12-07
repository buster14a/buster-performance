# gatetable.py LINES.txt...: gate2.sh's output, the one reader (head) against main's exact and vector paths, a library a
# row: the counts must agree, and the table is by bands of exports and references.
import re, statistics, sys
rows = {}
kind = None
problems = []
for path in sys.argv[1:]:
    for line in open(path):
        m = re.match(r"== (head|exact|vector) (\d+)", line)
        if m:
            kind = m.group(1)
            continue
        m = re.match(r"exit (\d+)", line)
        if m:
            if m.group(1) != '0':
                problems.append(f'{path}: {kind} exit {m.group(1)}')
            continue
        m = re.match(r"(\S+) (read|exact|vector|unread) (\d+) (\d+) ([\d.]+) ([\d.]+)$", line.strip())
        if m:
            row = rows.setdefault(m.group(1), {})
            if kind in row:
                problems.append(f'{m.group(1)}: {kind} twice')
            row[kind] = (m.group(2), int(m.group(3)), int(m.group(4)), float(m.group(5)), float(m.group(6)))
        elif line.strip():
            problems.append(f'{path}: {line.strip()[:100]}')
complete = {k: v for k, v in rows.items() if len(v) == 3}
for k, v in rows.items():
    if len(v) != 3:
        problems.append(f'{k}: only {sorted(v)}')
    elif not (v['head'][0] == 'read' and v['head'][1:3] == v['exact'][1:3] == v['vector'][1:3]):
        problems.append(f'{k}: counts differ {v}')
print(f'{len(rows)} libraries, {len(complete)} with all three')
bands = [(0, 3), (4, 7), (8, 15), (16, 31), (32, 63), (64, 127), (128, 255), (256, 1023), (1024, 4095), (4096, 10**9)]
print('| Exports and references | Libraries | Head cycles, median | Exact, median | Vector, median | Head / exact: least | Median | Most | Slower than exact | Head / vector: least | Median | Most | Slower than vector |')
print('| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
for low, high in bands:
    band = [v for v in complete.values() if low <= v['head'][1] + v['head'][2] <= high]
    if band:
        e = [v['head'][3] / v['exact'][3] for v in band]
        w = [v['head'][3] / v['vector'][3] for v in band]
        label = f'{low}–{high}' if high < 10**9 else f'{low} and more'
        print(f"| {label} | {len(band)} | {statistics.median(v['head'][3] for v in band):,.0f} | {statistics.median(v['exact'][3] for v in band):,.0f} | {statistics.median(v['vector'][3] for v in band):,.0f} | {min(e):.3f} | {statistics.median(e):.3f} | {max(e):.3f} | {sum(1 for x in e if x > 1)} | {min(w):.3f} | {statistics.median(w):.3f} | {max(w):.3f} | {sum(1 for x in w if x > 1)} |")
e = sorted(((v['head'][3] / v['exact'][3], k, v) for k, v in complete.items()), reverse=True)
print('\nClosest to the exact path:')
for ratio, k, v in e[:8]:
    print(f"  {ratio:.3f} {k} {v['head'][1]}+{v['head'][2]} head {v['head'][3]} exact {v['exact'][3]} vector {v['vector'][3]}")
w = sorted(((v['head'][3] / v['vector'][3], k, v) for k, v in complete.items()), reverse=True)
print('Closest to the vector path:')
for ratio, k, v in w[:8]:
    print(f"  {ratio:.3f} {k} {v['head'][1]}+{v['head'][2]} head {v['head'][3]} exact {v['exact'][3]} vector {v['vector'][3]}")
print(f'\n{len(problems)} problems')
for p in problems[:20]:
    print(' ', p)
