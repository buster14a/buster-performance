#!/usr/bin/env python3
# conv.py OUT NAME=DRIVER[,ARG...]...: every run-time conversion of C, by source, destination and place, from each driver against clang and gcc.
# A cell is a function that writes what it observed. Its operands are objects of another unit, so nothing is constant. clang's sanitizer
# marks the cells that are undefined for a set of values. Cells where clang and gcc differ are left out.
import sys,os,subprocess,collections,concurrent.futures as cf,re
out=os.path.abspath(sys.argv[1]); os.makedirs(out,exist_ok=True)
drv=[(a.split('=',1)[0],a.split('=',1)[1].split(',')) for a in sys.argv[2:]]
UNIT=int(os.environ.get('UNIT','900'))
# name, C type, class, bits
T=[('b','_Bool','u',1),('c','char','s',8),('sc','signed char','s',8),('uc','unsigned char','u',8),('s','short','s',16),('us','unsigned short','u',16),
   ('i','int','s',32),('u','unsigned','u',32),('l','long','s',64),('ul','unsigned long','u',64),('x','__int128','s',128),('ux','unsigned __int128','u',128),
   ('f','float','f',32),('d','double','f',64),('ld','long double','f',80)]
C={n:t for n,t,_,_ in T}; K={n:k for n,_,k,_ in T}; B={n:b for n,_,_,b in T}
BF=[('b3u','unsigned',3),('b5s','int',5),('b1b','_Bool',1),('b8uc','unsigned char',8),('b40ul','unsigned long',40),('b33l','long',33),('b32u','unsigned',32)]
W='long double' # wide enough for a value of any type here but the widest 128-bit ones
isint=lambda n: K[n]!='f'
# sources: name, expression, type name or None where it is another one
def sources():
    r=[]
    for n,*_ in T:
        v=f'g_{n}'
        r+= [(f'{n}',v,'object'),(f'{n}:deref',f'*p_{n}','object'),(f'{n}:atomic',f'ga_{n}','_Atomic object')]
        r+= [(f'{n}:neg',f'-{v}','unary'),(f'{n}:plus',f'+{v}','unary'),(f'{n}:not',f'!{v}','unary'),(f'{n}:add',f'{v} + {v}','binary'),(f'{n}:mul',f'{v} * {v}','binary'),
             (f'{n}:lt',f'{v} < h_{n}','binary'),(f'{n}:cond',f'g_one ? {v} : h_{n}','?:'),(f'{n}:comma',f'g_one, {v}','comma'),(f'{n}:assign',f't_{n} = {v}','assignment'),
             (f'{n}:addassign',f't_{n} += {v}','compound assignment'),(f'{n}:postinc',f't_{n}++','++'),(f'{n}:preinc',f'++t_{n}','++'),(f'{n}:predec',f'--t_{n}','++'),
             (f'{n}:call',f'r_{n}()','call'),(f'{n}:cast_i',f'({C[n]})g_i','cast'),(f'{n}:cast_d',f'({C[n]})g_d','cast'),(f'{n}:atomicadd',f'ta_{n} += 1','_Atomic compound assignment')]
        if isint(n): r+= [(f'{n}:compl',f'~{v}','unary'),(f'{n}:shl',f'{v} << 1','binary'),(f'{n}:shr',f'{v} >> 1','binary'),(f'{n}:and',f'{v} & h_{n}','binary'),(f'{n}:orassign',f't_{n} |= {v}','compound assignment')]
        if isint(n) or True: r+= [(f'{n}:negatomic',f'-ga_{n}','_Atomic unary')]
    for n,_,_ in BF:
        r+= [(f'{n}',f'gb.{n}','bit-field'),(f'{n}:neg',f'-gb.{n}','bit-field unary'),(f'{n}:compl',f'~gb.{n}','bit-field unary'),(f'{n}:assign',f'tb.{n} = g_i','bit-field assignment'),
             (f'{n}:addassign',f'tb.{n} += 1','bit-field compound assignment'),(f'{n}:postinc',f'tb.{n}++','bit-field ++'),(f'{n}:preinc',f'++tb.{n}','bit-field ++'),(f'{n}:shl',f'gb.{n} << 1','bit-field binary'),
             (f'{n}:cond',f'g_one ? gb.{n} : gb.{n}','bit-field ?:'),(f'{n}:comma',f'g_one, gb.{n}','bit-field comma')]
    return r
