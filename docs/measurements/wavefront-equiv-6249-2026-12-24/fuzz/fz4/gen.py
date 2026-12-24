# random functions with more of C, and copies with one change: python3 gen.py SEED N DIR
import random,sys,copy
seed,N,D=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3]
R=random.Random(seed)
HELP=6
VARS=["a","b","c","d","x","y","z","w","s"]
SET=["x","y","z","w","s"]
UN=["-","~","!"]; BIN=["+","-","*","&","|","^"]; CMP=["<","<=",">",">=","==","!="]
IT=["long","unsigned long","int","unsigned"]; NT=["signed char","unsigned char","short","unsigned short","int","unsigned","_Bool"]
SF=["a","b","c","d"]; BF=["f1","f2","f3","f4"]
inhelp=[False]
def const():
    return R.choice([0,1,2,3,4,5,7,8,15,16,31,63,100,127,128,255,256,1000,65535,-1,-2,-8,-128,0x7fffffff,0x80000000,0xffffffff,0x100000000])
def var(): return ["v",R.choice(["a","c"] if inhelp[0] else VARS)]
def leaf():
    r=R.random()
    if inhelp[0]: return var() if r<0.7 else ["k",const()]
    if r<0.52: return var()
    if r<0.72: return ["k",const()]
    if r<0.86: return ["m",R.choice("pqr"),var() if R.random()<0.5 else ["k",R.randrange(4)]]
    if r<0.91: return ["sf",R.choice(SF)]
    if r<0.95: return ["bf",R.choice(BF)]
    if r<0.98: return ["g",R.choice(["gx","gy"])]
    return ["lit",var()]
def dexpr(d):
    k=R.random()
    if d<=0 or k<0.4: return ["di",expr(d-1)] if R.random()<0.75 else ["dk",R.choice([0.0,1.0,0.5,-2.0,3.25,1e9,-0.1])]
    if k<0.8: return ["db",R.choice(["+","-","*"]),dexpr(d-1),dexpr(d-1)]
    if k<0.9: return ["df",dexpr(d-1)]
    return ["dt",cond(d-1),dexpr(d-1),dexpr(d-1)]
def expr(d):
    k=R.random()
    if d<=0 or k<0.17: return leaf()
    if k<0.50: return ["b",R.choice(BIN+["+","-"]),expr(d-1),expr(d-1)]
    if k<0.60: return ["s",R.choice(["<<",">>",">>>"]),expr(d-1),R.choice([["k",R.randrange(64)],var()])]
    if k<0.67: return ["q",R.choice(["/","%"]),R.choice(IT),expr(d-1),["k",R.choice([1,2,3,5,7,8,10,16,100,-3,-1000])] if R.random()<0.7 else expr(d-1)]
    if k<0.73: return ["u",R.choice(UN),expr(d-1)]
    if k<0.81: return ["c",R.choice(NT),expr(d-1)]
    if k<0.86: return ["t",cond(d-1),expr(d-1),expr(d-1)]
    if k<0.89: return ["dl",dexpr(d-1)]
    if k<0.91: return ["hi",expr(d-1),expr(d-1)]
    if inhelp[0]: return leaf()
    if k<0.95: return ["h",R.randrange(HELP),expr(d-1),expr(d-1)]
    if k<0.97: return ["fp",cond(d-1),expr(d-1),expr(d-1)]
    return ["f",expr(d-1)]
def cond(d):
    k=R.random()
    if k<0.12 and d>0: return [R.choice(["and","or"]),cond(d-1),cond(d-1)]
    if k<0.22: return ["dr",R.choice(CMP),dexpr(d),dexpr(d)]
    return ["r",R.choice(CMP),R.choice(IT),expr(d),expr(d)]
