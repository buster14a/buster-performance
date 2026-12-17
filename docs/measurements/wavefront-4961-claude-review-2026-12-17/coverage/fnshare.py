# Share of sqlite3.c's functions, and of the lines inside them, that a run executed.
# Usage: python3 fnshare.py export.json   (from: llvm-cov export BINARY -instr-profile=P -skip-expansions)
import json
import sys

d = json.load(open(sys.argv[1]))
tot_n = ex_n = tot_l = ex_l = 0
for f in d['data'][0]['functions']:
    if not f['filenames'][0].endswith('sqlite3.c'):
        continue
    regs = [r for r in f['regions'] if r[5] == 0]
    if not regs:
        continue
    lines = max(r[2] for r in regs) - min(r[0] for r in regs) + 1
    tot_n += 1
    tot_l += lines
    if f['count'] > 0:
        ex_n += 1
        ex_l += lines
print('sqlite3.c functions', tot_n, 'executed', ex_n, '(%.1f%%)' % (100.0 * ex_n / tot_n))
print('lines inside functions', tot_l, 'inside executed functions', ex_l, '(%.1f%%)' % (100.0 * ex_l / tot_l))
