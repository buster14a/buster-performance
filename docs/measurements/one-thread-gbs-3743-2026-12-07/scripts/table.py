#!/usr/bin/env python3
# The per-list table from stat.sh's outputs. usage: table.py RESULTS_DIR NAME=tokens:bytes ...
import re, sys, os
d = sys.argv[1]
def read(name):
    v = {}
    p = os.path.join(d, 'stat-%s.txt' % name)
    if not os.path.exists(p): return None
    walls = []
    for line in open(p):
        m = re.match(r'\s+wall elapsed_ns (\d+)', line)
        if m: v['wall'] = int(m.group(1)) / 1e6
        m = re.match(r'\s+(\d+)\s+page-faults', line)
        if m: v['faults'] = int(m.group(1))
        m = re.match(r'\s+(\S+)\s+(\d+)\s+\+-', line)
        if m and m.group(1) not in v: v[m.group(1)] = int(m.group(2))
        m = re.match(r'\s+units the tape path left: (\d+)', line)
        if m: v['left'] = int(m.group(1))
        m = re.match(r'== \S+ \((\d+) units', line)
        if m: v['units'] = int(m.group(1))
    return v
for arg in sys.argv[2:]:
    name, rest = arg.split('=')
    tokens, nbytes = (float(x) for x in rest.split(':'))
    v = read(name)
    if v is None or 'cycles:u' not in v: print(name, 'missing'); continue
    cu, ck, ins, mis = v['cycles:u'], v['cycles:k'], v['instructions:u'], v['branch-misses:u']
    ops, disp = v.get('ex_ret_ops:u', 0), v.get('de_src_op_disp.all:u', 0)
    fe, be = v.get('de_no_dispatch_per_slot.no_ops_from_frontend:u', 0), v.get('de_no_dispatch_per_slot.backend_stalls:u', 0)
    slots = 8 * cu
    print('%-22s units %5d left %4d | wall %9.2f ms %6.3f GB/s | user %8.1f M kernel %7.1f M (%4.1f%%) | instr %8.1f M ipc %.2f | misp %7.0f K | faults %6d' % (
        name, v.get('units', 0), v.get('left', 0), v['wall'], nbytes / v['wall'] / 1e6 if nbytes else 0, cu / 1e6, ck / 1e6, 100 * ck / (cu + ck), ins / 1e6, ins / cu, mis / 1e3, v.get('faults', 0)))
    if tokens:
        print('%-22s a token: %6.1f cycles (user %6.1f, kernel %5.1f), %6.1f instructions, %5.2f mispredicted; a byte: %5.2f cycles; M tokens/s %6.1f' % (
            '', (cu + ck) / tokens, cu / tokens, ck / tokens, ins / tokens, mis / tokens, (cu + ck) / nbytes if nbytes else 0, tokens / v['wall'] / 1e3))
    print('%-22s slots: retired %4.1f%%, wrong path %4.1f%%, nothing from the front end %4.1f%%, back end %4.1f%%; ops/8 = %6.1f M cycles; a unit: %7.1f K user, %7.1f K kernel, %5.0f faults' % (
        '', 100 * ops / slots, 100 * (disp - ops) / slots, 100 * fe / slots, 100 * be / slots, ops / 8e6, cu / 1e3 / max(1, v.get('units', 1)), ck / 1e3 / max(1, v.get('units', 1)), v.get('faults', 0) / max(1, v.get('units', 1))))
