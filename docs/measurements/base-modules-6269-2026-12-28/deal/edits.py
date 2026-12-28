# edits.py TREE TIMES OUT [all]: the four units' bitcode in front of the splitter, clean and after each edit, in OUT/EDIT/UNIT.bc where it differs.
# The edits are the two of wf_bench --build-times that reach these units (arena, import; TIMES is candidate.sh's helper), and with `all` one in every
# file of the base and the linker that has a function in them: a statement on a line of its own at the start of the function in the file's middle.
import concurrent.futures as f,glob,hashlib,os,re,shlex,subprocess,sys
tree,times,out=sys.argv[1:4]; B=tree+'/build/cmake/znver5'; U=['main','main_unit_link','main_unit_executable','main_unit_dynamic']
os.makedirs(out,exist_ok=True); sha=lambda p: hashlib.sha256(open(p,'rb').read()).hexdigest()
def command(u):
    o='CMakeFiles/buster_%s.dir/Develop/src/buster/app/%s.c.o'%(u,u)
    line=subprocess.run(['ninja','-f','build-Develop.ninja','-t','commands',o],cwd=B,capture_output=True,text=True,check=True).stdout.splitlines()[-1]
    w=shlex.split(line); k=[]; skip=False
    for x in w:
        if skip or x in ('-MD','-MMD'): skip=False
        elif x in ('-o','-MF','-MT'): skip=True
        else: k.append(x)
    return k
C={u:command(u) for u in U}
def make(name):
    d=out+'/'+name; os.makedirs(d,exist_ok=True)
    def one(u): return subprocess.run(C[u]+['-o','%s/%s.bc'%(d,u)],cwd=B,capture_output=True,text=True)
    with f.ThreadPoolExecutor(4) as p: r=list(p.map(one,U))
    good=all(x.returncode==0 for x in r)
    if good and name!='clean':
        for u in U:
            if sha('%s/%s.bc'%(d,u))==sha('%s/clean/%s.bc'%(out,u)): os.remove('%s/%s.bc'%(d,u))
    return good
assert make('clean')
for n in ('arena','import'):
    subprocess.run([times,tree,n,'in'],check=True,capture_output=True); assert make('bench-'+n); subprocess.run([times,tree,n,'out'],check=True,capture_output=True)
if len(sys.argv)>4:
    files=sorted(p for p in glob.glob(tree+'/src/buster/*.[ch]')+glob.glob(tree+'/src/buster/linker/*.[ch]'))
    for p in files:
        text=open(p).read(); lines=text.split('\n')
        at=[i for i in range(1,len(lines)) if lines[i]=='{' and re.search(r'\)$',lines[i-1]) and not lines[i-1].startswith((' ','#'))]
        name=os.path.relpath(p,tree+'/src/buster').replace('/','_'); done=False
        for i in sorted(at,key=lambda i:abs(at.index(i)-len(at)//2)):
            open(p,'w').write('\n'.join(lines[:i+1]+['    __asm__ volatile("");']+lines[i+1:])); done=make(name); open(p,'w').write(text)
            if done: break
        n=len(os.listdir(out+'/'+name)) if done else 0
        print(name,len(lines),'no function' if not at else 'no unit changes' if n==0 else '%d units, %s'%(n,lines[i-1][:70]),flush=True)
        if n==0: subprocess.run(['rm','-rf',out+'/'+name])
        else: open(out+'/'+name+'/lines','w').write(str(len(lines)))
