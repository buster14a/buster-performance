#!/usr/bin/env python3
"""Vectors in file-scope declarations whose initializers span tiles (#6458 x #5573).
Usage: streamvec.py CC OPT.  Each program is also written with a short table, which doesn't stream."""
import subprocess,sys,os,itertools,random,concurrent.futures as cf,tempfile
CC,OPT=sys.argv[1:3]; D=tempfile.mkdtemp(prefix='sv',dir=os.path.dirname(os.path.abspath(sys.argv[0])))
SZ={'char':1,'short':2,'int':4,'long':8,'float':4,'double':8,'unsigned':4,'unsigned char':1}
def vals(t,n,seed):
    r=random.Random(seed); return [r.randrange(-99,99) if 'unsigned' not in t else r.randrange(0,200) for _ in range(n)]
def braces(t,lanes,rows,seed):
    v=vals(t,lanes*rows,seed); return '{ '+', '.join('{ '+', '.join(map(str,v[i*lanes:i*lanes+lanes]))+' }' for i in range(rows))+' }'
def one(t,lanes,seed): return '{ '+', '.join(map(str,vals(t,lanes,seed)))+' }'
def flat(t,n,seed): return '{ '+', '.join(map(str,vals(t,n,seed)))+' }'
PRE='''int printf(const char*, ...);
static void show(const char* n, const void* p, unsigned long s, unsigned long a)
{
    unsigned long h = 1469598103934665603ul;
    const unsigned char* b = p;
    for (unsigned long i = 0; i < s; i += 1) h = (h ^ b[i]) * 1099511628211ul;
    printf("%s %lu %lu %lx %lu\\n", n, s, a, h, (unsigned long)p % a);
}
#define SHOW(x) show(#x, (const void*)&x, sizeof(x), __alignof__(x))
'''
def programs():
    out=[]
    for (t,b),big in itertools.product([('char',16),('short',8),('int',16),('int',32),('long',64),('float',16),('double',128),('unsigned',64),('unsigned char',4096)],(0,1)):
        l=b//SZ[t]; N=(60000//(l+1) if big else 3); F=(60000 if big else 6); A='__attribute__((vector_size(%d)))'%b; key=(t,b,big)
        B=lambda s:braces(t,l,N,s); V=lambda s:one(t,l,s); G=lambda s:flat(t,F,s)
        P={
         'typedef': f'typedef {t} V {A};\nV a[] = {B(1)}, c = {V(2)}, d[{N}] = {B(3)};\n',
         'spec_after': f'{t} {A} a[] = {B(1)}, c = {V(2)}, d[{N+1}] = {B(3)};\n',
         'spec_before': f'{A} {t} a[{N}] = {B(1)}, c = {V(2)}, d[] = {B(3)};\n',
         'static_const': f'static const {t} {A} a[] = {B(1)}, c = {V(2)}, d[] = {B(3)};\n',
         'volatile': f'volatile {A} {t} a[] = {B(1)}, c = {V(2)}, d[] = {B(3)};\n',
         'one_after_name': f'{t} a[] = {G(1)}, c {A} = {V(2)}, d[] = {G(3)};\n',
         'one_before_name': f'{t} a[] = {G(1)}, {A} c = {V(2)}, d[] = {G(3)};\n',
         'array_after_name': f'{t} a[{N}] {A} = {B(1)}, c = 3, d[] = {G(3)};\n',
         'second_array': f'{t} c = 5, a[] = {G(1)}, d[{N}] {A} = {B(3)};\n',
         'before_array': f'{t} c = 5, a[] = {G(1)}, {A} d[{N}] = {B(3)};\n',
         'typeof': f'{t} {A} z = {V(9)};\n__typeof__(z) a[] = {B(1)}, c = {V(2)}, d[] = {B(3)};\n',
         'struct': f'struct S {{ {t} {A} v; int k; }} a[] = {{ '+', '.join('{ '+one(t,l,i)+f', {i} }}' for i in range(N))+f' }}, c = {{ {V(2)}, 7 }}, d[2] = {{ {{ {V(4)}, 1 }} }};\n',
         'member_array': f'struct S {{ {t} {A} v[{N}]; }} a = {{ {B(1)} }}, c, d = {{ {B(3)} }};\n',
         'pointer': f'{t} {A} e = {V(5)}, a[] = {B(1)}, *c = &e, d[] = {B(3)};\n',
         'aligned': f'{t} {A} __attribute__((aligned(256))) a[] = {B(1)}, c = {V(2)}, d[] = {B(3)};\n',
        }
        for k,body in P.items(): out.append(('%s_%s_%d_%d'%(k,t.replace(' ','_'),b,big),PRE+body+'int main(void)\n{\n    SHOW(a);\n    SHOW(c);\n    SHOW(d);\n    return 0;\n}\n'))
    bad=['vector_size(3)','vector_size(0)','vector_size(-16)','vector_size(6)']
    for i,x in enumerate(bad):
        for big in (0,1):
            F=60000 if big else 6
            out.append((f'bad_after{i}_{big}',f"int a[] = {flat('int',F,1)}, c __attribute__(({x})) = {{ 1 }};\nint main(void) {{ return 0; }}\n"))
            out.append((f'bad_stream{i}_{big}',f"int c = 1, a[] __attribute__(({x})) = {flat('int',F,1)};\nint main(void) {{ return 0; }}\n"))
            out.append((f'bad_spec{i}_{big}',f"int __attribute__(({x})) c, a[] = {flat('int',F,1)};\nint main(void) {{ return 0; }}\n"))
            out.append((f'bad_struct{i}_{big}',f"struct S {{ int a; }} c, a[] __attribute__((vector_size(16))) = {{ {', '.join('{ %d }'%j for j in range(F//3))} }};\nint main(void) {{ return 0; }}\n"))
    return out
def go(pr):
    n,src=pr; f=f'{D}/{n}.c'; open(f,'w').write(src); res=[]
    for name,cmd in (('clang',['clang','-w','-O0']),('cc',[CC]),('opt',[OPT,'-O2'])):
        o=f'{D}/{n}.{name}.o'; r=subprocess.run(cmd+['-c',f,'-o',o],capture_output=True,text=True,timeout=120)
        if r.returncode: res.append(('REFUSED' if r.returncode==1 else 'CRASH %d'%r.returncode,r.stderr[:160])); continue
        x=f'{D}/{n}.{name}'; subprocess.run(['clang','-no-pie',o,'-o',x],check=True,capture_output=True); r=subprocess.run([x],capture_output=True,text=True,timeout=60); res.append((r.returncode,r.stdout)); os.remove(x); os.remove(o)
    return n,res
P=programs(); bad=0; ref=0
with cf.ThreadPoolExecutor(8) as ex:
    for n,r in ex.map(go,P):
        ref+=r[0][0]=='REFUSED'
        if r[0][0]=='REFUSED': ok=all(x[0]=='REFUSED' for x in r)
        else: ok=r[0]==r[1]==r[2]
        if not ok:
            bad+=1
            if bad<=25: print('DIFF',n,*[str(x)[:150] for x in r],sep='\n    ')
print(len(P),'programs, clang refuses',ref,', different',bad)
