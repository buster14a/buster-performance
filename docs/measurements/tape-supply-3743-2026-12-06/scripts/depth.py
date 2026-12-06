#!/usr/bin/env python3
# depth.py LOG [COUNT]: depth.sh's log as a table: by how late the jump is resolved, a block's cost with every jump
# predicted, and what a mispredicted jump adds (random mode less cycle mode, a misprediction): cycles, the ops
# dispatched and not retired (the wrong path's), and the cycles with the op queue and the reorder buffer empty.
import re, sys, collections
count = float(sys.argv[2]) if len(sys.argv) > 2 else 20e6
vals = collections.OrderedDict(); dropped = []
for l in open(sys.argv[1]):
    m = re.match(r'depth (\d+) (\d+) (cycle|random) ([AB]) (.*)', l)
    if not m: continue
    d = vals.setdefault((int(m.group(1)), int(m.group(2))), {}).setdefault(m.group(3), {})
    found = re.findall(r'(\S+?)=([0-9.]+)\(([0-9.]+)%\)', m.group(5))
    if float(found[0][2]) > 5: dropped.append(l.split(' cycles')[0])
    for ev, v, spread in found:
        d.setdefault(ev.replace(':u', ''), []).append((float(found[0][2]), float(v)))
def get(k, mode, ev):
    v = vals[k][mode][ev]
    return min(v)[1]   # of the rows that count the event (the cycles are in both), the one whose runs agree best
print('%7s %6s | %8s %6s %9s | %9s %9s %9s %9s %9s %9s %9s' % ('blocks', 'depth', 'cycles', 'IPC', 'thrown', 'mispred.', 'cycles', 'thrown', 'q-empty', 'ROB-empty', 'not-done', 'starved'))
print('%7s %6s | %26s | %s' % ('', '', 'every jump predicted, a block', 'a mispredicted jump adds'))
for k in vals:
    c = get(k, 'cycle', 'cycles') / count
    thrown_c = (get(k, 'cycle', 'de_src_op_disp.all') - get(k, 'cycle', 'ex_ret_ops')) / count
    m = get(k, 'random', 'ex_ret_brn_misp') - get(k, 'cycle', 'ex_ret_brn_misp')
    def d(ev): return (get(k, 'random', ev) - get(k, 'cycle', ev)) / m
    thrown = ((get(k, 'random', 'de_src_op_disp.all') - get(k, 'random', 'ex_ret_ops')) - (get(k, 'cycle', 'de_src_op_disp.all') - get(k, 'cycle', 'ex_ret_ops'))) / m
    print('%7d %6d | %8.2f %6.2f %9.2f | %9.3f %9.2f %9.1f %9.2f %9.2f %9.2f %9.1f' % (k[0], k[1], c, get(k, 'cycle', 'instructions') / get(k, 'cycle', 'cycles'), thrown_c, m / count, d('cycles'), thrown, d('de_op_queue_empty'), d('ex_no_retire.empty'), d('ex_no_retire.not_complete'), d('de_no_dispatch_per_slot.no_ops_from_frontend')))
if dropped: print('\nrows whose three runs\' cycles are more than 5% apart (their cycles are not used; their other counts are): ' + ', '.join(dropped))
