# Random static objects whose initializers nest compound literals: size, value of every scalar and of what each pointer leads to, against clang.
import random,subprocess,sys,os,concurrent.futures as F
AUTO=len(sys.argv)>4 # objects in functions
def unit(seed,n=40):
    R=random.Random(seed); decl=[]; body=[]; cnt=[0]
    SC=['int','char','short','long','unsigned','_Bool','float','double','unsigned char']
    recs=[]
    def ty(d):
        r=R.random()
        if d<=0 or r<.45: return ('s',R.choice(SC))
        if r<.55: return ('str',)
        if r<.60: return ('z',R.choice(['Z','ZF']))
        if r<.65: return ('v',R.choice(['I4','F4']))
        if r<.72 and recs: return R.choice(recs)
        if r<.86: return ('p',ty(d-1),R.randint(1,3))
        return ('a',ty(d-1),R.randint(1,3))
    def spell(t,name):
        if t[0] in('s','z','v'): return f'{t[1]} {name}'
        if t[0]=='str': return f'const char *{name}'
        if t[0] in('r','u'): return f'{t[1]} {name}'
        if t[0]=='p': return spell(t[1],f'(*{name})' if t[1][0]=='a' else '*'+name)
        return spell(t[1],f'{name}[{t[2]}]')
    def scalar(t):
        return {'_Bool':R.choice('01'),'float':R.choice(['1.5f','-2','0.25']),'double':R.choice(['1e3','2.5','-7'])}.get(t,str(R.randint(0,100)))
    def lit(t,open_=False):
        name=spell(('a',t[1],''),'') if open_ else spell(t,'')
        return f'({name}){braces(t)}'
    def lanes(k): return '{ '+', '.join(str(R.randint(0,9)) for _ in range(R.randint(1,k)))+' }'
    def braces(t):
        if t[0]=='z': return lanes(2)
        if t[0]=='v': return lanes(4)
        if t[0]=='a':
            k=R.randint(1,t[2]); v=[val(t[1]) for _ in range(k)]
            if R.random()<.2 and t[2]>1: i=R.randrange(t[2]); v=v[:i]+[f'[{i}] = '+val(t[1])]
            return '{ '+', '.join(v)+' }'
        if t[0] in('r','u') and R.random()<.06: return '{}'
        if t[0]=='u': m=R.choice(t[2]); return '{ .'+m[0]+' = '+val(m[1])+' }'
        if t[0]=='r':
            ms=t[2]; k=R.randint(1,len(ms)); v=[(('.'+m+' = ') if R.random()<.3 else '')+val(x) for m,x in ms[:k]]
            return '{ '+', '.join(v)+' }'
        return '{ '+val(t)+' }'
    def val(t,top=False):
        if t[0]=='z': return R.choice([str(R.randint(0,9)),lanes(2),paren('('+R.choice(['Z','ZF'])+')'+lanes(2)),paren('('+R.choice(['int','float'])+'){ '+R.choice(['1','2.5','0.1'])+' }')])
        if t[0]=='v': return R.choice([lanes(4),paren('('+R.choice(['I4','F4'])+')'+lanes(4))])
        if t[0]=='s': return scalar(t[1])
        if t[0]=='str': return '0' if R.random()<.15 else '"'+''.join(R.choice('abcxyz') for _ in range(R.randint(0,4)))+'"'
        if t[0]=='p':
            if R.random()<.1: return '0'
            if t[2]==1 and t[1][0] in('r','u') and R.random()<.4: return R.choice(['&','&','__extension__ &'])+lit(t[1])
            a=('a',t[1],t[2]); return paren(lit(a,False))
        if t[0] in('r','u') and R.random()<.5: return paren(lit(t))
        if t[0]=='a' and top and R.random()<.7: return paren(lit(t))
        return braces(t)
    def paren(x):
        for _ in range(2):
            r=R.random(); x='('+x+')' if r<.15 else '__extension__ '+x if r<.25 else x
        return x
    def show(t,e,d):
        cnt[0]+=1
        if t[0]=='s': return f'P("%g ",(double){e});'
        if t[0]=='z': return f'P("%g+%gi ",(double)__real__ {e},(double)__imag__ {e});'
        if t[0]=='v': return f'dump(&{e},sizeof {e});'
        if t[0]=='str': return f'P("%s ",{e}?{e}:"-");'
        if t[0]=='p': i=f'i{cnt[0]}'; return f'if({e}) for(int {i}=0;{i}<{t[2]};{i}++) {{ '+show(t[1],f'{e}[{i}]' if e[0]!='*' else f'({e})[{i}]',d+1)+' } else P("null ");'
        if t[0]=='a': i=f'i{cnt[0]}'; return f'for(int {i}=0;{i}<{t[2]};{i}++) {{ '+show(t[1],f'{e}[{i}]',d+1)+' }'
        if t[0]=='u': return f'dump(&{e},sizeof {e});' if all(m[1][0]=='s' for m in t[2]) else 'P("u ");'
        return ''.join(show(x,f'{e}.{m}',d+1) for m,x in t[2])
    for i in range(R.randint(2,5)):
        u=R.random()<.2; ms=[(f'm{j}',('s',R.choice(SC)) if u else ty(2)) for j in range(R.randint(1,4))]
        t=('u' if u else 'r',f'T{i}',ms); decl.append(f'typedef {"union" if u else "struct"} {{ '+' '.join(spell(x,m)+';' for m,x in ms)+f' }} T{i};'); recs.append(t)
    fn=[]
    for i in range(n):
        t=ty(3); loc=False
        q='' if AUTO else R.choice(['','static ','const ','_Thread_local ','static const ']); o=f'o{i}'
        op=t[0]=='a' and R.random()<.6
        if op:
            l=lit(t,R.random()<.5); l=paren(l); d=f'{q}{spell(("a",t[1],""),o)} = {l};'
            s=f'P("{o} %zu ",sizeof {o}); for(unsigned z=0;z<sizeof {o}/sizeof {o}[0];z++) {{ '+show(t[1],f'{o}[z]',0)+' } P("\\n");'
        else:
            d=f'{q}{spell(t,o)} = {val(t,True)};'; s=f'P("{o} %zu ",sizeof {o}); '+show(t,o,0)+' P("\\n");'
        if 'const' in q and t[0]=='a': d=d.replace(q,q.replace('const ',''))
        if AUTO:
            decl.append(f'__attribute__((noinline)) static void h{i}(void) {{ int a{i} = 7; {d} int g{i} = {1000+i}; '+s+f' if(g{i}!={1000+i} || a{i}!=7) P("overlap {o}\\n"); }}'); body.append(f'h{i}();'); continue
        if op and 'static' not in q and R.random()<.4: decl.append('extern '+q.replace('const ','')+spell(('a',t[1],''),o)+';')
        decl.append(d); decl.append(f'static int g{i} = {1000+i};'); body.append(s+f'if(g{i}!={1000+i}) P("overlap {o}\\n");')
    return '#include <stdio.h>\ntypedef _Complex double Z; typedef _Complex float ZF; typedef int I4 __attribute__((vector_size(16))); typedef float F4 __attribute__((vector_size(16)));\n#define P printf\nstatic void dump(const void*p,unsigned long n){for(unsigned long i=0;i<n;i++)P("%02x",((const unsigned char*)p)[i]);P(" ");}\n'+'\n'.join(decl)+'\nint main(void) {\n'+'\n'.join(body)+'\n}\n'
