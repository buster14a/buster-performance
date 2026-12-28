#!/usr/bin/env python3
"""plan.py WORK NINJA_LOG OUT [order=list|pre|dirfirst|preshare] [shares=count|weight|trace] [lanes=8] [sets=1] [rank=FILE] [trace=FILE]
A plan for the candidate. order: list (by path); pre (all units by their first includes); preshare (list's shares, each by first
includes); dirfirst (list's shares: a unit of each directory first, then the rest by first includes)."""
import os, sys, struct, corpus
work, log, out = sys.argv[1:4]; opt = dict(a.split('=', 1) for a in sys.argv[4:])
units = [l.rstrip('\n').split('\t') for l in open(f'{work}/units')]; n = len(units); lanes = int(opt.get('lanes', 8)); sets = int(opt.get('sets', 1))
rule = [l for l in open(f'{work}/build.ninja') if l.startswith('  command = ')][0].split()[2:]
flags = rule[1:rule.index('-MD')]
hashes = {}
for l in open(log):
    f = l.rstrip('\n').split('\t')
    if len(f) == 5: hashes[f[3]] = f[4]
size = [os.path.getsize(s) for s, _ in units]
weight = [24000 + 7 * s for s in size]
if opt.get('shares') == 'trace':
    raw = open(opt['trace'], 'rb').read()
    for u, _, a, b in struct.iter_unpack('<4I', raw): weight[u] = a + b
rank = list(range(n))
if 'rank' in opt:
    for r, u in enumerate(int(x) for x in open(opt['rank'])): rank[u] = r
order_kind = opt.get('order', 'list')
base = sorted(range(n), key=lambda u: rank[u]) if order_kind == 'pre' else list(range(n))
setof = [u * sets // n for u in range(n)] if sets > 1 else [0] * n
if opt.get('shares', 'weight') == 'count': cut = [n * k // lanes for k in range(lanes + 1)]
else:
    total = sum(weight); cut = [0]; acc = 0
    for i, u in enumerate(base):
        if len(cut) < lanes and acc + weight[u] / 2 >= total * len(cut) / lanes: cut.append(i)
        acc += weight[u]
    cut += [n] * (lanes + 1 - len(cut))
order = []
for k in range(lanes):
    part = base[cut[k]:cut[k + 1]]
    if order_kind in ('preshare', 'dirfirst'):
        first = []
        if order_kind == 'dirfirst':
            seen = {}
            for u in part:
                d = os.path.dirname(units[u][1])
                if d not in seen or weight[u] < weight[seen[d]]: seen[d] = u
            first = list(seen.values())
        rest = sorted((u for u in part if u not in set(first)), key=lambda u: (setof[u], rank[u]))
        part = first + rest
    order += part
text = bytearray(); at = {}
def s(t):
    if t not in at: at[t] = len(text); text.extend(t.encode() + b'\0')
    return at[t]
dirs = sorted({os.path.dirname(o) for _, o in units}); dno = {d: i for i, d in enumerate(dirs)}
body = b''
for u, (src, obj) in enumerate(units):
    h = int(hashes.get(obj, '0'), 16)
    body += struct.pack('<8I', s(src), s(obj), s(obj + '.d'), s('%x' % h), s('%x' % (h ^ 0xffffffffffffffff)), dno[os.path.dirname(obj)], setof[u], min(weight[u], 0xffffffff))
body += b''.join(struct.pack('<I', s(d)) for d in dirs)
args = []; ranges = []
for k in range(sets):
    a = flags + ([f'-DBUSTER_SET={k}'] if sets > 1 else []) + ['-MD', '-c']; ranges.append((len(args), len(a))); args += [s(x) for x in a]
body += b''.join(struct.pack('<2I', *r) for r in ranges) + struct.pack(f'<{len(args)}I', *args) + struct.pack(f'<{n}I', *order)
body += b''.join(struct.pack('<2I', cut[k], cut[k + 1] - cut[k]) for k in range(lanes))
open(out, 'wb').write(struct.pack('<8s8I', b'STEP0PL1', n, len(dirs), sets, lanes, len(args), len(text), 0, 0) + body + text)
touched = [len({os.path.dirname(units[u][1]) for u in order[cut[k]:cut[k + 1]]}) for k in range(lanes)]
print(f'{os.path.basename(out)}: {n} units, {len(dirs)} directories, {sets} sets, shares {[cut[k+1]-cut[k] for k in range(lanes)]}, directories a share {touched}, {"hashes missing!" if len(hashes) < n else "hashes ok"}')
