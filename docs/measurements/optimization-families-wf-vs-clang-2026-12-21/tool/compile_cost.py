#!/usr/bin/env python3
"""compile_cost.py STUDY OUT.tsv CONFIG...: LLVM's own compile cost of each configuration on sqlite3.c, one job at a time.

User + system seconds of the opt run and of the back-end run (best of 3), in this container: a relative proxy for what
each family costs LLVM, not a 9700X timing and not Buster's cost.
"""
import os
import resource
import subprocess
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cfg  # noqa: E402


def timed(cmd):
    best = None
    for _ in range(3):
        r0 = resource.getrusage(resource.RUSAGE_CHILDREN)
        subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        r1 = resource.getrusage(resource.RUSAGE_CHILDREN)
        t = (r1.ru_utime - r0.ru_utime) + (r1.ru_stime - r0.ru_stime)
        best = t if best is None else min(best, t)
    return best


def main():
    root, out = sys.argv[1], sys.argv[2]
    o2 = open(root + '/o2_pipeline.txt').read().strip()
    with open(out, 'w') as f:
        f.write('config\topt_s\tbackend_s\ttotal_s\ttext_bytes\n')
        for name in sys.argv[3:]:
            c = cfg.Config(name)
            bc = '%s/fe/%s/sqlite3.bc' % (root, c.fe_key())
            t_opt = timed(['opt-23', '-passes=' + c.pipeline(o2), bc, '-o', '/dev/shm/cc.mid.bc'])
            t_be = timed(['clang'] + c.be_flags() + ['-c', '/dev/shm/cc.mid.bc', '-o', '/dev/shm/cc.o'])
            text = int(subprocess.run(['size', '/dev/shm/cc.o'], stdout=subprocess.PIPE, text=True).stdout.splitlines()[1].split()[0])
            f.write('%s\t%.2f\t%.2f\t%.2f\t%d\n' % (name, t_opt, t_be, t_opt + t_be, text))
            f.flush()
            print(name, round(t_opt, 2), round(t_be, 2), text, flush=True)


main()
