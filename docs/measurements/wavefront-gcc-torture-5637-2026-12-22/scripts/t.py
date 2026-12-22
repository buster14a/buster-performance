import subprocess as sp,os,re,glob,json,sys,resource,shlex,time,collections
from concurrent.futures import ThreadPoolExecutor as T
G='/tmp/claude-0/s/250668133554/scratchpad/gt';E=G+'/src/gcc/testsuite/gcc.c-torture/execute';W=G+'/run'
CC={'gcc':['gcc','-O0'],'clang':['clang','-O0','-Wno-error=implicit-int','-Wno-error=implicit-function-declaration','-Wno-error=int-conversion','-Wno-error=incompatible-pointer-types','-Wno-error=return-type'],'wf':[os.environ.get('WF',G+'/wf')]}
def lim():
    resource.setrlimit(resource.RLIMIT_FSIZE,(1<<26,1<<26));resource.setrlimit(resource.RLIMIT_CORE,(0,0))
def r(a,cwd,t,pre=None):
    try: x=sp.run(a,cwd=cwd,capture_output=True,timeout=t,stdin=sp.DEVNULL,preexec_fn=pre);return x.returncode,(x.stderr.decode(errors='replace')),x.stdout
    except sp.TimeoutExpired: return 'timeout','',b''
def opts(s,p):
    o=[]
    for m in re.finditer(r'\{\s*dg-(?:additional-)?options\s+(?:"([^"]*)"|\{\s*"([^"]*)"\s*\})\s*(\{\s*target[^\n]*)?',s):
        t=m.group(3) or ''
        if t and not('x86_64' in t or 'fpic' in t): continue
        o+=shlex.split(m.group(1) or m.group(2) or '')
    x=p[:-2]+'.x'
    if os.path.exists(x) and 'fno-trapping-math' in open(x).read(): o.append('-fno-trapping-math')
    if '/ieee/' in p: o.append('-fno-inline')
    return o
def one(p):
    s=open(p,errors='replace').read();n=os.path.relpath(p,E)[:-2];d=f'{W}/{n.replace("/","_")}';os.makedirs(d,exist_ok=True);o=opts(s,p);res={}
    for c in WHO:
        rc,e,_=r([*CC[c],'-w',*o,'-c',p,'-o',f'{d}/{c}.o'],d,20)
        if rc!=0: res[c]=['compile',rc,next((l for l in e.splitlines() if 'error' in l),e[:300])[-300:]];continue
        rc,e,_=r(['clang','-no-pie',f'{d}/{c}.o','-lm','-o',f'{d}/{c}'],d,20)
        if rc!=0: res[c]=['link',rc,' ; '.join(sorted(set(re.findall(r"undefined reference to `[^']*'|multiple definition of `[^']*'",e))) or [e[-200:]])];continue
        rc,e,out=r(['unshare','-n',f'{d}/{c}'],d,8,lim);res[c]=['run',rc,e[-150:]];os.unlink(f'{d}/{c}')
    return n,o,res
if __name__=='__main__':
    WHO=sys.argv[1].split(',');F=sorted(glob.glob(E+'/*.c')+glob.glob(E+'/ieee/*.c'))
    if len(sys.argv)>3: F=[f for f in F if re.search(sys.argv[3],f)]
    t=time.time()
    with T(4) as q: R=list(q.map(one,F))
    json.dump(R,open(sys.argv[2],'w'));print(len(R),'programs',round(time.time()-t),'s')
    for c in WHO: print(c,collections.Counter((x[2][c][0],'ok' if x[2][c][1]==0 else x[2][c][1]) for x in R).most_common())
