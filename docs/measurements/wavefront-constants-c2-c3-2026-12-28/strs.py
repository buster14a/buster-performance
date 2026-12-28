# strs.py SEED SECONDS CC [ARGS]: functions whose `const` objects have string literals and copy each other's, against clang
import random,subprocess,sys,time,tempfile
seed,secs,drv=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3:]
R=random.Random(seed); D=tempfile.mkdtemp(); lit=0
def L(w=''):
    global lit; lit+=1; return '%s"s%d%s"'%(w,lit,''.join(R.choice('abcdefgh') for _ in range(R.randint(2,14))))
def expr(ks,d=0):
    r=R.random()
    if not ks or r<.2: return L()
    k,t=R.choice(ks)
    b={'K':lambda:'%s.%s'%(k,R.choice(['s','t'])),'P':lambda:k,'A':lambda:'%s[%d]'%(k,R.randrange(3)),'N':lambda:'%s.in[%d].%s'%(k,R.randrange(2),R.choice(['s','t']))}[t]()
    r=R.random()
    if r<.15: b='%s + %d'%(b,R.randint(0,2))
    elif r<.22: b='&%s[1]'%b
    elif r<.3 and d<2: b='(%d ? %s : %s)'%(R.randint(0,1),b,expr(ks,d+1))
    elif r<.38 and d<2: b='((struct K){ %s, %s, 1 }).%s'%(b,expr(ks,d+1),R.choice(['s','t']))
    elif r<.43 and d<2: b='((const char* const[2]){ %s, %s })[%d]'%(b,expr(ks,d+1),R.randint(0,1))
    return b
def func(n):
    out=['void f%d(void)'%n,'{']; ks=[]; vs=[]; c=[0]
    def block(ks,depth,dead):
        for _ in range(R.randint(2,7)):
            r=R.random(); c[0]+=1; i=c[0]; q=lambda:expr(ks)
            if r<.4:
                t=R.choice('KKPAN')
                v={'K':lambda:'const struct K k%d = { %s, %s, %d };'%(i,q(),q(),i),'P':lambda:'const char* const k%d = %s;'%(i,q()),'A':lambda:'const char* const k%d[3] = { %s, %s, %s };'%(i,q(),q(),q()),
                   'N':lambda:'const struct N k%d = { { { %s, %s, 1 }, { %s, %s, 2 } } };'%(i,q(),q(),q(),q())}[t]()
                out.append(v); ks=ks+[('k%d'%i,t)]
            elif r<.7: out.append('static const char* v%d = %s;'%(i,q())); show(i,'v%d'%i,dead)
            elif r<.78: out.append('static struct K v%d = { %s, %s, 4 };'%(i,q(),q())); show(i,'v%d.s'%i,dead); show(i,'v%d.t'%i,dead)
            elif r<.83: out.append('static char v%d = (%s)[%d];'%(i,q(),R.randint(0,2))); out.append('printf("%%d ", v%d);'%i if not dead else ';')
            elif r<.87: out.append('static int v%d = sizeof((const char*[]){ %s, %s });'%(i,q(),q())); out.append('printf("%%d ", v%d);'%i if not dead else ';')
            elif r<.92 and depth<2: out.append(R.choice(['if (0)','while (0)','if (1) ; else'])+' {'); block(ks,depth+1,True); out.append('}')
            elif depth<2: out.append('{'); block(ks,depth+1,dead); out.append('}')
    def show(i,v,dead):
        if not dead: out.append('put(%s);'%v)
        else: out.append('put(%s);'%v)
    block(ks,0,False); out.append('puts("");'); out.append('}'); return '\n'.join(out)
H='''int printf(const char*, ...); int puts(const char*);
struct K { const char* s; const char* t; int n; }; struct N { struct K in[2]; };
static const char* seen[4096]; static int count;
static void put(const char* p) { int same = 0; for (int i = 0; i < count; i += 1) { same += seen[i] == p ? i * 7 + 1 : 0; } seen[count++ & 4095] = p; printf("%s/%d ", p, same); }
'''
end=time.time()+secs; n=bad=ref=0
while time.time()<end:
    lit=0; F=4; src=H+'\n'.join(func(i) for i in range(F))+'\nint main(void) { '+' '.join('f%d();'%i for i in range(F))+' return 0; }\n'
    open(D+'/a.c','w').write(src)
    if subprocess.run(['clang','-w','-fno-merge-all-constants',D+'/a.c','-o',D+'/w'],capture_output=True).returncode: ref+=1; continue
    want=subprocess.run([D+'/w'],capture_output=True).stdout; n+=1
    q=subprocess.run(drv+['-c',D+'/a.c','-o',D+'/a.o'],capture_output=True,text=True)
    if q.returncode: got=('compiler %d %s'%(q.returncode,q.stderr[-150:])).encode()
    else:
        subprocess.run(['clang','-no-pie',D+'/a.o','-o',D+'/g'],capture_output=True); g=subprocess.run([D+'/g'],capture_output=True); got=g.stdout if g.returncode==0 else b'program %d'%g.returncode
    if got!=want:
        bad+=1; open('./strs-%d-%d.c'%(seed,bad),'w').write(src)
        if bad<4: print('BAD',seed,bad,got[:160],b'|',want[:160])
print('seed',seed,'units',n,'refused by clang',ref,'bad',bad)
