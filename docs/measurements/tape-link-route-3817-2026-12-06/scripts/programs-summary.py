#!/usr/bin/env python3
# programs-summary.py LOG: measure-tier1-programs' measured runs in LOG (harness-job.sh's tier1-programs.log), each
# program's median wall time by each build (ms), the tape path's against Tier 0's, and both builds' cycles and
# instructions (M).
import collections
import statistics
import sys

runs = collections.defaultdict(list)
for line in open(sys.argv[1]):
    f = line.rstrip('\n').split('\t')
    if f[0] == 'tier1-programs-run' and f[1] == 'measured':
        runs[(f[4], f[5])].append((int(f[6]), int(f[7]), int(f[8])))
programs = ['speedtest1', 'calls', 'tables', 'strings', 'arithmetic', 'closures']
builds = ['tier0', 'tape', 'tier1', 'clang0', 'clang2', 'tcc']
print('| program | runs | Tier 0 | the tape path | tape / Tier 0 | --tier1 | clang -O0 | clang -O2 | tcc | cycles M, Tier 0 and tape | instructions M, Tier 0 and tape |')
print('|---|---:|---:|---:|---:|---:|---:|---:|---:|---|---|')
total = collections.Counter()
for p in programs:
    row = [statistics.median(x[0] for x in runs[(p, b)]) / 1e6 for b in builds]
    if p != 'speedtest1':
        for b, m in zip(builds, row):
            total[b] += m
    c = [statistics.median(x[1] for x in runs[(p, b)]) / 1e6 for b in ('tier0', 'tape')]
    n = [statistics.median(x[2] for x in runs[(p, b)]) / 1e6 for b in ('tier0', 'tape')]
    print('| %s | %d | %.3f | %.3f | %.3f | %.3f | %.3f | %.3f | %.3f | %.1f, %.1f | %.1f, %.1f |' % (
        p, len(runs[(p, 'tape')]), row[0], row[1], row[1] / row[0], row[2], row[3], row[4], row[5], c[0], c[1], n[0], n[1]))
print('| Lua, the five | | %.1f | %.1f | %.3f | %.1f | %.1f | %.1f | %.1f | | |' % (
    total['tier0'], total['tape'], total['tape'] / total['tier0'], total['tier1'], total['clang0'], total['clang2'], total['tcc']))
