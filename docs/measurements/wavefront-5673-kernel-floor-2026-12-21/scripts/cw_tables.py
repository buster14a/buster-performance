#!/usr/bin/env python3
"""Tables of the whole-core census (buster#5673): cycles a compile by reason, one column a corpus.
Shares of the profile's samples (cw_buckets_MODE.tsv) are scaled to the cycles counted without a profiler
(cw_stat_MODE.csv): kernel shares to cycles:k, user shares to cycles:u.
usage: cw_tables.py RES_DIR MODE(ow|fresh|warm) OUT.tsv CORPUS...   (prints a Markdown table too)"""
import sys, os, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cw_sum

ROWS = [
    ('user: the compiler', lambda c: c == 'user: the compiler'),
    ('launcher: spawn, wait, exec before the new image', lambda c: c.startswith('launcher')),
    ('exec: the new image', lambda c: c.startswith('exec (')),
    ('exit: tear down the address space', lambda c: c == 'exit: tear down the address space'),
    ('exit: close files', lambda c: c == 'exit: close files' or c.startswith('sys: work on return') or c.startswith('kernel worker')),
    ('exit: the rest', lambda c: c == 'exit: the rest'),
    ('deferred frees (RCU), timer ticks, other tasks', lambda c: c.startswith('interrupt') or c.startswith('other tasks') or c.startswith('other:')),
    ('fault: anonymous 2 MiB page', lambda c: c.startswith('fault: anonymous 2 MiB')),
    ('fault: anonymous 4 KiB page', lambda c: c.startswith('fault: anonymous 4 KiB')),
    ('fault: file pages mapped', lambda c: c.startswith('fault: file')),
    ('fault: tmpfs page', lambda c: c.startswith('fault: tmpfs')),
    ('fault: copy on write', lambda c: c.startswith('fault: copy on write')),
    ('fault: entry, VMA lookup, other', lambda c: c.startswith('fault: entry') or c.startswith('fault: other')),
    ('openat', lambda c: c.startswith('sys openat')),
    ('read', lambda c: c.startswith('sys read') or c.startswith('sys pread')),
    ('fstat, fstatat, statx, fstatfs', lambda c: c.startswith('sys fstat') or c.startswith('sys statx')),
    ('getdents64', lambda c: c.startswith('sys getdents64')),
    ('access, faccessat', lambda c: c.startswith('sys access')),
    ('close', lambda c: c == 'sys close'),
    ('write, writev', lambda c: c.startswith('sys write')),
    ('mmap (with populate)', lambda c: c.startswith('sys mmap')),
    ('madvise, process_madvise (with populate)', lambda c: c.startswith('sys madvise') or c.startswith('sys process_madvise')),
    ('munmap, brk, mprotect', lambda c: c.startswith('sys munmap') or c.startswith('sys brk') or c.startswith('sys mprotect')),
    ('other calls and entry stubs', lambda c: c.startswith('sys ')),
]

def stat(path):
    o = {}
    for l in open(path):
        q = l.strip().split(',')
        if len(q) > 3 and q[0] and not q[0].startswith('#'):
            try:
                o[q[2]] = float(q[0])
            except ValueError:
                pass
    return o

def column(res, c, mode):
    cats, work, _, _ = cw_sum.load(f'{res}/{c}/cw_buckets_{mode}.tsv')
    if mode == 'warm':
        a, b = stat(f'{res}/{c}/cw_warm_stat_1.csv'), stat(f'{res}/{c}/cw_warm_stat_21.csv')
        cu, ck = (b['cycles:u'] - a['cycles:u']) / 20, (b['cycles:k'] - a['cycles:k']) / 20
    else:
        s = stat(f'{res}/{c}/cw_stat_{mode}.csv')
        n = float(open(f'{res}/{c}/cw_stat_runs.txt').read().split()[1])
        cu, ck = s['cycles:u'] / n, s['cycles:k'] / n
    skip = lambda k: k.startswith('tool') or k == 'idle loop'
    is_user = lambda k: k.endswith('user') or k == 'user: the compiler'
    ksamples = sum(n for k, n in cats.items() if not skip(k) and not is_user(k))
    usamples = sum(n for k, n in cats.items() if not skip(k) and is_user(k))
    out = collections.OrderedDict((name, 0.0) for name, _ in ROWS)
    for k, n in cats.items():
        if skip(k):
            continue
        if k == 'launcher: user':
            out['launcher: spawn, wait, exec before the new image'] += n * cu / usamples
            continue
        scale = cu / usamples if is_user(k) else ck / ksamples
        for name, pred in ROWS:
            if pred(k):
                out[name] += n * scale
                break
        else:
            out['other calls and entry stubs'] += n * scale
    wsum = sum(work.values())
    wout = {w: n * ck / wsum for w, n in work.items()}
    return out, wout, cu, ck

def main():
    res, mode, out_path = sys.argv[1], sys.argv[2], sys.argv[3]
    corpora = sys.argv[4:]
    cols = {c: column(res, c, mode) for c in corpora}
    with open(out_path, 'w') as f:
        f.write('kind\trow\t' + '\t'.join(corpora) + '\n')
        for name, _ in ROWS:
            f.write('reason\t' + name + '\t' + '\t'.join(f'{cols[c][0][name]:.0f}' for c in corpora) + '\n')
        f.write('total\tuser cycles (counted)\t' + '\t'.join(f'{cols[c][2]:.0f}' for c in corpora) + '\n')
        f.write('total\tkernel cycles (counted)\t' + '\t'.join(f'{cols[c][3]:.0f}' for c in corpora) + '\n')
        works = sorted({w for c in corpora for w in cols[c][1]}, key=lambda w: -sum(cols[c][1].get(w, 0) for c in corpora))
        for w in works:
            f.write('work\t' + w + '\t' + '\t'.join(f'{cols[c][1].get(w, 0):.0f}' for c in corpora) + '\n')
    fmt = lambda v: f'{v / 1000:.1f}' if v < 99950 else f'{v / 1000:.0f}'
    print(f'| K cycles a compile ({mode}) | ' + ' | '.join(corpora) + ' |')
    print('|---|' + '---:|' * len(corpora))
    for name, _ in ROWS:
        print(f'| {name} | ' + ' | '.join(fmt(cols[c][0][name]) for c in corpora) + ' |')
    print('| **kernel, all** | ' + ' | '.join(f'**{fmt(cols[c][3])}**' for c in corpora) + ' |')
    print('| kernel share of all cycles | ' + ' | '.join(f'{100 * cols[c][3] / (cols[c][2] + cols[c][3]):.1f}%' for c in corpora) + ' |')
    print()
    print(f'| kernel K cycles by the work done ({mode}) | ' + ' | '.join(corpora) + ' |')
    print('|---|' + '---:|' * len(corpora))
    for w in works:
        print(f'| {w} | ' + ' | '.join(fmt(cols[c][1].get(w, 0)) for c in corpora) + ' |')

main()
