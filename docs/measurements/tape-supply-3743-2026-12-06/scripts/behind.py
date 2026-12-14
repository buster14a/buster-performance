#!/usr/bin/env python3
# behind.py LOG [COUNT]: behind.sh's log as a table: by the chain's length, carried or local, a block's cost with
# every jump predicted, and what a mispredicted jump adds (random mode less cycle mode, a misprediction): cycles, the
# ops dispatched and not retired, and the cycles with the op queue and the reorder buffer empty.
import re, sys, collections
count = float(sys.argv[2]) if len(sys.argv) > 2 else 20e6
vals = collections.OrderedDict(); dropped = []
for l in open(sys.argv[1]):
    m = re.match(r'behind (\S+) (\d+) (\d+) (cycle|random) ([AB]) (.*)', l)
    if not m: continue
    d = vals.setdefault((m.group(1), int(m.group(2)), int(m.group(3))), {}).setdefault(m.group(4), {})
    found = re.findall(r'(\S+?)=([0-9.]+)\(([0-9.]+)%\)', m.group(6))
    if float(found[0][2]) > 5: dropped.append(l.split(' cycles')[0])
    for ev, v, spread in found:
        d.setdefault(ev.replace(':u', ''), []).append((float(found[0][2]), float(v)))
def get(k, mode, ev):
    v = vals[k][mode][ev]
    return min(v)[1]   # of the rows that count the event (the cycles are in both), the one whose runs agree best
print('%8s %5s %6s %6s | %8s %6s | %9s %9s %9s %9s %9s' % ('chain', 'late', 'mults', 'cycles', 'cycles', 'IPC', 'mispred.', 'cycles', 'thrown', 'q-empty', 'ROB-empty'))
print('%8s %5s %6s %6s | %15s | %s' % ('', '', '', '', 'predicted, a block', 'a mispredicted jump adds'))
for k in vals:
    c = get(k, 'cycle', 'cycles') / count
    m = get(k, 'random', 'ex_ret_brn_misp') - get(k, 'cycle', 'ex_ret_brn_misp')
    def d(ev): return (get(k, 'random', ev) - get(k, 'cycle', ev)) / m
    thrown = ((get(k, 'random', 'de_src_op_disp.all') - get(k, 'random', 'ex_ret_ops')) - (get(k, 'cycle', 'de_src_op_disp.all') - get(k, 'cycle', 'ex_ret_ops'))) / m
    print('%8s %5d %6d %6d | %8.2f %6.2f | %9.3f %9.2f %9.1f %9.2f %9.2f' % (k[0], 3 * k[1], k[2], 3 * k[2], c, get(k, 'cycle', 'instructions') / get(k, 'cycle', 'cycles'), m / count, d('cycles'), thrown, d('de_op_queue_empty'), d('ex_no_retire.empty')))
if dropped: print('\nrows whose three runs\' cycles are more than 5% apart (their cycles are not used; their other counts are): ' + ', '.join(dropped))
