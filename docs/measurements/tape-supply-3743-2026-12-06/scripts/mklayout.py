#!/usr/bin/env python3
# mklayout.py TRACE.t32 LINK BBMAP.txt OUT-PREFIX [MIN-COUNT [MODE [SEED]]]: a layout of the tape unit's code from a compile's
# instruction trace. LINK is the traced executable's link (for its functions' addresses), BBMAP.txt is
# `llvm-readobj --bb-addr-map` of the unit's object compiled with -fbasic-block-address-map (the same code). Writes
#   OUT-PREFIX.clusters   clang's -fbasic-block-sections=list= file: a function's blocks that ran at least MIN-COUNT
#                         times, in chains along the transfers taken most, the entry first; the rest go to .text.split
#   OUT-PREFIX.order      the functions with such blocks, the order their hot sections are linked in
#   OUT-PREFIX.txt        what the trace says of the unit's blocks
# MODE: chains (the default; the layout described above), random-chains (the same chains, in random order after the
# entry's: the same fall-throughs on other lines), shuffled (the same blocks in random order after the entry: every
# fall-through a jump). The trace's block counts are kept beside the trace (TRACE.blocks.npz) for the next run.
import os, random, re, subprocess, sys, collections
import numpy as np
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from parts import part
trace_path, link, bbmap_path, out = sys.argv[1:5]
min_count = int(sys.argv[5]) if len(sys.argv) > 5 else 1
mode = sys.argv[6] if len(sys.argv) > 6 else 'chains'
seed = int(sys.argv[7]) if len(sys.argv) > 7 else 1
assert mode in ('chains', 'random-chains', 'shuffled')
rng = random.Random(seed)

# the unit's functions and blocks
funcs = collections.OrderedDict()
name = None
for l in open(bbmap_path):
    m = re.match(r'\s+Name: (\S+)', l)
    if m: name = m.group(1); funcs[name] = []; continue
    m = re.match(r'\s+ID: (\d+)', l)
    if m: funcs[name].append([int(m.group(1)), None, None]); continue
    m = re.match(r'\s+Offset: (0x[0-9A-Fa-f]+)', l)
    if m: funcs[name][-1][1] = int(m.group(1), 16); continue
    m = re.match(r'\s+Size: (0x[0-9A-Fa-f]+)', l)
    if m: funcs[name][-1][2] = int(m.group(1), 16); continue
syms = collections.defaultdict(list)
for l in subprocess.run(['nm', link], capture_output=True, text=True).stdout.splitlines():
    a = l.split()
    if len(a) == 3 and a[1] in 'tT': syms[a[2]].append(int(a[0], 16))
lo = min(syms['c_tape_try_compile']); hi = min(syms['c_tape_try_compile_g'])
starts = []; sizes = []; bfunc = []; bid = []
fnames = []
for fn, blocks in funcs.items():
    at = [a for a in syms.get(fn, []) if lo <= a < hi]
    if len(at) != 1: continue
    fi = len(fnames); fnames.append(fn)
    for (i, off, size) in blocks:
        starts.append(at[0] + off); sizes.append(size); bfunc.append(fi); bid.append(i)
order = np.argsort(np.array(starts), kind='stable')
starts = np.array(starts, dtype=np.int64)[order]; sizes = np.array(sizes, dtype=np.int64)[order]
bfunc = np.array(bfunc, dtype=np.int64)[order]; bid = np.array(bid, dtype=np.int64)[order]
nb = len(starts)
print('unit: %d functions placed in [%x, %x), %d blocks, %d bytes' % (len(fnames), lo, hi, nb, sizes.sum()), file=sys.stderr)

# the trace
cache = trace_path + '.blocks.npz'
if os.path.exists(cache):
    z = np.load(cache)
    assert z['starts'].shape == starts.shape and (z['starts'] == starts).all()
    entered = z['entered']; instr = z['instr']; edges = collections.Counter(dict(zip(z['edge_keys'].tolist(), z['edge_counts'].tolist())))
    print('trace: block counts from %s' % cache, file=sys.stderr)