# places: name, group, code with E for the expression
def places(full):
    p=[]
    for n,*_ in T:
        c=C[n]; z=f'sizeof({c})' if n!='ld' else '10'
        p+= [(f'init {n}','initializer',f'{c} d = E; O(&d, {z});'),(f'cast {n}','cast',f'{W} d = ({c})(E); O(&d, 10);'),(f'return {n}','return',None),(f'arg {n}','argument',f'take_{n}(E);')]
        if full:
            p+= [(f'assign {n}','assignment',f'{c} d; d = E; O(&d, {z});'),(f'store {n}','assignment',f'*q_{n} = E; O(q_{n}, {z});'),(f'argptr {n}','argument',f'(*tp_{n})(E);'),
                 (f'member {n}','initializer',f'struct {{ char c; {c} d; }} d = {{ 1, E }}; O(&d.d, {z});'),(f'element {n}','initializer',f'{c} d[2] = {{ 0, E }}; O(&d[1], {z});'),
                 (f'atomic {n}','assignment',f'_Atomic {c} d; d = E; {c} e = d; O(&e, {z});'),(f'?: {n}','?: arm',f'{W} d = g_one ? (E) : h_{n}; O(&d, 10);'),(f'?: other {n}','?: arm',f'{W} d = !g_one ? h_{n} : (E); O(&d, 10);')]
            for o,s in (('add','+'),('sub','-'),('mul','*'),('div','/')): p.append((f'{s}= {n}','compound assignment',f'{c} d = h_{n}; d {s}= E; O(&d, {z});'))
            if isint(n):
                for s in ('%','&','|','^','<<','>>'): p.append((f'{s}= {n}','compound assignment (integers)',f'{c} d = h_{n}; d {s}= E; O(&d, {z});'))
            for s in ('+','-','*','<','=='): p.append((f'{s} {n}','binary operand',f'{W} d = (E) {s} h_{n}; O(&d, 10);'))
            p.append((f'atomic+= {n}','_Atomic compound assignment',f'_Atomic {c} d = h_{n}; d += E; {c} e = d; O(&e, {z});'))
    p+= [('wide','as it is',f'{W} d = E; O(&d, 10);'),('variadic','variadic argument','take_v(E);'),('old style','argument without prototype','take_o(E);'),('size','size',f'int d = sizeof(E); O(&d, 4);'),
         ('if','condition','int d = 1; if (E) d = 2; O(&d, 4);'),('!','condition','int d = !(E); O(&d, 4);'),('&&','condition','int d = (E) && g_one; O(&d, 4);'),('while','condition','int d = 1; while (E) { d = 2; break; } O(&d, 4);')]
    if full:
        p+= [('comma','comma',f'{W} d = (g_one, (E)); O(&d, 10);')]
        for n,_,_ in BF: p.append((f'field {n}','bit-field',f'struct BF d = gb; d.{n} = E; {W} e = d.{n}; O(&e, 10);'))
        for n,_,_ in BF: p.append((f'field init {n}','bit-field',f'struct {{ unsigned long a : 7; {dict((x[0],x[1]) for x in BF)[n]} f : {dict((x[0],x[2]) for x in BF)[n]}; }} d = {{ 1, E }}; {W} e = d.f; O(&e, 10);'))
        for b,cond in (('popcount',1),('popcountl',1),('popcountll',1),('clz',1),('clzll',1),('ctz',1),('ctzll',1),('bswap16',1),('bswap32',1),('bswap64',1),('ffs',1),('parity',1)): p.append((f'__builtin_{b}','builtin',f'long d = __builtin_{b}(E); O(&d, 8);'))
        p+= [('index','index','signed char d = g_arr[(E)]; O(&d, 1);'),('pointer +','index','long d = (g_arr + (E)) - g_arr; O(&d, 8);'),('switch','switch','int d = 0; switch (E) { case 1: d = 1; break; case 5: d = 5; break; case -1: d = 7; break; case 255: d = 9; break; default: d = 3; } O(&d, 4);'),
             ('1 << e','shift count','int d = 1 << (E); O(&d, 4);'),('1L << e','shift count','long d = 1L << (E); O(&d, 8);')]
    return p
FULL=('object','bit-field')

