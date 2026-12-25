# need.py: which x87 instructions and run-time functions the open functions use, in clang's -O0 code and in ours
import collections,re,subprocess,os,concurrent.futures as cf
S='/tmp/claude-0/s/784911910304/scratchpad'; T=S+'/t/gaps/o'; os.makedirs(T,exist_ok=True)
units={}
for l in open(S+'/t/v6/mn.tsv'):
    p=l.rstrip('\n').split('\t'); units[p[0]]=p
want=collections.defaultdict(lambda: collections.defaultdict(set))
for l in open(S+'/t/gaps/groups.tsv'):
    g,u,c,f=l.rstrip('\n').split('\t')[:4]
    if g in ('long double','x87 in our code or in assembly','both','float128'): want[u][f].add(g)
cc={'clang':['clang', '-w', '-std=gnu17', '-w', '-O0', '-fPIE', '-fno-builtin', '-fno-jump-tables', '-fno-stack-protector', '-fcf-protection=none', '-fno-asynchronous-unwind-tables', '-ffp-contract=off', '-Xclang', '-fno-elide-constructors', '-fsanitize=signed-integer-overflow,shift-exponent,integer-divide-by-zero,bool,array-bounds,vla-bound,float-cast-overflow,builtin', '-fsanitize-trap=all', '-mllvm', '-trap-unreachable'],'cc':[S+'/bin/main/buster-wf-cc'],'opt':[S+'/bin/main/buster-wf-opt','-O2']}
def one(a):
    u,k=a; p=units[u]; o='%s/%s.%s.o'%(T,u.replace('/','_'),k)
    fl=[x for x in p[2:] if x]
    r=subprocess.run(cc[k]+fl+['-c',p[1],'-o',o],capture_output=True,text=True,errors='replace',cwd=S+'/wf-inputs/raddebugger/build')
    if r.returncode: return u,k,None
    d=subprocess.run(['llvm-objdump','-dr','--no-show-raw-insn','--no-leading-addr',o],capture_output=True,text=True,errors='replace').stdout
    os.unlink(o)
    fn=None; ins=collections.defaultdict(collections.Counter); calls=collections.defaultdict(collections.Counter)
    for l in d.splitlines():
        m=re.match(r'^<(.+)>:$',l)
        if m: fn=m.group(1); continue
        if fn is None: continue
        t=l.strip().split(None,1)
        if not t: continue
        if 'R_X86_64_PLT32' in l:
            n=re.search(r'R_X86_64_PLT32\s+([\w.$]+)',l)
            if n: calls[fn][n.group(1)]+=1
        elif re.match(r'^f[a-z0-9]+$',t[0]): ins[fn][t[0]]+=1
    return u,k,(ins,calls)
jobs=[(u,k) for u in want for k in cc]
x=collections.defaultdict(collections.Counter); rt=collections.defaultdict(lambda: collections.defaultdict(set)); bad=[]
only=collections.Counter()
with cf.ThreadPoolExecutor(4) as pool:
    for u,k,res in pool.map(one,jobs):
        if res is None: bad.append((u,k)); continue
        ins,calls=res
        for f,gs in want[u].items():
            if gs & {'long double','x87 in our code or in assembly','both'}:
                for i in ins.get(f,{}): x[i][k]+=1
            for c in calls.get(f,{}):
                if re.match(r'^__\w*(tf|xc|xf|ti|hf)\w*$',c): rt['float128' if gs&{'float128','both'} else 'long double'][c].add((k,u,f))
print('x87 instructions: functions with it in clang\'s -O0, cc, opt')
for i,c in sorted(x.items(),key=lambda t:-max(t[1].values())): print('  %-9s %4d %4d %4d'%(i,c['clang'],c['cc'],c['opt']))
for g in rt:
    print(g,'run-time functions:',', '.join('%s %d'%(n,len({(u,f) for k,u,f in s})) for n,s in sorted(rt[g].items(),key=lambda t:-len(t[1]))))
print('not compiled',bad[:6],len(bad))
for g in rt:
    print(g,'by compiler: clang, cc, opt')
    for n,q in sorted(rt[g].items(),key=lambda t:-len(t[1])):
        print('   %-18s %3d %3d %3d'%(n,*[len({(u,f) for k,u,f in q if k==c}) for c in ('clang','cc','opt')]))