else:
    count = int(np.fromfile(trace_path, dtype=np.uint64, count=1)[0])
    trace = np.memmap(trace_path, dtype=np.uint32, mode='r', offset=8, shape=(count,))
    entered = np.zeros(nb, dtype=np.int64); instr = np.zeros(nb, dtype=np.int64)
    edges = collections.Counter()
    CH = 1 << 24
    prev_idx = -1; prev_in = False
    total_in = 0
    for s in range(0, count, CH):
        a = np.asarray(trace[s:s + CH]).astype(np.int64)
        idx = np.searchsorted(starts, a, side='right') - 1
        ok = idx >= 0
        idx = np.where(ok, idx, 0)
        inside = ok & (a < starts[idx] + sizes[idx])
        first = inside & (a == starts[idx])
        total_in += int(inside.sum())
        entered += np.bincount(idx[first], minlength=nb)
        instr += np.bincount(idx[inside], minlength=nb)
        pi = np.concatenate(([prev_idx if prev_idx >= 0 else 0], idx[:-1])); pin = np.concatenate(([prev_in], inside[:-1]))
        e = first & pin & (bfunc[pi] == bfunc[idx]) & (bid[idx] != 0)
        keys, counts = np.unique(pi[e] * nb + idx[e], return_counts=True)
        for k, c in zip(keys.tolist(), counts.tolist()): edges[k] += c
        prev_idx = int(idx[-1]); prev_in = bool(inside[-1])
    print('trace: %d instructions, %d in the unit\'s blocks; %d blocks entered, %d transfers between blocks of a function' % (count, total_in, int((entered > 0).sum()), len(edges)), file=sys.stderr)

    np.savez(cache, starts=starts, entered=entered, instr=instr, edge_keys=np.array(list(edges.keys()), dtype=np.int64), edge_counts=np.array(list(edges.values()), dtype=np.int64))

# a function's chains
by_func = collections.defaultdict(list)
for b in range(nb): by_func[int(bfunc[b])].append(b)
fedges = collections.defaultdict(list)
for k, c in edges.items(): fedges[int(bfunc[k // nb])].append((c, k // nb, k % nb))
clusters = {}; fstat = {}
for fi, blocks in by_func.items():
    hot = [b for b in blocks if entered[b] >= min_count or (bid[b] == 0 and instr[b] > 0)]
    entry = [b for b in blocks if bid[b] == 0][0]
    if not hot or instr[entry] == 0 and entered[entry] == 0 and not any(entered[b] >= min_count for b in blocks): continue
    if entry not in hot: hot.append(entry)
    hotset = set(hot)
    chain_of = {b: [b] for b in hot}
    for c, x, y in sorted(fedges[fi], reverse=True):
        if x in hotset and y in hotset and y != entry:
            cx = chain_of[x]; cy = chain_of[y]
            if cx is not cy and cx[-1] == x and cy[0] == y:
                cx.extend(cy)
                for b in cy: chain_of[b] = cx
    chains = []; seen = set()
    for b in hot:
        c = chain_of[b]
        if id(c) not in seen: seen.add(id(c)); chains.append(c)
    first_chain = chain_of[entry]
    rest = [c for c in chains if c is not first_chain]
    rest.sort(key=lambda c: -max(int(entered[b]) for b in c))
    if mode == 'random-chains': rng.shuffle(rest)
    layout = first_chain + [b for c in rest for b in c]
    if mode == 'shuffled':
        others = [b for b in layout if b != entry]; rng.shuffle(others); layout = [entry] + others
    clusters[fi] = layout
    fstat[fi] = (int(instr[blocks].sum()), int(sizes[layout].sum()), int(sizes[blocks].sum()), len(layout), len(blocks))

def group(fn):
    p = part(fn)
    return 0 if p.startswith('generator') else 1 if p.startswith('front') else 2
forder = sorted(clusters, key=lambda fi: (group(fnames[fi]), -fstat[fi][0]))
with open(out + '.clusters', 'w') as f:
    f.write('v1\n')
    for fi in forder:
        f.write('f %s\nc %s\n' % (fnames[fi], ' '.join(str(int(bid[b])) for b in clusters[fi])))
with open(out + '.order', 'w') as f:
    for fi in forder: f.write(fnames[fi] + '\n')
with open(out + '.txt', 'w') as f:
    hot_bytes = sum(s[1] for s in fstat.values()); all_bytes = sum(s[2] for s in fstat.values())
    f.write('blocks that ran at least %d times: %d of %d blocks in %d functions; %d bytes of their %d (%d in the unit)\n' % (min_count, sum(s[3] for s in fstat.values()), sum(s[4] for s in fstat.values()), len(fstat), hot_bytes, all_bytes, int(sizes.sum())))
    for g, label in ((0, 'the generator'), (1, 'the front'), (2, 'the rest')):
        fs = [fi for fi in forder if group(fnames[fi]) == g]
        f.write('%-14s %4d functions, hot %7d bytes of %7d, %11d instructions\n' % (label, len(fs), sum(fstat[fi][1] for fi in fs), sum(fstat[fi][2] for fi in fs), sum(fstat[fi][0] for fi in fs)))
    f.write('%-34s %12s %8s %8s %7s %7s\n' % ('function', 'instructions', 'hot B', 'all B', 'hot bb', 'all bb'))
    for fi in forder: f.write('%-34s %12d %8d %8d %7d %7d\n' % ((fnames[fi],) + fstat[fi]))
print(open(out + '.txt').read().split('function')[0], file=sys.stderr)