FULL=('object','bit-field')
bf='struct BF { '+' '.join(f'{t} {n} : {w};' for n,t,w in BF)+' };'
decl=['typedef __SIZE_TYPE__ size_t; void O(const void* p, size_t n); extern int g_one; extern signed char* g_arr; void take_v(int, ...);',bf+' extern struct BF gb, tb;']
for n,t,_,_ in T: decl.append(f'extern {t} g_{n}, h_{n}, t_{n}; extern _Atomic {t} ga_{n}, ta_{n}; extern {t} *p_{n}, *q_{n}; {t} r_{n}(void); void take_{n}({t}); extern void (*tp_{n})({t}); void ret_{n}({t} (*f)(void));')
KINDS=[('i','int'),('u','unsigned'),('l','long'),('ul','unsigned long'),('x','__int128'),('ux','unsigned __int128'),('d','double'),('ld','long double')]
decl+=[f'int old_{k}();' for k,_ in KINDS]
decl='\n'.join(decl)+'\n'
def run(cmd,**k): return subprocess.run(cmd,capture_output=True,text=True,**k)
# the promoted type of each source, from clang
src=sources()
q=decl+'#include <stdio.h>\n#define KIND(E) _Generic((E), _Bool: 0, char: 0, signed char: 0, unsigned char: 0, short: 0, unsigned short: 0, int: 0, unsigned: 1, long: 2, unsigned long: 3, __int128: 4, unsigned __int128: 5, float: 6, double: 6, long double: 7)\nint main(void) { static const int k[] = { '+', '.join(f'KIND(({s[1]}))' for s in src)+' }; for (unsigned i = 0; i < sizeof k / sizeof *k; i++) printf("%d\\n", k[i]); return 0; }\n'
open(out+'/kinds.c','w').write(q); r=run(['clang','-w','-std=gnu17',out+'/kinds.c','-o',out+'/kinds']);
if r.returncode: sys.exit(r.stderr[:2000])
kind=[int(x) for x in run([out+'/kinds']).stdout.split()]
cells=[]
for (sn,se,sg),kd in zip(src,kind):
    paren=f'({se})'
    for pn,pg,pt in places(sg in FULL):
        i=len(cells)
        if pt is None:
            n=pn.split()[1]; text=f'static {C[n]} k{i}(void) {{ return {se}; }} void c{i}(void) {{ ret_{n}(k{i}); }}'
        else:
            if pn=='variadic': pt=f'take_v({kd}, E);'
            if pn=='old style': pt=f'old_{KINDS[kd][0]}(E);'
            comma=',' in se and re.search(r'take|tp_|old_|__builtin|\{ [01],|= \{',pt)
            text=f'void c{i}(void) {{ '+re.sub(r'\bE\b',lambda m:paren if comma or (' ' in se and re.search(r'E [-+*<=/%&|^>]|!E|\+ E',pt)) else se,pt)+' }'
        cells.append((f'{sn} | {pn}',sg,pg,text))
N=len(cells)
open(out+'/cells.tsv','w').write(''.join(f'{i}\t{a}\t{b}\t{c}\t{d}\n' for i,(a,b,c,d) in enumerate(cells)))
SETS=5
def val(t,s):
    k=K[t]; b=B[t]
    if k=='f': return ['5.5','-1.25','200.75','0.25','65.0'][s]
    if t=='b': return ['1','1','1','0','1'][s]
    if s==0: return '5'
    if s==1: return '-1' if k=='s' else f'({C[t]})-1'
    if s==2: return f'({C[t]})((unsigned __int128)1 << {b-1})'
    if s==3: return '0'
    return f'({C[t]})(((unsigned __int128)0x0123456789ABCDEFull << 64) | 0x1122334455667789ull)'
def bval(n,t,w,s): return val(t if t!='int' else 'i',s)
env=['#include <stdio.h>\n#include <stdarg.h>\n#include <string.h>\n#include <signal.h>\n#include <setjmp.h>\n#include <stdlib.h>',decl.replace('extern ','extern ')]
for n,t,_,_ in T:
    z=f'sizeof({t})' if n!='ld' else '10'
    env.append(f'{t} g_{n}, h_{n}, t_{n}; _Atomic {t} ga_{n}, ta_{n}; {t} vp_{n}, vq_{n}, *p_{n} = &vp_{n}, *q_{n} = &vq_{n}; {t} r_{n}(void) {{ return g_{n}; }} void take_{n}({t} v) {{ O(&v, {z}); }} void (*tp_{n})({t}) = take_{n}; void ret_{n}({t} (*f)(void)) {{ {t} v = f(); O(&v, {z}); }}')
