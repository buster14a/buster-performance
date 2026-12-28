import random,subprocess,sys,os,concurrent.futures as cf
S=os.path.dirname(os.path.abspath(__file__)); B=os.environ.get('BDIR',S+'/dev0')
E={'signed char':(1,1,1),'unsigned char':(1,0,1),'short':(2,1,1),'unsigned short':(2,0,1),'int':(4,1,1),'unsigned':(4,0,1),'long':(8,1,1),'unsigned long':(8,0,1),'float':(4,1,0),'double':(8,1,0)}
def decl(r,t,n,z,init=''):
    a=f'__attribute__((vector_size({z})))'
    f=r.randrange(7)
    return [f'{t} {n} {a}{init};',f'{t} {a} {n}{init};',f'{a} {t} {n}{init};',f'{t} ({n}) {a}{init};',f'const int dummy_{n} = 1; (void)dummy_{n}; {t} {a} {n}{init};',f'typedef {t} T_{n} {a}; T_{n} {n}{init};',f'typedef {t} {a} T_{n}, *P_{n}; T_{n} {n}{init}; P_{n} p_{n} = &{n}; (void)p_{n};'][f]
def tn(t,z): return f'{t} __attribute__((vector_size({z})))'
class G:
    def __init__(s,r): s.r=r
    def vec(s,t,z,d):
        r=s.r; sz,sg,it=E[t]; nl=z//sz
        c=r.randrange(12) if d>0 else 0
        vs=[v for v,(vt,vz) in s.vars.items() if vt==t and vz==z]
        if c<=1 or d<=0:
            if vs and r.random()<.8: return r.choice(vs)
            return f'(({tn(t,z)}){{'+','.join(s.lit(t) for _ in range(min(nl,r.randrange(1,9))))+'})'
        if c<=5:
            op=r.choice(['+','-','*']+(['&','|','^'] if it else ['/']))
            a=s.vec(t,z,d-1); b=s.vec(t,z,d-1) if r.random()<.6 else s.scal(t)
            if op=='/' : b='('+tn(t,z)+'){'+','.join(['2']*min(nl,300))+'}' if nl<=64 else ('2.0f' if t=='float' else '2.0')
            if r.random()<.4 and b!=a and op not in('/',): a,b=(b,a)
            if op=='*' and not it: b=s.scal(t) if 'v' in b else b
            return f'({a} {op} {b})'
        if c==6 and it:
            # shift
            b=str(r.randrange(8*sz)) if r.random()<.6 else f'(({s.vec(t,z,0)}) & {8*sz-1})'
            a=s.vec(t,z,d-1)
            return f'({a} {r.choice(["<<",">>"])} {b})'
        if c==7:
            op=r.choice(['==','!=','<','<=','>','>='])
            ct={1:'signed char',2:'short',4:'int',8:'long'}[sz]
            x=f'({s.vec(t,z,d-1)} {op} {s.vec(t,z,d-1) if r.random()<.7 else s.scal(t)})'
            return f'(({tn(t,z)}){x})' if it else f'(({tn(t,z)})({x} & {"0x3f800000" if sz==4 else "0x3ff0000000000000"}))'
        if c==8: return f'(-{s.vec(t,z,d-1)})'
        if c==9 and it: return f'(~{s.vec(t,z,d-1)})'
        if c==10 and it:
            b=s.vec(t,z,d-1)
            return f'({s.vec(t,z,d-1)} {r.choice(["/","%"])} (({b} & 15) + 1))'
        if c==11:
            return f'(cnd ? (({tn(t,z)}){s.vec(t,z,0)}) : (({tn(t,z)}){s.vec(t,z,0)}))'
        return s.vec(t,z,0)
    def lit(s,t):
        r=s.r; sz,sg,it=E[t]
        return str(r.randrange(0,100) if not sg else r.randrange(-100,100)) if it else r.choice(['0.5','1.5','2','-3.25','4','8','0.125'])
    def scal(s,t):
        r=s.r; sz,sg,it=E[t]
        o=[s.lit(t)]
        if it:
            o+=[f's_{k}' for k,(ks,kg,ki) in (('c',(1,1,1)),('h',(2,1,1)),('i',(4,1,1)),('l',(8,1,1))) if ks<=sz]
            if sz>=4: o+=['1L','2ul','sizeof(int)','(short)3',"'a'",'(1+2)','(1 << 4)']
            if sz==1: o+=['200','-128','255']
            if sz==4: o+=['0xFFFFFFFFL','0x80000000','-2147483647L']
        else:
            o+=['2.0','-0.5','(1.0/4)','3','-2','1.5f','(-2.0*0.5)','s_f','s_h','(double)2','16777216']
            if sz==8: o+=['0.1','s_i','s_d','1e300','4294967296L']
        return r.choice(o)
