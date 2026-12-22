import subprocess,sys,os,concurrent.futures as cf
S='/tmp/claude-0/s/634105549498/scratchpad/'
drv=sys.argv[1]; a,b=int(sys.argv[2]),int(sys.argv[3]); D=S+'cs/'; os.makedirs(D,exist_ok=True)
def run(c,t=20):
    try: return subprocess.run(c,capture_output=True,text=True,timeout=t)
    except subprocess.TimeoutExpired: return None
def one2(i):
    q=S+'cs/s%d'%i
    run([S+'bin/base-cc','-c',q+'a.c','-o',q+'.b.o']); run(['clang',q+'.b.o','-o',q+'.b.x','-lm']); r=run([q+'.b.x'],20)
    return 'ok' if r and r.stdout+str(r.returncode)==open(q+'.ref').read() else 'no'
def one(i):
    p=D+'s%d'%i
    if not os.path.exists(p+'a.c'):
        if not os.path.exists(p+'.c'): run(['csmith','-s',str(i),'--no-packed-struct','--max-funcs','8','-o',p+'.c'])
        run(['python3',S+'ai_cs.py',p+'.c',p+'a.c'])
    if not os.path.exists(p+'.ref'):
        r=run(['clang','-w','-O1','-I/usr/include/csmith',p+'.c','-o',p+'.x','-lm'],60); r=run([p+'.x'],5)
        open(p+'.ref','w').write('T' if r is None else r.stdout+str(r.returncode))
    ref=open(p+'.ref').read()
    if ref=='T': return i,'skip'
    q=p+'.'+os.path.basename(drv)
    r=run([S+'bin/'+drv,'-c','-I/usr/include/csmith',p+'a.c','-o',q+'.o'])
    if r is None or r.returncode: return i,'compile '+(r.stderr[:160].replace(chr(10),' ') if r else 'timeout')
    r=run(['clang',q+'.o','-o',q+'.x','-lm'])
    if r.returncode: return i,'link '+r.stderr[:160].replace(chr(10),' ')
    r=run([q+'.x'],20)
    if r is None or r.stdout+str(r.returncode)!=ref:
        if drv!='base-cc' and one2(i)!='ok': return i,'both'
        return i,'WRONG'
    os.remove(q+'.x'); os.remove(q+'.o')
    return i,'ok'
from collections import Counter
c=Counter()
with cf.ThreadPoolExecutor(4) as ex:
    for i,r in ex.map(one,range(a,b)):
        c[r.split()[0]]+=1
        if r not in('ok','skip','both'): print(i,r)
print(drv,c)
