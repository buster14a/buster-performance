#!/usr/bin/env python3
"""aggregate.py OUT_DIR RESULTS_DIR: the 9700X runs' raw files (run_chunk_v1.sh) into tables.

runs.tsv   every round's counters of every program run, one row per run
prog.tsv   config, run, rounds, median user cycles, instructions, branches, branch misses, kernel cycles, task-clock
           ms, page faults, and the lowest and highest user cycles over the rounds
mech.tsv   config, run, and each counter of the mech and mech2 rounds
t2.tsv     config, case, class, repetitions, lowest seconds over the rounds, digest
al.tsv     config, kernel, class, lowest ns per element over the rounds, digest
status.tsv every run's exit status that was not 0
"""
import collections
import glob
import os
import statistics
import sys


def read_csv(path):
    ev = {}
    for line in open(path):
        p = line.rstrip('\n').split(',')
        if len(p) < 3 or line.startswith('#'):
            continue
        try:
            ev[p[2]] = float(p[0])
        except ValueError:
            ev[p[2]] = None
    return ev


def main():
    out, res = sys.argv[1], sys.argv[2]
    os.makedirs(res, exist_ok=True)
    bad = []
    for st in glob.glob(out + '/*/status.txt'):
        for line in open(st):
            cfg, label, rc = line.split()
            if rc != '0':
                bad.append((os.path.basename(os.path.dirname(st)), cfg, label, rc))
    with open(res + '/status.tsv', 'w') as f:
        f.write('round\tconfig\trun\texit\n')
        for b in bad:
            f.write('\t'.join(b) + '\n')
    prog = collections.defaultdict(list)
    mech = collections.defaultdict(dict)
    runs = []
    for path in sorted(glob.glob(out + '/*/*.csv')):
        mode = os.path.basename(os.path.dirname(path)).split('.')[0]
        rnd = os.path.basename(os.path.dirname(path)).split('.')[1]
        base = os.path.basename(path)[:-4]
        cfg, label = base.rsplit('.', 1)
        ev = read_csv(path)
        if mode == 'prog':
            if all(ev.get(c) is not None for c in ('cycles:u', 'instructions:u', 'branches:u', 'branch-misses:u',
                                                    'cycles:k', 'task-clock', 'page-faults')):
                prog[(cfg, label)].append(ev)       # a file still being written is left out
                runs.append((rnd, cfg, label, ev))
        else:
            for k, v in ev.items():
                if k not in ('duration_time', 'task-clock', 'page-faults'):
                    mech[(cfg, label)][k.replace(':u', '')] = v
    cols = ['cycles:u', 'instructions:u', 'branches:u', 'branch-misses:u', 'cycles:k', 'task-clock', 'page-faults']
    with open(res + '/prog.tsv', 'w') as f:
        f.write('config\trun\trounds\tcycles_u\tinstructions_u\tbranches_u\tbranch_misses_u\tcycles_k\ttask_clock_ms\tpage_faults\tcycles_u_min\tcycles_u_max\n')
        for (cfg, label), evs in sorted(prog.items()):
            med = [statistics.median(e[c] for e in evs) for c in cols]
            cu = [e['cycles:u'] for e in evs]
            f.write('%s\t%s\t%d\t%s\t%.0f\t%.0f\n' % (cfg, label, len(evs), '\t'.join('%.2f' % m if c == 'task-clock' else '%.0f' % m for m, c in zip(med, cols)), min(cu), max(cu)))
    with open(res + '/runs.tsv', 'w') as f:
        f.write('round\tconfig\trun\tcycles_u\tinstructions_u\tbranches_u\tbranch_misses_u\tcycles_k\ttask_clock_ms\tpage_faults\n')
        for rnd, cfg, label, ev in sorted(runs, key=lambda r: (int(r[0][1:]), r[1], r[2])):
            f.write('%s\t%s\t%s\t%s\n' % (rnd, cfg, label, '\t'.join('%.2f' % ev[c] if c == 'task-clock' else '%.0f' % ev[c] for c in cols)))
    names = sorted({k for d in mech.values() for k in d})
    with open(res + '/mech.tsv', 'w') as f:
        f.write('config\trun\t' + '\t'.join(names) + '\n')
        for (cfg, label), d in sorted(mech.items()):
            f.write('%s\t%s\t%s\n' % (cfg, label, '\t'.join('%.0f' % d[n] if d.get(n) is not None else '' for n in names)))
    t2 = {}
    for path in glob.glob(out + '/t2.r*/*.t2.txt'):
        cfg = os.path.basename(path)[:-7]
        for line in open(path):
            p = line.split()
            if len(p) == 6:
                key = (cfg, p[0])
                sec = float(p[4])
                if key not in t2 or sec < t2[key][2]:
                    t2[key] = (p[1], p[3], sec, p[5])
    with open(res + '/t2.tsv', 'w') as f:
        f.write('config\tcase\tclass\treps\tseconds\tdigest\n')
        for (cfg, case), v in sorted(t2.items()):
            f.write('%s\t%s\t%s\t%s\t%.6f\t%s\n' % (cfg, case, v[0], v[1], v[2], v[3]))
    al = {}
    for path in glob.glob(out + '/al.r*/*.al.txt'):
        cfg = os.path.basename(path)[:-7]
        for line in open(path):
            p = line.split()
            if len(p) == 7:
                key = (cfg, p[0])
                ns = float(p[5])
                if key not in al or ns < al[key][1]:
                    al[key] = (p[1], ns, p[6])
    with open(res + '/al.tsv', 'w') as f:
        f.write('config\tkernel\tclass\tns_per_element\tdigest\n')
        for (cfg, k), v in sorted(al.items()):
            f.write('%s\t%s\t%s\t%.4f\t%s\n' % (cfg, k, v[0], v[1], v[2]))
    print('prog %d  mech %d  t2 %d  al %d  failed runs %d' % (len(prog), len(mech), len(t2), len(al), len(bad)))


main()
