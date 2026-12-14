#!/usr/bin/env python3
# lay.py LOG... [--base VARIANT]: lay.sh's logs as a table: a variant's median over the rounds of each counter, and its
# difference from the base variant's; then each variant's range of cycles, and the cycles with an empty op queue and
# with an empty reorder buffer for each mispredicted branch, and the ops dispatched and not retired for each (where
# the log has them). A unit of under 5 M cycles (small.sh's) is printed in thousands, or as the count itself.
import re, sys, statistics, collections
base = 'main-d7083aa6'
paths = []
a = sys.argv[1:]
while a:
    x = a.pop(0)
    if x == '--base': base = a.pop(0)
    else: paths.append(x)
vals = collections.defaultdict(list)   # (mode, unit, variant, event) -> readings
objects = collections.defaultdict(set)
order = []
for p in paths:
    for l in open(p):
        m = re.match(r'(\S+) (\S+) (\S+) object (\S+) (\S+)', l)
        if m: objects[(m.group(2), m.group(3))].add((m.group(4), m.group(5))); continue
        m = re.match(r'(\S+) (one|pipe1|pipe2) (\S+) (\d+) (\S+) ([ABCE]) (.*)', l)
        if not m: continue
        mode, unit, variant = m.group(2), m.group(3), m.group(5)
        if (mode, unit) not in order: order.append((mode, unit))
        for ev, v in re.findall(r'(\S+?)=([0-9.]+)\(', m.group(7)):
            ev = ev.replace(':u', '').replace('op_cache_hit_miss.', '').replace('de_no_dispatch_per_slot.', 'slots_').replace('ic_tag_hit_miss.', '').replace('de_src_op_disp.', 'ops_')
            if ev == 'cycles:k': ev = 'kernel_cycles'
            vals[(mode, unit, variant, ev)].append(float(v))
events = ['cycles', 'kernel_cycles', 'instructions', 'ex_ret_brn_misp', 'ex_ret_brn_tkn', 'ex_ret_uncond_brnch_instr', 'op_cache_miss', 'all_op_cache_accesses', 'ops_x86_decoder', 'ic_cache_fill_l2', 'instruction_cache_miss', 'de_op_queue_empty', 'starved_cycles', 'slots_no_ops_from_frontend', 'slots_backend_stalls', 'bp_l2_btb_correct', 'bp_de_redirect', 'ex_no_retire.all', 'ex_no_retire.empty', 'ex_no_retire.not_complete', 'ex_no_retire.load_not_complete', 'ops_all', 'ex_ret_ops', 'ex_ret_brn', 'ex_ret_ind_brch_instr', 'ex_ret_brn_ind_misp', 'ex_ret_msprd_brnch_instr_dir_msmtch', 'page-faults', 'bp_l1_tlb_miss_l2_tlb_miss.all']
def med(k):
    v = vals.get(k)
    return statistics.median(v) if v else None
for mode, unit in order:
    variants = sorted({k[2] for k in vals if k[0] == mode and k[1] == unit}, key=lambda v: (v != base, v))
    print('\n%s, %s: objects %s' % (unit, mode, ', '.join(sorted('%s %s' % o for o in objects[(mode, unit)]))))
    print('%-28s' % 'median over the rounds' + ''.join('%16s' % v[:15] for v in variants))
    small = (med((mode, unit, variants[0], 'cycles')) or 1e9) < 5e6   # a small unit: thousands, or the count itself
    for ev in events:
        row = [med((mode, unit, v, ev)) for v in variants]
        if row[0] is None: continue
        n = len(vals[(mode, unit, variants[0], ev)])
        cells = []
        for i, x in enumerate(row):
            if x is None: cells.append('%16s' % '-'); continue
            scale, unit_name, digits = 1e6, ' M', 3
            if small: scale, unit_name, digits = (1e3, ' K', 1) if row[0] >= 1e4 else (1.0, '', 1)
            if i == 0: cells.append('%16s' % ('%.*f%s' % (digits, x / scale, unit_name)))
            else: cells.append('%16s' % ('%+.*f %+.1f%%' % (digits, (x - row[0]) / scale, 100 * (x - row[0]) / row[0] if row[0] else 0)))
        print('%-28s' % (ev[:24] + ' x%d' % n) + ''.join(cells))
    for v in variants:
        if med((mode, unit, v, 'ops_all')) is not None: vals[(mode, unit, v, 'thrown')] = [med((mode, unit, v, 'ops_all')) - med((mode, unit, v, 'ex_ret_ops'))]
    for label, over in (('queue-empty a mispredict', 'de_op_queue_empty'), ('ROB-empty a mispredict', 'ex_no_retire.empty'), ('ops thrown a mispredict', 'thrown')):
        row = [(med((mode, unit, v, over)), med((mode, unit, v, 'ex_ret_brn_misp'))) for v in variants]
        if row[0][0] is None or row[0][1] is None: continue
        print('%-28s' % label + ''.join('%16s' % ('%.2f' % (x / y) if x is not None and y else '-') for x, y in row))
    print('%-28s' % 'cycles: min..max, M' + ''.join('%16s' % ('%.2f..%.2f' % (min(vals[(mode, unit, v, 'cycles')]) / 1e6, max(vals[(mode, unit, v, 'cycles')]) / 1e6)) for v in variants))
