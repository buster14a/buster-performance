# random signatures, and copies with one change: python3 gen.py SEED N DIR
import random,sys,copy
seed,N,D=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3]
R=random.Random(seed)
SC=["long","int","short","signed char","_Bool","unsigned char","unsigned","unsigned long","double","float"]
ST={"struct S1":[("signed char","a")],"struct S2":[("int","a"),("int","b")],"struct S3":[("long","a"),("int","b")],"struct S4":[("double","a"),("float","b")],
"struct S5":[("float","a"),("float","b"),("float","c")],"struct S6":[("long","a"),("long","b"),("long","c")],"struct S7":[("signed char","a"),("short","b"),("signed char","c")],
"struct S8":[("double","a"),("long","b")],"struct S9":[("int","a"),("float","b"),("double","c")],"struct SA":[("double","a"),("double","b"),("double","c")],"struct SB":[("int","a"),("int","b"),("int","c")],"struct SC":[("unsigned char","a"),("double","b")]}
ALL=SC+list(ST)
def ty(): return R.choice(SC) if R.random()<0.55 else R.choice(list(ST))
NE=10
EXT=[(ty(),[ty() for _ in range(R.randrange(1,9))]) for _ in range(NE)]
VP=[[R.choice(["int","long","double"]) for _ in range(R.randrange(0,8))] for _ in range(5)] # patterns of variadic arguments
BIN=["+","-","*","&","|","^"]; CMP=["<","<=",">",">=","==","!="]
def leaves(params,loc):
    out=[]
    for n,t in params+loc:
        out+=[["a",n,t]] if t in SC else [["a",n+"."+f,ft] for f,ft in [(b,a) for a,b in ST[t]]]
    return out
def expr(d,L):
    k=R.random()
    if d<=0 or k<0.35: return copy.deepcopy(R.choice(L)) if L and R.random()<0.85 else ["k",R.choice([0,1,2,3,7,100,255,-1,-5,65536,1<<33])]
    if k<0.75: return ["b",R.choice(BIN),expr(d-1,L),expr(d-1,L)]
    if k<0.88: return ["c",R.choice(["int","short","signed char","unsigned char","unsigned","_Bool"]),expr(d-1,L)]
    return ["t",R.choice(CMP),expr(d-1,L),expr(d-1,L),expr(d-1,L),expr(d-1,L)]
def E(e):
    if e[0]=="a": return "(long)(int)%s"%e[1] if e[2] in("double","float") else "(long)%s"%e[1]
    if e[0]=="k": return "%dL"%e[1]
    if e[0]=="b": return "(long)((unsigned long)(%s) %s (unsigned long)(%s))"%(E(e[2]),e[1],E(e[3]))
    if e[0]=="c": return "(long)(%s)(%s)"%(e[1],E(e[2]))
    if e[0]=="t": return "((%s) %s (%s) ? %s : %s)"%(E(e[2]),e[1],E(e[3]),E(e[4]),E(e[5]))
def small(t,s): return "(%s)(int)((%s) & 0xfffff)"%(t,s) if t in("double","float") else "(%s)(%s)"%(t,s)
def value(t,params,loc,L):
    same=[n for n,x in params+loc if x==t]
    if same and R.random()<0.35: return ["n",R.choice(same)]
    if t in SC: return ["v",t,expr(2,L)]
    return ["s",t]+[["v",ft,expr(1,L)] for ft,_ in ST[t]]
def V(v):
    if v[0]=="n": return v[1]
    if v[0]=="v": return small(v[1],E(v[2]))
    return "(%s){ %s }"%(v[1],", ".join(V(x) for x in v[2:]))
def func():
    params=[("p%d"%i,ty()) for i in range(R.randrange(1,10))]; ret=ty(); loc=[]; body=["{"]
    for i in range(R.randrange(0,4)):
        L=leaves(params,loc); k=R.random()
        if k<0.55:
            e=R.randrange(NE); rt,ats=EXT[e]; body.append(["call","r%d"%i,rt,e]+[value(t,params,loc,L) for t in ats]); loc.append(("r%d"%i,rt))
        elif k<0.70:
            p=R.randrange(len(VP)); body.append(["vcall","r%d"%i,p]+[value(t,params,loc,L) for t in VP[p]]); loc.append(("r%d"%i,"long"))
        elif k<0.85 : body.append(["set",R.choice(L),expr(2,L)]) if L else None
        else: t=ty(); body.append(["loc","r%d"%i,t,value(t,params,loc,L)]); loc.append(("r%d"%i,t))
    return params,ret,body,value(ret,params,loc,leaves(params,loc))
def text(name,f):
    params,ret,body,r=f; out="%s %s(%s)\n{\n"%(ret,name,", ".join("%s %s"%(t,n) for n,t in params))
    for s in body[1:]:
        if s[0]=="call": out+="  %s %s = e%d(%s);\n"%(s[2],s[1],s[3],", ".join(V(x) for x in s[4:]))
        if s[0]=="vcall": out+="  long %s = vx(%d%s);\n"%(s[1],s[2],"".join(", "+V(x) for x in s[3:]))
        if s[0]=="set": out+="  %s = %s;\n"%(s[1][1],small(s[1][2],E(s[2])))
        if s[0]=="loc": out+="  %s %s = %s;\n"%(s[2],s[1],V(s[3]))
    return out+"  return %s;\n}\n"%V(r)
