#!/usr/bin/env python3
# why.py CC: the units of errmat.py that CC accepts and clang refuses, by place and by clang's words
import sys,os,re,subprocess,multiprocessing as mp,collections,importlib.util
S=os.environ['S']; cc=sys.argv[1]; sys.argv=['drift',cc,cc]
sp=importlib.util.spec_from_file_location('dr',S+'/tools/drift.py'); dr=importlib.util.module_from_spec(sp); sp.loader.exec_module(dr); em=dr.em; N=dr.N
D=S+'/wy'; os.makedirs(D,exist_ok=True)
def chunk(us):
    w=mp.current_process()._identity[0]; p=f'{D}/w{w}.c'
    open(p,'w').write(em.PRE+''.join(re.sub(r'\bg\(',f'g{k}(',dr.fn(*u,f't{k}')) for k,u in enumerate(us)))
    e=subprocess.run(['clang','-std=gnu17','-fsyntax-only','-w','-ferror-limit=0','-Wno-everything',p],capture_output=True,text=True,errors='replace').stderr; bad={}
    for m in re.finditer(r'^[^\n:]*:(\d+):\d+: (?:fatal )?error: (.*)$',e,re.M): bad.setdefault(int(m[1])-N-1,m[2])
    r=[]
    for k,u in enumerate(us):
        if k in bad:
            open(p,'w').write(em.PRE+dr.fn(*u,'t0'))
            if subprocess.run([cc,'-w','-c',p,'-o',p+'.o'],capture_output=True).returncode==0: r.append((u[0],u[1],bad[k]))
    return r
if __name__=='__main__':
    us=list(em.units()); cs=[us[i:i+250] for i in range(0,len(us),250)]
    with mp.Pool(4) as pool: res=[u for r in pool.imap(chunk,cs) for u in r]
    print(len(res),'accepted though clang refuses them'); g=collections.OrderedDict()
    for n,b,m in res:
        k=re.sub(r"'[^']*'( \(aka '[^']*'\))?","'..'",m); k=re.sub(r'\((vector of )?.*? values?\)','',k); g.setdefault(k[:110],[]).append((dr.place(n),b))
    for k,v in sorted(g.items(),key=lambda x:-len(x[1]))[:45]:
        c=collections.Counter(x[0] for x in v); print(f'{len(v):5} {k} | '+', '.join(f'{a} {b}' for a,b in c.most_common(4))[:120]+' | '+v[0][1][:60]+' | '+v[len(v)//2][1][:60])
    # CAUSE: by what a check would ask
    C=[('left operand no modifiable lvalue',r"expression is not assignable|const-qualified|assignment to cast|array type .* is not assignable|non-object type|cannot (increment|decrement) value|read-only"),
       ('vector and something else in an operator',r"vector"),
       ('arms of ?:',r"incompatible operand types"),
       ('call of something that is no function',r"called object type"),
       ('pointers to different types subtracted',r"are not pointers to compatible types"),
       ('initializer of another type',r"^initializing|illegal initializer|array initializer|initializer"),
       ('assignment from another type',r"^assigning"),
       ('unary operator',r"invalid argument type|indirection requires|cannot take the address|address of"),
       ('subscript',r"subscript"),
       ('member of something that is no structure',r"member reference"),
       ('cast',r"used type|cast to"),
       ('argument',r"^passing"),
       ('return',r"^returning"),
       ('void or a struct in && || , or an array in op=',r"invalid operands to binary expression"),
       ('goto, switch',r"indirect goto|statement requires expression of integer")]
    n=collections.Counter(); ex={}; rest=collections.Counter()
    for a,b,m in res:
        w='vector' in m or re.search(r'\b(v|fv|lv)\b',b) and dr.place(a) in('binary operator','compound assignment','?:')
        k=next((c for c,r in C if (w if c.startswith('vector') else re.search(r,m))),None)
        if k is None: rest[m[:90]]+=1; k='rest'
        n[k]+=1; ex.setdefault(k,[]).append(b)
    print('---'); 
    for k,v in n.most_common(): print(f'{v:5} {k} | '+' | '.join(ex[k][i*len(ex[k])//5][:50] for i in range(5)))
    print(sum(n.values()),rest.most_common(12))
