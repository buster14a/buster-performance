# fdiff.py A.o B.o: functions whose code differs
import re, sys, subprocess
def funcs(p):
    out = subprocess.run(['objdump', '-d', '--no-show-raw-insn', '-M', 'intel', p], capture_output=True, text=True).stdout
    d = {}; cur = None
    for l in out.splitlines():
        m = re.match(r'[0-9a-f]+ <([\w.]+)>:', l)
        if m: cur = m.group(1); d[cur] = []; continue
        if cur and l.strip() and 'int3' not in l:
            l = re.sub(r'^\s*[0-9a-f]+:\s+', '', l); l = re.sub(r'[0-9a-f]+ <([\w.]+)\+0x[0-9a-f]+>', r'\1+X', l)
            d[cur].append(l.strip())
    return d
a, b = funcs(sys.argv[1]), funcs(sys.argv[2])
for k in a:
    if a[k] != b.get(k): print(f'  {k} {len(a[k])} -> {len(b.get(k, []))}')
