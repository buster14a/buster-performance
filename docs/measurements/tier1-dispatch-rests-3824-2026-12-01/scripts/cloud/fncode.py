import sys, re
# fncode.py A.dis B.dis: functions whose instructions differ (addresses and targets stripped), with counts of stores/loads to the stack
def load(path):
    funcs = {}; cur = None
    for line in open(path):
        m = re.match(r'^[0-9a-f]+ <(.*)>:', line)
        if m: cur = m.group(1); funcs[cur] = []; continue
        m = re.match(r'^\s+[0-9a-f]+:\s+(.*)$', line)
        if m and cur is not None:
            t = re.sub(r'[0-9a-f]+ <[^>]*>', 'T', m.group(1))
            t = re.sub(r'#.*', '', t).strip(); t = re.sub(r'-?0x[0-9a-f]+\(%rip\)', 'X(%rip)', t)
            funcs[cur].append(t)
    return funcs
a = load(sys.argv[1]); b = load(sys.argv[2])
for f in sorted(set(a) | set(b)):
    x = a.get(f, []); y = b.get(f, [])
    if x != y:
        st = lambda l: sum(1 for t in l if re.match(r'mov\S*\s+%[a-z0-9]+,-?(0x[0-9a-f]+)?\(%rsp\)', t))
        ld = lambda l: sum(1 for t in l if re.match(r'mov\S*\s+-?(0x[0-9a-f]+)?\(%rsp\),%', t))
        print('%-36s instructions %d -> %d, stack stores %d -> %d, stack loads %d -> %d' % (f, len(x), len(y), st(x), st(y), ld(x), ld(y)))
