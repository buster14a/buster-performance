# gen.py UNITS: C sources for the Windows target without headers: types that all units share, own ones, functions with lines and locals
import random,sys
n=int(sys.argv[1]); random.seed(7)
base=['int','unsigned','short','char','long long','float','double','unsigned char']
def struct(name,r,refs):
    f=[f'  {r.choice(base)} m{i};' for i in range(r.randint(3,14))]
    for t in r.sample(refs,min(len(refs),r.randint(0,3))): f.append(f'  struct {t} *p_{t};')
    if refs and r.random()<.4: t=r.choice(refs); f.append(f'  struct {t} in_{t};')
    r.shuffle(f)
    return f'struct {name} {{\n'+'\n'.join(f)+'\n};\n'
shared=[]; names=[]
r=random.Random(1)
for i in range(400): shared.append(struct(f'Shared{i}',r,names[-40:])); names.append(f'Shared{i}')
open('shared.h','w').write(''.join(shared)+'\n'.join(f'enum E{i} {{ '+', '.join(f'E{i}_{k}={k*r.randint(1,9)}' for k in range(r.randint(3,20)))+' };' for i in range(120))+'\n')
for u in range(n):
    r=random.Random(1000+u); s=['#include "shared.h"\n']; own=[]
    for i in range(25): s.append(struct(f'Own{u}_{i}',r,own[-10:]+r.sample(names,5))); own.append(f'Own{u}_{i}')
    s.append(f'static int table{u}[{r.randint(10,400)}]; int global{u}_a; double global{u}_b = {u}.5; extern int global{(u+1)%n}_a;\n')
    for i in range(60):
        t=r.choice(own+r.sample(names,10))
        s.append(f'{"static " if r.random()<.3 else ""}int fn{u}_{i}(struct {t} *a, enum E{r.randint(0,119)} e, int x)\n{{\n  struct {r.choice(names)} s;\n  int y = x * {r.randint(2,99)};\n')
        for k in range(r.randint(2,12)): s.append(f'  y += table{u}[(x + {k}) & 7] ^ (int)e;\n  if (y > {r.randint(1,9999)}) {{ int z{k} = y - {k}; global{u}_a += z{k}; }}\n')
        s.append(f'  s.m0 = 0; return y + (a != 0) + global{(u+1)%n}_a;\n}}\n')
    s.append(f'int unit{u}(int x) {{ return '+' + '.join(f'fn{u}_{i}(0, 0, x)' for i in range(60))+'; }\n')
    open(f'u{u}.c','w').write(''.join(s))
open('main.c','w').write(''.join(f'int unit{u}(int);\n' for u in range(n))+'int _fltused = 0;\nint mainCRTStartup(void) { int t = 1;\n'+''.join(f't += unit{u}(t);\n' for u in range(n))+'return t & 0xff; }\n')
