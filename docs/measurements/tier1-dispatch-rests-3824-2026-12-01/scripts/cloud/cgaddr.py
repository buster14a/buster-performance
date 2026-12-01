import sys, re
from collections import Counter
# cgaddr.py CG DIS KINDS FUNCTION BASE: per instruction of FUNCTION, "addr count tag text" (self Ir from callgrind).
cg, dis, kinds, fn, base = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], int(sys.argv[5], 0)
# disassembly of the function
ins = []
on = False
for line in open(dis):
    m = re.match(r'^([0-9a-f]+) <(.*)>:', line)
    if m:
        on = m.group(2) == fn
        continue
    if on:
        m = re.match(r'^\s+([0-9a-f]+):\s+(.*)$', line)
        if m:
            ins.append((int(m.group(1), 16), m.group(2).strip()))
tags = ''
for line in open(kinds):
    name, _, t = line.rstrip('\n').partition('\t')
    if name == fn:
        tags = t
counts = Counter()
names = {}
cur = None
addr = 0
skip = False
for line in open(cg):
    if line.startswith('fn='):
        m = re.match(r'fn=\((\d+)\)(?: (.*))?', line.strip())
        if m:
            if m.group(2): names[m.group(1)] = m.group(2)
            cur = names.get(m.group(1))
        else:
            cur = line.strip()[3:]
        continue
    if line.startswith('calls='):
        skip = True
        continue
    if not line or not (line[0] in '0123456789+-*'):
        continue
    parts = line.split()
    a = parts[0]
    if a.startswith('0x'): addr = int(a, 16)
    elif a.startswith('+'): addr += int(a[1:], 0)
    elif a.startswith('-'): addr -= int(a[1:], 0)
    elif a == '*': pass
    else: addr = int(a, 0)
    if skip:
        skip = False
        continue
    if len(parts) > 2:
        counts[addr] += int(parts[2])
for i, (a, t) in enumerate(ins):
    tag = tags[i] if i < len(tags) else '?'
    print('%x\t%d\t%s\t%s' % (a, counts.get(a + base, 0), tag, t))
