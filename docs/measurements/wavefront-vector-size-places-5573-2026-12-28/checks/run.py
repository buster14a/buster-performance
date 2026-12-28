import sys,subprocess,os,json,hashlib,concurrent.futures as cf
S=os.path.dirname(os.path.abspath(__file__)); tsv=sys.argv[1]; d=os.path.abspath(sys.argv[2]); os.makedirs(d,exist_ok=True)
CC=os.environ.get('BCC',S+'/dev0/buster-cc'); OPT=os.environ.get('BOPT',S+'/dev0/buster-opt')
open(d+'/main.c','w').write('int printf(const char*,...); int f(void); int main(void){printf("%d",f());return 0;}')
subprocess.run(['clang','-c',d+'/main.c','-o',d+'/main.o'],check=True)
def run(name,src,who):
    c=f'{d}/{name}.c'; o=f'{d}/{name}.{who}.o'; x=f'{d}/{name}.{who}'
    for q in (o,x):
        if os.path.exists(q): os.unlink(q)
    cmd={'clang':['clang','-w','-std=gnu17','-O0','-c',c,'-o',o],'gcc':['gcc','-w','-std=gnu17','-O0','-c',c,'-o',o],'cc':[CC,'-c',c,'-o',o],'opt':[OPT,'--wf-opt','-O2','-c',c,'-o',o]}[who]
    r=subprocess.run(cmd,capture_output=True,text=True,timeout=60)
    if r.returncode!=0:
        e=[l for l in r.stderr.splitlines() if 'error' in l] or r.stderr.splitlines()
        return 'REF' if r.returncode>0 else f'SIG{r.returncode}', (e[0] if e else '')
    l=subprocess.run(['clang','-no-pie',d+'/main.o',o,'-o',x],capture_output=True,text=True)
    if l.returncode: return 'LINK',l.stderr.splitlines()[0]
    r=subprocess.run([x],capture_output=True,text=True,timeout=20)
    return (r.stdout if r.returncode==0 else f'CRASH{r.returncode}'),''
rows=[l.rstrip('\n').split('\t',1) for l in open(tsv) if l.strip()]
whos=['clang','gcc','cc','opt']
CF=S+'/refcache.json'; cache=json.load(open(CF)) if os.path.exists(CF) else {}
def cached(n,s,w):
    if w in('cc','opt'): return run(n,s,w)
    k=w+hashlib.sha1(s.encode()).hexdigest()
    if k not in cache: cache[k]=run(n,s,w)
    return cache[k]
def job(r):
    n,s=r; open(f'{d}/{n}.c','w').write(s.replace('\\n','\n')+'\n'); return n,[cached(n,s,w) for w in whos]
bad=0
with cf.ThreadPoolExecutor(4) as ex:
    for n,res in ex.map(job,rows):
        v=[x[0] for x in res]
        ok = v[2]==v[0] and v[3]==v[0] or (v[2]==v[1] and v[3]==v[1])
        bad+=not ok
        if not ok or '-a' in sys.argv:
            print(('ok  ' if ok else 'BAD ')+n.ljust(24),' '.join(a.ljust(9) for a in v), ' | '.join(x[1][-110:] for x in res if x[1]))
print('rows',len(rows),'bad',bad)
json.dump(cache,open(CF,'w'))
