# functions without parameters: up to three declarations in every order, and whether the function has a prototype at the end
import itertools,sys
F={'void':lambda t,n:f'{t} {n}(void);','open':lambda t,n:f'{t} {n}();','lvoid':lambda t,n:f'{t} {n}_o(), {n}(void);','lopen':lambda t,n:f'{t} {n}_o(), {n}();',
'tvoid':lambda t,n:f'typedef {t} {n}_T(void); {n}_T {n};','topen':lambda t,n:f'typedef {t} {n}_U(); {n}_U {n};','dvoid':lambda t,n:f'{t} {n}(void) {{ return 3; }}','dopen':lambda t,n:f'{t} {n}() {{ return 3; }}',
'svoid':lambda t,n:f'static {t} {n}(void);','sopen':lambda t,n:f'static {t} {n}();','iopen':lambda t,n:f'static inline {t} {n}() {{ return 3; }}','ivoid':lambda t,n:f'static inline {t} {n}(void) {{ return 3; }}',
'bopen':lambda t,n:f'void {n}_b(void) {{ {t} {n}(); }}','bvoid':lambda t,n:f'void {n}_c(void) {{ {t} {n}(void); }}','use':lambda t,n:f'int {n}_u(void) {{ return (int){n}(); }}'}
D={'dvoid','dopen','iopen','ivoid'}
i=0; body=[]; out=['int printf(const char*, ...);']; names=[]
for k in (1,2,3):
  for s in itertools.product(F,repeat=k):
    st=[f for f in s if f in('svoid','sopen','iopen','ivoid')]
    if sum(f in D for f in s)!=1 or any(s.count(f)>1 for f in s) or s[0]=='use': continue
    if st and (s[0] not in('svoid','sopen','iopen','ivoid') or ('dvoid' in s and s[0] not in('svoid','sopen')) ): continue
    if 'use' in s and all(f in('bopen','bvoid') for f in s[:s.index('use')]): continue
    if any(f in('bopen','bvoid') for f in s) and st and s.index(next(f for f in s if f in('bopen','bvoid')))<1: continue
    for t in('int','double'):
      n=f'f{i}'; out.append(' '.join(F[f](t,n) for f in s)); out.append(f'int k{i}(void) {{ return _Generic(&{n}, {t} (*)(int): 1, default: 2) * 10 + (int){n}(); }}'); body.append(f'printf("{i} %d\\n", k{i}());'); names.append(f'{i} {t} '+' ; '.join(s)); i+=1
open(sys.argv[1],'w').write('\n'.join(out)+'\nint main(void) {\n'+'\n'.join(body)+'\nreturn 0; }\n'); open(sys.argv[2],'w').write('\n'.join(names)+'\n'); print(i)
