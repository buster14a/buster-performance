# Random programs with variably modified types against sanitized clang: python3 vlagen.py FIRST LAST ARMS SHOW
import random,subprocess,sys,os
from concurrent.futures import ThreadPoolExecutor
S='/tmp/claude-0/s/675215106676/scratchpad'
first,last,arms,show=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3].split(','),int(sys.argv[4])
CMD={'h4':[S+'/bin/h4'],'main':[S+'/bin/main'],'o0':[S+'/bin/buster-wf-opt','-O0'],'o2':[S+'/bin/buster-wf-opt','-O2']}
W=S+'/vlagen.d'; os.makedirs(W,exist_ok=True)
TY=['char','short','int','long','unsigned','unsigned char','double','float','struct P']
def program(seed):
    r=random.Random(seed); out=[]; uid=[0]; fns=[]
    def new(p): uid[0]+=1; return f'{p}{uid[0]}'
    def func(fi):
        # scope entries: (kind,name,elemtype,dims) kind arr | ptr (points to dims) | td
        params=['int n','int m']; scopes=[[]]; body=[]
        vars_=['n','m']
        pdims=[]
        if r.random()<.6:
            k=r.choice([1,2,2,3]); d=[r.choice(['n','m','n + 1','3','n * 2 - m']) for _ in range(k)]; t=r.choice(TY)
            sizes=d; nm=new('p'); outer=d[0]
            q=r.choice(['','static ','const ','']) if True else ''
            form=r.random()
            params.append(f'{t} {nm}['+q+outer+']'+''.join(f'[{x}]' for x in d[1:]) if form<.6 else f'{t} (*{nm})'+''.join(f'[{x}]' for x in d[1:]) if k>1 else f'{t} *{nm}')
            pdims=(t,d); scopes[0].append(('par',nm,t,d))
        lines=[]; depth=[0]
        def dimx():
            return r.choice(['n','m','n + m','n * 2','k','(unsigned char)n','n % 3 + 1','4','2','m + 1L','sizeof(short[n])/2','(k & 3) + 1','++c','c++ + 1','one(n)','({ int q = m; q; })','n > 2 ? 3 : m'])
        def live(kinds): return [e for s in scopes for e in s if e[0] in kinds]
        def lv(e,ro=True):  # an element expression, a scalar or struct
            k,nm,t,d=e
            def ix(x): return f'(unsigned)({r.choice(["n","m","k","i","c","n * 7 + k","3"])}) % {nm}_{x}'
            idx=[f'(unsigned long)({r.choice(["n","m","k","c" if ro else "k","n * 7 + k","3","1"])}) % {nm}_{j}' for j in range(len(d))]
            f=r.random()
            if f<.55: s=nm+''.join(f'[{x}]' for x in idx)
            elif f<.7: s='('+'*('*len(d)+nm+''.join(f' + ({x}))' for x in idx)+')'
            elif f<.8 and len(d)>1: s=f'(*({nm} + ({idx[0]})))'+''.join(f'[{x}]' for x in idx[1:])
            elif f<.9: s=f'({idx[0]})[{nm}]'+''.join(f'[{x}]' for x in idx[1:])
            else: s=f'(&{nm}[{idx[0]}])[0]'+''.join(f'[{x}]' for x in idx[1:])
            return s+('.a' if t=='struct P' and r.random()<.7 else '.b[1]' if t=='struct P' else '')
        def expr():
            es=live(['arr','par','ptr']); f=r.random()
            if not es or f<.15: return r.choice(['n','m','k','c','7'])
            e=r.choice(es)
            if f<.55: return f'(long){lv(e)}'
            if f<.8:
                if e[0]=='arr': return r.choice([f'(long)sizeof {e[1]}',f'(long)sizeof({e[1]}[0])',f'(long)(sizeof {e[1]} / sizeof *{e[1]})',f'(long)sizeof(__typeof__({e[1]}))',f'(long)sizeof *&{e[1]}',f'(long)((char *)(&{e[1]} + 1) - (char *){e[1]})',f'(long)sizeof {e[1]}[c++]',f'(&{e[1]}[{e[1]}_0 - 1] - {e[1]})'])
                return f'(long)sizeof *{e[1]}' if r.random()<.6 else f'(long)((char *)({e[1]} + 1) - (char *){e[1]})'
            if f<.9: return f'(long)sizeof({r.choice(TY)}[{dimx()}][{r.choice(['n','m','k','3'])}])'
            t=r.choice(['int','char','long']); 
            return f'({{ {t} z[{r.choice(["n","m","n + 2"])}]; z[0] = k; z[n > 1 ? 0 : 0] + {r.choice(["n","m","c"])}; }})'
        def filler(nm,d,t):
            s=''
            for j in range(len(d)): s+=f'for (int x{j} = 0; x{j} < {nm}_{j}; x{j}++) '
            el=nm+''.join(f'[x{j}]' for j in range(len(d)))
            val='(k + '+' + '.join(f'x{j} * {j+2}' for j in range(len(d)))+') & 63'
            return s+(f'{el} = (struct P){{ {val}, {{ 1, {val} }} }};' if t=='struct P' else f'{el} = {val};')
        def dimvars(nm,d):
            return ''.join(f'const int {nm}_{j} = {x}; ' for j,x in enumerate(d))
        def decl(ind):
            t=r.choice(TY); k=r.choice([1,1,1,2,2,3]); f=r.random(); nm=new('v')
            if f<.5:
                d=[dimx() for _ in range(k)]; lines.append(ind+dimvars(nm,d)); al=r.choice(['']*6+['_Alignas(32) ','_Alignas(64) '])
                # sizes with an effect are read once into the constants, and the array uses those or a fresh form
                use=[r.choice([f'{nm}_{j}',f'({nm}_{j} + 0L)',f'{nm}_{j}']) for j in range(k)]
                lines.append(ind+f'{al}{t} {nm}'+''.join(f'[{x}]' for x in use)+';'); lines.append(ind+filler(nm,d,t))
                if al: lines.append(ind+f'r += (unsigned long){nm} % {al[9:11]};')
                scopes[-1].append(('arr',nm,t,d))
            elif f<.65:
                d=[dimx() for _ in range(k)]; lines.append(ind+dimvars(nm,d)); T=new('T')
                lines.append(ind+f'typedef {t} {T}'+''.join(f'[{nm}_{j}]' for j in range(1,k) )+';' if k>1 else ind+f'typedef {t} {T};')
                lines.append(ind+f'{T} {nm}[{nm}_0]; k++;'); lines.append(ind+filler(nm,d,t)); scopes[-1].append(('arr',nm,t,d))
            elif f<.8:
                c=[e for e in live(['arr'])]
                if c:
                    e=r.choice(c); d=e[3]
                    for j in range(len(d)): lines.append(ind+f'const int {nm}_{j} = {e[1]}_{j};')
                    form=r.random()
                    if form<.3: lines.append(ind+f'__auto_type {nm} = &{e[1]}[0];')
                    elif form<.5: lines.append(ind+f'__typeof__(&{e[1]}[0]) {nm} = {e[1]};')
                    else:
                        dd=''.join(f'[{nm}_{j}]' for j in range(1,len(d)))
                        lines.append(ind+(f'{e[2]} (*{nm}){dd} = '+r.choice([e[1],f'&{e[1]}[0]',f'({e[2]} (*){dd})(void *){e[1]}']) if dd else f'{e[2]} *{nm} = {e[1]}')+';')
                    if r.random()<.5: lines.append(ind+f'{nm}++; r += {nm} - {e[1]}; --{nm}; {nm} += {nm}_0; {nm} -= {nm}_0; r += {nm} == {e[1]};')
                    scopes[-1].append(('ptr',nm,e[2],d))
            else:
                es=live(['arr','par','ptr'])
                if es: lines.append(ind+f'{lv(r.choice(es),False)} {r.choice(["=","+=","^=","="])if False else "="} (r + k) & 31;')
        def stmt(ind,lvl,inloop):
            f=r.random()
            if r.random()<.08 and lvl<3:
                # an array in a for statement's first clause, with or without braces around what follows
                nm=new('v'); i=new('i'); t=r.choice(['int','long','char']); d=[r.choice(['n','m','n + m','k % 5 + 2'])]
                lines.append(ind+f'{{ const int {nm}_0 = {d[0]};')
                pre=r.choice(['','','if (n > 2) ','while (k++ % 3) ','do '])
                post=' while (k++ % 3);' if pre=='do ' else ''
                lines.append(ind+f'{pre}for ({t} {nm}[{nm}_0], {i} = 0; {i} < {nm}_0; {i}++) ')
                if r.random()<.4:
                    lines.append(ind+f'  if ({i}) r += {nm}[{i} - 1]; else for ({t} {nm}[2], {i}j = 0; {i}j < 2; {i}j++) r += {nm}[0] = {i}j;'.replace(f'r += {nm}[{i} - 1]',f'{nm}[{i}] = r & 7') )
                else:
                    lines.append(ind+f'  {{ {nm}[{i}] = {i} + 1; for (int q = {i}; q < {nm}_0; q++) {nm}[q] = q;'); scopes.append([('arr',nm,t,d)])
                    block(ind+'  ',lvl+1,True); scopes.pop(); lines.append(ind+'  }')
                lines.append(ind+post+' }'); return
            if r.random()<.04:
                nm=new('v'); lines.append(ind+f'{{ static int s{nm}[4][3] = {{ {{1,2,3}}, {{4,5,6}} }}; const int w = n % 2 + 2; static int (*{nm})[w]; {nm} = (int (*)[w])s{nm}; {nm}++; r += (*{nm})[1] + sizeof *{nm}; }}'); return
            if f<.3: decl(ind)
            elif f<.5: lines.append(ind+f'r = (r & 0xffffff) * 3 + ({expr()});')
            elif f<.62:
                es=live(['arr','par','ptr'])
                if es: lines.append(ind+f'{lv(r.choice(es),False)} = ({expr()}) & 31;')
            elif f<.72 and lvl<3:
                i=new('i'); lines.append(ind+r.choice([f'for (int {i} = 0; {i} < {r.choice(["2","n","3"])}; {i}++) {{',f'for (int {i} = 3; {i}-- > 0;) {{'])); block(ind+'  ',lvl+1,True); lines.append(ind+'}')
            elif f<.8 and lvl<3:
                lines.append(ind+f'if (({expr()}) & {r.choice([1,2])}) {{'); block(ind+'  ',lvl+1,inloop)
                if r.random()<.4: lines.append(ind+'} else {'); block(ind+'  ',lvl+1,inloop)
                lines.append(ind+'}')
            elif f<.84 and inloop: lines.append(ind+f'if ((({expr()}) & 3) == 1) {r.choice(["break","continue"])};')
            elif f<.87: lines.append(ind+f'if ((({expr()}) & 15) == 5) return r + k;')
            elif f<.9 and lvl<3:
                l=new('L'); g=new('g'); lines.append(ind+f'{{ int {g} = 0; {l}:;'); block(ind+'  ',lvl+1,inloop); lines.append(ind+f'  if ({g}++ < 2) goto {l}; }}')
            elif f<.94 and lvl<3:
                l=new('E'); lines.append(ind+'{ {'); block(ind+'  ',lvl+1,inloop); lines.append(ind+f'  if (({expr()}) & 1) goto {l};'); block(ind+'  ',lvl+1,inloop); lines.append(ind+f'}} {l}:; }}')
            elif f<.97 and lvl<3:
                lines.append(ind+f'switch (({expr()}) & 3) {{ case 0: {{'); block(ind+'  ',lvl+1,inloop); lines.append(ind+'  break; } case 1: {'); block(ind+'  ',lvl+1,inloop); lines.append(ind+'  } default: k++; }')
            elif fns:
                name,pd=r.choice(fns)
                if pd is None: lines.append(ind+f'r += {name}(n % 4 + 2, m % 3 + 2);')
                else:
                    t,d=pd; a=new('v'); dd=[x.replace('n','N_').replace('m','M_') for x in d]
                    lines.append(ind+f'{{ const int N_ = n % 3 + 3, M_ = m % 3 + 2; {dimvars(a,dd)}{t} {a}'+''.join(f'[{a}_{j}]' for j in range(len(d)))+f'; {filler(a,dd,t)} r += {name}(N_, M_, {a}); }}')
        def block(ind,lvl,inloop):
            scopes.append([]); vars_n=len(lines)
            for _ in range(r.randint(1,4)): stmt(ind,lvl,inloop)
            scopes.pop()
        name=f'f{fi}'
        if pdims:
            t,d=pdims; nm=scopes[0][0][1]
            lines.append('  '+dimvars(nm,d))
        lines.append('  long r = 0; int k = n; int c = 1; (void)c; (void)k;')
        for _ in range(r.randint(4,9)): stmt('  ',0,False)
        q=r.choice(['static ','static inline ','static inline __attribute__((always_inline)) ','__attribute__((noinline)) static ','static '])
        if r.random()<.25 and 'inline' not in q:
            import re as _re
            nms=[_re.search(r'(\w+)\)?(\[|$)',x.replace('static ','').replace('const ','')).group(1) for x in params]
            old=params[:]; r.shuffle(nms) if False else None
            decls=[old[1],old[0]]+[x.replace('static ','') for x in old[2:]]
            out.append(f'{q}long {name}({", ".join(nms)}) {"; ".join(decls)}; {{\n'+'\n'.join(lines)+'\n  return r + k + c;\n}'); fns.append((name,pdims or None)); return
        out.append(f'{q}long {name}({", ".join(params)}) {{\n'+'\n'.join(lines)+'\n  return r + k + c;\n}')
        fns.append((name,pdims or None))
    out.append('int printf(const char *, ...); void *memset(void *, int, unsigned long);\nstruct P { int a; signed char b[3]; };\n__attribute__((noinline)) static int one(int x) { return x; }')
    for fi in range(r.randint(2,3)): func(fi)
    main=['int main(void) {','  for (int n = 3; n < 6; n++) { int m = n % 2 + 2;']
    for name,pd in fns:
        if pd is None: main.append(f'    printf("%ld\\n", {name}(n, m));')
        else:
            t,d=pd; main.append(f'    {{ {t} z'+''.join(f'[{x}]' for x in d)+f'; memset(z, 1, sizeof z); printf("%ld\\n", {name}(n, m, z)); }}')
    out.append('\n'.join(main)+'\n  }\n  return 0;\n}')
    return '\n'.join(out)+'\n'