D=sys.argv[1]; a,b=int(sys.argv[2]),int(sys.argv[3]); C={'cc':[D+'/buster-cc'],'O1':[D+'/buster-opt','-O1'],'O2':[D+'/buster-opt','-O2']}
def one(s):
    f=f'f{s}'; open(f+'.c','w').write(unit(s)); r=subprocess.run(['clang','-w',f+'.c','-o',f],capture_output=True,text=True)
    if r.returncode: return s,'clang refuses: '+next((l for l in r.stderr.split('\n') if 'error' in l),'')[:120]
    w=subprocess.run(['./'+f],capture_output=True,errors='replace',text=True).stdout; res='ok'
    for n,c in C.items():
        r=subprocess.run(c+['-w','-c',f+'.c','-o',f+n+'.o'],capture_output=True,text=True)
        if r.returncode: res=f'{n} refuses: '+next((l for l in (r.stderr+r.stdout).split('\n') if 'error' in l),'')[:160]; break
        subprocess.run(['clang',f+n+'.o','-o',f+n],capture_output=True); g=subprocess.run(['./'+f+n],capture_output=True,errors='replace',text=True).stdout
        if g!=w: k=[(x,y) for x,y in zip(w.split('\n'),g.split('\n')) if x!=y]; res=f'{n} DIFFERS '+str(k[:1])[:300]; break
    if res=='ok':
        for x in ('','cc','O1','O2','cc.o','O1.o','O2.o','.c'):
            os.remove(f+x)
    return s,res
import collections
with F.ThreadPoolExecutor(8) as p: r=list(p.map(one,range(a,b)))
c=collections.Counter(x.split(':')[0].split(' [')[0] for _,x in r); print(c)
for s,x in [y for y in r if y[1]!='ok'][:12]: print(s,x)
