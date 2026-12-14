#!/usr/bin/env python3
# ibssites.py COMM COUNT PREFIX... [--dis FILE]: ibsop.sh's op samples of mispredicted branches by address, for the
# COUNT functions with most of them. A site is one branch instruction (for a compare and jump that the processor
# fuses, the compare's address). For each site: its sampled branches and how many were taken, its mispredicted
# branches and how many of those were taken, their wait from dispatch to completion, and how long older work was
# still under way when they were found out (completion to retirement, less 5: ibsretire.py's). A site that
# mispredicts and is taken every time is an indirect jump (a conditional branch that mispredicts is taken in some of
# its samples and not in others); with --dis, a disassembly of the compiler (llvm-objdump -d --no-show-raw-insn), the
# instruction is printed too. A sample is 125 ops a compile (one op in 250,000 over 2,000 compiles).
# The two ends of a misprediction's cost are ibsretire.py's; "saved" is what the group's mispredictions would cost
# less with every wait at 6.1 cycles (a branch whose inputs are ready when it is dispatched), at the higher price
# and at the lower.
import lzma, sys, collections, statistics, re
a = sys.argv[1:]
comm, count = a[0], int(a[1]); prefixes = []; dis = None
i = 2
while i < len(a):
    if a[i] == '--dis': dis = a[i + 1]; i += 2
    else: prefixes.append(a[i]); i += 1
FLOOR, RESTART, LEAST, PER = 5, 19, 6.1, 125
text = {}; following = {}
if dis:
    last = None
    for l in open(dis):
        m = re.match(r'\s*([0-9a-f]+):\s+(.*)', l)
        if not m: continue
        ip = int(m.group(1), 16); text[ip] = ' '.join(m.group(2).split())
        if last is not None: following[last] = ip
        last = ip
sites = collections.defaultdict(lambda: [0, 0, 0, 0, [], []])   # (function, ip) -> branches, taken, mispredicted, of those taken, waits, overhangs
total = 0
for prefix in prefixes:
    syms = [l.split() for l in lzma.open(prefix + '.syms.xz', 'rt')]
    raw = [l.split() for l in lzma.open(prefix + '.raw.xz', 'rt')]
    recs = []; cur = None
    for k, v in raw:
        if k == 'ibs_op_ctl:': cur = {}; recs.append(cur)
        elif cur is not None: cur[k] = int(v, 16)
    assert len(recs) == len(syms), (prefix, len(recs), len(syms))
    for s, r in zip(syms, recs):
        if s[0] != comm or len(s[1]) > 12 or 'ibs_op_data:' not in r or len(s) < 3: continue
        d = r['ibs_op_data:']
        if not (d >> 37) & 1: continue
        comp, tag = d & 0xffff, (d >> 16) & 0xffff
        taken, misp = (d >> 35) & 1, (d >> 36) & 1
        e = sites[(s[2].split('+')[0], int(s[1], 16))]
        e[0] += 1; e[1] += taken
        if misp:
            total += 1
            e[2] += 1; e[3] += taken; e[4].append(tag - comp); e[5].append(max(0, comp - FLOOR))
def low(w, o): return min(w + 14, max(0, RESTART - o))
def summary(label, group):
    w = [x for e in group for x in e[4]]; o = [x for e in group for x in e[5]]
    if not w: return '  %-34s %4d sites' % (label, len(group))
    n = len(w) * PER / 1e3
    hi = statistics.mean([x + 14 for x in w]); lo = statistics.mean([low(x, y) for x, y in zip(w, o)])
    save_hi = statistics.mean([max(0, x - LEAST) for x in w])
    save_lo = statistics.mean([low(x, y) - low(min(x, LEAST), y + max(0, x - LEAST)) for x, y in zip(w, o)])
    return '  %-34s %4d sites %6.1f K a compile  wait %5.1f  last to finish %3.0f%%  cost %5.2f to %5.2f M  saved %5.2f to %5.2f M' % (label, len(group), n, statistics.mean(w), 100 * sum(1 for x in o if x <= 1) / len(o), n * lo / 1e3, n * hi / 1e3, n * save_lo / 1e3, n * save_hi / 1e3)
def instruction(ip):
    t = text.get(ip, '')
    if t and not re.match(r'j|call|ret', t) and ip in following: t += ' ; ' + text.get(following[ip], '')
    return t
byf = collections.defaultdict(dict)
for (f, ip), e in sites.items(): byf[f][ip] = e
print('%d mispredicted branches sampled in %s: %.0f K a compile' % (total, comm, total * PER / 1e3))
for f, s in sorted(byf.items(), key=lambda kv: -sum(e[2] for e in kv[1].values()))[:count]:
    mis = [e for e in s.values() if e[2]]
    jumps = [e for e in mis if e[2] >= 3 and e[3] == e[2] and e[1] == e[0]]
    conditional = [e for e in mis if e[2] >= 3 and not (e[3] == e[2] and e[1] == e[0])]
    few = [e for e in mis if e[2] < 3]
    print()
    print(summary(f, mis).strip())
    print(summary('taken every time (indirect jumps)', jumps))
    print(summary('taken in some (conditional)', conditional))
    print(summary('one or two samples', few))
    print('  %-10s %8s %6s %6s %6s %6s %7s' % ('site', 'branches', 'taken', 'misp.', 'taken', 'wait', 'outlast'))
    for ip, e in sorted(s.items(), key=lambda kv: -kv[1][2])[:16]:
        if e[2] < 3: break
        print('  %-10x %8d %6d %6d %6d %6.1f %7.1f  %s' % (ip, e[0], e[1], e[2], e[3], statistics.mean(e[4]), statistics.mean(e[5]), instruction(ip)))
