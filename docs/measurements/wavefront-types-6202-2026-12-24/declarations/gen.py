import sys,itertools
# parameter lists whose arguments need the prototype's conversion; K&R-compatible ones only
P={'long':('long x','x','-3','%ld','long'),'double':('double x','x','7','%g','double'),'ptr':('void*x','x','0','%d','long')}
forms={
 'proto':  lambda t,n:f'{t} {n}({t});',
 'open':   lambda t,n:f'{t} {n}();',
 'lproto': lambda t,n:f'{t} {n}_o(), {n}({t});',
 'lopen':  lambda t,n:f'{t} {n}_o(), {n}();',
 'tproto': lambda t,n:f'typedef {t} {n}_T({t}); {n}_T {n};',
 'topen':  lambda t,n:f'typedef {t} {n}_U(); {n}_U {n};',
 'def':    lambda t,n:f'{t} {n}({t} x) {{ return x * 2; }}',
 'kr':     lambda t,n:f'{t} {n}(x) {t} x; {{ return x * 2; }}',
 'static': lambda t,n:f'static {t} {n}({t});',
 'bopen':  lambda t,n:f'void {n}_b(void) {{ {t} {n}(); }}',
 'use':    lambda t,n:f'{t} (*{n}_p)({t}) = {n};',
}
seqs=[s for k in (1,2,3) for s in itertools.product(forms,repeat=k)]
def ok(s):
    if sum(f in('def','kr') for f in s)>1 or s[0]=='use' or s.count('use')>1 or s[-1]=='use': return False
    if 'static' in s and (s[0]!='static' or not any(f in('def','kr') for f in s)): return False
    if any(s.count(f)>1 for f in forms): return False
    if 'use' in s and all(f=='bopen' for f in s[:s.index('use')]): return False
    return any(f in ('proto','lproto','tproto','def','static') for f in s)
seqs=[s for s in seqs if ok(s)]
out=open(sys.argv[1],'w'); o2=open(sys.argv[2],'w'); names=open(sys.argv[3],'w')
out.write('int printf(const char*, ...);\n'); body=[]; i=0
part=int(sys.argv[4]) if len(sys.argv)>4 else -1
for s in seqs:
  for t,(a,f) in {'long':('m1','%ld'),'double':('p3','%g')}.items():
    if part>=0 and i!=part: i+=1; continue
    n=f'f{i}'
    # block declarations only name functions that are declared before
    out.write(' '.join(forms[k](t,n) for k in s)+'\n')
    out.write(f'{t} g{i}(int m1, int p3) {{ return {n}({a}); }}\n')
    out.write(f'{t} h{i}(int m1, int p3) {{ {t} (*q)({t}) = {n}; return _Generic(&{n}, {t} (*)({t}): 1, default: 0) ? q({a}) : -99; }}\n')
    body.append(f'printf("{i} {f} {f}\\n", g{i}(-3, 7), h{i}(-3, 7));')
    for x in ('lproto','lopen'):
        pass
    if not any(k in('def','kr') for k in s): o2.write(f'{t} {n}({t} x) {{ return x * 2; }}\n')
    names.write(f'{i} {t} '+' ; '.join(s)+'\n'); i+=1
out.write('int main(void) {\n'+'\n'.join(body)+'\nreturn 0; }\n')
