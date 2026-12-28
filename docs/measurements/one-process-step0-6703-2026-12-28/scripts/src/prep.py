#!/usr/bin/env python3
"""prep.py CORPUS WORK BUSTER_CC STUB ROOT LUA: what every arm needs, except the candidate's plans (plan.py)."""
import os, sys, corpus
name, work, cc, stub, root, lua = sys.argv[1:7]
units, flags = corpus.load(name, root, lua); os.makedirs(work, exist_ok=True)
def ninja(tool):
    return ('ninja_required_version = 1.3\nrule cc\n  command = ' + ' '.join([tool] + flags) + ' -MD -MF $out.d -c $in -o $out\n  description = CC $out\n  deps = gcc\n  depfile = $out.d\n' +
            ''.join(f'build {o}: cc {s}\n' for s, o in units) + 'build all: phony ' + ' '.join(o for _, o in units) + '\ndefault all\n')
open(f'{work}/build.ninja', 'w').write(ninja(cc)); open(f'{work}/stub.ninja', 'w').write(ninja(stub))
open(f'{work}/units', 'w').write(''.join(f'{s}\t{o}\n' for s, o in units))
dirs = []
for _, o in units:                                   # with their parents, in the order in which mkdir needs them
    p = os.path.dirname(o).split('/')
    for i in range(1, len(p) + 1):
        d = '/'.join(p[:i])
        if d not in dirs: dirs.append(d)
open(f'{work}/dirs', 'w').write('\n'.join(dirs) + '\n')
size = [os.path.getsize(s) for s, _ in units]; n = len(units)
def share(how):
    """eight contiguous shares: of equally many units, as in the old record, or of equal weight"""
    if how == 'count': return [n * k // 8 for k in range(9)]
    w = [24000 + 7 * s for s in size]; total = sum(w); out = [0]; acc = 0
    for i, x in enumerate(w):
        if len(out) < 8 and acc + x / 2 >= total * len(out) / 8: out.append(i)
        acc += x
    return out + [n]
for how in ('count', 'weight'):
    cut = share(how)
    for k in range(8):
        with open(f'{work}/{how}{k}.manifest', 'w') as f:
            f.write('#buster-wf-manifest-v1\n' + ''.join(f'job {i}\nsrc {units[i][0]}\nobj {units[i][1]}\ndep {units[i][1]}.d\ntarget \n' for i in range(cut[k], cut[k + 1])))
        open(f'{work}/{how}{k}.args', 'w').write('\n'.join([cc] + flags + ['-MD', '-c', f'@{work}/{how}{k}.manifest']) + '\n')
used = {os.path.dirname(o) for _, o in units}
print(f'{name}: {n} units, {sum(size)} bytes, {len(used)} output directories, largest {max(size)}, {sum(s >= 65536 for s in size)} of 64 KiB or more')
