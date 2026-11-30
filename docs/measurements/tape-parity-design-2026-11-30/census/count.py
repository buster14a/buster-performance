import sys, collections
rows = []
for line in open(sys.argv[1]):
    p = line.rstrip('\n').split('\t')
    if len(p) != 12:
        print('bad line', p[:2], file=sys.stderr); continue
    rows.append(dict(file=p[0], fs=int(p[1]), fb=int(p[2]), fw=int(p[3]), fe=int(p[4]), d=int(p[5]), dr=p[6], t=int(p[7]), tr=p[8], ts=int(p[9]), tb=int(p[10]), same=int(p[11])))
n = len(rows)
print('units', n)
clean = [r for r in rows if r['fs'] == 0 and r['fb'] == 0]
warn = [r for r in rows if r['fs'] == 0 and r['fb'] > 0]
bad = [r for r in rows if r['fs'] != 0]
print('full pipeline: compiles silently', len(clean), '| compiles and prints', len(warn), '| exits nonzero', len(bad))
def c(rs, k): return sum(1 for r in rs if r[k])
print('direct writes', c(rows,'d'), ': of silent', c(clean,'d'), 'of printing', c(warn,'d'), 'of failing', c(bad,'d'))
print('tape writes  ', c(rows,'t'), ': of silent', c(clean,'t'), 'of printing', c(warn,'t'), 'of failing', c(bad,'t'))
both = sum(1 for r in rows if r['d'] and r['t'])
print('both write', both, '| direct only', sum(1 for r in rows if r['d'] and not r['t']), '| tape only', sum(1 for r in rows if r['t'] and not r['d']), '| neither', sum(1 for r in rows if not r['t'] and not r['d']))
print('silent units: tape leaves', sum(1 for r in clean if not r['t']), '| direct leaves', sum(1 for r in clean if not r['d']), '| both leave', sum(1 for r in clean if not r['t'] and not r['d']))
print('tape writes where full prints (status 0):', c(warn,'t'), ' where full exits nonzero:', c(bad,'t'))
print('tape-run output differs from full (any unit):', sum(1 for r in rows if not r['same']))
# among warn units tape writes: how many have warnings vs only other output
print('  of printing units tape writes: with " warning: " lines', sum(1 for r in warn if r['t'] and r['fw']>0), 'with " error: "', sum(1 for r in warn if r['t'] and r['fe']>0))
print('nonzero tape status among tape runs', sum(1 for r in rows if r['ts']!=0), 'vs full nonzero', len(bad), 'status differs', sum(1 for r in rows if (r['ts']!=0)!=(r['fs']!=0)))
if len(sys.argv) > 2:
    which = sys.argv[2]
    if which == 'tape-reasons-clean':
        h = collections.Counter(r['tr'] for r in clean if not r['t'])
    elif which == 'direct-only':
        h = collections.Counter(r['tr'] for r in rows if r['d'] and not r['t'])
    elif which == 'tape-reasons-all':
        h = collections.Counter(r['tr'] for r in rows if not r['t'])
    elif which == 'direct-reasons-clean':
        h = collections.Counter(r['dr'] for r in clean if not r['d'])
    elif which == 'tape-wrong-files':
        for r in bad:
            if r['t']: print(r['file'], r['fs'], r['fe'])
        h = {}
    elif which == 'by-dir':
        h = collections.Counter()
        d = collections.defaultdict(lambda: [0,0,0,0,0])
        for r in rows:
            k = '/'.join(r['file'].split('/')[:2])
            d[k][0]+=1; d[k][1]+= (r['fs']==0 and r['fb']==0); d[k][2]+=r['d']; d[k][3]+=r['t']; d[k][4]+= (r['fs']==0 and r['fb']==0 and r['t'])
        for k,v in sorted(d.items(), key=lambda kv:-kv[1][0])[:14]: print(k, 'units', v[0], 'silent', v[1], 'direct', v[2], 'tape', v[3], 'tape-of-silent', v[4])
    n = sum(h.values()) if h else 0
    if h: print(which, 'total', n, 'distinct', len(h))
    for k, v in (h.most_common(int(sys.argv[3]) if len(sys.argv) > 3 else 40) if h else []):
        print(f'{v:6d}  {k}')
