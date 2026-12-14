#!/usr/bin/env python3
# ibsretire.py COMM PREFIX...: ibsop.sh's op samples again, for what a mispredicted branch leaves unfinished. A
# sample has the cycles from its op's completion to its retirement. An op retires when every older op has completed,
# and no sooner than 5 cycles after its own completion (depth.c's mispredicted jumps, which nothing outlasts, read 5).
# So completion to retirement, less 5, is how long older work was still under way when the branch was found out:
# 0 for a branch that is the last of the work before it to finish, whose restart leaves the reorder buffer empty.
# Printed: that time's distribution for mispredicted branches, by their wait from dispatch to completion, by part of
# the tape path and by function; and the two ends between which a misprediction's cost lies, as behind.c gives them:
# wait + 14 where the right path waits for none of that older work (its chain begun anew in each block: 23.1 to 24.3
# cycles at every length of chain, for a wait of 9), and 19 less the time older work outlasts the branch where the
# right path waits for all of it (its chain carried: 14.2 cycles where this script reads 5.0), never more than the
# first and never less than nothing.
import lzma, sys, collections, statistics
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from parts import part
comm = sys.argv[1]
FLOOR = 5
RESTART = 19
rows = []
for prefix in sys.argv[2:]:
    syms = [l.split() for l in lzma.open(prefix + '.syms.xz', 'rt')]
    raw = [l.split() for l in lzma.open(prefix + '.raw.xz', 'rt')]
    recs = []; cur = None
    for k, v in raw:
        if k == 'ibs_op_ctl:': cur = {}; recs.append(cur)
        elif cur is not None: cur[k] = int(v, 16)
    assert len(recs) == len(syms), (prefix, len(recs), len(syms))
    for s, r in zip(syms, recs):
        if s[0] != comm or len(s[1]) > 12 or 'ibs_op_data:' not in r: continue
        d = r['ibs_op_data:']
        comp, tag = d & 0xffff, (d >> 16) & 0xffff
        rows.append((s[2].split('+')[0] if len(s) > 2 else '?', tag - comp, max(0, comp - FLOOR), (d >> 37) & 1, (d >> 36) & 1))
def q(v, f): return sorted(v)[min(len(v) - 1, int(f * len(v)))]
def line(label, v, extra=''):
    if not v: return '%-42s %7d' % (label, 0)
    h = collections.Counter(0 if x <= 1 else 1 if x <= 4 else 2 if x <= 8 else 3 if x <= 13 else 4 for x in v)
    return '%-42s %7d %7.1f %5d %5d %5d %5d   %s%s' % (label, len(v), statistics.mean(v), q(v, 0.25), q(v, 0.5), q(v, 0.75), q(v, 0.9), ' '.join('%5.1f' % (100 * h[i] / len(v)) for i in range(5)), extra)
mis = [r for r in rows if r[3] and r[4]]; hit = [r for r in rows if r[3] and not r[4]]
print('%d samples of %s, %d of mispredicted branches' % (len(rows), comm, len(mis)))
print('cycles older work outlasts the op (completion to retirement, less %d)' % FLOOR)
print('%-42s %7s %7s %5s %5s %5s %5s   share at 0-1, 2-4, 5-8, 9-13, 14+ cycles' % ('', 'samples', 'mean', '25%', '50%', '75%', '90%'))
print(line('mispredicted branches', [r[2] for r in mis]))
print(line('predicted branches', [r[2] for r in hit]))
print(line('every op', [r[2] for r in rows]))
print()
print('mispredicted branches, by their wait from dispatch to completion')
for lo, hi in ((0, 8), (9, 9), (10, 12), (13, 16), (17, 22), (23, 32), (33, 99999)):
    print(line('  a wait of %d to %d' % (lo, hi) if hi < 99999 else '  a wait of %d or more' % lo, [r[2] for r in mis if lo <= r[1] <= hi]))
print()
print('mispredicted branches, by part and by function; then their wait, and the two ends of a misprediction\'s cost')
def ends(v): return '   wait %5.1f   %5.1f to %5.1f' % (statistics.mean([r[1] for r in v]), statistics.mean([min(r[1] + 14, max(0, RESTART - r[2])) for r in v]), statistics.mean([r[1] + 14 for r in v])) if v else ''
byp = collections.defaultdict(list); byf = collections.defaultdict(list)
for r in mis: byp[part(r[0])].append(r); byf[r[0]].append(r)
gen = [r for k, v in byp.items() if k.startswith('generator') for r in v]; fro = [r for k, v in byp.items() if k.startswith('front') for r in v]
print(line('all', [r[2] for r in mis], ends(mis)))
print(line('the generator', [r[2] for r in gen], ends(gen))); print(line('the front', [r[2] for r in fro], ends(fro)))
for k, v in sorted(byp.items(), key=lambda kv: -len(kv[1])): print(line(k[:42], [r[2] for r in v], ends(v)))
print()
for k, v in sorted(byf.items(), key=lambda kv: -len(kv[1]))[:20]: print(line(k[:42], [r[2] for r in v], ends(v)))
