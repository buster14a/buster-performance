#!/bin/bash
# trace.sh SHAPE [MIN]: where the generator's instructions for one statement of shapes/SHAPE.i go, by source line
# (the per-line counts of 2,000 statements, divided), lines of MIN instructions a statement or more, in file order.
cd /home/user/work/gen2/shapes
S=/home/user/buster/src/buster/compiler
valgrind --tool=callgrind --callgrind-out-file=/tmp/claude-0/tr.out /home/user/work/gen/gen-cg $1.i -o /dev/null > /dev/null 2>&1
callgrind_annotate --auto=yes --show-percs=no /tmp/claude-0/tr.out $S/c_tape_expr.c $S/c_tape_values.c $S/c_tape_x86.c $S/c_tape_types.c $S/c_tape_cc.c $S/c_tape_shapes.c 2>/dev/null > /tmp/claude-0/tr-lines.txt
python3 - "${2:-2}" <<'PY'
import re, sys
minimum = float(sys.argv[1])
cur = None; lineno = None; rows = []; total = 0
for l in open('/tmp/claude-0/tr-lines.txt'):
    m = re.match(r'-- (?:Auto|User)-annotated source: (.*)', l)
    if m: cur = m.group(1).strip().split('/')[-1]; lineno = None; continue
    m = re.match(r'-- line (\d+) -+', l)
    if m: lineno = int(m.group(1)) - 1; continue
    if cur is None or lineno is None or l.startswith('--'): continue
    lineno += 1
    m = re.match(r'\s*([\d,]+)\s(.*)', l.rstrip('\n'))
    if m and '=>' not in m.group(2)[:8] and 'unidentified' not in l and 'events annotated' not in l and cur.startswith('c_tape_') and 'scalar' not in cur and 'base' not in cur:
        n = int(m.group(1).replace(',', '')) / 2000.0
        total += n
        if n >= minimum: rows.append((cur.replace('c_tape_', ''), lineno, n, m.group(2).strip()[:105]))
print('lines shown hold %.0f of %.0f instructions a statement' % (sum(r[2] for r in rows), total))
for f, ln, n, src in rows: print('%6.1f  %s:%d  %s' % (n, f, ln, src))
PY
