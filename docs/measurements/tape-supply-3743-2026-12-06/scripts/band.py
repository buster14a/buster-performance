#!/usr/bin/env python3
# band.py BLOCKS.npz TRACE-LINK BBMAP.txt: the tape unit's code by how often one compile enters each basic block: bytes,
# instructions run and blocks by class, for the generator and the front, and the functions that hold the middle band.
import re, subprocess, sys, collections, bisect
import numpy as np
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from parts import part
z = np.load(sys.argv[1]); link = sys.argv[2]; bbmap = sys.argv[3]
starts = z['starts']; entered = z['entered']; instr = z['instr']
funcs = collections.OrderedDict(); name = None
for l in open(bbmap):
    m = re.match(r'\s+Name: (\S+)', l)
    if m: name = m.group(1); funcs[name] = []; continue
    m = re.match(r'\s+Offset: (0x[0-9A-Fa-f]+)', l)
    if m: funcs[name].append([int(m.group(1), 16), None]); continue
    m = re.match(r'\s+Size: (0x[0-9A-Fa-f]+)', l)
    if m: funcs[name][-1][1] = int(m.group(1), 16); continue
syms = collections.defaultdict(list)
for l in subprocess.run(['nm', link], capture_output=True, text=True).stdout.splitlines():
    a = l.split()
    if len(a) == 3 and a[1] in 'tT': syms[a[2]].append(int(a[0], 16))
lo = min(syms['c_tape_try_compile']); hi = min(syms['c_tape_try_compile_g'])
size = {}; owner = {}
for fn, blocks in funcs.items():
    at = [a for a in syms.get(fn, []) if lo <= a < hi]
    if len(at) != 1: continue
    for off, sz in blocks: size[at[0] + off] = sz; owner[at[0] + off] = fn
classes = ['never', '1 to 63', '64 to 1,023', '1,024 to 16,383', '16,384 or more']
def cls(c): return 0 if c == 0 else 1 if c < 64 else 2 if c < 1024 else 3 if c < 16384 else 4
groups = ['the generator', 'the front', 'the rest']
def group(fn):
    p = part(fn)
    return 0 if p.startswith('generator') else 1 if p.startswith('front') else 2
B = np.zeros((3, 5)); I = np.zeros((3, 5)); NB = np.zeros((3, 5)); E = np.zeros((3, 5))
band = collections.Counter(); bandi = collections.Counter(); hotb = collections.Counter()
for i in range(len(starts)):
    a = int(starts[i])
    if a not in size: continue
    g = group(owner[a]); c = cls(int(entered[i]))
    B[g, c] += size[a]; I[g, c] += int(instr[i]); NB[g, c] += 1; E[g, c] += int(entered[i])
    if c == 3: band[owner[a]] += size[a]; bandi[owner[a]] += int(instr[i])
    if c == 4: hotb[owner[a]] += size[a]
print('%-16s %-18s %10s %8s %14s %8s %12s' % ('', 'entered a compile', 'KB', 'blocks', 'instructions', 'share', 'entries'))
for g in range(3):
    for c in range(5):
        print('%-16s %-18s %10.1f %8d %14.2f M %7.1f%% %10.2f M' % (groups[g] if c == 0 else '', classes[c], B[g, c] / 1024, NB[g, c], I[g, c] / 1e6, 100 * I[g, c] / I.sum(), E[g, c] / 1e6))
print('%-16s %-18s %10.1f %8d %14.2f M' % ('all', '', B.sum() / 1024, NB.sum(), I.sum() / 1e6))
print('\nthe band (1,024 to 16,383 entries), by function: KB, instructions run in it, and the function\'s KB entered 16,384 times or more')
for fn, b in band.most_common(16): print('  %-30s %7.1f KB %8.2f M %7.1f KB' % (fn, b / 1024, bandi[fn] / 1e6, hotb[fn] / 1024))