NEW=[0]
def fresh(): NEW[0]+=1; return NEW[0]
def more(d,loop):
    k=R.random(); u=fresh()
    if k<0.22: return ["al",u,R.choice([32,64,128,256]),expr(1),expr(1),R.randrange(3),R.choice(["x","y","z"]),R.random()<0.3]
    if k<0.38: return ["ls",u,R.choice("pq"),R.choice("pq"),R.choice(SF),expr(2),R.random()<0.5]
    if k<0.50: return ["un",u,expr(2),R.choice([4,2,1]),R.randrange(2),expr(1),R.choice(["x","y"])]
    if k<0.62: return ["tab",u,R.choice(["int","long","signed char","unsigned short"]),[R.randrange(-300,300) for _ in range(R.choice([4,8]))],expr(1),R.choice(["x","y","z"])]
    if k<0.72: return ["mm",R.choice(["memmove","memset"]),R.choice([1,2,4,7,8,12,16,24,31,32]),R.randrange(3),expr(1)]
    if k<0.82: return ["at",R.choice(["add","sub","and","or","xor"]),R.choice(["fetch","xchg","cas"]),R.choice(["p[1]","q[3]","gx","gy"]),expr(1),R.choice(["x","y"]),R.choice([0,2,3,5])]
    if k<0.92 and d>0: return ["do",u,block(d-1,2,True),R.choice([["k",R.randrange(1,4)],["v","c"]])]
    return ["ptr",u,R.choice(["p","q","r"]),expr(1),R.choice(BIN),expr(1),R.choice(["x","y"])]
def stmt(d,loop=False):
    k=R.random()
    if k<0.35: return more(d,loop)
    k=R.random()
    if k<0.26: return ["=",R.choice(SET),expr(3)]
    if k<0.34: return ["op",R.choice(SET),R.choice(BIN),expr(2)]
    if k<0.38: return ["inc",R.choice(SET+["p[1]","q[2]","r[3]","gx"]),R.choice(["++","--"])]
    if k<0.52: return ["M",R.choice("pqr"),var() if R.random()<0.5 else ["k",R.randrange(4)],expr(3)]
    if k<0.57: return ["SF",R.choice(SF),expr(2)]
    if k<0.62: return ["BF",R.choice(BF),expr(2)]
    if k<0.65: return ["G",R.choice(["gx","gy"]),expr(2)]
    if k<0.67: return ["SC",R.randrange(2),R.randrange(2)]
    if k<0.79 and d>0: return ["if",cond(2),block(d-1,2,loop),block(d-1,2,loop) if R.random()<0.5 else None]
    if k<0.84 and d>0: return ["for",R.choice([["k",R.randrange(1,4)],["v","c"],["v","d"]]),block(d-1,3,True)]
    if k<0.88 and d>0: return ["sw",expr(1),[block(d-1,2,loop) for _ in range(R.randrange(2,5))],[R.random()<0.7 for _ in range(5)],R.random()<0.7]
    if k<0.91: return ["st",R.randrange(1000),R.choice(["int","long","unsigned char"]),R.randrange(100),R.choice(BIN),expr(1),R.choice(["x","y"])]
    if k<0.94: return ["arr",R.randrange(1000),expr(1),expr(1),R.randrange(3),R.choice(["x","y","z"])]
    if k<0.96 and loop: return ["brk",cond(1),R.choice(["break","continue"])]
    if k<0.98: return ["x",expr(2)]
    return ["=",R.choice(["x","y"]),["f",expr(2)]]
def block(d,n,loop=False): return ["{"]+[stmt(d,loop) for _ in range(R.randrange(1,n+1))]
def DE(e):
    t=e[0]
    if t=="di": return "(double)(int)(%s)"%E(e[1])
    if t=="dk": return "(%r)"%e[1]
    if t=="db": return "((%s) %s (%s))"%(DE(e[2]),e[1],DE(e[3]))
    if t=="df": return "(double)(float)(%s)"%DE(e[1])
    if t=="dt": return "(%s ? %s : %s)"%(E(e[1]),DE(e[2]),DE(e[3]))
