import random,sys
seed=int(sys.argv[1]); R=random.Random(seed)
S={1:'u8',2:'u16',4:'u32',8:'u64',16:'u128'}
V={}
for sz in(1,2,4,8,16,32):
    V[sz]=[(f'v{sz}_{l}',l,sz//l) for l in(1,2,4,8,16) if l<=sz]
print('int printf(const char*,...);typedef unsigned char u8;typedef unsigned short u16;typedef unsigned u32;typedef unsigned long long u64;typedef unsigned __int128 u128;int fork(void);int wait(int*);void _exit(int);int fflush(void*);')
for sz in V:
    for n,l,c in V[sz]: print(f'typedef {S[l]} {n} __attribute__((vector_size({sz})));')
allt=[(S[s],s,None) for s in S]+[(n,sz,(l,c)) for sz in V for n,l,c in V[sz]]
info={t[0]:t for t in allt}
print('static u32 seed=12345;static u8 rb(void){seed=seed*1103515245u+12345u;return seed>>16;}')
for t,sz,_ in allt:
    print(f'static {t} g_{t},a_{t}[4];static {t} f_{t}({t} x){{g_{t}=x;return x;}}static {t}*p_{t}(u32 i){{return &a_{t}[i&3];}}')
def E(t,d):
    n,sz,v=info[t]
    if d<=0 or R.random()<.12:
        return R.choice([f'l_{t}',f'g_{t}',f'a_{t}[i{R.randrange(3)}]',f'*q_{t}',f's.m_{t}'] + ([] if v else [f'({t}){R.choice(["3","250u","0x12345678u","0xfedcba9876543210ull","-1"])}']))
    k=R.random()
    if v:
        l,c=v
        if k<.45:
            cands=[x for x in V[sz] if x[0]!=t]
            if sz<=16 and (R.random()<.6 or not cands): return f'(({t})({E(S[sz],d-1)}))'
            return f'(({t})({E(R.choice(cands)[0],d-1)}))'
        if k<.7:
            o=R.choice('+-^&|' ); return f'({E(t,d-1)} {o} {E(t,d-1)})'
        if k<.78: return f'({R.choice("-~")}{E(t,d-1)})'
        if k<.86: return f'f_{t}({E(t,d-1)})'
        if k<.92: return f'(*p_{t}((u32)({E("u32",d-1)})))'
        s=S[l]
        return f'({E(t,d-1)} {R.choice("+-^")} {E(s,d-1)})'
    if k<.35: return f'(({t})({E(R.choice(V[sz])[0],d-1)}))'
    if k<.5:
        n2,l,c=R.choice(V[R.choice([z for z in V if z>=sz])]) 
        cs=[x for z in V for x in V[z] if x[1]==sz]; n2,l,c=R.choice(cs)
        ix=str(R.randrange(c)) if R.random()<.5 else f'(({E("u32",d-1)})&{c-1})'
        b=E(n2,d-1)
        return f'(({b})[{ix}])'
    if k<.6: return f'(({t})({E(S[R.choice(list(S))],d-1)}))'
    if k<.68: return f'f_{t}({E(t,d-1)})'
    if k<.74: return f'(*p_{t}((u32)({E("u32",d-1)})))'
    if k<.8: return f'(({t})({E("u32",d-1)} & 1 ? {E(t,d-1)} : {E(t,d-1)}))'
    return f'(({t})({E(t,d-1)} {R.choice("+-^&|")} {E(t,d-1)}))'
N=250
print('struct M{'+''.join(f'{t} m_{t};' for t,_,_ in allt)+'};')
decl=''.join(f'{t} l_{t};for(u32 k=0;k<{sz};k++)((u8*)&l_{t})[k]=rb();g_{t}=l_{t};for(u32 k=0;k<{sz*4};k++)((u8*)a_{t})[k]=rb();{t}*q_{t}=a_{t}+2;s.m_{t}=a_{t}[3];' for t,sz,_ in allt)
for i in range(N):
    t=R.choice(allt)[0]
    x=E(t,R.randrange(1,5))
    # f_ writes g_: read a global in the same expression only when no call can write it
    if 'f_' in x: x=x.replace('g_','l_')
    if '*q_' in x and 0: pass
    form=R.random(); 
    if form<.5: st=f'{t} r={x};'
    elif form<.7: st=f'{t} r;r={x};'
    elif form<.85: st=f'a_{t}[i1]={x};{t} r=a_{t}[1];'
    else: st=f'{t} r[2]={{{x},l_{t}}};'
    print(f'static void t{i}(void){{seed={i*77+1};struct M s;u32 i0=0,i1=1,i2=2;{decl}{st}printf("{i}:");for(u32 k=0;k<sizeof r;k++)printf("%02x",((u8*)&r)[k]);printf("\\n");}}')
print('int main(void){void(*f[])(void)={'+','.join(f't{i}' for i in range(N))+f'}};for(int i=0;i<{N};i++){{fflush(0);if(!fork()){{f[i]();fflush(0);_exit(0);}}wait(0);}}return 0;}}')
