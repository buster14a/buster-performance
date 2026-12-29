# targetvec.py CC OPT: functions with __attribute__((target)) that return 32- and 64-byte vectors spelled with a direct vector_size, at the default
# -march=x86-64. Callee and caller are two files, each built by clang -O0 and -O2, buster-cc, and buster-opt at -O2 and with --wf-opt -O2: every pairing has to print
# every lane as clang with clang does. Behind each function stand an int, a function and a 16-byte vector's function without attributes.
import subprocess,sys,tempfile,shutil,re
from concurrent.futures import ThreadPoolExecutor
D=tempfile.mkdtemp(dir='/dev/shm')
E={'int':'%d','unsigned':'%u','long':'%ld','short':'%d','float':'%g','double':'%g','char':'%d'}; Z={'int':4,'unsigned':4,'long':8,'short':2,'float':4,'double':8,'char':1}
TG={32:['avx2','avx'],64:['avx512f','avx512f,avx512bw']}
# %E the element, %V the vector_size, %T the target attribute (or nothing), %D the declarator
S={'lead':'%T %V %E %D','spec':'%T %E %V %D','spec const':'%T const %E %V %D','target behind':'%E %V %T %D','one list':'__attribute__((%t vector_size(%N))) %E %D','one list 2':'%E __attribute__((vector_size(%N) %u)) %D','extern':'extern %T %E %V %D','typeof':'%T __typeof__(%E %V) %D','two sizes':'%T %E %V %D','group':'%T %E %V (%D)'}
W={'both':(1,1),'proto':(1,0),'def':(0,1)}
C=[(s,e,n,t,w) for s in S for e in E for n in (32,64) for t in TG[n] for w in W]
def ty(s,e,n,t,on,d):
    T='__attribute__((target("%s")))'%t if on else ''; k=S[s]
    k=k.replace('%t','target("%s"),'%t if on else '').replace('%u',', target("%s")'%t if on else '').replace('%N',str(n)).replace('%V','__attribute__((vector_size(%d)))'%n).replace('%E',e).replace('%T',T)
    if s=='group': m=re.match(r'(\w+)(\(.*\))$',d); return k.replace('(%D)','(%s)%s'%(m[1],m[2]))
    return k.replace('%D',d)
def files(ch):
    a='#include <stdio.h>\n'; b='#include <stdio.h>\n'; m='int main(void) {\n'
    for i,(s,e,n,t,w) in ch:
        p,q=W[w]; l=n//Z[e]; pr=ty(s,e,n,t,p,'f%d(%s a, %s b)'%(i,e,e)); df=ty(s,e,n,t,q,'f%d(%s a, %s b)'%(i,e,e)).replace('extern ','')
        # the callee's own prototype comes first, so a target that stands on it alone counts there too
        lanes=', '.join('(%s)(a + b * %d)'%(e,k%5+1) if k%2 else '(%s)(b - a * %d)'%(e,k%3+1) for k in range(l))
        rest='int g%d = %d; int h%d(int x) { return x + g%d; }\nint __attribute__((vector_size(16))) v%d(int x) { return (int __attribute__((vector_size(16)))){ x, 2, 3, x + 1 }; }\n'%(i,i,i,i,i)
        a+=pr+';\n'+df+' { return (%s __attribute__((vector_size(%d)))){ %s }; }\n'%(e,n,lanes)+rest
        # the caller sees the target on its prototype in each case: what clang needs to call it at all
        b+=ty(s,e,n,t,1,'f%d(%s a, %s b)'%(i,e,e))+';\nextern int g%d; int h%d(int); int __attribute__((vector_size(16))) v%d(int);\n'%(i,i,i)
        b+='__attribute__((target("%s"), noinline)) void c%d(%s a, %s b) { %s __attribute__((vector_size(%d))) r = f%d(a, b); printf("%d:"); for (int k = 0; k < %d; k++) printf(" %s", r[k]); printf("\\n"); }\n'%(t,i,e,e,e,n,i,i,l,E[e])
        b+='void o%d(void) { int __attribute__((vector_size(16))) r = v%d(5); printf("%d- %%d %%d %%d %%d %%d %%d\\n", (int)sizeof(g%d), h%d(1), r[0], r[1], r[2], r[3]); }\n'%(i,i,i,i,i); m+='c%d(7, 3); o%d();\n'%(i,i)
    return a,b+m+'return 0; }\n'
B={'clang0':['clang','-O0'],'clang2':['clang','-O2'],'cc':[sys.argv[1]],'opt':[sys.argv[2],'-O2'],'strict':[sys.argv[2],'--wf-opt','-O2']}
def one(i):
    ch=[(i,C[i])]; a,b=files(ch); o={}; msg={}
    for x,t in (('a',a),('b',b)):
        open('%s/%d%s.c'%(D,i,x),'w').write(t)
        for k,c in B.items():
            r=subprocess.run(c+['-w','-c','%s/%d%s.c'%(D,i,x),'-o','%s/%d%s.%s.o'%(D,i,x,k)],capture_output=True,text=True); o[x,k]=r.returncode
            if r.returncode and k not in msg: msg[k]=next((l for l in r.stderr.split('\n') if 'error' in l),'')[-120:]
    out={}
    for p in B:
        for q in B:
            if o['a',p] or o['b',q]: out[p,q]='refused'; continue
            x='%s/%d.%s.%s'%(D,i,p,q); r=subprocess.run(['clang','%s/%da.%s.o'%(D,i,p),'%s/%db.%s.o'%(D,i,q),'-o',x],capture_output=True,text=True)
            if r.returncode: out[p,q]='link'; continue
            r=subprocess.run([x],capture_output=True,text=True); out[p,q]=r.stdout if r.returncode==0 else 'crash %d'%r.returncode; subprocess.run(['rm',x])
    return out,msg
with ThreadPoolExecutor(4) as ex: R=list(ex.map(one,range(len(C))))
n={}; shown={}
for c,(out,msg) in zip(C,R):
    ref=out['clang0','clang0']; good=ref==out['clang2','clang2']==out['clang0','clang2']==out['clang2','clang0'] and not ref.startswith(('refused','link','crash'))
    if not good: k='clang refuses' if ref=='refused' else 'clang differs with itself'; n[k]=n.get(k,0)+1; shown.setdefault(k,[]).append((c,msg.get('clang0','')[-90:], 'cc '+('refuses' if out['cc','cc']=='refused' else 'takes'))); continue
    bad=[p for p in out if out[p]!=ref]; k='right' if not bad else 'WRONG'; n[k]=n.get(k,0)+1; n['pairings']=n.get('pairings',0)+len(out)-len(bad)
    if bad: shown.setdefault(k,[]).append((c,bad[:3],[out[b][:60] for b in bad[:2]],msg))
for k,v in shown.items():
    for x in v[:8]: print(k,x)
print(len(C),n); shutil.rmtree(D)
