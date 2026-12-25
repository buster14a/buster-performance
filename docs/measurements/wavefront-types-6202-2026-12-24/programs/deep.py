# deep.py SEED COUNT: programs with pointers of 5 to 20 levels, read, written, stepped, passed and compared; clang -O0 against both drivers
import random,subprocess,sys,os
S='/tmp/claude-0/s/828884553907/scratchpad/'; W=S+'dp/w'+sys.argv[1]; os.makedirs(W,exist_ok=True); os.chdir(W)
from multiprocessing import Pool
BASES=[('char','7','%d'),('int','70','%d'),('unsigned short','700','%d'),('double','2.5','%g'),('struct P','{ 3, 4 }',None),('fn','inc',None),('arr','{ 5, 6, 7 }',None),('void*','&anchor',None),('const long','11','%ld'),('_Bool','1','%d'),('__int128','9',None),('enum E','E1','%d'),('_Complex float','2.0f',None)]
def program(rng):
    b,init,fmt=rng.choice(BASES); n=rng.randint(5,20)
    def decl(k,name):
        st='*'*k
        if b=='fn': return f'int ({st}{name})(int)'
        if b=='arr': return f'short ({st}{name})[3]'
        return f'{b} {st}{name}'
    def leaf(e): # value of an expression of the base type
        if b=='struct P': return f'({e}).a * 10 + ({e}).b'
        if b=='fn': return f'({e})(4)'
        if b=='arr': return f'({e})[1] + (int)sizeof({e})'
        if b=='void*': return f'({e}) == (void*)&anchor'
        if b=='_Complex float': return f'(int)__real__({e})'
        return f'(int)({e})'
    o=['int printf(const char*, ...);','struct P { int a, b; };','enum E { E0, E1 = 77 };','static int anchor;','static int inc(int x) { return x + 1; }']
    if b=='fn': o.append('int (*p1)(int) = inc;'); lo=2; base1='p1'
    elif b=='arr': o.append('short v[3] = { 5, 6, 7 };'); o.append('short (*p1)[3] = &v;'); lo=2
    else: o.append(f'{b} v = {init};'); o.append(f'{b} *p1 = &v;'); lo=2
    for k in range(lo,n+1):
        o.append(f'{decl(k,"p%d"%k)} = &p{k-1};')
    # an array of pointers to step over
    m=rng.randint(max(2,n-3),n); o.append(f'{decl(m,"a[3]")} = {{ {"p1" if m==1 else "&p%d"%(m-1)}, 0, &p{m-1} }};')
    o.append('struct H { char pad; '+decl(m,'m')+'; } h = { 1, &p%d };'%(m-1))
    o.append(decl(m,'id'+('('+decl(m,'x')+')')) .replace('id(','id(') + ' { return x; }' if b not in('fn','arr') else f'typedef {decl(m,"T")}; T id(T x) {{ return x; }}')
    def deref(e,k): # e has k levels; down to the base
        while k>0:
            c=rng.randrange(7); j=rng.randint(1,k)
            if c<=2: e='('+'*'*j+e+')'; k-=j
            elif c==3: e=f'{e}[0]'; k-=1
            elif c==4: e=f'(*&*{e})'; k-=1
            elif c==5: e=f'(*({e} + 0))'; k-=1
            elif len(e)<12 and e[0]!='i' and '(' not in e: e=f'(0 ? {e} : {e})'
        return e
    # a function designator can't be selected and addressed in every form: keep c==6 to lvalues of pointer type
    lines=[]
    for _ in range(6):
        c=rng.randrange(9); k=rng.randint(max(1,n-6),n)
        if c==0: lines.append(f'printf("%d\\n", {leaf(deref("p%d"%k,k))});')
        elif c==1 and k>=2: j=rng.randint(1,k-1); lines.append(f'printf("%d\\n", {"*"*j}p{k} == p{k-j});')
        elif c==2: lines.append(f'printf("%d\\n", {leaf(deref("h.m",m))});')
        elif c==3: lines.append(f'printf("%d\\n", {leaf(deref("a[2]",m))});')
        elif c==4: lines.append(f'printf("%d\\n", {leaf(deref("id(a[0])",m))});')
        elif c==5: q=rng.randint(max(2,n-2),n); lines.append(f'{{ {decl(q,"q")} = p{q}; q++; --q; q += 2; q -= 2; printf("%d %d\\n", (int)(q - p{q}), {leaf(deref("q",q))}); }}')
        elif c==6: q=rng.randint(max(3,n-2),n); lines.append(f'{{ {decl(q-1,"t")} = *p{q}; *p{q} = 0; printf("%d ", !*p{q}); *p{q} = t; printf("%d\\n", {leaf(deref("p%d"%q,q))}); }}')
        elif c==7: q=rng.randint(max(2,n-2),n); lines.append(f'printf("%d %d\\n", (int)sizeof(*p{q}), (int)sizeof({"*"*min(q-1,7)}p{q}));')
        else: q=rng.randint(max(2,n-2),n); lines.append(f'{{ int i = 2; {decl(m,"*q")} = a; q += i; printf("%d %d\\n", {leaf(deref("(*q)",m))}, (int)(&a[2] - q)); }}')
    o.append('int main(void) { '+'\n '.join(lines)+' return 0; }')
    return '\n'.join(o)+'\n'
def one(a):
    i,seed=a; src=program(random.Random(seed)); f=f'c{i}.c'; open(f,'w').write(src); r={}
    p=subprocess.run(['clang','-w','-O0',f,'-o',f'c{i}.r'],capture_output=True,text=True)
    if p.returncode: return ('clangrefuses',seed,p.stderr[:300],src)
    def run(x):
        q=subprocess.run([x],capture_output=True,text=True); return (q.returncode,q.stdout)
    r=run(f'./c{i}.r'); res=[]
    for n,c in (('base',[S+'base/buster-wf-cc']),('cc',[S+'new/buster-wf-cc']),('opt',[S+'new/buster-wf-opt','-O2'])):
        q=subprocess.run(c+['-w','-c',f,'-o',f'c{i}.o'],capture_output=True,text=True)
        if q.returncode: res.append((n,'REF',q.stderr[:200])); continue
        q=subprocess.run(['clang',f'c{i}.o','-o',f'c{i}.x'],capture_output=True,text=True)
        x=run(f'./c{i}.x') if q.returncode==0 else 'LINK'
        res.append((n,'ok' if x==r else 'WRONG',str(x)[:200]))
    for e in ('.c','.r','.o','.x'):
        try: os.unlink(f'c{i}{e}')
        except OSError: pass
    return ('ran',seed,res,src,r)
if __name__=='__main__':
    s0,n=int(sys.argv[1]),int(sys.argv[2]); import collections; C=collections.Counter(); shown=0
    with Pool(8) as p:
        for x in p.imap_unordered(one,[(i%4096+0,s0*1000003+i) for i in range(n)],chunksize=1):
            if x[0]!='ran':
                C['clang refuses']+=1
                if C['clang refuses']<=2: print(x[2])
                continue
            for a in x[2]: C[a[0]+' '+a[1]]+=1
            if any(a[0]!='base' and a[1]!='ok' for a in x[2]) and shown<3: shown+=1; print(x[1],[a for a in x[2]],x[4]); print(x[3])
    print(dict(C))
