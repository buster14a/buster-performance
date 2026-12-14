"""Find consecutive getrusage deltas matching the native executable and write stage counters.
Join the two timestamp intervals to perf's fault addresses. Emit per-process counts without addresses.
"""
from pathlib import Path
from collections import Counter
import gzip
import re
import sys
from decimal import Decimal
sample = re.compile(r'^\s*\S+\s+(\d+)\s+([0-9.]+): page-faults:\s+[0-9a-f]+ .+? \(([^)]*)\)\s+[0-9a-f]+ (.+?) \(([^)]*)\)')
trace = re.compile(r'^([0-9.]+) getrusage\(RUSAGE_SELF, .*?ru_minflt=(\d+)')
folder = Path(sys.argv[1])
binary = sys.argv[2]
by_pid = {}
for i in range(1,11):
    clock = {}
    for line in (folder / f'clock-{i}').read_text().splitlines():
        cells = line.split('\t')
        if cells[:1] == ['time-stage'] and cells[1] in ('executable','write','release'):
            clock[cells[1]] = int(cells[5])
    matches = []
    for path in folder.glob(f'trace-{i}.*'):
        marks = []
        for line in path.read_text().splitlines():
            if m := trace.match(line):
                marks.append((Decimal(m[1]), int(m[2])))
        for j in range(len(marks)-2):
            a,b,c = marks[j:j+3]
            # The single-source driver marks release at the executable, frontend and command levels,
            # then reads getrusage once to print its final report. Match both the position and deltas.
            if (len(marks)-j == 7 and marks[-2][1]-c[1] == clock['release'] and
                    b[1]-a[1] == clock['executable'] and c[1]-b[1] == clock['write']):
                matches.append((path.suffix[1:], (a[0], b[0], c[0]), clock, i))
    assert len(matches) == 1, (i, clock, matches)
    pid, *meta = matches[0]
    by_pid[pid] = meta
counts = Counter()
with gzip.open(folder / 'samples.gz', 'rt') as stream:
    for line in stream:
        m = sample.match(line)
        if not m or m[1] not in by_pid:
            continue
        (start, split, end),clock,i = by_pid[m[1]]
        t = Decimal(m[2])
        if not start <= t < end:
            continue
        stage = 'executable' if t < split else 'write'
        data = m[3]
        kind = ('static snapshot' if 'runtime-static.snapshot' in data else
                'compiler image' if Path(data).name == binary else
                'stack' if data == '[stack]' else
                'anonymous or unidentified' if data in ('[unknown]','//anon','[heap]') else 'other mappings')
        counts[i,stage,kind] += 1
print('run\tstage\tclock_minor_faults\tsampled_faults\tsnapshot\tcompiler_image\tstack\tanon_or_unidentified\tother')
for marks,clock,i in sorted(by_pid.values(), key=lambda row:row[2]):
    for stage in ('executable','write'):
        groups = [counts[i,stage,k] for k in ('static snapshot','compiler image','stack','anonymous or unidentified','other mappings')]
        assert sum(groups) > 0, (i, stage, clock)
        print(i,stage,clock[stage],sum(groups),*groups,sep='\t')
