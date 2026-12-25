import random,subprocess,sys,os
seed,N=int(sys.argv[1]),int(sys.argv[2]); cc=sys.argv[3]; lang=sys.argv[4]; fl=sys.argv[5:]
H='''#define ONE 1
#define LONG 200809L
#define BIG 0xffffffffffUL
#define ALIAS ONE
#define ALIAS2 ALIAS
#define NOTHING
#define PLUS +
#define OPEN (
#define STR "a"
#define FLT 1.5
#define CH 'a'
#define TWO 1 2
#define SUM (ONE + 2)
#define SELF SELF
#define GE(a, b) ((ONE << 16) + LONG >= ((a) << 16) + (b))
#define BARE(a) a + 1
#define BAD1(a) (a
#define BAD2(a) a +
#define BAD3(a) a a
#define BAD4(a, b) (a) (b)
#define EMPTYF(a)
#define ZERO() 0
#define CONST(a) 0
#define NEG(a) -a
#define NOT(a) !a
#define TERN(a) (a ? 1 : 0)
#define COMMA(a) (a, 1)
#define ATTR(x) __has_attribute (x)
#define BUILTIN(x) __has_builtin (x)
#define ATTR2(x) (__has_attribute (x) && 1)
#define USE_A 1
#define USE_B FLT
#define USE(F) USE_ ## F
#define USE2(F) (USE_ ## F)
#define CATN(F) F ## 1
#define VAR(...) 1
#define STRF(a) #a
#define NEST(a) GE(a, 1)
#define INBAD(a) (a + STR)
#define INP(a) (a + PLUS)
#define DEFD(a) defined a
#define FLT2(a) (a + 1.0)
#define OR(a) a || 1
#define OR0(a) 0 || a
#define AND(a) a && 1
#define PICK(a) a ? 2 : 3
#define PICK0(a) a ? 0 : 0
#define ORP(a) (a || 1)
#define OBJOR 0 || 1
#define OBJT 1 ? 2 : 3
#define SPLIT(a) (a) || (1)
#define NESTOR(a) OR(a)
#define QOR(a) __has_attribute (a) || 1
'''
A=['1','0','42','4','UNDEF','ONE','LONG','BIG','ALIAS','ALIAS2','SUM','SELF','OBJOR','OBJT','NOTHING','PLUS','OPEN','STR','FLT','CH','TWO',"'x'",'1.0','0x10','010','08','1u','1UL','1ull','1L','1lu','12abc','1e+1','"s"','__LINE__','__has_include','GE','int','if','a$b','.5','@','99999999999999999999','1\'0']
AR=['A','B','C','1','0','ONE','UNDEF','STR','','1 2','(1)','-1','ONE + 1','deprecated','__builtin_expect','noreturn','FLT','ALIAS','GE','x)','(1','A, B','1, 2']
FN=['GE','BARE','BAD1','BAD2','BAD3','BAD4','EMPTYF','ZERO','CONST','NEG','NOT','TERN','COMMA','ATTR','BUILTIN','ATTR2','USE','USE2','CATN','VAR','STRF','NEST','INBAD','INP','DEFD','FLT2','OR','OR0','AND','PICK','PICK0','ORP','SPLIT','NESTOR','QOR','OR','PICK','UNDEFF','__has_attribute','__has_builtin','__has_include','defined','ONE']
OP=['+','-','*','/','%','<','>','<=','>=','==','!=','<<','>>','&','|','^','&&','||']
BO=['=','+=','?',':',',','->','++','<=>','<<=','.','!','~','`','%:','&&&','<:','#','and','or']
def opd(r,d):
    c=r.random()
    if c<.30: return r.choice(A[:14]) if r.random()<.75 else r.choice(A)
    if c<.62:
        f=r.choice(FN); n=2 if f in('GE','BAD4') and r.random()<.9 else 1
        if f=='__has_include': return f+r.choice([' ',''])+'('+r.choice(['<stdio.h>','"nope.h"','<nope.h','stdio.h',''])+')'
        return f+r.choice([' ',''])+'('+', '.join(r.choice(AR[:7]) if r.random()<.75 else r.choice(AR) for _ in range(n))+')'
    if c<.72: return 'defined '+r.choice(['ONE','UNDEF','(ONE)','( UNDEF )','(ONE','1','','GE','ONE ONE'][:4 if r.random()<.8 else 9])
    if c<.80: return r.choice(['!','~','-','+','! ','- ','--','!='][:6 if r.random()<.9 else 8])+opd(r,d)
    if d<3: return '('+ex(r,d+1)+(')' if r.random()<.97 else r.choice(['','))']))
    return '1'
def ex(r,d):
    o=opd(r,d)
    while r.random()<.42:
        sp=r.choice(['',' ',' ',' /* c */ ',' \\\n '])
        o+=sp+(r.choice(OP) if r.random()<.96 else r.choice(BO))+r.choice(['',' ',' '])+(opd(r,d) if r.random()<.985 else '')
    return o
def cond(r):
    x=ex(r,1); k=r.randint(0,7)
    return ['0 && '+x,'1 || '+x,'(0 && '+x+') || 1','!(1 || '+x+')','0 && '+x+' || 1','defined ONE || '+x,'defined UNDEF && ('+x+')','1 || '+x+' && '+ex(r,2)][k]
r=random.Random(seed); bad=0; both=0; same=0
ext='.cpp' if lang=='c++' else '.c'
fn='dd%s%d%s'%(lang[-1],seed,ext); ob=fn+'.o'
src=[cond(r) for _ in range(N)]
def run(c,x):
    open(fn,'w').write(H+'#if '+x+'\nextern int taken; int taken = 1;\n#else\nextern int other; int other = 1;\n#endif\n')
    if lang=='c++':
        open(fn,'w').write(H+'#if '+x+'\n#else\n#error other_group\n#endif\n')
        p=subprocess.run(c+(['-w','-fsyntax-only',fn] if 'wf' not in c[0] else ['-c',fn,'-o',ob]),capture_output=True,text=True,errors='replace')
        if p.returncode<0 or p.returncode>1: return 'CRASH %d'%p.returncode
        k=[l for l in p.stderr.split('\n') if 'error:' in l]
        if 'wf' in c[0]: return 'T' if "can't be compiled yet" in p.stderr else 'O' if p.stderr.count('error:')==1 and '#error directive' in p.stderr else 'R'
        return 'T' if p.returncode==0 else 'O' if len(k)==1 and 'other_group' in k[0] else 'R'
    if os.path.exists(ob): os.unlink(ob)
    p=subprocess.run(c+['-w','-c',fn,'-o',ob],capture_output=True,text=True,errors='replace')
    if p.returncode<0 or p.returncode>1: return 'CRASH %d'%p.returncode
    if p.returncode or not os.path.exists(ob): return 'R'
    return 'T' if b'taken' in open(ob,'rb').read() else 'O'
for x in src:
    a=run(['clang' if lang=='c' else 'clang++'],x); b=run([cc]+fl,x)
    if a==b: same+=1; both+=a!='R'; continue
    g=run(['gcc' if lang=='c' else 'g++'],x)
    if g!=b: bad+=1; print('clang',a,'gcc',g,'ours',b,repr(x))
print('seed',seed,'same',same,'accepted',both,'neither',bad)
