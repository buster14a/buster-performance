#!/usr/bin/env python3
"""Summarize sampled fault addresses and faulting instructions per fresh compiler process."""
from collections import Counter, defaultdict
import gzip
from pathlib import Path
import re
from statistics import median
import sys

# perf prints the faulting data symbol/DSO followed by the instruction symbol/DSO.
pattern = re.compile(r'^\s*\S+\s+(\d+) page-faults:\s+[0-9a-f]+ (.+?) \(([^)]*)\)\s+[0-9a-f]+ (.+?) \(([^)]*)\)')
rows = defaultdict(Counter)
with gzip.open(sys.argv[1], 'rt') as stream:
    for line in stream:
        m = pattern.match(line)
        if m is None:
            continue
        pid, data_symbol, data, symbol, ip = m.groups()
        if not (sys.argv[2] == Path(ip).name or sys.argv[2] == Path(data).name or line.lstrip().startswith(sys.argv[2] + ' ')):
            continue
        if 'runtime-static.snapshot' in data:
            kind = 'static snapshot'
        elif Path(data).name == sys.argv[2]:
            kind = 'compiler image'
        elif data == '[stack]':
            kind = 'stack'
        elif data in ('[unknown]','//anon','[heap]'):
            kind = 'anonymous or unidentified'
        else:
            kind = 'other mappings'
        stage = ('bind/check' if symbol.startswith(('bind_', 'link_check', 'runtime_packet_hash','runtime_piece_')) else
                 'snapshot open' if symbol.startswith(('runtime_open','snapshot_')) else
                 'writer or hash' if symbol.startswith(('executable_', 'dynamic_inputs', 'static_inputs')) else 'other instructions')
        rows[pid][stage, kind] += 1
# The driver's exit helper inherits the compiler name. Only the linking process reads the runtime mapping.
rows = {pid: values for pid, values in rows.items() if any(kind == 'static snapshot' for stage,kind in values)}
assert len(rows) == 20, (len(rows), sys.argv[2])
print('instruction_group\tdata_mapping\tprocesses\tmedian_faults\ttotal_faults')
for key in sorted({key for counters in rows.values() for key in counters}):
    vals = [counts[key] for counts in rows.values()]
    print(*key, len(vals), median(vals), sum(vals), sep='\t')

if len(sys.argv) == 4:
    with open(sys.argv[3], 'w') as stream:
        print('run\tinstruction_group\tdata_mapping\tfaults', file=stream)
        for i,counts in enumerate(rows.values(),1):
            for (stage,kind),n in sorted(counts.items()):
                print(i,stage,kind,n,sep='\t',file=stream)
