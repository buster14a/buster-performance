# static and automatic initializers with outer designators, ranges, replaced values: bytes and addresses vs clang
import random,subprocess,sys,os
S=sys.argv[1]; seed=int(sys.argv[2]); N=int(sys.argv[3]); bins=sys.argv[4:]
w=f"{S}/fz{seed}"; os.makedirs(w,exist_ok=True)
NR=1
R=random.Random(seed)
PRE='''extern int printf(const char*,...); extern int memcmp(const void*,const void*,unsigned long);
int x[64],y[64];
struct P{int*a;int*b;}; struct U{int k;union{struct{int a,b;};struct{struct{int c;}q;int d;};};};
struct Q{union{struct{struct P i,j;};struct P r[2];int*e;};int z;}; struct T{struct U u; struct U v[3]; union{struct U w;int*s;struct P p;};};
struct R{int*p[4];int n;};
'''
def addr(): return R.choice(["&x[%d]","&y[%d]"])%R.randrange(64) if R.random()<.85 else "0"
def I(): return str(R.randrange(1,99))
def rg(n):
    a=R.randrange(n)
    if NR==0 and R.random()<.2:
        b=R.randrange(a,min(n,a+4)); return f"[{a} ... {b}]"
    return f"[{a}]"
def P(): return R.choice([lambda:f"{{{addr()},{addr()}}}",lambda:f"{{.b={addr()}}}",lambda:f"{{{addr()},{addr()},.a={addr()}}}",lambda:f"(struct P){{{addr()},.a={addr()}}}"])()
def U(): return R.choice([lambda:f"{{.a={I()}}}",lambda:f"{{.d={I()},.q={{{I()}}}}}",lambda:f"{{{I()},{I()},{I()}}}",lambda:f"{{.k={I()},.b={I()}}}",lambda:f"{{{I()},{{{I()}}}}}"])()
def Ud(): return R.choice([".a=",".b=",".d=",".q.c=",".k="])+I()
def Pd(): return R.choice([".a=",".b="])+addr()
def Q(): return R.choice([lambda:f"{{.i={P()},.j{Pd()}}}",lambda:f"{{.r={{{rg(2)}={P()}}},.z={I()}}}",lambda:f"{{.e={addr()}}}"])()
def item(t,n):
    e=rg(n)
    if t=="struct P": return e+R.choice([lambda:Pd(),lambda:"="+P()])()
    if t=="struct U": return e+R.choice([Ud,Ud,lambda:"="+U()])()
    if t=="struct Q": return e+R.choice([lambda:"="+Q(),lambda:".i"+Pd(),lambda:".j="+P(),lambda:".r"+rg(2)+Pd(),lambda:".e="+addr(),lambda:".z="+I()])()
    if t=="struct T": return e+R.choice([lambda:"={.u="+U()+",.w="+U()+"}",lambda:".u="+U(),lambda:".u"+Ud(),lambda:".v"+rg(3)+Ud(),lambda:".v"+rg(3)+"="+U(),lambda:".w"+Ud(),lambda:".p="+P(),lambda:".p"+Pd(),lambda:".s="+addr()])()
    if t=="struct R": return e+R.choice([lambda:"={{"+rg(4)+"="+addr()+"}}",lambda:".p"+rg(4)+"="+addr(),lambda:".n="+I()])()
    return e+"="+addr()
src=PRE+'int*warm[]={'+','.join(f'[{i}]=&x[{i%64}]' for i in range(512))+','+','.join(f'[{i}]=&y[{i%64}]' for i in range(512))+'};\n'; objs=[]
for c in range(N):
    t=R.choice(["struct P","struct U","struct Q","struct T","struct R","int*"])
    n=R.choice([3,6,24,40]); m=R.choice([4,12,60,150])
    b=",".join(item(t,n) for _ in range(m)); q=R.choice(["static ","","_Thread_local "])
    dim=R.choice(["",str(n)])
    src+=f"{q}{t} g{c}[{dim}]={{{b}}};\n"
    if R.random()<.7: src+=f"void f{c}(void);void f{c}(void){{ {t} l[{dim}]={{{b}}}; dump({c}000,l,sizeof l); }}\n"; objs.append((c,1))
    else: objs.append((c,0))
D='''static void dump(int c,const void*p,unsigned long n){ const unsigned long*q=p; const int*w=p; unsigned long i;
 for(i=0;i<n/4;i++){ if((((unsigned long)(w+i))&7)==0&&i+1<n/4){ unsigned long v; v=*(const unsigned long*)(w+i); if(v-(unsigned long)x<256){printf("%d+%lu x%lu\\n",c,i,v-(unsigned long)x);i++;continue;} if(v-(unsigned long)y<256){printf("%d+%lu y%lu\\n",c,i,v-(unsigned long)y);i++;continue;} } if(w[i])printf("%d+%lu %d\\n",c,i,w[i]); } (void)q; }
'''
src=src.replace(PRE,PRE+D)
src+="int main(void){"+"".join(f"dump({c},g{c},sizeof g{c});"+(f"f{c}();" if l else "") for c,l in objs)+"return 0;}\n"
open(w+"/t.c","w").write(src)
def run(cmd,o):
    r=subprocess.run(cmd+["-c",w+"/t.c","-o",o+".o"],capture_output=True,text=True)
    if r.returncode: return "COMPILE "+r.stderr[:300]
    r=subprocess.run(["clang","-no-pie",o+".o","-o",o],capture_output=True,text=True)
    if r.returncode: return "LINK "+r.stderr[:300]
    r=subprocess.run([o],capture_output=True,text=True); return r.stdout+f"rc{r.returncode}"
ref=run(["clang","-w","-O0","-std=gnu17","-fno-pie"],w+"/ref")
for b in bins:
    o=run([b]+(["-O2"] if b.endswith("opt") else []),w+"/"+b.replace("/","_"))
    if o!=ref:
        d=sorted(set(o.split("\n"))^set(ref.split("\n")))
        print("DIFF",seed,b.split("/")[-2:],o[:300] if o[:4] in("COMP","LINK") else d[:6])
