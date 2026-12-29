# Vector sizes in text of the file that is read from inside a function which hides the names in it: every form of the attribute's place, by the
# construct that is read late, by what hides the names. Values against clang, both drivers and main.
# BASECC, BCC and BOPT name the drivers.
import subprocess,os,tempfile,itertools,sys
from concurrent.futures import ThreadPoolExecutor
D=tempfile.mkdtemp(dir='/dev/shm')
A='__attribute__((vector_size(N * sizeof(T))))'
FORMS={'lead':A+' T x','spec':'T '+A+' x','behind':'T x '+A,'star':'T *'+A+' x' ,'ptr':'T '+A+' *x','group':'T (x) '+A,'array':'T '+A+' x[2]','of tag':'T x __attribute__((vector_size(sizeof(struct G))))','grp ptr':'T '+A+' (*x)[N]','fnptr':'T '+A+' (*x)(T '+A+')'}
del FORMS['star']
SIZE='(int)(sizeof(x) * 100 + sizeof(*(__typeof__(x) *)0) + _Alignof(__typeof__(x)))'
LATE={
 'member':('struct L { char c; %F; };','struct L l; r += sizeof(l) * 100 + sizeof(l.x);'),
 'nested member':('struct L { struct { char c; %F; } in; };','struct L l; r += sizeof(l) * 100 + sizeof(l.in.x);'),
 'union member':('union L { char c; %F; };','union L l; r += sizeof(l) * 100 + sizeof(l.x);'),
 'needs another':('struct K { %F; };\nstruct L { struct K k[N]; };','struct L l; r += sizeof(l) * 100 + sizeof(l.k[0].x);'),
 'param':('static int late(%F);\nstatic int late(%F) { return %S; }','__typeof__(late) *p = late; r += p != 0;'),
 'param tag':('static int late(struct H { char h[N]; } *h, %F) { return sizeof(*h) + %S; }','__typeof__(late) *p = late; r += p != 0;'),
 'inline':('static inline __attribute__((always_inline)) int late(int k) { %F; return k + %S; }','r += late(3);'),
 'inline tag':('static inline __attribute__((always_inline)) int late(int k) { struct G { char g[N * 2]; }; %F; return k + sizeof(struct G) + %S; }','r += late(3);'),
 'static fn':('static int late(int k) { %F; return k + %S; }','r += late(3);'),
 'typedef':('typedef %F;','{ x *p = 0; r += sizeof(*p) * 100 + _Alignof(x); }'),
 'object':('extern %F;','r += %S;'),
}
HIDE={'none':'','enum':'enum { N = 8 };','typedef':'typedef char T;','both':'enum { N = 2 }; typedef short T;','object':'int N = 3, T = 4; r += N + T;','tag':'struct G { char g[32]; } g; r += sizeof(g);','all':'enum { N = 2 }; typedef short T; struct G { char g[64]; } g; r += sizeof(g);'}
C=[(f,l,h,w) for f in FORMS for l in LATE for h in HIDE for w in ('body','param')]
def unit(c):
    f,l,h,w=c; F=FORMS[f]; decl,use=(t.replace('%F',F).replace('%S',SIZE) for t in LATE[l])
    head='int printf(const char *, ...);\nenum { N = 4 };\ntypedef int T;\nstruct G { char g[16]; };\n'+decl+'\n'
    if w=='body': return head+'int f(void) { int r = 0; '+HIDE[h]+' { '+use+' } return r; }\nint main(void) { printf("%d\\n", f()); return 0; }\n'
    tag='struct G { char g[8]; } *g, int k' if h in('tag','all') else 'int k'
    return head+'int f('+tag+') { int r = k; '+(HIDE[h] if h not in('tag','all') else 'r += sizeof(*g);')+' { '+use+' } return r; }\nint main(void) { printf("%d\\n", f('+('0, 1' if h in('tag','all') else '1')+')); return 0; }\n'
def run(i):
    s='%s/%d.c'%(D,i); open(s,'w').write(unit(C[i])); r=[]
    for n,c in (('clang',['clang']),('cc',[os.environ['BCC']]),('opt',[os.environ['BOPT'],'-O2']),('main',[os.environ['BASECC']])):
        o='%s/%d.%s'%(D,i,n); x=subprocess.run(c+['-w','-c',s,'-o',o+'.o'],capture_output=True,text=True)
        if x.returncode<0 or x.returncode>1: r.append('abnormal %d'%x.returncode); continue
        if x.returncode: r.append('refused: '+x.stderr.split('\n')[0].split('error:')[-1][:80]); continue
        if subprocess.run(['clang',o+'.o','-o',o],capture_output=True).returncode: r.append('link'); continue
        r.append(subprocess.run([o],capture_output=True,text=True).stdout.strip())
    return r
with ThreadPoolExecutor(4) as ex: A_=list(ex.map(run,range(len(C))))
cnt={}
for c,r in zip(C,A_):
    for n,v in zip(('cc','opt','main'),r[1:]):
        same = v==r[0] or (v[:7]=='refused' and r[0][:7]=='refused'); k=(n,'ok' if same else 'NO'); cnt[k]=cnt.get(k,0)+1
        if not same and n!='main' and cnt[k]<=12: print(n,c,'clang',r[0][:60],'ours',v)
print(len(C),sum(r[0][:7]=='refused' for r in A_),'refused by clang',cnt)
import shutil; shutil.rmtree(D)
