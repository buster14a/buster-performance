# static and automatic initializers with outer designators, ranges, replaced values: bytes and addresses vs clang
import re,random,subprocess,sys,os
S=sys.argv[1]; seed=int(sys.argv[2]); N=int(sys.argv[3]); bins=sys.argv[4:]
w=f"{S}/fz{seed}"; os.makedirs(w,exist_ok=True)
R=random.Random(seed)
PRE='''extern int printf(const char*,...); extern int memcmp(const void*,const void*,unsigned long);
int x[64],y[64];
struct P{int*a;int*b;}; struct U{int k;union{struct{int a,b;};struct{struct{int c;}q;int d;};};};
struct Q{union{struct{struct P i,j;};struct P r[2];int*e;};int z;}; struct T{struct U u; struct U v[3]; union{struct U w;int*s;struct P p;};};
struct R{int*p[4];int n;}; struct M{int k;unsigned char c[6];int g:3,h:7;float f;_Bool w;short s;};
struct P sP={&x[3],&y[4]};struct U sU={7,{{8,9}}};struct Q sQ={{{{&x[5],&y[6]},{&x[7],0}}},8};struct T sT={{1,{{2,3}}},{{4,{{5,6}}},{7,{{8,9}}}},{{10,{{11,12}}}}};struct R sR={{&x[1],&x[2],0,&y[3]},4};struct M sM={1,{2,3,4,5,6,7},1,2,3.0f,1,9};
'''
def addr(): return R.choice(["&x[%d]","&y[%d]"])%R.randrange(64) if R.random()<.85 else "0"
def I(): return str(R.randrange(1,99))
def rg(n):
    a=R.randrange(n)
    if R.random()<.2:
        b=R.randrange(a,min(n,a+4)); return f"[{a} ... {b}]"
    return f"[{a}]"
NOD=False
def P(): return R.choice([lambda:f"{{{addr()},{addr()}}}",lambda:f"{{.b={addr()}}}",lambda:f"{{{addr()},{addr()},.a={addr()}}}"]+([] if NOD else [lambda:f"(struct P){{{addr()},.a={addr()}}}"]))()
def U(): return R.choice([lambda:f"{{.a={I()}}}",lambda:f"{{{I()},{I()},{I()}}}",lambda:f"{{.k={I()},.b={I()}}}",lambda:f"{{{I()},{{{I()}}}}}"]+([] if NOD else [lambda:f"{{.d={I()},.q={{{I()}}}}}"]))()
def Ud(): return R.choice([".a=",".b=",".k="]+([] if NOD else [".d=",".q.c="]))+I()
def Pd(): return R.choice([".a=",".b="])+addr()
def Q(): return R.choice([lambda:f"{{.i={P()},.j{Pd()}}}",lambda:f"{{.r={{{rg(2)}={P()}}},.z={I()}}}",lambda:f"{{.e={addr()}}}"])()
def seq(f,m): return ",".join(f() for _ in range(R.randrange(1,m+1)))
LV={"struct P":[(".a",0),(".b",0)],"struct U":[(".k",1),(".a",1),(".b",1)],"struct Q":[(".i.a",0),(".i.b",0),(".j.a",0),(".j.b",0)],
"struct T":[(p+q,1) for p in(".u",".v[0]",".v[1]",".v[2]") for q in(".k",".a",".b")],"struct R":[(f".p[{i}]",0) for i in range(4)]+[(".n",1)],
"struct M":[(".k",1)]+[(f".c[{i}]",1) for i in range(6)]+[(".g",2),(".h",1),(".f",1),(".w",3),(".s",1)],"int*":[("",0)]}
def val(k): return [addr,I,lambda:str(R.randrange(4)),lambda:R.choice("01")][k]()
# an item without braces, and the same member by member
def elided(t):
    lv=LV[t]; m=R.randrange(1,len(lv)+1); vs=[(p,val(k)) for p,k in lv[:m]]; txt=[v for _,v in vs]
    if t in("struct U","struct T") and m>=3 and R.random()<.5: txt[1:3]=["{"+txt[1]+","+txt[2]+"}"]
    if t=="struct M" and m>=7 and R.random()<.5: txt[1:7]=["{"+",".join(txt[1:7])+"}"]
    return ",".join(txt),vs
import re
def spread(x):
    h,_,v=x.partition("="); m=re.search(r"\[(\d+) \.\.\. (\d+)\]",h)
    if not m: return [x]
    return [y for i in range(int(m[1]),int(m[2])+1) for y in spread(h[:m.start()]+f"[{i}]"+h[m.end():]+"="+v)]
REF=[]
EXPR={m[1]:m[2] for m in re.finditer(r"struct \w (s\w)=(\{.*?\});",PRE)}
def expr(t): return {"struct P":"sP","struct U":"sU","struct Q":"sQ","struct T":"sT","struct R":"sR","struct M":"sM"}.get(t)
def item(t,n):
    if R.random()<EL:
        e=rg(n); a,vs=elided(t)
        for y in spread(e+"="):
            REF.extend(y[:-1]+p+"="+v for p,v in vs)
        return e+"="+a
    x=item1(t,n); h,_,v=x.partition("=")
    REF.extend(spread(h+"="+EXPR.get(v,v))); return x
