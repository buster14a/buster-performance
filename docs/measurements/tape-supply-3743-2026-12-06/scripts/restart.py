#!/usr/bin/env python3
# restart.py LOG [COUNT]: restart.sh's log as two tables: a block's cost with every jump predicted (cycle mode), by the
# size of the code; and what a mispredicted jump adds (random mode less cycle mode, over the mispredictions).
import re, sys, collections
count = float(sys.argv[2]) if len(sys.argv) > 2 else 20e6
vals = collections.OrderedDict(); dropped = []
for l in open(sys.argv[1]):
    m = re.match(r'restart (\d+) (cycle|random) ([AB]) (.*)', l)
    if not m: continue
    d = vals.setdefault(int(m.group(1)), {}).setdefault(m.group(2), {})
    found = re.findall(r'(\S+?)=([0-9.]+)\(([0-9.]+)%\)', m.group(4))
    if float(found[0][2]) > 5: dropped.append(l.split(' cycles')[0])
    for ev, v, spread in found:
        d.setdefault(ev.replace(':u', ''), []).append((float(found[0][2]), float(v)))
def get(b, mode, ev):
    v = vals[b][mode][ev]
    return min(v)[1]   # of the rows that count the event (the cycles are in both), the one whose runs agree best
print('every jump predicted (cycle mode), a block of 23 instructions in one 64-byte line')
print('%7s %8s %8s %6s %10s %10s %10s %10s %10s %10s' % ('blocks', 'KB', 'cycles', 'IPC', 'oc misses', 'dec. ops', 'L2 fills', 'q-empty', 'ROB-empty', 'starved'))
for b in vals:
    c = get(b, 'cycle', 'cycles') / count
    print('%7d %8.1f %8.2f %6.2f %10.2f %10.2f %10.3f %10.2f %10.2f %10.1f' % (b, b * 64 / 1024, c, get(b, 'cycle', 'instructions') / get(b, 'cycle', 'cycles'), get(b, 'cycle', 'op_cache_hit_miss.op_cache_miss') / count, get(b, 'cycle', 'de_src_op_disp.x86_decoder') / count, get(b, 'cycle', 'ic_cache_fill_l2') / count, get(b, 'cycle', 'de_op_queue_empty') / count, get(b, 'cycle', 'ex_no_retire.empty') / count, get(b, 'cycle', 'de_no_dispatch_per_slot.no_ops_from_frontend') / count))
print()
print('a mispredicted jump (random mode less cycle mode, a misprediction)')
print('%7s %8s %10s %10s %10s %10s %10s %10s %10s' % ('blocks', 'KB', 'mispred.', 'cycles', 'q-empty', 'ROB-empty', 'starved', 'L2 fills', 'dec. ops'))
for b in vals:
    m = get(b, 'random', 'ex_ret_brn_misp') - get(b, 'cycle', 'ex_ret_brn_misp')
    def d(ev): return (get(b, 'random', ev) - get(b, 'cycle', ev)) / m
    print('%7d %8.1f %10.3f %10.2f %10.2f %10.2f %10.1f %10.3f %10.2f' % (b, b * 64 / 1024, m / count, d('cycles'), d('de_op_queue_empty'), d('ex_no_retire.empty'), d('de_no_dispatch_per_slot.no_ops_from_frontend'), d('ic_cache_fill_l2'), d('de_src_op_disp.x86_decoder')))
if dropped: print('\nrows whose three runs\' cycles are more than 5% apart (their cycles are not used; their other counts are): ' + ', '.join(dropped))
