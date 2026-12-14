#!/usr/bin/env python3
# ibsop.py COMM REPS PERIOD PREFIX...: ibsop.sh's op samples (PREFIX.syms.xz and PREFIX.raw.xz, summed over the
# prefixes) of the process COMM: for retired branches, mispredicted and not, the cycles from an op's dispatch (its
# tag) to its completion, which for a branch is when it is resolved; then the same by the part of the tape path and
# by function, and what the loads say (first-level misses and their latency, values forwarded from a store).
# A sample stands for PERIOD dispatched ops over REPS runs.
import lzma, sys, collections, statistics
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from parts import part
comm, reps, period = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
rows = []
for prefix in sys.argv[4:]:
    syms = [l.split() for l in lzma.open(prefix + '.syms.xz', 'rt')]
    raw = [l.split() for l in lzma.open(prefix + '.raw.xz', 'rt')]
    recs = []; cur = None
    for k, v in raw:
        if k == 'ibs_op_ctl:': cur = {}; recs.append(cur)
        elif cur is not None: cur[k] = int(v, 16)
    assert len(recs) == len(syms), (prefix, len(recs), len(syms))
    for s, r in zip(syms, recs):
        if s[0] != comm or len(s[1]) > 12 or 'ibs_op_data:' not in r: continue
        d = r['ibs_op_data:']; d3 = r.get('ibs_op_data3:', 0)
        comp, tag = d & 0xffff, (d >> 16) & 0xffff
        rows.append((s[2].split('+')[0] if len(s) > 2 else '?', tag - comp, comp, (d >> 37) & 1, (d >> 36) & 1, (d >> 35) & 1, (d >> 34) & 1, d3 & 1, (d3 >> 1) & 1, (d3 >> 7) & 1, (d3 >> 12) & 1, (d3 >> 32) & 0xffff))
scale = period / reps
def q(v, f): return sorted(v)[min(len(v) - 1, int(f * len(v)))]
def line(label, v, extra=''):
    if not v: return '%-46s %9d' % (label, 0)
    h = collections.Counter(0 if x <= 2 else 1 if x <= 5 else 2 if x <= 10 else 3 if x <= 20 else 4 if x <= 40 else 5 for x in v)
    return '%-46s %9d %9.3f %8.1f %6d %6d %6d %6d   %s%s' % (label, len(v), len(v) * scale / 1e6, statistics.mean(v), q(v, 0.25), q(v, 0.5), q(v, 0.75), q(v, 0.9), ' '.join('%5.1f' % (100 * h[i] / len(v)) for i in range(6)), extra)
print('%d samples of %s, each %d dispatched ops over %d runs: %.2f M retired ops a run sampled' % (len(rows), comm, period, reps, len(rows) * scale / 1e6))
print('cycles from dispatch to completion')
print('%-46s %9s %9s %8s %6s %6s %6s %6s   %s' % ('', 'samples', 'M a run', 'mean', '25%', '50%', '75%', '90%', 'share at 0-2, 3-5, 6-10, 11-20, 21-40, 41+ cycles'))
mis = [r for r in rows if r[3] and r[4]]; hit = [r for r in rows if r[3] and not r[4]]
print(line('mispredicted branches', [r[1] for r in mis]))
print(line('  taken', [r[1] for r in mis if r[5]]))
print(line('  not taken', [r[1] for r in mis if not r[5]]))
print(line('branches predicted', [r[1] for r in hit]))
print(line('loads', [r[1] for r in rows if r[7]]))
print(line('  that missed the first-level cache', [r[1] for r in rows if r[7] and r[9]]))
print(line('  that took their value from a store', [r[1] for r in rows if r[7] and r[10]]))
print(line('stores', [r[1] for r in rows if r[8] and not r[7]]))
print(line('every op', [r[1] for r in rows]))
lm = [r for r in rows if r[7] and r[9]]
if lm:
    print()
    print('loads that missed the first-level cache, by the miss\'s latency (a latency over 200 cycles is kept apart: nearly all of those read 3,800)')
    print('%-46s %9s %9s %8s %8s %12s %10s' % ('', 'samples', 'M a run', 'median', 'mean', 'summed, M', 'over 200'))
    def missline(label, v):
        ok = sorted(x[11] for x in v if x[11] <= 200)
        return '%-46s %9d %9.3f %8d %8.1f %12.2f %10.3f' % (label, len(v), len(v) * scale / 1e6, ok[len(ok) // 2] if ok else 0, statistics.mean(ok) if ok else 0, sum(ok) * scale / 1e6, (len(v) - len(ok)) * scale / 1e6)
    print(missline('all', lm))
    bym = collections.defaultdict(list)
    for r in lm: bym[part(r[0])].append(r)
    for k, v in sorted(bym.items(), key=lambda kv: -len(kv[1])): print(missline(k, v))
    byg = collections.defaultdict(list)
    for r in lm: byg[r[0]].append(r)
    for k, v in sorted(byg.items(), key=lambda kv: -len(kv[1]))[:10]: print(missline('  ' + k[:43], v))
print('completion to retirement, mean cycles: mispredicted branches %.1f, predicted %.1f, every op %.1f' % (statistics.mean([r[2] for r in mis]) if mis else 0, statistics.mean([r[2] for r in hit]) if hit else 0, statistics.mean([r[2] for r in rows])))
print()
print('mispredicted branches by part')
byp = collections.defaultdict(list); byf = collections.defaultdict(list)
for r in mis: byp[part(r[0])].append(r[1]); byf[r[0]].append(r[1])
gen = [x for k, v in byp.items() if k.startswith('generator') for x in v]; fro = [x for k, v in byp.items() if k.startswith('front') for x in v]
print(line('the generator', gen)); print(line('the front', fro))
for k, v in sorted(byp.items(), key=lambda kv: -len(kv[1])): print(line(k, v))
print()
print('mispredicted branches by function')
for k, v in sorted(byf.items(), key=lambda kv: -len(kv[1]))[:24]: print(line(k[:45], v))