def gen(seed):
    r=random.Random(seed); g=G(r)
    out=['int printf(const char *, ...);','unsigned long H; static void mix(const void *p, unsigned long n) { const unsigned char *q = p; for (unsigned long i = 0; i < n; i++) H = (H ^ q[i]) * 1099511628211ul; }']
    fs=[]
    for f in range(4):
        t=r.choice(list(E)); z=r.choice([x for x in (4,8,16,16,32,64,128,256,512,1024) if x>=E[t][0]])
        g.vars={}
        body=['signed char s_c = 3; short s_h = -5; int s_i = 77; long s_l = -9; float s_f = 0.25f; double s_d = 1.75; volatile int cv = %d; int cnd = cv; (void)s_c; (void)s_h; (void)s_i; (void)s_l; (void)s_f; (void)s_d; (void)cnd;'%r.randrange(2)]
        glob=''
        n=E[t][0]
        g.vars['a']=(t,z); g.vars['b']=(t,z)
        for k in range(r.randrange(2,5)):
            v=f'v{f}_{k}'
            if r.random()<.25:
                d=decl(r,t,v,z,' = {'+','.join(g.lit(t) for _ in range(min(6,z//n)))+'}')
                if 'dummy' not in d and '*P_' not in d: glob+=(('static ' if d.startswith(t) and r.random()<.5 and 'typedef' not in d else '')+d+'\n')
                else: body.append(d)
            else: body.append(decl(r,t,v,z,' = '+g.vec(t,z,2)))
            g.vars[v]=(t,z)
        for k in range(r.randrange(1,5)):
            v=r.choice([x for x in g.vars])
            it=E[t][2]
            c=r.randrange(4)
            if c==0: body.append(f'{v} = {g.vec(t,z,3)};')
            elif c==1: body.append(f'{v} {r.choice(["+","-","*"])}= {g.vec(t,z,2) if r.random()<.5 else g.scal(t)};')
            elif c==2: body.append(f'{v}[{r.randrange(z//n)}] = {g.lit(t)};')
            else: body.append(f'for (int q = 0; q < {min(3,z//n)}; q++) {v}[q] += a[q];')
        body.append(f'mix(&{r.choice(list(g.vars))}, {z});')
        body.append(f'return {g.vec(t,z,3)};')
        sfx=r.random()<.5
        p=lambda n:(f'{t} {n} __attribute__((vector_size({z})))' if sfx else f'{t} __attribute__((vector_size({z}))) {n}')
        out.append(glob+f'{r.choice(["","static ","__attribute__((noinline)) "])}{tn(t,z)} f{f}({p("a")}, {p("b")}) {{\n  '+'\n  '.join(body)+'\n}')
        lits=lambda:'{'+','.join(g.lit(t) for _ in range(min(z//n,12)))+'}'
        fs.append(f'  {{ {p("x")} = {lits()}; {p("y")} = {lits()}; {p("w")} = f{f}(x, y); mix(&w, {z}); printf("{f} %016lx\\n", H); }}')
    out.append('int main(void) {\n'+'\n'.join(fs)+'\n  return 0;\n}')
    return '\n'.join(out)+'\n'
def one(seed,D):
    c=f'{D}/f{seed}.c'; open(c,'w').write(gen(seed))
    def cc(cmd,o):
        r=subprocess.run(cmd+[c,'-o',o],capture_output=True,text=True); return r.returncode,r.stderr
    rc,e=cc(['clang','-w','-std=gnu17','-O0','-ffp-contract=off'],f'{D}/f{seed}.ref')
    if rc: 
        res=[]
        for w,cmd in (('cc',[B+'/buster-cc','-c']),('opt',[B+'/buster-opt','--wf-opt','-O2','-c'])):
            k,_=cc(cmd,f'{D}/f{seed}.{w}.o')
            if k==0: res.append(f'{w} ACCEPTS what clang refuses: '+[l for l in e.splitlines() if 'error' in l][0][:200])
        return seed,'invalid',res
    ref=subprocess.run([f'{D}/f{seed}.ref'],capture_output=True,text=True); res=[]
    if ref.returncode<0: return seed,'refcrash',[]
    for w,cmd in (('cc',[B+'/buster-cc','-c']),('opt',[B+'/buster-opt','--wf-opt','-O2','-c'])):
        k,e2=cc(cmd,f'{D}/f{seed}.{w}.o')
        if k: res.append(f'{w} REFUSES: '+e2.strip()[-200:]); continue
        l=subprocess.run(['clang','-no-pie',f'{D}/f{seed}.{w}.o','-o',f'{D}/f{seed}.{w}'],capture_output=True,text=True)
        if l.returncode: res.append(w+' LINK '+l.stderr[:200]); continue
        o=subprocess.run([f'{D}/f{seed}.{w}'],capture_output=True,text=True)
        if o.stdout!=ref.stdout or o.returncode!=ref.returncode: res.append(f'{w} DIFFERS rc {o.returncode}')
    if not res:
        for x in ('.c','.ref','.cc','.cc.o','.opt','.opt.o'):
            try: os.unlink(f'{D}/f{seed}{x}')
            except OSError: pass
    return seed,'ok',res
if __name__=='__main__':
    a,b=int(sys.argv[1]),int(sys.argv[2]); D=S+'/fz'; os.makedirs(D,exist_ok=True); n={}
    with cf.ThreadPoolExecutor(4) as ex:
        for s,k,res in ex.map(lambda q:one(q,D),range(a,b)):
            n[k]=n.get(k,0)+1
            for x in res: n['bad']=n.get('bad',0)+1; print(s,x)
    print(n)
