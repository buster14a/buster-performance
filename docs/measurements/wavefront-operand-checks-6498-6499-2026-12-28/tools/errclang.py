# errclang.py A B: units that A refuses and B takes; which of them clang takes
import sys,os,subprocess,multiprocessing as mp,importlib.util,re,collections
S=os.environ['S']; A,B=sys.argv[1:3]; sys.argv=['x',A,B]
sp=importlib.util.spec_from_file_location('em',S+'/tools/errmat.py'); em=importlib.util.module_from_spec(sp); sp.loader.exec_module(em)
import glob; CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
def one(u):
    name,body,ret=u; w=mp.current_process()._identity[0]; p=f'{S}/em/c{w}.c'; m=re.match(r'(.*\(\*)(\).*)',ret); hd=(m.group(1)+'t0(void)'+m.group(2)) if m else ret+' t0(void)'
    open(p,'w').write(em.PRE+hd+' { '+body+(' return 0;' if ret=='int' and not body.startswith('return') else '')+' }\n')
    r=lambda c:subprocess.run(c+['-w','-c',p,'-o',p+'.o'],capture_output=True,text=True)
    a=r([A])
    if a.returncode==0: return None
    if r([B]).returncode!=0: return None
    c=r([CL,'-std=gnu17','-ferror-limit=1']); return name,body,a.stderr.split('\n')[0][-120:],c.returncode
with mp.Pool(4) as pool: res=[x for x in pool.map(one,list(em.units()),chunksize=64) if x]
t=[x for x in res if x[3]==0]; print(len(res),'refused by A alone;',len(t),'of them clang takes')
g=collections.defaultdict(list)
for x in t: g[x[2][x[2].find('error:'):]].append(x)
for k,v in g.items(): print(len(v),k,[x[0] for x in v[:8]])