def E(e):
    t=e[0]
    if t=="v": return {"a":"a","b":"b"}.get(e[1],"(long)"+e[1])
    if t=="k": return "%dL"%e[1]
    if t=="m":
        i=E(e[2]); return {"p":"p[%s & 3]","q":"(long)q[%s & 7]","r":"(long)r[%s & 15]"}[e[1]]%i
    if t=="sf": return "(long)((struct S*)p)->%s"%e[1]
    if t=="bf": return "(long)((struct B*)q)->%s"%e[1]
    if t=="g": return "(long)%s"%e[1]
    if t=="lit": return "(long)\"Hello, world\"[%s & 7]"%E(e[1])
    if t=="b": return "(long)((unsigned long)(%s) %s (unsigned long)(%s))"%(E(e[2]),e[1],E(e[3]))
    if t=="s":
        x,c=E(e[2]),"((%s) & 63)"%E(e[3])
        return {"<<":"(long)((unsigned long)(%s) << %s)",">>":"((long)(%s) >> %s)",">>>":"(long)((unsigned long)(%s) >> %s)"}[e[1]]%(x,c)
    if t=="q": return "(long)((%s)(%s) %s (%s)(%s))"%(e[2],E(e[3]),e[1],e[2],E(e[4]))
    if t=="u": return "(long)(%s(%s))"%({"-":"0ul - (unsigned long)","~":"~","!":"!"}[e[1]],E(e[2]))
    if t=="c": return "(long)(%s)(%s)"%(e[1],E(e[2]))
    if t=="t": return "(%s ? %s : %s)"%(E(e[1]),E(e[2]),E(e[3]))
    if t=="dl": return "(long)(%s)"%DE(e[1])
    if t=="hi": return "(long)(((__int128)(%s) * (%s)) >> 64)"%(E(e[1]),E(e[2]))
    if t=="h": return "h%d(%s, (int)(%s))"%(e[1],E(e[2]),E(e[3]))
    if t=="fp": return "(%s ? h0 : h1)(%s, (int)(%s))"%(E(e[1]),E(e[2]),E(e[3]))
    if t=="f": return "ext(%s)"%E(e[1])
    if t=="r": return "((%s)(%s) %s (%s)(%s))"%(e[2],E(e[3]),e[1],e[2],E(e[4]))
    if t=="dr": return "(%s %s %s)"%(DE(e[2]),e[1],DE(e[3]))
    if t=="and": return "(%s && %s)"%(E(e[1]),E(e[2]))
    if t=="or": return "(%s || %s)"%(E(e[1]),E(e[2]))
