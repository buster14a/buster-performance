# stress.py [NAME...]: quick builds of the small tree with small limits in the inliner, so that its rare paths are common; each has to give clang's results
import subprocess,sys,os,re,concurrent.futures as cf
D='/home/user/w/strs'; T='/home/user/w/small'; W='/dev/shm/stress'; os.makedirs(W,exist_ok=True)
F='src/buster/compiler/c_wavefront_opt_inline.c'
def d(name,v): return (r'#define '+name+r' .*?( //.*)?\n', f'#define {name} {v}\n')
V={
 'depth2':[d('BUSTER_WF_INL_DEPTH','2u')],
 'depth4':[d('BUSTER_WF_INL_DEPTH','4u')],
 'kept1':[d('BUSTER_WF_INL_KEPT','1u')],
 'kept3':[d('BUSTER_WF_INL_KEPT','3u')],
 'objects2':[d('BUSTER_WF_INL_OBJECTS','2u')],
 'objects0':[d('BUSTER_WF_INL_OBJECTS','0u')],
 'states':[d('BUSTER_WF_INL_STATES','24u'),d('BUSTER_WF_INL_FOLDS','1u')],
 'blocks':[d('BUSTER_WF_INL_BLOCKS','6u')],
 'rows':[d('BUSTER_WF_INL_ROWS','60u')],
 'room':[d('BUSTER_WF_INL_ROOM','(UINT32_C(1) << 11)')],
 'masks':[(r'inl->mask_cap = 1u << 18;','inl->mask_cap = 1u << 9;')],
 'lists':[(r'inl->list_cap = 1u << 16;','inl->list_cap = 3u;'),(r'inl->lane_cap = 1u << 20;','inl->lane_cap = 40u;')],
 'grow':[(r'return tokens \+ 2000u;','return tokens < 60u ? tokens : 60u;'),d('BUSTER_WF_INL_FRAME','32u')],
 'much':[(r'static const WfInlRule wf_inl_fast = .*\n','static const WfInlRule wf_inl_fast = { .call = 0u, .rows = 400u, .loop = 400u, .few = 400u, .cost = 100000 };\n'),(r'return tokens \+ 2000u;','return tokens + 200000u;'),d('BUSTER_WF_INL_FRAME','65536u')],
}
src=open(f'{T}/{F}').read()
def build(n):
    o='/home/user/w/s2out/st-'+n
    if os.path.exists(o) and os.path.getmtime(o)>os.path.getmtime(f'{T}/{F}') and 'fresh' not in os.environ: return n
    t=src
    for a,b in V[n]:
        t,c=re.subn(a,lambda m:b,t,count=1); assert c==1,(n,a)
    b=f'{D}/{n}'; subprocess.run(f'rm -rf {b} && mkdir -p {b} && git ls-files -z -c -o --exclude-standard | grep -zv "^docs/\\|^tests/" | xargs -0 cp --parents -t {b}',shell=True,cwd=T,check=True)
    open(f'{b}/{F}','w').write(t); subprocess.run(['/home/user/w/qb.sh',b,'st-'+n,'8'],check=True); subprocess.run(['rm','-rf',b])
    return n
names=sys.argv[1:] or list(V)
with cf.ThreadPoolExecutor(4) as p: list(p.map(build,names))
P=T+'/tests/wavefront/opt_exec/'; PROG=['inline','inline_blocks','inline_small','inline_objects','struct_copies','verified','vectors']
def sh(c,**k): return subprocess.run(c,capture_output=True,**k)
want={}
for p in PROG:
    sh(['clang','-w','-std=gnu17','-O1',P+p+'.c','-o',f'{W}/{p}.c','-lm']); r=sh([f'{W}/{p}.c']); want[p]=(r.returncode,r.stdout)
def run(a):
    n,p,l=a; o=f'{W}/{n}.{p}{l}'
    c=sh(['/home/user/w/s2out/st-'+n,l,'-w','-std=gnu17','--opt-verify','--opt-report','-c',P+p+'.c','-o',o+'.o'],timeout=60)
    if c.returncode: return (n,p,l,'refused: '+c.stderr.decode(errors='replace')[-160:].strip())
    if sh(['clang',o+'.o','-o',o+'.x','-lm']).returncode: return (n,p,l,'does not link')
    r=sh([o+'.x'],timeout=30); f=len(re.findall(rb'takes -O0',c.stderr)); os.unlink(o+'.o'); os.unlink(o+'.x')
    return (n,p,l,'' if (r.returncode,r.stdout)==want[p] else f'WRONG (exit {r.returncode})',f)
with cf.ThreadPoolExecutor(4) as p: R=list(p.map(run,[(n,p,l) for n in names for p in PROG for l in ('-O1','-O2')]))
for n in names:
    bad=[x for x in R if x[0]==n and x[3]]; print(f'{n}: {sum(1 for x in R if x[0]==n)-len(bad)} right, {sum(x[4] for x in R if x[0]==n and len(x)>4)} functions with -O0 code; '+'; '.join(f'{x[1]} {x[2]} {x[3]}' for x in bad)[:600])
