#!/usr/bin/env python3
# usage: ibspp.py IBS_TXT BINARY [FUNC_SUBSTR] : IBS op samples by innermost source line for functions matching FUNC_SUBSTR
# (outermost frame); columns: op samples, branch samples, mispredicted samples
import sys, json, subprocess, collections
ibs, binp = sys.argv[1], sys.argv[2]
want = sys.argv[3] if len(sys.argv) > 3 else 'wf_pp_'
rows = []
for ln in open(ibs):
    if ln.startswith('#'):
        print(ln.strip()); continue
    r, o, b, t, m = ln.split()
    rows.append((int(r, 16), int(o), int(b), int(t), int(m)))
p = subprocess.run(['llvm-symbolizer', '--obj=' + binp, '--output-style=JSON', '--inlining', '--functions=linkage'],
                   input='\n'.join(hex(r[0]) for r in rows), capture_output=True, text=True)
syms = {}
for ln in p.stdout.splitlines():
    d = json.loads(ln); syms[int(d['Address'], 16)] = d.get('Symbol', [])
fun = collections.Counter(); funm = collections.Counter(); line = collections.Counter(); linem = collections.Counter(); lineb = collections.Counter()
tot = 0; totm = 0
for a, o, b, t, m in rows:
    fr = syms.get(a, [])
    outer = fr[-1]['FunctionName'] if fr else '?'
    tot += o; totm += m
    fun[outer] += o; funm[outer] += m
    if want in outer:
        inner = (fr[0]['FileName'].rsplit('/', 1)[-1] + ':' + str(fr[0]['Line']), fr[0]['FunctionName']) if fr else ('?', '?')
        key = (outer, inner[0], inner[1])
        line[key] += o; linem[key] += m; lineb[key] += b
print(f'total op samples {tot}, mispredicted {totm}')
print('functions matching', want, '(op samples, mispredicted):')
for f, v in sorted(((f, v) for f, v in fun.items() if want in f), key=lambda x: -x[1])[:25]:
    print(f'  {v:8d} {funm[f]:6d}  {f}')
print('lines by mispredicts:')
for k, v in linem.most_common(40):
    print(f'  mp {v:5d} br {lineb[k]:6d} ops {line[k]:7d}  {k[0]:34s} {k[1]:24s} {k[2]}')
print('lines by op samples:')
for k, v in line.most_common(30):
    print(f'  ops {v:7d} mp {linem[k]:5d}  {k[0]:34s} {k[1]:24s} {k[2]}')
