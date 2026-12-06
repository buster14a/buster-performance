#!/usr/bin/env python3
# summary.py TABLE.md: the gate's ratios (table.py's table) as three small tables: the shapes without tail calls by
# the functions a call writes, the shapes with tail calls by their count, and the longer advances.
import re, sys
ratio = {}
for line in open(sys.argv[1]):
    m = re.match(r'\| `(\S+)` \|.*\| ([\d.]+) \| (yes|NO) \|', line)
    if m:
        ratio[m.group(1)] = m.group(2) if m.group(3) == 'yes' else m.group(2) + ' (other bytes)'
fs = [1, 2, 8, 9, 64, 1024]
print('| Shape | ' + ' | '.join(f'{f}' for f in fs) + ' |')
print('| --- |' + ' ---: |' * len(fs))
for s in ['plain-s00', 'plain-s03-frame64', 'plain-s3f-frame4096', 'pointer-s00', 'pointer-s01', 'pointer-s3d', 'open-s00', 'open-s03-frame64', 'open-pointer-s01']:
    print(f'| `{s}` | ' + ' | '.join(ratio[f'{s}-f{f}'] for f in fs) + ' |')
print()
ts = [1, 2, 3, 4, 5, 8, 9, 10, 16, 17, 64, 256]
print('| Shape, functions a call | ' + ' | '.join(f'{t}' for t in ts) + ' |')
print('| --- |' + ' ---: |' * len(ts))
for s in ['tails-s00', 'tails-s00-frame64', 'tails-s03-frame64', 'tails-s3f-frame64', 'tails-pointer-s00', 'tails-pointer-s3d', 'tails-open-s03-frame64']:
    for f in [1, 64]:
        print(f'| `{s}`, {f} | ' + ' | '.join(ratio[f'{s}-f{f}-t{t}'] for t in ts) + ' |')
print()
ds = [100, 300, 70000]
print('| Shape | ' + ' | '.join(f'{d}' for d in ds) + ' |')
print('| --- |' + ' ---: |' * len(ds))
for s in ['plain-s03-frame64-f64', 'pointer-s01-f64', 'tails-s00-f64-t9', 'tails-s03-frame64-f64-t4']:
    print(f'| `{s}` | ' + ' | '.join(ratio[f'delta{d}-{s}'] for d in ds) + ' |')
