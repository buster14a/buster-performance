import random,subprocess,sys,os,concurrent.futures as cf
wf,D,seed,N=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]); os.makedirs(D,exist_ok=True)
R=random.Random(seed)
def frag(r):
    n=r.randint(0,6); o=''
    for _ in range(n): o+=r.choice(['a','bc','\\n','\\\\','\\"','\\1','2','x y','//','/*','*/',"'",',',')','(','\\\n','\\\r\n','\\ \t\n','L','#','%','z'*r.choice([1,9,40])])
    return o
def lit(r): return r.choice(['','','','L','u8','u','U'])+'"'+frag(r)+r.choice(['"','"','"','','\n','\n"','"\n'])
HEAD='int printf(const char*,...);\n#define E(x)\n#define V(...) \n#define SEL(x,y) y\n#define ID(x) x\n#define S(x) #x\n#define XS(x) S(x)\n#define ST(x) (int)sizeof(S(x)), S(x)\n'
def gen(r):
    pad=' '*r.randint(0,63); k=r.randint(0,9); L=lit(r)
    if k==0: b='const char *g = (const char*)%s;\nint after;\n'%L
    elif k==1: b='#define Q %s\nint after;\n%s'%(L,r.choice(['','const char *g=(const char*)Q;\n','E(Q)\n','int v=SEL(Q,2);\n','const char s[]=XS(Q);\n','const char s[]=XS(1 Q 3);\n']))
    elif k==2: b='E(%s\n)\nint after;\n'%L
    elif k==3: b='V(1,%s\n,%s\n)\nint after;\n'%(L,lit(r))
    elif k==4: b='const char s[]=%s(%s%s\n);\nint after;\n'%(r.choice(['S','XS']),r.choice(['','1 ','(']),L)
    elif k==5: b='#if 0\n%s\n#endif\nint after;\n'%L
    elif k==6: b='#if %s%s\n#endif\nint after;\n'%(r.choice(['','1 ','0 && ','0\n#elif ','1\n#elif ']),L)
    elif k==7: b='int v = SEL(%s\n, 4);\nint after;\n'%L
    elif k==8: b='const char *g[] = {(const char*)%s, (const char*)%s};\nint after;\n'%(L,lit(r))
    else: b='#%s %s\nint after;\n'%(r.choice(['ident','line 5','pragma x','undef X','endif' if 0 else 'warning']),L)
    return HEAD+pad+b+'const char tail[] = "t";\n'
def run(a):
    try: return subprocess.run(a,capture_output=True,timeout=20)
    except subprocess.TimeoutExpired: return subprocess.CompletedProcess(a,99,b'',b'TIMEOUT')
def objd(o):
    out=[l for l in run(['nm','-S','--defined-only',o]).stdout.decode().split('\n') if l and '.L' not in l]
    return sorted((l.split()[-1],l.split()[1] if len(l.split())>3 else '') for l in out)
def sval(o):
    # bytes of const arrays
    run(['objcopy','-O','binary','--only-section=.rodata*',o,o+'.b'])
    try: return open(o+'.b','rb').read()
    except: return b''
def one(i):
    t=gen(random.Random(seed*1000003+i)); f='%s/%d'%(D,i); open(f+'.c','w',newline='').write(t)
    r={}
    for k,x in (('wf',wf),('cl','clang'),('ba',sys.argv[6])):
        p=run([x,'-std=c17','-c']+([] if k=='cl' else ['-w'])+[f+'.c','-o',f+'.'+k]); r[k]=(p.returncode,(p.stderr+p.stdout).decode(errors='replace'),objd(f+'.'+k) if p.returncode==0 else None)
    a,b=r['wf'],r['cl']; bad=''
    if (a[0]==0)!=(b[0]==0): bad='rc'
    elif a[0]==0 and a[2]!=b[2]: bad='syms'
    elif a[0] not in (0,1): bad='crash'
    c=r['ba']; mt="missing terminating '\"'" in b[1]
    if bad and bad!='crash':
        if c[0]==a[0] and c[2]==a[2]: bad='OPEN-ACCEPTED' if (mt and a[0]==0 and b[0]!=0) else ('OPEN same as main '+bad if mt else ''); pre=1
    m=a[1].strip()[-60:] if a[0] else ''
    for e in ('.ba','.wf','.cl','.wf.b','.cl.b'):
        if os.path.exists(f+e): os.unlink(f+e)
    if not bad: os.unlink(f+'.c')
    return i,bad,t[len(HEAD):],a,b,m,r['ba']
from collections import Counter
C=Counter(); shown=0
with cf.ThreadPoolExecutor(6) as ex:
    for i,bad,t,a,b,m,r_ in ex.map(one,range(N)):
        C[('BAD '+bad) if bad else ('ok accept' if a[0]==0 else 'ok refuse '+m[m.find('): ')+3:])]+=1
        if bad and shown<int(sys.argv[5]):
            shown+=1; print(i,bad,repr(t.strip(' ')),a[0],a[1].strip()[-70:],a[2],'| CL',b[0],b[1].split('\n')[0][-70:],b[2],'| BASE',r_[0],r_[2])
print(C)
