import sys, re
def shapes(path):
    d = {}
    for l in open(path):
        c = int(l[:12]); ins = l[14:].split(':', 1)[-1].strip()
        if c == 0: continue
        m = ins.split(None, 1); op = m[0]; args = m[1] if len(m) > 1 else ''
        mem = 'PTR' in args or '[' in args
        if op.startswith('j') or op in ('call', 'ret'):
            k = op if op in ('call', 'ret', 'jmp') else 'jcc'
        elif op in ('mov', 'movzx', 'movsx', 'movsxd') and not mem:
            k = op + ' r,r/imm'
        elif op in ('mov', 'movzx', 'movsx', 'movsxd', 'movsd', 'movss', 'movaps', 'movups', 'movdqu', 'vmovdqu'):
            k = op + (' load' if args.split(',')[-1].strip().endswith(']') else ' store')
        else:
            k = op + (' mem' if mem else '')
        d[k] = d.get(k, 0) + c
    return d
a = shapes(sys.argv[1]); b = shapes(sys.argv[2])
print('total %d %d %+d' % (sum(a.values()), sum(b.values()), sum(b.values()) - sum(a.values())))
for k in sorted(set(a) | set(b), key=lambda k: -abs(b.get(k, 0) - a.get(k, 0)))[:18]:
    print('%14d %14d %+12d %s' % (a.get(k, 0), b.get(k, 0), b.get(k, 0) - a.get(k, 0), k))
