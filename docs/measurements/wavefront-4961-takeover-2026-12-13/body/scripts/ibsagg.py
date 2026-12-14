import sys, json, subprocess, collections
ibs, binp = sys.argv[1], sys.argv[2]
rows = []
for ln in open(ibs):
    if ln.startswith('#'):
        print(ln.strip()); continue
    r, o, b, t, m = ln.split()
    rows.append((int(r, 16), int(o), int(b), int(t), int(m)))
addrs = [hex(r[0]) for r in rows]
p = subprocess.run(['llvm-symbolizer', '--obj=' + binp, '--output-style=JSON', '--inlining', '--functions=linkage'],
                   input='\n'.join(addrs), capture_output=True, text=True)
syms = {}
for ln in p.stdout.splitlines():
    d = json.loads(ln)
    a = int(d['Address'], 16)
    syms[a] = d.get('Symbol', [])
def short(f):
    return f.rsplit('/', 1)[-1]
fun = collections.defaultdict(lambda: [0, 0, 0])
filet = collections.defaultdict(lambda: [0, 0, 0])
line = collections.defaultdict(lambda: [0, 0, 0, 0, set()])
tot = [0, 0, 0]
for a, o, b, t, m in rows:
    fr = syms.get(a, [])
    if not fr:
        outer = ('?', '?'); inner = ('?', 0, '?')
    else:
        outer = (fr[-1]['FunctionName'], short(fr[-1]['FileName']))
        inner = (short(fr[0]['FileName']), fr[0]['Line'], fr[0]['FunctionName'])
    f = fun[outer[0]]; f[0] += o; f[1] += b; f[2] += m
    g = filet[outer[1]]; g[0] += o; g[1] += b; g[2] += m
    tot[0] += o; tot[1] += b; tot[2] += m
    if b:
        L = line[(inner[0], inner[1])]; L[0] += b; L[1] += t; L[2] += m; L[3] += o; L[4].add(inner[2] + '@' + outer[0])
print('== by file of the outermost function: ops% branches misp misp%')
for k, v in sorted(filet.items(), key=lambda kv: -kv[1][2])[:12]:
    print('%-28s %6.2f%% %7d %6d %6.2f%%' % (k, 100.0 * v[0] / tot[0], v[1], v[2], 100.0 * v[2] / tot[2]))
print('== top functions by mispredicts: misp misp% ops% branches misp/branch')
for k, v in sorted(fun.items(), key=lambda kv: -kv[1][2])[:40]:
    print('%6d %6.2f%% %6.2f%% %7d %6.3f  %s' % (v[2], 100.0 * v[2] / tot[2], 100.0 * v[0] / tot[0], v[1], v[2] / max(v[1], 1), k))
print('== top source lines by mispredicts: misp misp% branches taken% misp/branch  line  inner@outer')
for k, v in sorted(line.items(), key=lambda kv: -kv[1][2])[:70]:
    print('%5d %5.2f%% %6d %5.1f%% %6.3f  %s:%d  %s' % (v[2], 100.0 * v[2] / tot[2], v[0], 100.0 * v[1] / max(v[0], 1), v[2] / max(v[0], 1), k[0], k[1], ' '.join(sorted(v[4]))[:110]))
