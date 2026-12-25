# calls whose length, nesting and commas cross 64 tokens, for macros that don't use their arguments, against clang
import random,subprocess,sys
cc=sys.argv[1]; r=random.Random(9); bad=0; N=0
def arg(k,commas):
    o=[]
    while len(o)<k:
        x=r.random()
        if x<.25 and k-len(o)>=3:
            d=r.randint(1,k-len(o)-2); o+=['(']+arg(d,True)+[')']
        elif x<.35 and commas: o.append(',')
        else: o.append(r.choice(['a','1','+','x','"s"',';']))
    return o[:k] if o[:k].count('(')==o[:k].count(')') else arg(k,commas)
for t in range(500):
    L=['#define A1(x) 1','#define E1(x)','#define A0() 2','#define A2(x,y) 3','#define E2(x,y)','#define V(x,...) 4','#define V0(...) 5','#define A3(x,y,z) 6']
    U=[]
    for i in range(8):
        k=r.choice([0,1,5,20,60,61,62,63,64,65,66,90,130]); n=r.choice([1,1,2,2,3]); a=[arg(max(0,k//n+r.randint(-1,1)),False) for _ in range(n)]
        m=r.choice(['A1','E1','A0','A2','E2','V','V0','A3']) if r.random()<.25 else {1:'A1',2:'A2',3:'A3'}[n]
        U.append('0 '+m+'('+' , '.join(' '.join(x) for x in a)+')')
    for u in U:
        N+=1; src='\n'.join(L)+'\nint z[] = { sizeof(#) };\n'.replace('sizeof(#)','0')+'const char* s = "x" ;\nint w = 0 + '+u[2:]+' + 0;\n'
        open('ce.c','w').write(src); v=[]
        for c in('clang',cc):
            p=subprocess.run([c,'-w','-c','ce.c','-o','ce.o'],capture_output=True); v.append(p.returncode==0 and open('ce.o','rb').read()[:0]==b'')
        if v[0]!=v[1]: bad+=1; print(v,u[:200]) if bad<6 else None
print('calls',N,'bad',bad)
