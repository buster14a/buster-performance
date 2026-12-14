#!/usr/bin/env python3
# ibs_hot.py SYMS.xz RAW.xz COMM REPS PERIOD BLOCKS.npz MAIN-LINK TRACE-LINK: the fetch samples (IBS) of a compile by how
# often the trace of one compile enters the basic block a fetch is in: where the fetches that wait for the second-level
# cache are. The samples are of main's build and the block counts of the trace's build, whose functions after the
# study's hook lie 0x140 further on; the functions' addresses in the two links give each sample its block.
import lzma, re, sys, collections, subprocess, bisect
import numpy as np
syms_path, raw_path, comm, reps, period, blocks_path, main_link, trace_link = sys.argv[1:9]
reps = int(reps); period = int(period)
def table(link):
    t = {}
    for l in subprocess.run(['nm', link], capture_output=True, text=True).stdout.splitlines():
        a = l.split()
        if len(a) == 3 and a[1] in 'tT': t.setdefault(a[2], []).append(int(a[0], 16))
    return t
tm = table(main_link); tt = table(trace_link)
z = np.load(blocks_path)
starts = z['starts']; entered = z['entered']
sizes = np.diff(np.append(starts, starts[-1] + 64))
lo = min(tt['c_tape_try_compile']); hi = min(tt['c_tape_try_compile_g'])
# main's address -> the trace build's: by the function the sample's symbol names
syms = [l.split() for l in lzma.open(syms_path, 'rt')]
raw = [l for l in lzma.open(raw_path, 'rt') if l.startswith('MaxCnt')]
assert len(syms) == len(raw)
scale = period / reps
classes = ['not in the unit', 'never entered in the trace', '1 to 63 times', '64 to 1,023', '1,024 to 16,383', '16,384 or more']
def cls(count):
    return 1 if count == 0 else 2 if count < 64 else 3 if count < 1024 else 4 if count < 16384 else 5
kinds = ['op cache hit', 'op cache miss, instruction cache hit', 'both missed, from L2: completed', 'both missed, from L2: aborted', 'from beyond L2']
n = collections.Counter(); lat = collections.Counter(); total = 0
for s, r in zip(syms, raw):
    if s[0] != comm or len(s[1]) > 12: continue
    f = dict(re.findall(r'(\w+)\s+(\d+)', r))
    oc = int(f['FetchOcMiss']); ic = int(f['IcMiss']); l2 = int(f.get('L2Miss', 0)); comp = int(f['Comp'])
    kind = 0 if not oc else 1 if not ic else 4 if l2 else 2 if comp else 3
    a = int(s[1], 16); c = 0
    if len(s) > 2 and '+' in s[2]:
        name, off = s[2].rsplit('+', 1)
        cm = sorted(tm.get(name, [])); ct = sorted(tt.get(name, []))
        hit = [j for j, x in enumerate(cm) if a - x == int(off, 16)]
        if len(hit) == 1 and len(cm) == len(ct):
            b = ct[hit[0]] + int(off, 16)
            if lo <= b < hi:
                i = bisect.bisect_right(starts, b) - 1
                c = cls(int(entered[i])) if i >= 0 else 1
    n[(kind, c)] += 1; lat[(kind, c)] += int(f['Lat']); total += 1
print('fetches a compile, millions, by how often the trace enters the block (%d samples, each %g fetches a compile)' % (total, scale))
print('%-40s' % 'kind of fetch' + ''.join('%18s' % c[:17] for c in classes) + '%10s' % 'all')
for k, kind in enumerate(kinds):
    row = [n[(k, c)] * scale / 1e6 for c in range(6)]
    print('%-40s' % kind + ''.join('%18.3f' % x for x in row) + '%10.3f' % sum(row))
print('\nlatency summed, million cycles a compile')
for k, kind in enumerate(kinds):
    row = [lat[(k, c)] * scale / 1e6 for c in range(6)]
    print('%-40s' % kind + ''.join('%18.3f' % x for x in row) + '%10.3f' % sum(row))
# the unit's bytes by class
by = collections.Counter(); ins = collections.Counter()
for i in range(len(starts)):
    by[cls(int(entered[i]))] += int(sizes[i]) if sizes[i] < 4096 else 0
print('\nbytes of the unit\'s blocks by class: ' + ', '.join('%s: %.1f KB' % (classes[c], by[c] / 1024) for c in range(1, 6)))