env.append('int g_one; struct BF gb, tb; static signed char arrs[601]; signed char* g_arr = arrs + 300;')
env.append('void take_v(int k, ...) { va_list ap; va_start(ap, k); switch (k) { '+' '.join(f'case {j}: {{ {t} v = va_arg(ap, {t}); O(&v, {"10" if k=="ld" else f"sizeof({t})"}); break; }}' for j,(k,t) in enumerate(KINDS))+' } va_end(ap); }')
for k,t in KINDS: env.append(f'int old_{k}({t} v) {{ O(&v, {"10" if k=="ld" else f"sizeof({t})"}); return 0; }}')
env.append('static unsigned char buf[64]; static size_t used; static int undefined; void O(const void* p, size_t n) { if (used + n <= sizeof buf) { memcpy(buf + used, p, n); used += n; } }')
env.append('void __ubsan_on_report(void) { undefined = 1; }')
env.append('static void set(int s) { g_one = 1; for (int i = 0; i < 601; i++) arrs[i] = (signed char)(i * 7 + 1); switch (s) {')
for s in range(SETS):
    env.append(f'case {s}: '+' '.join(f'g_{n} = {val(n,s)}; vp_{n} = g_{n}; ga_{n} = g_{n}; h_{n} = {"1" if n=="b" else "3"};' for n,*_ in T)+' '+' '.join(f'gb.{n} = ({t}){val({"unsigned":"u","int":"i","_Bool":"b","unsigned char":"uc","unsigned long":"ul","long":"l"}[t],s)};' for n,t,w in BF)+' break;')
env.append('} }\nstatic void reset(void) { '+' '.join(f't_{n} = {"1" if n=="b" else "7"}; ta_{n} = {"1" if n=="b" else "7"}; vq_{n} = 0;' for n,*_ in T)+' '+' '.join(f'tb.{n} = 1;' for n,_,_ in BF)+' }')
env.append('static sigjmp_buf back; static void caught(int s) { siglongjmp(back, s); }')
env.append('extern void (*const cells[])(void); extern const int cell_ids[]; extern const int cell_count; int main(int argc, char** argv) { struct sigaction a; memset(&a, 0, sizeof a); a.sa_handler = caught; a.sa_flags = SA_NODEFER; sigaction(SIGSEGV, &a, 0); sigaction(SIGFPE, &a, 0); sigaction(SIGILL, &a, 0); sigaction(SIGBUS, &a, 0); sigaction(SIGTRAP, &a, 0); sigaction(SIGABRT, &a, 0); for (int s = argc > 1 ? atoi(argv[1]) : 0; s <= (argc > 1 ? atoi(argv[1]) : %d - 1); s++) { set(s); for (int i = 0; i < cell_count; i++) { reset(); used = 0; undefined = 0; int sig = sigsetjmp(back, 0); if (sig == 0) cells[i](); printf("%%d %%d %%d ", cell_ids[i], s, undefined); if (sig != 0) printf("signal%%d", sig); else for (size_t k = 0; k < used; k++) printf("%%02x", buf[k]); printf("\\n"); } } return 0; }' % SETS)
open(out+'/env.c','w').write('\n'.join(env)+'\n')
r=run(['clang','-w','-std=gnu17','-O2','-c',out+'/env.c','-o',out+'/env.o'])
if r.returncode: sys.exit(r.stderr[:3000])
r=run(['clang','-w','-std=gnu17','-O1','-c',out+'/env.c','-o',out+'/env_san.o'])
units=[list(range(a,min(a+UNIT,N))) for a in range(0,N,UNIT)]
def write(path,ids): open(path,'w').write(decl+''.join(cells[i][3]+'\n' for i in ids))
def table(path,ids): open(path,'w').write(''.join(f'void c{i}(void);\n' for i in ids)+'void (*const cells[])(void) = { '+', '.join(f'c{i}' for i in ids)+' };\nconst int cell_ids[] = { '+', '.join(map(str,ids))+' };\nconst int cell_count = %d;\n' % len(ids))
def msg(e):
    l=e.strip().split('\n')[0]; m=re.match(r'^.*?compile failed \([^)]*\): (.*)$',l); return m.group(1) if m else l
