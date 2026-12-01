import re, sys, collections
REG = ['rax','rcx','rdx','rbx','rsp','rbp','rsi','rdi','r8','r9','r10','r11','r12','r13','r14','r15']
def loc(n):
    n = int(n)
    if n < 0: return 'none'
    if n >= 0x80000000 or n == -2147483648: return 'remat'
    if n < 32: return REG[n] if n < 16 else 'g%d' % n
    if n < 96: return '%s%d' % ('xk'[(n // 32) - 1], n % 32)
    return 's%d' % (n - 96)

def load(path, which=None):
    """Load the dump of the function whose header line contains `which` (or the largest)."""
    funcs = []
    cur = None
    for line in open(path):
        if line.startswith('DUMP '):
            cur = dict(header=line.strip(), blocks={}, values={}, edges={})
            funcs.append(cur)
        elif line.startswith('B '):
            m = re.match(r'B (\d+) \[(\d+),(\d+)\) preds(.*) succs(.*) phis(.*)', line)
            b = int(m.group(1))
            phis = re.findall(r'v(\d+)\(([^)]*)\)', m.group(6))
            cur['blocks'][b] = dict(start=int(m.group(2)), end=int(m.group(3)), preds=[int(x) for x in m.group(4).split()], succs=[int(x) for x in m.group(5).split()], phis=[(int(v), [int(o) for o in ops.split(',')]) for v, ops in phis])
        elif line.startswith('V '):
            head = line.split(' I', 1)[0].split()
            v = int(head[1][1:])
            info = dict(p.split('=', 1) for p in head[2:] if '=' in p)
            ivs = []
            for iv in re.findall(r"I(\d+)\[(\d+),(\d+)\)(?:<[^>]*>)?\{([^}]*)\}", line):
                frags = []
                for f in iv[3].split(','):
                    pos, l = f.split(':')
                    frags.append((int(pos), l))
                ivs.append((int(iv[0]), int(iv[1]), int(iv[2]), frags))
            cur['values'][v] = dict(info=info, ivs=ivs)
        elif line.startswith('E '):
            m = re.match(r'E (\d+)->(\d+) place=(\d+)(.*)', line)
            moves = [(int(a), int(b), int(c)) for a, b, c in re.findall(r'v(\d+):(-?\d+)>(-?\d+)', m.group(4))]
            cur['edges'][(int(m.group(1)), int(m.group(2)))] = (int(m.group(3)), moves)
    if which is None:
        return max(funcs, key=lambda f: len(f['blocks']))
    return [f for f in funcs if which in f['header']][0]

def at(f, v, pos):
    for (i, s, e, frags) in f['values'][v]['ivs']:
        if s <= pos < e:
            l = None
            for (p, x) in frags:
                if p <= pos: l = x
            return l
    return None
