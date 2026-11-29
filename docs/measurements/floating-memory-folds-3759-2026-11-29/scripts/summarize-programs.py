#!/usr/bin/env python3
# summarize-programs.py TIME-RUNS-OUTPUT...: per file, each placement's (link order's or padding's) median user cycles
# and instructions for base and head, the paired head/base log ratio per placement, and their mean with a 95% t interval
# over the placements (independent layouts, not runs).
import re, sys, math, statistics, collections
T = {2: 12.706, 3: 4.303, 4: 3.182, 5: 2.776, 6: 2.571, 7: 2.447, 8: 2.365, 9: 2.306, 10: 2.262, 11: 2.228, 12: 2.201, 16: 2.131}
for path in sys.argv[1:]:
    cyc = collections.defaultdict(list)
    ins = collections.defaultdict(list)
    for line in open(path):
        m = re.match(r'run \d+ list \d+ (\w+) placement (\d+): .* (\d+) user cycles, (\d+) instructions, status (\d+)', line)
        if m:
            cyc[(m.group(1), int(m.group(2)))].append(int(m.group(3)))
            ins[(m.group(1), int(m.group(2)))].append(int(m.group(4)))
    places = sorted({p for _, p in cyc})
    logs = [math.log(statistics.median(cyc[('head', p)]) / statistics.median(cyc[('base', p)])) for p in places]
    n = len(logs)
    mean = statistics.mean(logs)
    half = T.get(n, 2.0) * statistics.stdev(logs) / math.sqrt(n) if n > 1 else float('nan')
    bi = statistics.median([statistics.median(ins[('base', p)]) for p in places])
    hi = statistics.median([statistics.median(ins[('head', p)]) for p in places])
    bc = statistics.median([statistics.median(cyc[('base', p)]) for p in places])
    hc = statistics.median([statistics.median(cyc[('head', p)]) for p in places])
    name = path.rsplit('/', 1)[-1].replace('.txt', '')
    print(f'{name:28} {n:2} placements  cycles base {bc/1e6:8.3f} M head {hc/1e6:8.3f} M  paired {100*(math.exp(mean)-1):+6.2f}% '
          f'[{100*(math.exp(mean-half)-1):+6.2f}%, {100*(math.exp(mean+half)-1):+6.2f}%]  per placement {min(logs)*100:+.2f}..{max(logs)*100:+.2f}%  '
          f'instructions {100*(hi/bi-1):+.3f}%  head lower in {sum(1 for l in logs if l < 0)}/{n}')
