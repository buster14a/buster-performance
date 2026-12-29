#!/usr/bin/env python3
"""Overloaded functions (#6927) whose parameters or arguments are vectors (#5573), against clang: which one is called, its
name, its result, and what is refused.  Usage: ovvec.py CC OPT"""
import subprocess,sys,os,itertools,concurrent.futures as cf,tempfile
CC,OPT=sys.argv[1:3]; D=tempfile.mkdtemp(prefix='ov',dir=os.path.dirname(os.path.abspath(sys.argv[0])))
T={ # name: (prelude, spelled as a parameter "{}" is the name)
 'i16':('','int __attribute__((vector_size(16))) {}'),'i16b':('','int {} __attribute__((vector_size(16)))'),'i16t':('typedef int V16 __attribute__((vector_size(16)));','V16 {}'),
 'u16':('','unsigned __attribute__((vector_size(16))) {}'),'f16':('','float __attribute__((vector_size(16))) {}'),'l16':('','long __attribute__((vector_size(16))) {}'),
 'c16':('','signed char __attribute__((vector_size(16))) {}'),'i32':('','int __attribute__((vector_size(32))) {}'),'d64':('','double __attribute__((vector_size(64))) {}'),
 'i128':('','int __attribute__((vector_size(128))) {}'),'c4096':('','signed char __attribute__((vector_size(4096))) {}'),'i8':('','int __attribute__((vector_size(8))) {}'),
 'int':('','int {}'),'dbl':('','double {}'),'str':('struct S { int a; };','struct S {}'),'pv':('','int __attribute__((vector_size(16))) *{}'),'pcv':('','const int __attribute__((vector_size(16))) *{}'),
 'cplx':('','double _Complex {}'),'ptr':('','int *{}')}
OV='__attribute__((overloadable)) '
def unit(params,arg,place):
    pre='\n'.join(sorted({T[x][0] for x in params+[arg] if T[x][0]}))+'\nint printf(const char*, ...);\n'
    for i,x in enumerate(params): pre+=f'int {OV}f({T[x][1].format("p")}) {{ (void)p; return {i+1}; }}\n'
    pre+='static '+T[arg][1].format('a')+';\n'
    call={'call':'f(a)','paren':'(f)(a)','size':'(int)sizeof(char[f(a) ? 1 : 1])','cast':None,'init':None}[place] if place in('call','paren') else None
    if place=='init':
        body='int (*q)('+T[arg][1].format('')+') = f; int r = q(a);'
    else: body=f'int r = {call};'
    return pre+'int main(void) { '+body+' printf("%d\\n", r); return 0; }\n'
