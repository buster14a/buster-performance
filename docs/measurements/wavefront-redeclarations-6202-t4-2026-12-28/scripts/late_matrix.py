# late_matrix.py BINDIR: a tag that a function names, and another kind of the same name in the file, before or behind it, for every way in which a
# function is read; against clang and gcc.
import itertools,subprocess,sys,tempfile,os
from concurrent.futures import ThreadPoolExecutor
B=sys.argv[1]; D=tempfile.mkdtemp(dir='/dev/shm')
FORMS={'plain':'int f(%s) { %s return 0; }','static':'static int f(%s) { %s return 0; }','noinline':'static __attribute__((noinline)) int f(%s) { %s return 0; }','inline':'static inline int f(%s) { %s return 0; }',
 'always':'static inline __attribute__((always_inline)) int f(%s) { %s return 0; }','gnu':'extern inline __attribute__((gnu_inline, always_inline)) int f(%s) { %s return 0; }','unused':None,'proto':'int f(%s);','late_proto':'int f(%s);'}
MENTION={'struct':'struct S *','union':'union S *','enum':'enum S *'}
DEF={'struct':'struct S { int a; };','union':'union S { int a; };','enum':'enum S { SA };','struct_decl':'struct S;','union_decl':'union S;'}
PLACE={'list':('%s p',''),'body':('void *p','{ %s q = 0; (void)q; }'),'inner':('int (*p)(%s)',''),'body_list':('void *p','{ int (*q)(%s) = 0; (void)q; }'),'body_proto':('void *p','{ int k(%s); }'),'sizeof':('void *p','p = p + sizeof(%s);')}
cases=[]
for fn,fs in FORMS.items():
    if fs is None: continue
    for m,mt in MENTION.items():
        for d,dt in DEF.items():
            for pl,(a,b) in PLACE.items():
                if 'proto' in fn and b: continue
                for order in ('before','behind','fwd'):
                    a1=a%mt if '%s' in a else a; b1=b%mt if '%s' in b else b
                    f=fs%((a1,) if 'proto' in fn else (a1,b1))
                    use='int main(void) { %s return 0; }'%('f(0);' if fn!='proto' else 'return 0;')
                    if fn=='late_proto': use='int g(int x) { return x ? f(0) : 0; } int main(void) { return 0; }'
                    if order=='before': s=dt+' '+f+' '+use
                    elif order=='behind': s=f+' '+dt+' '+use
                    else: s=mt.replace(' *','')+'; '+f+' '+dt+' '+use
                    cases.append(((fn,m,d,pl,order),s+'\n'))
def go(i):
    k,s=cases[i]; f=D+'/%d.c'%i; open(f,'w').write(s)
    return [subprocess.run(c+['-w','-c',f,'-o',f+'.o%d'%n],capture_output=True).returncode!=0 for n,c in enumerate((['clang'],['gcc'],[B+'/buster-cc'],[B+'/buster-opt','--wf-opt','-O2']))]
with ThreadPoolExecutor(8) as ex: v=list(ex.map(go,range(len(cases))))
import collections
c=collections.Counter(); ex={}
for (k,s),r in zip(cases,v):
    if r[0]!=r[1]: c['refs differ']+=1; continue
    for n,d in ((2,'cc'),(3,'opt')):
        t='right, '+('refused' if r[0] else 'accepted') if r[n]==r[0] else ('MISSED' if r[0] else 'FALSE REFUSAL')
        c[(d,t)]+=1
        if t in('MISSED','FALSE REFUSAL'): c[(d,t,k[0],k[4])]+=1; ex.setdefault((d,t,k[0]),s)
for k in sorted(c,key=str): print(c[k],k)
for k in ex: print(k,ex[k].strip())
