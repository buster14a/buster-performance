# ampf.py BASE NEW SEED FILES: functions with every form of `&` at random places; both compilers must give the same objects
import sys,random,subprocess,os
base,new,seed,files=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]); d='/dev/shm/ampf'; os.makedirs(d,exist_ok=True); r=random.Random(seed); bad=0; n=0
P='struct S { int f; int g[4]; struct S* n; }; int use(void*, ...); int ga[8]; struct S gs;\n'
def ex(v):
    x=r.choice(v); y=r.choice(v)
    return r.choice([f'{x} & {y}',f'3 & {x}',f'{x} & 7',f'7ull & {x}',f'a[1] & {x}',f'{x}++ & {y}',f'{x}-- & {y}',f'({x}) & {y}',f'(int)sizeof "abc" & {x}',f'*&{x}',f'*(&{x})',f'*&({x})',f'*(&(({x})))',f'*(int*)(void*)&{x}',
      f'*&p->f',f'*&p->g[{x} & 3]',f'*&a[{x} & 3]',f'*&(p->f)',f'*&((p)->f)',f'*&((p))->n->f',f'(&*p)->f',f'(&p)[0]->f',f'(&(p))[0]->f',f'(&((p)))[0]->f',f'*&s.f',f'*&(s.f)',f'*&((s.f))',f'*&__extension__ {x}',f'*&__extension__ ({x})',
      f'use(&{x})',f'use(&{x}, &{y})',f'use(&p->g[1], {x} & 1)',f'use(&p)',f'use(&(p))',f'(int)({x} && {y})',f'use(&a[2])',f'use((char*)&{x} + 1)',f'(~{x} & {y})',f'(!{x} & {y})',f'({x} | {y} & 3)',f'use(p, &s, &{x})'])
for k in range(files):
    t=P
    for f in range(120):
        v=['x','y','z','w'][:r.randint(1,4)]; pad=''.join(r.choice([' ;',' x += 1;',' y ^= x;']) if len(v)>1 else ' x += 1;' for _ in range(r.randint(0,14)))
        t+=f'int f{f}(int x, struct S* p) {{ int a[4] = {{ x }}; struct S s = {{ x }}; int '+', '.join(f'{q} = {i}' for i,q in enumerate(v[1:]+['t'],1))+';'+pad+''.join(f' t += {ex(v)};' if r.random()<.7 else f' if ({ex(v)}) {{ {r.choice(v)} += 2; }}' for _ in range(r.randint(1,9)))+' return t; }\n'; n+=1
    open(d+'/t.c','w').write(t); o=[]
    for i,b in enumerate((base,new)):
        q=subprocess.run([b,'-w','-c','t.c','-o',f'o{i}.o'],cwd=d,capture_output=True,text=True); o.append((q.returncode,q.stderr,open(f'{d}/o{i}.o','rb').read() if q.returncode==0 else b''))
    if o[0]!=o[1]: bad+=1; open(f'{d}/bad{k}.c','w').write(t)
    if k==0: print('exit',o[0][0],o[0][1][:200])
print(n,'functions',files,'files',bad,'differ')