def bad(i,s): return s
def programs():
    out=[]; names=list(T)
    pairs=[('i16','f16'),('i16','i32'),('i16b','d64'),('i16t','int'),('u16','l16'),('c16','c4096'),('i128','i32'),('i128','c4096'),('i8','dbl'),('pv','ptr'),('pcv','pv'),('cplx','i16'),('str','i16'),('i16','u16'),('dbl','f16'),('i16','i16t'),('i16b','i16'),('d64','i32','i128'),('i16','f16','c16','l16')]
    for p in pairs:
        for a in names:
            for pl in ('call','paren','init'): out.append((f'{"_".join(p)}-{a}-{pl}',unit(list(p),a,pl)))
    V='int __attribute__((vector_size(16)))'
    extra={
     'ret_vec':f'int printf(const char*, ...); {V} {OV}g(int a) {{ return ({V}){{ a, 2, 3, 4 }}; }} {V} {OV}g({V} a) {{ return a + 1; }} int main(void) {{ {V} r = g(g(5)); printf("%d %d %d %d\\n", r[0], r[1], r[2], r[3]); }}',
     'suffix_fn':f'int g(int a) {OV} __attribute__((vector_size(16))); int main(void) {{ return 0; }}',
     'suffix_fn2':f'int g(int a) __attribute__((overloadable, vector_size(16))); int main(void) {{ return 0; }}',
     'block':f'int printf(const char*, ...); int main(void) {{ int {OV}g({V}); int {OV}g(double); return (int)sizeof(g(1.0)); }}',
     'block_suffix':f'int main(void) {{ int g({V}) {OV}; int g(double) {OV}; return (int)sizeof(g(1.0)); }}',
     'block_suffix_bad':f'int main(void) {{ int g({V}) {OV} __attribute__((vector_size(16))); return 0; }}',
     'obj_ov':f'{V} x {OV}; int main(void) {{ return 0; }}',
     'local_ov':f'int main(void) {{ {V} x {OV} = {{ 1 }}; return x[0]; }}',
     'local_ov2':f'int main(void) {{ int x {OV} __attribute__((vector_size(16))) = {{ 1 }}; return x[0]; }}',
     'arith':f'int printf(const char*, ...); int {OV}g({V} a) {{ return a[0]; }} int {OV}g(int a) {{ return -a; }} int main(void) {{ {V} a = {{ 3, 4 }}; printf("%d %d %d\\n", g(a + 1), g(a[1]), g(a < 9)); }}',
     'scalar_arg':f'int {OV}g({V} a) {{ return a[0]; }} int main(void) {{ return g(3); }}',
     'in_cast':f'int {OV}g({V} a) {{ return a[0]; }} int {OV}g(int a) {{ return a; }} int main(void) {{ {V} a = {{ 7 }}; return ((int (*)({V}))g)(a) - 7; }}',
     'add_ov':f'int {OV}g({V} a) {{ return a[0]; }} int {OV}g(int a) {{ return a; }} int main(void) {{ {V} a = {{ 7 }}; return (a + g)[0]; }}',
     'cond_ov':f'int {OV}g({V} a) {{ return a[0]; }} int {OV}g(int a) {{ return a; }} int main(void) {{ {V} a = {{ 7 }}; return (1 ? a : g)[0]; }}',
     'assign_ov':f'int {OV}g({V} a) {{ return a[0]; }} int {OV}g(int a) {{ return a; }} int main(void) {{ {V} a; a = g; return a[0]; }}',
     'list_ov':f'int {OV}g({V} a) {{ return a[0]; }} int {OV}g(int a) {{ return a; }} int main(void) {{ {V} a = {{ g }}; return a[0]; }}',
     'list_ov2':f'int {OV}g({V} a) {{ return a[0]; }} int {OV}g(int a) {{ return a; }} {V} a = {{ g }}; int main(void) {{ return a[0]; }}',
     'table':f'int printf(const char*, ...); int {OV}g({V} a) {{ return a[0]; }} int {OV}g(int a) {{ return -a; }} struct {{ int (*v)({V}); int (*i)(int); }} t = {{ g, g }}; int main(void) {{ {V} a = {{ 7 }}; printf("%d %d\\n", t.v(a), t.i(3)); }}',
     'pass':f'int printf(const char*, ...); int {OV}g({V} a) {{ return a[0]; }} int {OV}g(int a) {{ return -a; }} int h(int (*v)({V}), int (*i)(int)) {{ {V} a = {{ 9 }}; return v(a) * 100 + i(4); }} int main(void) {{ printf("%d\\n", h(g, g)); }}',
     'elem_ov':f'int {OV}g({V} a) {{ return a[0]; }} int {OV}g(int a) {{ return a; }} int main(void) {{ {V} a = {{ 7 }}; a[1] = g; return 0; }}',
    }
    out+= [('x_'+k,v+'\n') for k,v in extra.items()]
    return out
def syms(o): return sorted(l.split()[-1] for l in subprocess.run(['llvm-nm',o],capture_output=True,text=True).stdout.split('\n') if l and l.split()[-1] not in('a',) and ' r ' not in l)
def go(pr):
    n,src=pr; f=f'{D}/{n}.c'; open(f,'w').write(src); res=[]
    for name,cmd in (('clang',['clang','-w','-O0']),('cc',[CC]),('opt',[OPT,'-O2'])):
        o=f'{D}/{n}.{name}.o'; r=subprocess.run(cmd+['-c',f,'-o',o],capture_output=True,text=True,timeout=60)
        if r.returncode: res.append(('REFUSED' if r.returncode==1 else 'CRASH %d'%r.returncode,[x for x in r.stderr.split('\n') if 'error' in x][:1])); continue
        x=f'{D}/{n}.{name}'; l=subprocess.run(['clang','-no-pie',o,'-o',x],capture_output=True,text=True)
        if l.returncode: res.append(('nolink',l.stderr[:120])); continue
        r=subprocess.run([x],capture_output=True,text=True,timeout=60); res.append((r.returncode,r.stdout,[s for s in syms(o) if s.startswith('_Z')] if name!='opt' else None)); os.remove(x); os.remove(o)
    return n,src,res
P=programs(); bad=ref=0
with cf.ThreadPoolExecutor(8) as ex:
    for n,src,r in ex.map(go,P):
        ref+=r[0][0]=='REFUSED'
        if r[0][0]=='REFUSED': ok=all(x[0]=='REFUSED' for x in r)
        else: ok=r[0]==r[1] and r[0][:2]==r[2][:2]
        if not ok:
            bad+=1
            if bad<=int(os.environ.get('N','30')): print('DIFF',n,*[str(x)[:230] for x in r],sep='\n    ')
print(len(P),'programs, clang refuses',ref,', different',bad)
