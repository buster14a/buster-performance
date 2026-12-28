import itertools,re,subprocess,sys,os,collections,concurrent.futures as F
src=open('g0.py').read(); ns={}; exec(src[:src.index('F={')],ns); P,T,lit=ns['P'],ns['T'],ns['lit']
S=sys.argv[1]
FORMS={
 'member':'struct {{ {D} m; int k; }} o = {{ {L}, 7 }}; DUMP(o.m); DUMP(o.k);', 'member_dot':'struct {{ int k; {D} m; int n; }} o = {{ .m = {L}, 7 }}; DUMP(o.m); DUMP(o.n); DUMP(o.k);',
 'member_paren':'struct {{ {D} m; int k; }} o = {{ ({L}), 7 }}; DUMP(o.m); DUMP(o.k);', 'element':'{D} o[3] = {{ {L}, {L} }}; DUMP(o);', 'element_at':'{D} o[3] = {{ [1] = {L} }}; DUMP(o);', 'braced':'{D} o = {{ {L} }}; DUMP(o);',
 'nested':'struct {{ struct {{ int j; {D} m; }} n[2]; int k; }} o = {{ {{ {{ 1, {L} }} }}, 9 }}; DUMP(o.n[0].m); DUMP(o.n[1].m); DUMP(o.k);', 'whole':'{D} o = {L}; DUMP(o);',
 'param':'struct K {{ {D} m; int k; }}; struct K* q = &(struct K){{ {L}, 7 }}; DUMP(q->m); DUMP(q->k);', 'again':'struct {{ {D} m; int k; }} o = {{ .m = {L}, .k = 1, .m = {L} }}; DUMP(o.m); DUMP(o.k);',
}
H=P.replace('\n',' ')+' void dump(int, const void*, unsigned long);\n'
cases=[(f,d,s,'void f%d(void) { '+t.format(D=d,L=lit(s)).replace('DUMP(','dump(%d, &')+' }') for f,t in FORMS.items() for d,s in itertools.product(T,T) if not (d in('AO','IO') and f!='whole')]
def text(i): 
    c=cases[i][3].replace('f%d','f'+str(i),1).replace('%d',str(i))
    return re.sub(r'dump\((\d+), &([^)]*)\)',r'dump(\1, &\2, sizeof(\2))',c)
L=[text(i) for i in range(len(cases))]
open('all.c','w').write(H+'\n'.join(L)+'\n')
def bad(cc):
    e=subprocess.run(cc+['-c','all.c','-o','/dev/null'],capture_output=True,text=True).stderr
    return {int(m)-2-H.count('\n')+1 for m in re.findall(r'^all\.c:(\d+):\d+: error',e,re.M)}
cl=bad(['clang','-w','-ferror-limit=0','-fsyntax-only']); gc=bad(['gcc','-w','-flax-vector-conversions'])
os.makedirs('c',exist_ok=True)
for i,l in enumerate(L): open(f'c/{i}.c','w').write(H+l+'\n')
def verdict(b,opt):
    def one(i): return subprocess.run([f'{S}/{b}/{opt[0]}',*opt[1:],'-w','-c',f'c/{i}.c','-o',f'/dev/shm/a64{b}{len(opt)}{i}.o'],capture_output=True,text=True).returncode
    with F.ThreadPoolExecutor(8) as p: r=list(p.map(one,range(len(L))))
    subprocess.run(f'rm -f /dev/shm/a64{b}{len(opt)}*.o',shell=True); return {i for i,x in enumerate(r) if x}
D={'cc':['buster-cc'],'opt':['buster-opt','-O2']}
res={(b,n):verdict(b,o) for b in ('newmm','new0') for n,o in D.items()}
name=lambda i:f'{cases[i][0]}: {cases[i][1]} = {cases[i][2]}'
print(len(L),'cases, clang refuses',len(cl),'gcc',len(gc))
for k,r in res.items():
    over=[i for i in r if i not in cl]; miss=[i for i in range(len(L)) if i in cl and i not in r]; both=[i for i in miss if i in gc]
    print(k,'valid refused',len(over),'invalid accepted',len(miss),'of which gcc refuses',len(both),[name(i) for i in both[:6]])
for n in D:
    print(n,'newly refused though clang takes it:',[name(i) for i in res['new0',n]-res['newmm',n] if i not in cl][:10],'newly taken:',len(res['newmm',n]-res['new0',n]),[name(i) for i in res['newmm',n]-res['new0',n] if i in cl][:6])
M='#include <stdio.h>\nvoid dump(int i, const void* p, unsigned long n) { printf("%d:", i); for (unsigned long k = 0; k < n; k++) printf("%02x", ((const unsigned char*)p)[k]); puts(""); }\nint main(void) {'
for n,o in D.items():
  for b in ('newmm','new0'):
    ok=[i for i in range(len(L)) if i not in cl and i not in res[b,n]]
    open('v.c','w').write(H+'\n'.join(L[i] for i in ok)+'\n'); open('m.c','w').write('\n'.join(f'void f{i}(void);' for i in ok)+'\n'+M+''.join(f' f{i}();' for i in ok)+' }\n')
    subprocess.run(['clang','-w','-c','m.c','-o','m.o'],check=True); out={}
    for t,c in (('clang',['clang','-w']),('ours',[f'{S}/{b}/{o[0]}',*o[1:],'-w'])):
        e=subprocess.run(c+['-c','v.c','-o','v.o'],capture_output=True,text=True)
        if e.returncode: print(b,n,t,e.stderr[:300]); break
        subprocess.run(['clang','v.o','m.o','-latomic','-o','v'],check=True); out[t]=subprocess.run(['./v'],capture_output=True,text=True).stdout.split('\n')
    else:
        df=sorted({int(x.split(':')[0]) for x,y in zip(out['clang'],out['ours']) if x!=y}); print(b,n,'values compared',len(ok),'different',len(df),[name(i) for i in df[:12]])
