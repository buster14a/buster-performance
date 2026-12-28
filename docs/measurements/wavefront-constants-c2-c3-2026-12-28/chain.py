# chain.py SEED SECONDS CC [ARGS]: `const` objects of a function that need each other in any order, against clang
import random,subprocess,sys,time,tempfile
seed,secs,drv=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3:]
R=random.Random(seed); D=tempfile.mkdtemp()
def func(n):
    out=['void f%d(void)'%n,'{']; ks=[]
    def ref():
        if not ks or R.random()<.15: return str(R.randint(1,9))
        k,t=R.choice(ks[-R.choice([2,3,12]):]); return {'s':k,'a':'%s[%d]'%(k,R.randrange(3)),'r':'%s.%s'%(k,R.choice(['x','y'])),'p':'*%s'%k}[t]
    def e(d=0):
        r=R.random()
        if d>2 or r<.4: return ref()
        if r<.75: return '(%s %s %s)'%(e(d+1),R.choice('+-*'),e(d+1))
        if r<.85: return '(%s ? %s : %s)'%(e(d+1),e(d+1),e(d+1))
        if r<.92: return '((%s)%s)'%(R.choice(['int','long','double','unsigned char']),e(d+1))
        return '(int[2]){ %s, %s }[%d]'%(e(d+1),e(d+1),R.randrange(2))
    st=0
    for i in range(R.randint(4,16)):
        r=R.random(); ty=R.choice(['int','long','double','float','short','unsigned'])
        if r<.5: out.append('const %s k%d = %s;'%(ty,i,e())); ks.append(('k%d'%i,'s'))
        elif r<.65: out.append('const %s k%d[3] = { %s, %s, %s };'%(ty,i,e(),e(),e())); ks.append(('k%d'%i,'a'))
        elif r<.78: out.append('const struct P k%d = { %s, %s };'%(i,e(),e())); ks.append(('k%d'%i,'r'))
        elif r<.88 and st<6: st+=1; out.append('static %s v%d = %s; printf("%%g ", (double)v%d);'%(ty,i,e(),i))
        elif r<.93 and ks: out.append('{ enum { E%d_%d = sizeof(struct Q%d { int q[2]; }) }; static double v%d = %s; printf("%%g ", v%d); }'%(n,i,i,i,e(),i))
        else: out.append('static struct P v%d = { %s, %s }; printf("%%g %%g ", (double)v%d.x, v%d.y);'%(i,e(),e(),i,i))
    out.append('static double last[2] = { %s, %s }; printf("%%g %%g\\n", last[0], last[1]);'%(e(),e())); out.append('}'); return '\n'.join(out)
end=time.time()+secs; n=bad=ref_=0
while time.time()<end:
    src='int printf(const char*, ...);\nstruct P { long x; double y; };\n'+'\n'.join(func(i) for i in range(4))+'\nint main(void) { f0(); f1(); f2(); f3(); return 0; }\n'
    open(D+'/a.c','w').write(src)
    if subprocess.run(['clang','-w',D+'/a.c','-o',D+'/w'],capture_output=True).returncode: ref_+=1; continue
    want=subprocess.run([D+'/w'],capture_output=True).stdout; n+=1
    q=subprocess.run(drv+['-c',D+'/a.c','-o',D+'/a.o'],capture_output=True,text=True)
    if q.returncode: got=('compiler %d %s'%(q.returncode,q.stderr[-150:])).encode()
    else:
        subprocess.run(['clang','-no-pie',D+'/a.o','-o',D+'/g'],capture_output=True); g=subprocess.run([D+'/g'],capture_output=True); got=g.stdout if g.returncode==0 else b'program %d'%g.returncode
    if got!=want:
        bad+=1; open('./chain-%d-%d.c'%(seed,bad),'w').write(src)
        if bad<4: print('BAD',seed,bad,got[:200],b'|',want[:120])
print('seed',seed,'units',n,'refused by clang',ref_,'bad',bad)
