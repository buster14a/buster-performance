import sys, subprocess, bisect, importlib.util
spec = importlib.util.spec_from_file_location('cg', '/tmp/claude-0/-home-user/5e3285ec-5270-5e2d-a2b3-0ebfd603a862/scratchpad/cgparse.py')
# reuse parse() without running main
src = open('/tmp/claude-0/-home-user/5e3285ec-5270-5e2d-a2b3-0ebfd603a862/scratchpad/cgparse.py').read().replace('\nmain()\n', '\n')
ns = {}
exec(src, ns)
def funcs(binary, out, base):
    syms = []
    for line in subprocess.run(['nm', '-S', '--defined-only', binary], capture_output=True, text=True).stdout.splitlines():
        p = line.split()
        if len(p) == 4 and p[2] in 'tTwW':
            syms.append((int(p[0], 16), int(p[1], 16), p[3]))
    syms.sort()
    starts = [s[0] for s in syms]
    counts = ns['parse'](out)
    per = {}
    for a, c in counts.items():
        a -= base
        i = bisect.bisect_right(starts, a) - 1
        name = syms[i][2] if i >= 0 and a < syms[i][0] + max(syms[i][1], 1) else '?'
        per[name] = per.get(name, 0) + c
    return per
a = funcs(sys.argv[1], sys.argv[2], 0x108000)
b = funcs(sys.argv[3], sys.argv[4], 0x108000)
names = set(a) | set(b)
rows = sorted(names, key=lambda n: -abs(b.get(n, 0) - a.get(n, 0)))
print('total', sum(a.values()), sum(b.values()))
for n in rows[:int(sys.argv[5])]:
    print('%14d %14d %+12d %s' % (a.get(n, 0), b.get(n, 0), b.get(n, 0) - a.get(n, 0), n))
