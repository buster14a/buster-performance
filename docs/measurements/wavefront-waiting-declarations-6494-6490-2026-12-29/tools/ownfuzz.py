import random,subprocess,os,sys,concurrent.futures as cf
S=os.environ['S']; D=S+'/'+sys.argv[1]; seed=int(sys.argv[2]); N=int(sys.argv[3]); W=S+f'/t/of{seed}'; os.makedirs(W,exist_ok=True)
R=random.Random(seed)
for h in range(6):
    n=[0,3,200,900,1800,20][h]
    open(f'{W}/h{h}.h','w').write((f'#ifndef H{h}\n#define H{h}\n' if h%2 else '')+(f'#include "h{h-2}.h"\n' if h>3 else '')+''.join(f'struct h{h}_{k} {{ int a; long b[{k%5+1}]; }};\nint h{h}f{k}(int, struct h{h}_{k}*);\n' for k in range(n))+(''.join(f'extern int hx{h}_{k}(int a, long b, char* c);\n' for k in range(n*6)))+(f'#define HM{h}(x) struct hm{h}_##x {{ int x; }};\n')+('#endif\n' if h%2 else ''))
    if h%2==0: # may be included once only
        t=open(f'{W}/h{h}.h').read(); open(f'{W}/h{h}.h','w').write('#pragma once\n'+t)
BAD=['struct BAD { int a; int a; };','struct BAD { int a[-1]; };','struct BAD { void v; };','struct BAD { int b : 40; };','int bad(int a[-1]);','union BAD { int a; struct { long a; }; };','typedef struct { int n; int d[]; int e; } BAD;','#define B struct BAD { int q; int q; };\nB']
def unit(i,r,bad):
    parts=[]; n=r.choice([5,20,60,400])
    for k in range(n):
        x=r.random()
        if x<.12: parts.append(f'#include "h{r.randrange(6)}.h"\n')
        elif x<.5: parts.append(f'struct s{k} {{ int a; char* b; long c[{k+1}]; }};\n')
        elif x<.6: parts.append(f'int f{k}(int x) {{ struct {{ int m; }} l = {{ x }}; return l.m + {k}; }}\n')
        elif x<.7: parts.append(f'int g{k}(int a[{k+1}], char* b);\n')
        elif x<.76: parts.append(f'static const int t{k}[] = {{ '+', '.join(str(j) for j in range(r.choice([10,3000,30000])))+' };\n')
        elif x<.84: parts.append(f'#define M{k}(x) struct m{k}_##x {{ int x; long y; }};\nM{k}(aa) M{k}(bb)\n')
        elif x<.9: parts.append(f'extern int e{k};\n#if {k%2}\nstruct i{k} {{ int a; }};\n#else\nstruct j{k} {{ int a; int a; }}' .replace('int a; int a;','int a; int b;')+';\n#endif\n')
        else: parts.append(f'int v{k} = {k};\n')
    if bad: parts.insert(r.randrange(len(parts)+1),bad+'\n')
    return ''.join(parts)
def one(i):
    r=random.Random(seed*100003+i); st=r.getstate(); bad=r.choice(BAD); src=unit(i,random.Random(i+seed),bad); good=unit(i,random.Random(i+seed),''); out=[]
    for nm,t in (('b',src),('g',good)):
        fn=f'{W}/{nm}{i}.c'; open(fn,'w').write(t)
        for x in (['buster-cc'],['buster-opt','-O2']): out.append(subprocess.run([D+'/'+x[0],*x[1:],'-w','-c',fn,'-o','/dev/null'],capture_output=True,text=True).returncode)
        if nm=='g' or out!=[1,1]: pass
    if out==[1,1,0,0]: [os.unlink(f'{W}/{nm}{i}.c') for nm in 'bg']
    return i,out,bad
bad=0
with cf.ThreadPoolExecutor(4) as ex:
    for i,o,b in ex.map(one,range(N)):
        if o!=[1,1,0,0]:
            bad+=1
            if bad<8: print(i,o,b[:60])
print(N,'files,',bad,'wrong')
