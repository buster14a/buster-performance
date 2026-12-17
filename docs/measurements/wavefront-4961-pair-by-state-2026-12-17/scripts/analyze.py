#!/usr/bin/env python3
# analyze.py RAW...: classify every timed run of wf_bench --pair raw output by the label that ran before it (from run
# order over `first`, `warmup` and `sample` lines), leave round 0 out, and print, for each pair of arms (labels
# ARM_CORPUS, grouped by CORPUS), the second arm's after-itself and after-other ratios of medians to the first's.
import re
import statistics
import sys

line_re = re.compile(r'^(first|warmup|sample) (?:round=(\d+) )?(?:slot=\d+ )?label=(\S+)(?: prev=\S+ state=\S+)? wall_ns=(\d+)')

for path in sys.argv[1:]:
    prev = None
    corpora = {}
    order = []
    for line in open(path):
        m = line_re.match(line)
        if not m:
            continue
        kind, rnd, label, wall = m.group(1), m.group(2), m.group(3), int(m.group(4))
        corpus = label.split('_', 1)[1] if '_' in label else ''
        if corpus not in corpora:
            corpora[corpus] = {'arms': [], 'samples': {}}
            order.append(corpus)
        c = corpora[corpus]
        if label not in c['arms']:
            c['arms'].append(label)
        if kind != 'first' and int(rnd) > 0:
            state = 'self' if prev == label else 'other'
            c['samples'].setdefault((label, state), []).append(wall)
        prev = label
    for corpus in order:
        c = corpora[corpus]
        a, b = c['arms'][0], c['arms'][1]
        s = c['samples']
        med = lambda k: statistics.median(s[k]) if s.get(k) else float('nan')
        self_ratio = med((b, 'self')) / med((a, 'self'))
        other_ratio = med((b, 'other')) / med((a, 'other'))
        counts = ' '.join(f'{k[0]}:{k[1]}={len(v)}' for k, v in sorted(s.items()))
        print(f'{path.split("/")[-1]} {corpus:8s} self {self_ratio:.4f} other {other_ratio:.4f} | {counts}')