def compile_ids(name,cmd,ids,tag,refused):
    # the objects that hold ids, after halving what the driver refuses
    c=f'{out}/{name}.{tag}.c'; o=c[:-1]+'o'; write(c,ids)
    try: r=run(cmd+['-c',c,'-o',o],timeout=60); rc,err=r.returncode,r.stderr
    except subprocess.TimeoutExpired: rc,err=124,'runs forever'
    if rc==0: return [(o,ids,err)]
    if len(ids)==1: refused[ids[0]]=(rc,msg(err)); return []
    h=len(ids)//2
    return compile_ids(name,cmd,ids[:h],tag+'a',refused)+compile_ids(name,cmd,ids[h:],tag+'b',refused)
def job(a):
    name,cmd,link,envo,u=a; ids=units[u]; refused={}; res={}; fell=set()
    parts=compile_ids(name,cmd,ids,str(u),refused); ok=[i for _,x,_ in parts for i in x]
    for _,_,err in parts: fell|={int(m.group(1)) for m in re.finditer(r"'[ck](\d+)' takes -O0's code",err)}
    if ok:
        t=f'{out}/{name}.{u}.table.c'; table(t,ok); x=f'{out}/{name}.{u}.x'
        r=run(link+['-w',t]+[o for o,_,_ in parts]+[envo,'-o',x,'-latomic','-lm'])
        if r.returncode: return name,{},{i:(1,'link: '+r.stderr[:200]) for i in ids},fell
        # the sanitizer reports a place once in a process, so each set of values has its own
        text=''
        for a in ([[str(s)] for s in range(SETS)] if name=='san' else [[]]):
            try: text+=run([x]+a,timeout=60).stdout
            except subprocess.TimeoutExpired as e: text+=(e.stdout or b'').decode() if isinstance(e.stdout,bytes) else (e.stdout or '')
        for l in text.split('\n'):
            f=l.split(' ')
            if len(f)==4: res[(int(f[0]),int(f[1]))]=(f[2],f[3])
    return name,res,refused,fell
jobs=[]
ref=[('clang',['clang','-w','-std=gnu17','-O0'],['clang'],out+'/env.o'),('gcc',['gcc','-w','-std=gnu17','-O0'],['clang'],out+'/env.o'),
     ('san',['clang','-w','-std=gnu17','-O0','-fsanitize=undefined,float-cast-overflow'],['clang','-fsanitize=undefined,float-cast-overflow'],out+'/env_san.o')]
for n,c,l,e in ref+[(n,c+['-w'],['clang','-no-pie'],out+'/env.o') for n,c in drv]: jobs+=[(n,c,l,e,u) for u in range(len(units))]
R=collections.defaultdict(dict); REF=collections.defaultdict(dict); FELL=collections.defaultdict(set)
with cf.ThreadPoolExecutor(4) as ex:
    for n,res,refused,fell in ex.map(job,jobs): R[n].update(res); REF[n].update(refused); FELL[n]|=fell
print(N,'cells,',SETS,'sets of values;','clang refuses',len(REF['clang']),'gcc',len(REF['gcc']),'sanitizer build',len(REF['san']))
with open(out+'/results.tsv','w') as f:
    f.write('cell\tname\tsource\tplace\tset\tclang\t'+'\t'.join(n for n,_ in drv)+'\tcode\n'); good=0; cnt=collections.defaultdict(collections.Counter); judged=set()
    for i,(a,b,c,d) in enumerate(cells):
        for s in range(SETS):
            x,y,z=R['clang'].get((i,s)),R['gcc'].get((i,s)),R['san'].get((i,s))
            if x is None or y is None or x[1]!=y[1] or x[1].startswith('signal') or z is None or z[0]!='0': continue
            good+=1; judged.add(i); row=[]
            for n,_ in drv:
                w=R[n].get((i,s)); v='refused' if i in REF[n] else 'none' if w is None else 'right' if w[1]==x[1] else w[1]
                row.append(v+(' by -O0' if i in FELL[n] and v not in ('right','refused') else ''))
            if any(v!='right' for v in row): f.write(f'{i}\t{a}\t{b}\t{c}\t{s}\t{x[1]}\t'+'\t'.join(row)+f'\t{d}\n')
print(good,'comparisons over',len(judged),'cells')
for n,_ in drv:
    m=collections.Counter(v[1] for v in REF[n].values()); print(n,'refuses',len(REF[n]),'cells:',dict(m.most_common(6)),'| takes -O0\'s code for',len(FELL[n]))