def Sx(s,ind,lv):
    p="  "*ind; t=s[0]
    if t=="{": return "".join(Sx(x,ind,lv) for x in s[1:])
    if t=="=": return p+"%s = %s;\n"%(s[1],E(s[2]))
    if t=="op": return p+"%s = (long)((unsigned long)%s %s (unsigned long)(%s));\n"%(s[1],s[1],s[2],E(s[3])) if s[2]=="*" else p+"%s %s= (unsigned long)(%s);\n"%(s[1],s[2],E(s[3]))
    if t=="inc": return p+"%s%s;\n"%(s[1],s[2])
    if t=="M": return p+{"p":"p[%s & 3] = %s;\n","q":"q[%s & 7] = (int)%s;\n","r":"r[%s & 15] = (unsigned char)%s;\n"}[s[1]]%(E(s[2]),E(s[3]))
    if t=="SF": return p+"((struct S*)p)->%s = %s;\n"%(s[1],E(s[2]))
    if t=="BF": return p+"((struct B*)q)->%s = %s;\n"%(s[1],E(s[2]))
    if t=="G": return p+"%s = %s;\n"%(s[1],E(s[2]))
    if t=="SC": return p+"((struct S*)p)[%d] = ((struct S*)q)[%d];\n"%(s[1],s[2])
    if t=="if": return p+"if (%s) {\n"%E(s[1])+Sx(s[2],ind+1,lv)+p+"}\n"+(p+"else {\n"+Sx(s[3],ind+1,lv)+p+"}\n" if s[3] else "")
    if t=="for": i="i%d"%lv; return p+"for (int %s = 0; %s < (int)(%s & 3); %s += 1) {\n"%(i,i,E(s[1]),i)+Sx(s[2],ind+1,lv+1)+p+"}\n"
    if t=="sw":
        out=p+"switch (%s & 7) {\n"%E(s[1])
        for n,b in enumerate(s[2]):
            out+=p+("default:\n" if s[4] and n==len(s[2])-1 else "case %d:\n"%(n*2 if n<3 else 7))+Sx(b,ind+1,lv)+(p+"  goto end%d_%d;\n"%(id(s)%99991,lv) if s[3][n] else "")
        return out+p+"}\n"+p+"end%d_%d:;\n"%(id(s)%99991,lv)
    if t=="st": return p+"{ static %s n%d = %d; n%d = (%s)((unsigned long)n%d %s (unsigned long)(%s)); %s ^= n%d; }\n"%(s[2],s[1],s[3],s[1],s[2],s[1],s[4],E(s[5]),s[6],s[1])
    if t=="arr": return p+"{ long v%d[3] = { %s, %s, 5 }; extp(v%d); %s = v%d[%d]; }\n"%(s[1],E(s[2]),E(s[3]),s[1],s[5],s[1],s[4])
    if t=="brk": return p+"if (%s) %s;\n"%(E(s[1]),s[2])
    if t=="x": return p+"(void)ext(%s);\n"%E(s[1])
    if t=="al": return p+"{ %s_Alignas(%d) long v%d[4] = { %s, %s, 5 }; ext%d(v%d); %s = v%d[%d]%s; }\n"%("long k%d = b; "%s[1] if s[7] else "",s[2],s[1],E(s[3]),E(s[4]),s[2],s[1],s[6],s[1],s[5]," ^ k%d"%s[1] if s[7] else "")
    if t=="ls": return p+"{ struct S t%d = *(struct S*)%s; t%d.%s = %s; %s*(struct S*)%s = t%d; }\n"%(s[1],s[2],s[1],s[4],E(s[5]),"extp((long*)&t%d); "%s[1] if s[6] and 0 else "",s[3],s[1])
    if t=="un": return p+"{ union { long l; int i[2]; short h[4]; unsigned char c[8]; } u%d; u%d.l = %s; u%d.%s[%s & %d] = %s; %s = u%d.l; }\n"%(s[1],s[1],E(s[2]),s[1],{4:"i",2:"h",1:"c"}[s[3]],"b" if s[4] else "3",8//s[3]-1,E(s[5]),s[6],s[1])
    if t=="tab": return p+"{ static const %s t%d[%d] = { %s }; %s += t%d[%s & %d]; }\n"%(s[2],s[1],len(s[3]),", ".join("(%s)%d"%(s[2],v) for v in s[3]),s[5],s[1],E(s[4]),len(s[3])-1) if s[5]!="z" else p+"{ static const %s t%d[%d] = { %s }; z ^= t%d[%s & %d]; }\n"%(s[2],s[1],len(s[3]),", ".join("(%s)%d"%(s[2],v) for v in s[3]),s[1],E(s[4]),len(s[3])-1)
    if t=="mm": return p+("memmove(p, (char*)q + %d, %d);\n"%(s[3]*8,s[2]) if s[1]=="memmove" else "memset((char*)p + %d, (int)(%s), %d);\n"%(s[3]*8,E(s[4]),s[2]))
    if t=="at":
        if s[2]=="fetch": return p+"%s = __atomic_fetch_%s(&%s, %s, %d);\n"%(s[5],s[1],s[3],E(s[4]),s[6] if s[6]!=2 else 5)
        if s[2]=="op": return p+"%s = __atomic_%s_fetch(&%s, %s, 5);\n"%(s[5],s[1],s[3],E(s[4]))
        if s[2]=="sync": return p+"%s = __sync_fetch_and_%s(&%s, %s);\n"%(s[5],s[1],s[3],E(s[4]))
        if s[2]=="xchg": return p+"%s = __atomic_exchange_n(&%s, %s, 5);\n"%(s[5],s[3],E(s[4]))
        return p+"{ %s old = 0; %s = __atomic_compare_exchange_n(&%s, &old, %s, 0, 5, 5) ? 1 : old; }\n"%("long" if s[3] in("p[1]","gx") else "int",s[5],s[3],E(s[4]))
    if t=="do": return p+"{ int j%d = 0; do {\n"%s[1]+Sx(s[2],ind+1,lv)+p+"} while (++j%d < (int)(%s & 3)); }\n"%(s[1],E(s[3]))
    if t=="ptr": return p+"{ %s* w%d = %s + (%s & 3); *w%d %s= (int)(%s); %s = w%d - %s; }\n"%({"p":"long","q":"int","r":"unsigned char"}[s[2]],s[1],s[2],E(s[3]),s[1],s[4],E(s[5]),s[6],s[1],s[2])
CT=["int","short","signed char","_Bool","unsigned char"]; RT=["long","int","short","_Bool","unsigned char","long"]
def fn(name,body,ret,ct,rt):
    b=Sx(body,1,0)
    import re
    ids={}
    b=re.sub(r"end(\d+)_(\d+)",lambda m:"end%d"%ids.setdefault(m.group(0),len(ids)),b)
    return "%s %s(long a, long b, %s c, unsigned d, long* p, int* q, unsigned char* r)\n{\n  long x = a, y = b; int z = c; short w = (short)d; signed char s = (signed char)a;\n%s  return %s;\n}\n"%(rt,name,ct,b,E(ret))
def nodes(t,acc):
    st=[t]
    while st:
        n=st.pop()
        if isinstance(n,list):
            if n and isinstance(n[0],str): acc.append(n)
            st+=[c for c in n if isinstance(c,list)]
    return acc
def other(o,l):
    n=R.choice(l); return n if n!=o else None
def mutate(body,ret):
    b,r=copy.deepcopy(body),copy.deepcopy(ret); al=nodes(["{",b,r],[])[1:]
    for _ in range(300):
        n=R.choice(al); t=n[0]; k=R.random(); new=None; i=None
        if t=="k": n[1]+=R.choice([1,-1,256,-256,1<<32]); return b,r
        if t=="dk": n[1]+=R.choice([1.0,0.5,-1.0]); return b,r
        if t=="v": i,new=1,other(n[1],VARS)
        if t in("b","db") and k<0.2: n[2],n[3]=n[3],n[2]; return b,r
        if t=="b": i,new=1,other(n[1],BIN)
        if t=="db": i,new=1,other(n[1],["+","-","*"])
        if t=="s": i,new=1,other(n[1],["<<",">>",">>>"])
        if t=="q": i,new=(1,other(n[1],["/","%"])) if k<0.4 else (2,other(n[2],IT))
        if t=="c": i,new=1,other(n[1],NT)
        if t=="r": i,new=(1,other(n[1],CMP)) if k<0.5 else (2,other(n[2],IT))
        if t=="dr": i,new=1,other(n[1],CMP)
        if t in("and","or"):
            if k<0.4: n[1],n[2]=n[2],n[1]
            else: n[0]="or" if t=="and" else "and"
            return b,r
        if t in("m","M"): i,new=1,other(n[1],"pqr")
        if t in("sf","SF"): i,new=1,other(n[1],SF)
        if t in("bf","BF"): i,new=1,other(n[1],BF)
        if t in("g","G"): i,new=1,other(n[1],["gx","gy"])
        if t=="u": i,new=1,other(n[1],UN)
        if t in("t","dt"): n[2],n[3]=n[3],n[2]; return b,r
        if t in("h","hi","fp"):
            if t=="h" and k<0.5: i,new=1,other(n[1],list(range(HELP)))
            elif t=="h": n[2],n[3]=n[3],n[2]; return b,r
        if t=="op": i,new=(2,other(n[2],BIN)) if k<0.6 else (1,other(n[1],SET))
        if t=="=": i,new=1,other(n[1],SET)
        if t=="inc": i,new=2,other(n[2],["++","--"])
        if t=="SC": i,new=R.choice([1,2]),R.randrange(2); new=new if new!=n[i] else None
        if t=="df": n[:]=copy.deepcopy(n[1]); return b,r
        if t=="sw" and k<0.5: j=R.randrange(len(n[2])); n[3][j]=not n[3][j]; return b,r
        if t=="sw": j=R.randrange(len(n[2])-1); n[2][j],n[2][j+1]=n[2][j+1],n[2][j]; return b,r
        if t=="st": i,new=(3,n[3]+1) if k<0.4 else (4,other(n[4],BIN)) if k<0.8 else (2,other(n[2],["int","long","unsigned char"]))
        if t=="arr": i,new=4,other(n[4],[0,1,2])
        if t=="brk": i,new=2,other(n[2],["break","continue"])
        if t=="al": i,new=(2,other(n[2],[32,64,128,256])) if k<0 else (5,other(n[5],[0,1,2]))
        if t=="ls": i,new=(4,other(n[4],SF)) if k<0.5 else (2,other(n[2],"pq"))
        if t=="un": i,new=(3,other(n[3],[4,2,1])) if k<0.6 else (4,1-n[4])
        if t=="tab":
            if k<0.5: j=R.randrange(len(n[3])); n[3][j]+=R.choice([1,-1]); return b,r
            i,new=2,other(n[2],["int","long","signed char","unsigned short"])
        if t=="mm": i,new=(2,other(n[2],[1,2,4,7,8,12,16,24,31,32])) if k<0.6 else (3,other(n[3],[0,1,2]))
        if t=="at": i,new=(1,other(n[1],["add","sub","and","or","xor"])) if k<0.4 else (2,other(n[2],["fetch","xchg","cas"])) if k<0.7 else (3,other(n[3],["p[1]","q[3]","gx","gy"]))
        if t=="ptr": i,new=(2,other(n[2],"pqr")) if k<0.4 else (4,other(n[4],BIN))
        if new is not None and i is not None: n[i]=new; return b,r
        if t=="{" and len(n)>2 and k<0.5:
            i=R.randrange(1,len(n)-1); n[i],n[i+1]=n[i+1],n[i]; return b,r
        if t=="{" and len(n)>2: del n[R.randrange(1,len(n))]; return b,r
    return b,r
A=open(D+"/a.c","w"); B=open(D+"/b.c","w")
head="extern long ext(long); extern void* memmove(void*, const void*, unsigned long); extern void* memset(void*, int, unsigned long); extern void extp(long*); extern void ext32(long*); extern void ext64(long*); extern void ext128(long*); extern void ext256(long*); extern long gx; extern int gy;\nstruct S { long a; int b; short c; signed char d; }; struct B { unsigned f1 : 5; int f2 : 9; unsigned f3 : 13; unsigned long f4 : 33; };\n"
inhelp[0]=True
for i in range(HELP):
    b=expr(3); head+="static long h%d(long a, int c) { return %s; }\n"%(i,E(b))
inhelp[0]=False
for f in (A,B): f.write(head)
cts,rts,stat,copies=[],[],[],[]
for i in range(N):
    body,ret=["{"]+[stmt(2) for _ in range(R.randrange(1,5))],expr(2); ct,rt=R.choice(CT),R.choice(RT)
    A.write(fn("f%d"%i,body,ret,ct,rt)); cts.append(ct); rts.append(rt)
    stat.append(1 if any(n[0]=="st" for n in nodes(body,[])) else 0); copies.append(1 if any(n[0] in ("SC","ls") for n in nodes(body,[])) else 0)
    if i%8: body,ret=mutate(body,ret)
    text=fn("f%d"%i,body,ret,ct,rt)
    if i%8 and R.random()<0.3:
        import re
        text=re.sub(r"_Alignas\((\d+)\)",lambda m:R.choice(["","_Alignas(16)",m.group(0),"_Alignas(32)"]),text)
    B.write(text)
sizes={"long":8,"int":4,"short":2,"_Bool":1,"unsigned char":1}
H=open(D+"/h.c","w")
H.write('#define N %d\n'%N+"typedef long F(long, long, int, unsigned, long*, int*, unsigned char*);\n"+"".join("F f%d, m_f%d;\n"%(i,i) for i in range(N))+"static F* const A[N] = {"+",".join("f%d"%i for i in range(N))+"};\nstatic F* const B[N] = {"+",".join("m_f%d"%i for i in range(N))+"};\nstatic const int size[N] = {"+",".join(str(sizes[x]) for x in rts)+"};\nstatic const int truth[N] = {"+",".join(str(int(x=="_Bool")) for x in cts)+"};\nstatic const int copies[N] = {"+",".join(map(str,copies))+"};\nstatic const int stat[N] = {"+",".join(map(str,stat))+"};\n"+open(D+"/../harness.c").read())
