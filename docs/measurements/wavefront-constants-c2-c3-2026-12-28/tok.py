# tok.py SEED SECONDS DRIVER...: mutates tokens of single declarations of const_values.c; a crash, sanitizer report or hang is kept
import random,subprocess,sys,re,time,tempfile
seed,secs,drv=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3:]
R=random.Random(seed); D=tempfile.mkdtemp()
src=re.sub(r'//.*','',open('./src/samples/compiler/values/const_values.c').read())
tok=re.findall(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[A-Za-z_]\w*|\.?\d[\w.]*|\.\.\.|->|\+\+|--|<<|>>|[-+*/%&|^]=|[=!<>]=|&&|\|\||\n|\S',src)
open(D+"/a.c","w").write(" ".join(tok)); r=subprocess.run(drv+["-c",D+"/a.c","-o",D+"/a.o"],capture_output=True,text=True); print("whole",r.returncode,r.stderr[:200])
end=time.time()+secs; n=bad=0; ok=0
while time.time()<end:
    t=tok[:]
    for _ in range(R.randint(1,3)):
        i=R.randrange(len(t)); r=R.random()
        if r<.3: del t[i]
        elif r<.5: t.insert(i,t[R.randrange(len(t))])
        elif r<.7: j=min(len(t)-1,i+R.randint(1,4)); t[i],t[j]=t[j],t[i]
        elif r<.85: t[i]=R.choice(['(',')','{','}','[',']','&','*',',','?',':','0','1','-1','cv_five','cv_table','cv_outer','.a','->','sizeof','_Generic','(int)','(V4i)','__extension__','"x"','&&','%','/'])
        else: del t[i:i+R.randint(2,8)]
    f=D+'/a.c'; open(f,'w').write(' '.join(t)); n+=1
    try: r=subprocess.run(drv+['-c',f,'-o',D+'/a.o'],capture_output=True,text=True,timeout=20)
    except subprocess.TimeoutExpired: r=None
    ok+=r is not None and r.returncode==0
    if r is None or r.returncode not in(0,1) or 'Sanitizer' in r.stderr or 'runtime error' in r.stderr:
        bad+=1; open('./tok-%d-%d.c'%(seed,bad),'w').write(' '.join(t)); print('BAD',seed,bad,'hang' if r is None else r.stderr[:300])
print('seed',seed,'runs',n,'compiled',ok,'bad',bad)