def nodes(t):
    acc,st=[],[t]
    while st:
        n=st.pop()
        if isinstance(n,list):
            if n and isinstance(n[0],str) and n[0]!="{": acc.append(n)
            st+=[c for c in n if isinstance(c,list)]
    return acc
def mutate(f):
    f=copy.deepcopy(f); params,ret,body,r=f; al=nodes([body,r])
    L=leaves(params,[])
    for _ in range(300):
        n=R.choice(al); t=n[0]
        if t=="k": n[1]+=R.choice([1,-1,256]); return f
        if t=="a" and len(L)>1:
            o=[x for x in L if x[2]==n[2] and x[1]!=n[1]]
            if o: n[1]=R.choice(o)[1]; return f
        if t=="b": o=n[1]; n[1]=R.choice(BIN)
        if t=="b" and n[1]!=o: return f
        if t=="c": o=n[1]; n[1]=R.choice(["int","short","signed char","unsigned char","unsigned","_Bool"])
        if t=="c" and n[1]!=o: return f
        if t=="t": n[4],n[5]=n[5],n[4]; return f
        if t=="n":
            o=[x for x,ty_ in params if x!=n[1] and dict(params).get(n[1])==ty_]
            if o: n[1]=R.choice(o); return f
        if t=="call" and len(n)>6 :
            ats=EXT[n[3]][1]; pairs=[(i,j) for i in range(len(ats)) for j in range(i) if ats[i]==ats[j]]
            if pairs: i,j=R.choice(pairs); n[4+i],n[4+j]=n[4+j],n[4+i]; return f
        if t=="vcall" and len(n)>4 and VP[n[2]][0]==VP[n[2]][1]: n[3],n[4]=n[4],n[3]; return f
        if t=="s" and len(n)>3 and n[2][1]==n[3][1]: n[2],n[3]=n[3],n[2]; return f
    return f
head="".join("%s { %s };\n"%(s," ".join("%s %s;"%x for x in fs)) for s,fs in ST.items())
decl="".join("extern %s e%d(%s);\n"%(rt,i,", ".join(ats)) for i,(rt,ats) in enumerate(EXT))+"extern long vx(int, ...);\n"
A=open(D+"/a.c","w"); B=open(D+"/b.c","w"); A.write(head+decl); B.write(head+decl); F=[]
for i in range(N):
    f=func(); F.append(f); A.write(text("f%d"%i,f)); B.write(text("f%d"%i,mutate(f) if i%8 else f))
H=open(D+"/h.c","w"); H.write(open(D+"/../harness.c").read()+head)
def log(t,x): return " ".join("note_%s(%s);"%("d" if ft in("double","float") else "l",y) for ft,y in ([(t,x)] if t in SC else [(ft,x+"."+f) for ft,f in ST[t]]))
def rnd(t): return ("(%s)val()"%t if t not in("double","float") else "(%s)(int)(rnd() & 0x3ffff)"%t) if t in SC else "(%s){ %s }"%(t,", ".join(rnd(ft) for ft,_ in ST[t]))
for pre in ("","m_"):
    for i,(rt,ats) in enumerate(EXT):
        H.write("%s %se%d(%s) { note_l(%d); %s mix(); %s r = %s; return r; }\n"%(rt,pre,i,", ".join("%s x%d"%(t,k) for k,t in enumerate(ats)),i," ".join(log(t,"x%d"%k) for k,t in enumerate(ats)),rt,rnd(rt)))
    H.write("long %svx(int n, ...) { va_list v; va_start(v, n); note_l(n); switch (n) {\n"%pre+"".join("case %d: %s break;\n"%(p," ".join("note_%s(va_arg(v, %s));"%("d" if t=="double" else "l",t) for t in VP[p])) for p in range(len(VP)))+"} va_end(v); mix(); return val(); }\n")
for i,(params,ret,body,r) in enumerate(F):
    sig=", ".join("%s %s"%(t,n) for n,t in params)
    H.write("%s f%d(%s); %s m_f%d(%s);\nstatic int t%d(int runs) { int ran = 0; for (int k = 0; k < runs; k++) { unsigned long s0 = start(k);\n"%(ret,i,sig,ret,i,sig,i)+"".join("  %s %s = %s;\n"%(t,n,rnd(t)) for n,t in params)+
    "  unsigned long s1 = rs; traced = 0; trap = 1; if (sigsetjmp(out, 1) == 0) { %s r = f%d(%s); %s trap = 0; } if (trap) continue; keep();\n"%(ret,i,", ".join(n for n,_ in params),log(ret,"r"))+
    "  rs = s1; traced = 0; trap = 1; if (sigsetjmp(out, 1) == 0) { %s r = m_f%d(%s); %s trap = 0; } ran++; (void)s0;\n  if (trap || differ()) { printf(\"%d %%d 1\\n\", ran); return 1; } }\n  printf(\"%d %%d 0\\n\", ran); return 0; }\n"%(ret,i,", ".join(n for n,_ in params),log(ret,"r"),i,i))
H.write("static int (*const T[])(int) = { "+", ".join("t%d"%i for i in range(N))+" };\nint main(int argc, char** argv) { catch(); for (int k = 2; k < argc; k++) T[atoi(argv[k])](atoi(argv[1])); return 0; }\n")
