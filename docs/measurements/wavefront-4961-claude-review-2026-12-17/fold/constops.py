import re, sys
from collections import Counter
# Count instructions in `objdump -d --no-show-raw-insn`-style output whose register inputs are all known
# constants in straight-line code: they compute a value the compiler could have folded.
# Known values come from `mov $imm`, register copies, sign/zero extensions, `xor r,r` and cltd/cqto.
# State is dropped at function starts, jump targets, jumps, calls, returns and anything not modelled.
FAM = {}
for f, names in {'a': 'rax eax ax al', 'b': 'rbx ebx bx bl', 'c': 'rcx ecx cx cl', 'd': 'rdx edx dx dl',
                 'si': 'rsi esi si sil', 'di': 'rdi edi di dil', 'bp': 'rbp ebp bp bpl', 'sp': 'rsp esp sp spl'}.items():
    for n in names.split():
        FAM[n] = f
for i in range(8, 16):
    for s in ('', 'd', 'w', 'b'):
        FAM['r%d%s' % (i, s)] = 'r%d' % i
def fam(op):
    op = op.strip()
    return FAM.get(op[1:]) if op.startswith('%') else None
lines = open(sys.argv[1]).read().split('\n')
ins = []
targets = set()
for l in lines:
    m = re.match(r'\s*([0-9a-f]+):\t(.*)$', l)
    if m:
        a = int(m.group(1), 16)
        s = re.sub(r'\s+#.*$', '', m.group(2)).strip()
        s = re.sub(r'^rex(\.\w+)? ', '', s)
        ins.append((a, s))
        j = re.match(r'(j\w+|call)\s+([0-9a-f]+)\b', s)
        if j:
            targets.add(int(j.group(2), 16))
    elif l.endswith('>:'):
        ins.append((None, '<FN>'))
ALU = {'add', 'sub', 'imul', 'and', 'or', 'xor', 'shl', 'sar', 'shr', 'sal'}
known = {}
EX = []
fold = Counter()
total = Counter()
for idx, (a, s) in enumerate(ins):
    if s == '<FN>' or a in targets:
        known = {}
        if s == '<FN>':
            continue
    parts = s.split(None, 1)
    mn = parts[0]
    ops = [o for o in re.split(r',(?![^(]*\))', parts[1])] if len(parts) > 1 else []
    base = re.sub(r'[bwlq]$', '', mn) if mn not in ('shl', 'sal', 'sar', 'shr', 'sub', 'add', 'and', 'or', 'xor', 'imul', 'div', 'idiv', 'mul') else mn
    if mn.startswith('j') or mn in ('call', 'ret', 'leave', 'syscall', 'ud2'):
        known = {}
        continue
    if mn in ('cltd', 'cqto', 'cltq', 'cwtl'):
        if mn in ('cltd', 'cqto'):
            if 'a' in known:
                known['d'] = 'K'
            else:
                known.pop('d', None)
        continue
    dst = fam(ops[-1]) if ops else None
    if base in ('mov', 'movabs') and len(ops) == 2 and ops[0].startswith('$') and dst:
        known[dst] = 'K'
        continue
    if base in ('mov', 'movslq', 'movzbl', 'movzwl', 'movsbl', 'movswl', 'movsbq', 'movswq', 'movzbq', 'movzwq', 'movsx', 'movzx', 'movs', 'movz') or re.match(r'mov[sz][bwl][lqw]$', mn):
        src = fam(ops[0]) if len(ops) == 2 else None
        if dst:
            if src and src in known:
                known[dst] = 'K'
            else:
                known.pop(dst, None)
        continue
    if mn in ('xor', 'sub') and len(ops) == 2 and ops[0].strip() == ops[1].strip() and dst:
        known[dst] = 'K'
        continue
    if mn in ('div', 'idiv') or re.match(r'i?div[bwlq]$', mn):
        total[mn] += 1
        r = fam(ops[0])
        if r and r in known and 'a' in known and 'd' in known:
            fold[mn] += 1
            EX.append((mn, idx))
            known['a'] = 'K'
            known['d'] = 'K'
        else:
            known.pop('a', None)
            known.pop('d', None)
        continue
    m2 = re.sub(r'[bwlq]$', '', mn) if mn not in ALU else mn
    if m2 in ALU and dst:
        total[m2] += 1
        srcs = []
        for o in ops[:-1] if len(ops) >= 2 else []:
            o = o.strip()
            if o.startswith('$'):
                continue
            f = fam(o)
            srcs.append(f if f else 'MEM')
        if m2 != 'imul' or len(ops) == 2:
            srcs.append(dst)
        else:
            srcs = [fam(ops[1].strip()) or 'MEM'] if not ops[0].strip().startswith('$') else [fam(ops[1].strip()) or 'MEM']
        if all(x in known for x in srcs):
            fold[m2] += 1
            EX.append((m2, idx))
            known[dst] = 'K'
        else:
            known.pop(dst, None)
        continue
    if mn in ('neg', 'not') and dst:
        total[mn] += 1
        if dst in known:
            fold[mn] += 1
            EX.append((mn, idx))
        else:
            known.pop(dst, None)
        continue
    # anything else that names a register last may write it
    if dst:
        known.pop(dst, None)
print(sys.argv[1], 'instructions', sum(1 for a, s in ins if a is not None))
print('  foldable:', sum(fold.values()), dict(fold.most_common()))
print('  of all  :', dict((k, total[k]) for k in fold))

# Foldable instructions inside the bitfield-store sequence (which saves and restores rcx and rdx)
bf = Counter()
for mn, i in EX:
    w = ' | '.join(x[1] for x in ins[max(0, i - 8):i + 3])
    bf['bitfield store' if re.search(r'(push|pop)\s+%rcx', w) else 'arithmetic'] += 1
print('  by context:', dict(bf))
# What follows a folded imul: an index scaled for an address, or a size
nx = Counter()
for mn, i in EX:
    if mn != 'imul':
        continue
    after = [x[1] for x in ins[i + 1:i + 3]]
    m = re.match(r'imul\s+\$\w+,%(\w+),%(\w+)|imul\s+%(\w+),%(\w+)', ins[i][1])
    d = (m.group(2) or m.group(4)) if m else None
    used = 'other'
    for a in after:
        if d and re.match(r'(add|sub)\s+%' + d + r',%\w+$', a):
            used = 'added to a pointer register'
            break
        if d and re.search(r'\(%\w+,%' + d, a):
            used = 'used as an index'
            break
    nx[used] += 1
print('  folded imul then:', dict(nx))