def item1(t,n):
    if LOC and EL==0 and expr(t) and t!="struct M" and R.random()<.1: return rg(n)+"="+expr(t)
    if t=="struct M": return rg(n)+R.choice([".c"+rg(6)+"="+I(),".f="+I(),".g="+str(R.randrange(8)),".h="+I(),".s="+I(),".w="+I(),"={"+seq(I,3)+"}",".c={"+seq(I,4)+"}"])
    e=rg(n)
    if t=="struct P": return e+R.choice([lambda:Pd(),lambda:"="+P()])()
    if t=="struct U": return e+R.choice([Ud,Ud,lambda:"="+U()])()
    if t=="struct Q" and NOD: return e+R.choice([lambda:".i"+Pd(),lambda:".j="+P(),lambda:".j"+Pd(),lambda:".z="+I(),lambda:"={{{"+addr()+"}}}"])()
    if t=="struct Q": return e+R.choice([lambda:"="+Q(),lambda:".i"+Pd(),lambda:".j="+P(),lambda:".r"+rg(2)+Pd(),lambda:".e="+addr(),lambda:".z="+I()])()
    if t=="struct T" and NOD: return e+R.choice([lambda:"={.u="+U()+",.w="+U()+"}",lambda:".u="+U(),lambda:".u"+Ud(),lambda:".v"+rg(3)+Ud(),lambda:".v"+rg(3)+"="+U(),lambda:".w"+Ud(),lambda:".w="+U()])()
    if t=="struct T": return e+R.choice([lambda:"={.u="+U()+",.w="+U()+"}",lambda:".u="+U(),lambda:".u"+Ud(),lambda:".v"+rg(3)+Ud(),lambda:".v"+rg(3)+"="+U(),lambda:".w"+Ud(),lambda:".p="+P(),lambda:".p"+Pd(),lambda:".s="+addr()])()
    if t=="struct R": return e+R.choice([lambda:"={{"+rg(4)+"="+addr()+"}}",lambda:".p"+rg(4)+"="+addr(),lambda:".n="+I()])()
    return e+"="+addr()
src=PRE; objs=[]; EL=.3; LOC=False
rsrc=src
for c in range(N):
    t=R.choice(["struct P","struct U","struct Q","struct T","struct R","struct M","int*"])
    n=R.choice([3,6,24,40]); m=R.choice([4,12,60,150])
    EL=R.choice([0,.35]); NOD=EL!=0; LOC=False; REF.clear(); b=",".join(item(t,n) for _ in range(m)); rb=",".join(REF)
    lb,rl=b,rb
    if R.random()<.5:
        LOC=True; NOD=True; REF.clear(); lb=",".join(item(t,n) for _ in range(m)); rl=",".join(REF)
    q=R.choice(["static ","","_Thread_local "]); dim=R.choice(["",str(n)]); l=R.random()<.7
    for ref_ in (0,1):
        x=f"{q}{t} g{c}[{dim}]={{{rb if ref_ else b}}};\n"
        if l: x+=f"void f{c}(void);void f{c}(void){{ {t} l[{dim}]={{{rl if ref_ else lb}}}; dump({c}000,l,sizeof l); }}\n"
        if ref_: rsrc+=x
        else: src+=x
    objs.append((c,int(l)))
D='''static void dump(int c,const void*p,unsigned long n){ const unsigned long*q=p; const int*w=p; unsigned long i;
 for(i=0;i<n/4;i++){ if((((unsigned long)(w+i))&7)==0&&i+1<n/4){ unsigned long v; v=*(const unsigned long*)(w+i); if(v-(unsigned long)x<256){printf("%d+%lu x%lu\\n",c,i,v-(unsigned long)x);i++;continue;} if(v-(unsigned long)y<256){printf("%d+%lu y%lu\\n",c,i,v-(unsigned long)y);i++;continue;} } if(w[i])printf("%d+%lu %d\\n",c,i,w[i]); } (void)q; }
'''
tail="int main(void){"+"".join(f"dump({c},g{c},sizeof g{c});"+(f"f{c}();" if l else "") for c,l in objs)+"return 0;}\n"
open(w+"/r.c","w").write(rsrc.replace(PRE,PRE+D)+tail); src=src.replace(PRE,PRE+D)+tail
open(w+"/t.c","w").write(src)
def run(cmd,o,f="t"):
    r=subprocess.run(cmd+["-c",w+f"/{f}.c","-o",o+".o"],capture_output=True,text=True)
    if r.returncode: return "COMPILE "+r.stderr[:300]
    r=subprocess.run(["clang","-no-pie",o+".o","-o",o],capture_output=True,text=True)
    if r.returncode: return "LINK "+r.stderr[:300]
    r=subprocess.run([o],capture_output=True,text=True); return r.stdout+f"rc{r.returncode}"
ref=run(["clang","-w","-O0","-std=gnu17","-fno-pie"],w+"/ref","r")
for b in bins:
    o=run([b]+(["-O2"] if b.endswith("opt") else []),w+"/"+b.replace("/","_"))
    if o!=ref:
        d=sorted(set(o.split("\n"))^set(ref.split("\n")))
        print("DIFF",seed,b.split("/")[-2:],o[:300] if o[:4] in("COMP","LINK") else d[:6])
