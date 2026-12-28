# random `#pragma GCC diagnostic` lines between any two tokens of preprocessed programs: the objects must stay as they are
import sys,random,subprocess,os,glob,re,concurrent.futures as F,hashlib
D=os.environ['S']+'/'+sys.argv[1]; seed=int(sys.argv[2]); per=int(sys.argv[3]); files=sys.argv[4:]
CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]; W=os.environ['S']+'/pragf'; os.makedirs(W,exist_ok=True)
tok=re.compile(r'(?:u8|[LuU])?"(?:\\.|[^"\\])*"|(?:u8|[LuU])?\'(?:\\.|[^\'\\])*\'|[A-Za-z_]\w*|\.?\d(?:[eEpP][+-]|[\w.])*|<<=|>>=|\.\.\.|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|##|[^\s\w]')
P=['ignored "-Wint-conversion"','ignored "-Wincompatible-pointer-types"','error "-Wint-conversion"','push','pop','push','pop','warning "-Weverything"','error "-Weverything"']
def pre(f):
    inc=['-I'+os.path.dirname(f)]; o=W+'/'+hashlib.md5(f.encode()).hexdigest()[:10]+'.i'
    q=subprocess.run([CL,'-E','-P','-w',*inc,f,'-o',o],capture_output=True); return o if q.returncode==0 else None
def obj(src,drv,o):
    q=subprocess.run([D+'/'+drv[0],*drv[1:],'-w','-c',src,'-o',o],capture_output=True,text=True); return (q.returncode,hashlib.md5(open(o,'rb').read()).hexdigest() if q.returncode==0 else q.stderr[-200:])
DR=(['buster-cc'],['buster-opt','-O2'])
def one(a):
    f,i,k=a; r=random.Random(seed*7919+k*131+int(hashlib.md5(f.encode()).hexdigest()[:6],16)); t=open(i,encoding='latin1').read(); T=tok.findall(t); n=len(T)
    base=W+f'/t{k}_{os.path.basename(i)}.c'; mut=W+f'/m{k}_{os.path.basename(i)}.c'
    m=r.choice([1,3,10,40,200]); at=sorted(r.randrange(n) for _ in range(m)); res=[]
    lines=[]; prev=0; cuts=set(at)
    def text(with_p):
        out=[];q=0
        for x in sorted(cuts):
            out.append(' '.join(T[q:x])); q=x
            if with_p: out+=['#pragma '+r.choice(['GCC','clang'])+' diagnostic '+r.choice(P) for _ in range(r.choice([1,1,2,3]))]
        out.append(' '.join(T[q:])); return '\n'.join(out)+'\n'
    open(base,'w',encoding='latin1').write(text(False)); open(mut,'w',encoding='latin1').write(text(True))
    for d in DR:
        os.makedirs(W+'/o',exist_ok=True); o=W+f'/o/x{k}_{os.path.basename(i)}.o'; a1=obj(base,d,o); b1=obj(mut,d,o)
        if a1!=b1 and a1[0]==0: res.append((d[0],b1))
    if not res:
        os.remove(base); os.remove(mut)
    return f,mut,res
prep=[(f,pre(f)) for f in files]; J=[(f,i,k) for f,i in prep if i for k in range(per)]
with F.ThreadPoolExecutor(4) as ex: R=list(ex.map(one,J))
b=[x for x in R if x[2]]; print(len(J),'variants of',len(files),'files,',len(b),'differ')
for x in b[:12]: print(x[1],x[2])
