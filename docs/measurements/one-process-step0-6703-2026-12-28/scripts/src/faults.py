#!/usr/bin/env python3
"""faults.py OUT CMD...: which pages of an engine's memory are read before they are written, from the kernel's page fault events (root)."""
import sys, subprocess, re, collections, os
TR = '/sys/kernel/tracing/'
def w(f, s): open(TR + f, 'w').write(s)
out, cmd = sys.argv[1], sys.argv[2:]
w('tracing_on', '0'); w('buffer_size_kb', '32768'); w('trace', ''); w('events/exceptions/page_fault_user/filter', 'common_pid != 0'); w('events/exceptions/page_fault_user/enable', '1'); w('tracing_on', '1')
r = subprocess.run(cmd, capture_output=True, text=True); w('tracing_on', '0'); w('events/exceptions/page_fault_user/enable', '0')
regions = [tuple(int(x, 16 if i == 1 else 10) for i, x in enumerate(l.split()[1:])) for l in r.stderr.split('\n') if l.startswith('region ')]
if r.returncode or not regions: sys.exit('failed: ' + r.stderr[:300])
first, kinds, moved, outside = {}, collections.Counter(), collections.defaultdict(set), 0
for l in open(TR + 'trace'):
    m = re.search(r'^\s*(\S+?)-(\d+).*page_fault_user: address=(\S+) .*error_code=(0x\w+)', l)
    if not m or not m[1].startswith('probe'): continue
    a = m[3]; e = int(m[4], 16); kinds[e] += 1
    if not a.startswith('0x'): continue
    a = int(a, 16) >> 12
    if e == 4: first.setdefault(a, 'read')
    elif e == 6: first.setdefault(a, 'write')
    elif e == 7:
        hit = [g for g in regions if g[1] >> 12 <= a < (g[1] + g[2]) >> 12]
        if hit: moved[(hit[0][2], hit[0][3], a - (hit[0][1] >> 12))].add(hit[0][0])
        else: outside += 1
print('faults by kind:', {hex(k): v for k, v in kinds.items()}, '| replaced pages in regions', sum(len(v) for v in moved.values()), 'elsewhere', outside)
by = collections.Counter(); 
for (size, nth, page), lanes in moved.items(): by[(size, nth)] += len(lanes)
for k, v in sorted(by.items()): print(f'  region of {k[0]} bytes, no. {k[1]}: {v}')
with open(out, 'w') as f:
    keys = sorted(k for k, v in moved.items()); i = 0
    while i < len(keys):
        s, n, p = keys[i]; c = 1
        while i + c < len(keys) and keys[i + c] == (s, n, p + c): c += 1
        f.write(f'{s} {n} {p} {c}\n'); i += c
