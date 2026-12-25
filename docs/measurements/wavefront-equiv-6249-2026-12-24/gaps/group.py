# group.py: sorts today's undecided functions by what the checker has no model for
import collections,re,subprocess,concurrent.futures as cf
S='/tmp/claude-0/s/784911910304/scratchpad'
units={}
for l in open(S+'/t/v6/mn.tsv'):
    p=l.rstrip('\n').split('\t'); units[p[0]]=p
rows=[l.rstrip('\n').split('\t') for l in open(S+'/t/v6/today.txt',errors='replace')]
rows=[r for r in rows if len(r)>=5 and r[1] in ('cc','opt') and r[3]=='undecided']
X87={'fldt','flds','fldl','fildl','fildll','filds','fldz','fld1'}
typed=[r for r in rows if 'a type that' in r[4] or 'run-time function' in r[4] or r[4] in X87]
def ir(u):
    p=units[u]
    r=subprocess.run(['clang','-O0','-w','-S','-emit-llvm','-o','-','-march=x86-64-v4']+[x for x in p[2:] if x]+[p[1]],capture_output=True,text=True,errors='replace',cwd=S+'/wf-inputs/raddebugger/build')
    text=r.stdout if r.returncode==0 else ''
    body={m.group(1):m.group(0) for m in re.finditer(r'^define [^\n]*?@"?([\w.$]+)"?\([^\n]*\{\n(.*?)^\}',text,re.M|re.S)}
    alias=dict(re.findall(r'^@"?([\w.$]+)"? = [^\n]*alias [^\n]*@"?([\w.$]+)"?$',text,re.M))
    return u,body,alias
body={};alias={}
with cf.ThreadPoolExecutor(4) as pool:
    for u,b,a in pool.map(ir,sorted({r[0] for r in typed})): body[u]=b; alias[u]=a
def group(r):
    why=r[4]
    if why in X87 or 'a type that' in why or 'run-time function' in why:
        b=body[r[0]].get(r[2]) or body[r[0]].get(alias[r[0]].get(r[2],''),'')
        ld='x86_fp80' in b; q='fp128' in b.replace('x86_fp80','')
        if ld and q: return 'both'
        if q: return 'float128'
        if ld: return 'long double'
        if why in X87: return 'x87 in our code or in assembly'
        if re.search(r'__(mul|div)xc3|__(add|sub|mul|div)tf3',b): return 'long double'
        return 'types: '+why
    if why in ('a rotation by a variable','a vector shift by a variable'): return why
    if why=='a frame of variable size': return why
    if why in ('cpuid','xgetbv','cvttps2dq','packuswb','pshufb','pmulhw','pmulhuw','packssdw','vucomisd','vucomiss','vcvtsi2sd','an atomic operation of another kind','a system call of another form'): return 'instruction: '+why
    return None
if __name__=='__main__':
    n=collections.defaultdict(lambda: collections.Counter()); where=collections.defaultdict(collections.Counter); ex=collections.defaultdict(list)
    for r in rows:
        g=group(r)
        if g is None: continue
        n[g][r[1]]+=1; where[(g,r[1])][r[0].split('/')[0]]+=1
        if r[1]=='cc' and len(ex[g])<400: ex[g].append((r[0],r[2],r[4]))
    for g in sorted(n,key=lambda g:-n[g]['cc']):
        print('%-52s cc %4d opt %4d  %s | %s'%(g,n[g]['cc'],n[g]['opt'],dict(where[(g,'cc')]),dict(where[(g,'opt')])))
    with open(S+'/t/gaps/groups.tsv','w') as f:
        for r in rows:
            g=group(r)
            if g: f.write('\t'.join([g]+r[:5])+'\n')
    for g in ('x87 in our code or in assembly','types: a result of a type that isn\'t modelled','types: an argument of a type that isn\'t modelled','types: a run-time function that isn\'t modelled','instruction: a system call of another form','instruction: an atomic operation of another kind','instruction: vucomisd','instruction: vucomiss','instruction: vcvtsi2sd'):
        print(g,[(u.split('/')[-1]+':'+f,w[:12]) for u,f,w in ex[g][:40]])