def run(seed):
    b=f'{W}/{seed}'; open(b+'.c','w').write(program(seed)); res={}
    c=subprocess.run(['clang','-w','-O0','-fsanitize=undefined,address','-fno-sanitize=alignment,vla-bound','-fno-sanitize-recover=all',b+'.c','-o',b+'.san'],capture_output=True,text=True)
    if c.returncode: return seed,'gen '+c.stderr[:300],{}
    try: a=subprocess.run([b+'.san'],capture_output=True,timeout=4)
    except subprocess.TimeoutExpired: return seed,'slow',{}
    os.remove(b+'.san')
    if a.returncode: return seed,'ub '+a.stderr.decode()[:200],{}
    for arm in arms:
        o=f'{b}.{arm}.o'
        c=subprocess.run(CMD[arm]+['-c',b+'.c','-o',o],capture_output=True,text=True)
        if c.returncode: res[arm]='refused '+c.stderr.strip()[-150:]; continue
        subprocess.run(['clang','-no-pie',o,'-o',o+'.x'],check=True)
        k=subprocess.run([S+'/objcheck',o],capture_output=True,text=True)
        try: x=subprocess.run([o+'.x'],capture_output=True,timeout=4); st='ok' if x.stdout==a.stdout and x.returncode==0 else f'WRONG {x.returncode}'
        except subprocess.TimeoutExpired: st='WRONG timeout'
        if st=='ok' and k.returncode: st='CHECK '+(k.stdout+k.stderr)[:150]
        res[arm]=st; os.remove(o+'.x'); 
        if st=='ok': os.remove(o)
    return seed,'ok',res
from collections import Counter
tot=Counter(); shown=0
with ThreadPoolExecutor(3) as ex:
    for seed,st,res in ex.map(run,range(first,last)):
        tot['prog '+st.split()[0]]+=1
        if st.split()[0] in ('gen','ub','slow') and shown<show: shown+=1; print(seed,st)
        for a,x in res.items():
            tot[a+' '+x.split()[0]]+=1
            if x!='ok' and shown<show: shown+=1; print(seed,a,x)
print(dict(tot),flush=True)
