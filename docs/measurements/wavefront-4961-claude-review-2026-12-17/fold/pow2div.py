import re, sys
from collections import Counter
# For each div/idiv in objdump output, find the divisor register's last `mov $imm` in the same straight-line run.
ins = []
targets = set()
for l in open(sys.argv[1]):
    m = re.match(r'\s*([0-9a-f]+):\t(.*)$', l.rstrip('\n'))
    if m:
        s = re.sub(r'\s+#.*$', '', m.group(2)).strip()
        s = re.sub(r'^rex(\.\w+)? ', '', s)
        ins.append((int(m.group(1), 16), s))
        j = re.match(r'(j\w+|call)\s+([0-9a-f]+)\b', s)
        if j:
            targets.add(int(j.group(2), 16))
    elif l.rstrip().endswith('>:'):
        ins.append((None, '<FN>'))
c = Counter()
for i, (a, s) in enumerate(ins):
    m = re.match(r'(i?div)[lq]?\s+%(\w+)$', s)
    if not m:
        continue
    reg = m.group(2)
    base = re.sub(r'd$', '', reg) if reg.startswith('r') and reg[1:-1].isdigit() else reg[1:] if reg.startswith('e') else reg[1:] if reg.startswith('r') else reg
    val = None
    k = i - 1
    while k >= 0 and k > i - 8:
        ka, ks = ins[k]
        if ks == '<FN>' or ks.startswith('j') or ks.startswith('call'):
            break
        mm = re.match(r'(?:mov[lq]?|movabs)\s+\$(0x[0-9a-f]+|\d+),%(\w+)$', ks)
        if mm and (mm.group(2) == reg or mm.group(2).rstrip('d') == reg.rstrip('d') or mm.group(2)[1:] == reg[1:]):
            val = int(mm.group(1), 0)
            break
        if ka in targets:
            break
        k -= 1
    kind = m.group(1)
    if val is None:
        c[kind + ' divisor not a nearby constant'] += 1
    elif val & (val - 1) == 0:
        c[kind + ' by a power of two'] += 1
    else:
        c[kind + ' by another constant'] += 1
for k, v in sorted(c.items()):
    print('%-40s %d' % (k, v))
