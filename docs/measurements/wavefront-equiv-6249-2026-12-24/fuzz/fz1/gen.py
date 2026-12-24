# random functions, and copies with one change: python3 gen.py SEED N DIR
import random,sys
seed,N,D=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3]
R=random.Random(seed)
VARS=["a","b","c","d","x","y","z","w","s"]   # long a,b; int c; unsigned d; locals long x,y; int z; short w; signed char s
UN=["-","~","!"]
def const():
    return R.choice([0,1,2,3,4,5,7,8,15,16,31,63,100,127,128,255,256,1000,65535,-1,-2,-8,-128,0x7fffffff,0x80000000,0xffffffff,0x100000000])
def expr(d):
    k=R.random()
    if d<=0 or k<0.18:
        r=R.random()
        if r<0.62: return ["v",R.choice(VARS)]
        if r<0.85: return ["k",const()]
        return ["m",R.choice("pqr"),["v",R.choice("abcdxyz")] if R.random()<0.5 else ["k",R.randrange(4)]]
    if k<0.60: return ["b",R.choice(["+","-","*","&","|","^","+","-"]),expr(d-1),expr(d-1)]
    if k<0.70: return ["s",R.choice(["<<",">>",">>>"]),expr(d-1),R.choice([["k",R.randrange(64)],["v",R.choice("abcd")]])]
    if k<0.76: return ["q",R.choice(["/","%"]),R.choice(["long","unsigned long","int","unsigned"]),expr(d-1),["k",R.choice([1,2,3,5,7,8,10,16,100,-3,-1000])]]
    if k<0.84: return ["u",R.choice(UN),expr(d-1)]
    if k<0.92: return ["c",R.choice(["signed char","unsigned char","short","unsigned short","int","unsigned"]),expr(d-1)]
    if k<0.97: return ["t",cond(d-1),expr(d-1),expr(d-1)]
    return ["f",expr(d-1)]
def cond(d): return ["r",R.choice(["<","<=",">",">=","==","!="]),R.choice(["long","unsigned long","int","unsigned"]),expr(d),expr(d)]
def stmt(d):
    k=R.random()
    if k<0.42: return ["=",R.choice(["x","y","z","w","s"]),expr(3)]
    if k<0.68: return ["M",R.choice("pqr"),["v",R.choice("abcdxyz")] if R.random()<0.5 else ["k",R.randrange(4)],expr(3)]
    if k<0.86 and d>0: return ["if",cond(2),block(d-1,2),block(d-1,2) if R.random()<0.5 else None]
    if k<0.92 and d>0: return ["for",R.choice([["k",R.randrange(1,4)],["v","c"],["v","d"]]),block(d-1,2)]
    if k<0.96: return ["x",expr(2)]
    return ["=",R.choice(["x","y"]),["f",expr(2)]]
def block(d,n): return ["{"]+[stmt(d) for _ in range(R.randrange(1,n+1))]
def E(e):
    t=e[0]
    if t=="v": return {"a":"a","b":"b"}.get(e[1],"(long)"+e[1])
    if t=="k": return "%dL"%e[1]
    if t=="m":
        i=E(e[2]); return {"p":"p[%s & 3]","q":"(long)q[%s & 7]","r":"(long)r[%s & 15]"}[e[1]]%i
    if t=="b": return "(long)((unsigned long)(%s) %s (unsigned long)(%s))"%(E(e[2]),e[1],E(e[3]))
    if t=="s":
        x,c=E(e[2]),"((%s) & 63)"%E(e[3])
        return {"<<":"(long)((unsigned long)(%s) << %s)",">>":"((long)(%s) >> %s)",">>>":"(long)((unsigned long)(%s) >> %s)"}[e[1]]%(x,c)
    if t=="q": return "(long)((%s)(%s) %s (%s)(%s))"%(e[2],E(e[3]),e[1],e[2],E(e[4]))
    if t=="u": return "(long)(%s(%s))"%({"-":"0ul - (unsigned long)","~":"~","!":"!"}[e[1]],E(e[2]))
    if t=="c": return "(long)(%s)(%s)"%(e[1],E(e[2]))
    if t=="t": return "(%s ? %s : %s)"%(E(e[1]),E(e[2]),E(e[3]))
    if t=="f": return "ext(%s)"%E(e[1])
    if t=="r": return "((%s)(%s) %s (%s)(%s))"%(e[2],E(e[3]),e[1],e[2],E(e[4]))
def Sx(s,ind,lv):
    p="  "*ind; t=s[0]
    if t=="{": return "".join(Sx(x,ind,lv) for x in s[1:])
    if t=="=": return p+"%s = %s;\n"%(s[1],E(s[2]))
    if t=="M": return p+{"p":"p[%s & 3] = %s;\n","q":"q[%s & 7] = (int)%s;\n","r":"r[%s & 15] = (unsigned char)%s;\n"}[s[1]]%(E(s[2]),E(s[3]))
    if t=="if": return p+"if (%s) {\n"%E(s[1])+Sx(s[2],ind+1,lv)+p+"}\n"+(p+"else {\n"+Sx(s[3],ind+1,lv)+p+"}\n" if s[3] else "")
    if t=="for": i="i%d"%lv; return p+"for (int %s = 0; %s < (int)(%s & 3); %s += 1) {\n"%(i,i,E(s[1]),i)+Sx(s[2],ind+1,lv+1)+p+"}\n"
    if t=="x": return p+"(void)ext(%s);\n"%E(s[1])
def fn(name,body,ret): return "long %s(long a, long b, int c, unsigned d, long* p, int* q, unsigned char* r)\n{\n  long x = a, y = b; int z = c; short w = (short)d; signed char s = (signed char)a;\n%s  return %s;\n}\n"%(name,Sx(body,1,0),E(ret))
def nodes(t,acc):
    st=[t]
    while st:
        n=st.pop()
        if isinstance(n,list):
            acc.append(n); st+= [c for c in n if isinstance(c,list)]
    return acc
import copy
def mutate(body,ret):
    b,r=copy.deepcopy(body),copy.deepcopy(ret); al=nodes(["{",b,r],[])[1:]
    for _ in range(200):
        n=R.choice(al); t=n[0]; k=R.random()
        if t=="k": n[1]+=R.choice([1,-1,256,-256,1<<32]); return b,r
        if t=="v": o=n[1]; n[1]=R.choice(VARS); 
        if t=="v" and n[1]!=o: return b,r
        if t=="b": o=n[1]; n[1]=R.choice(["+","-","*","&","|","^"])
        if t=="b" and k<0.2: n[2],n[3]=n[3],n[2]; return b,r
        if t=="b" and n[1]!=o: return b,r
        if t=="s": o=n[1]; n[1]=R.choice(["<<",">>",">>>"])
        if t=="s" and n[1]!=o: return b,r
        if t in("q","c") : 
            i=2 if t=="q" else 1; o=n[i]; n[i]=R.choice(["long","unsigned long","int","unsigned"] if t=="q" else ["signed char","unsigned char","short","unsigned short","int","unsigned"])
            if n[i]!=o: return b,r
        if t=="r":
            if k<0.5: o=n[1]; n[1]=R.choice(["<","<=",">",">=","==","!="])
            else: o=None
            if o is not None and n[1]!=o: return b,r
            if o is None:
                o=n[2]; n[2]=R.choice(["long","unsigned long","int","unsigned"])
                if n[2]!=o: return b,r
        if t=="m": o=n[1]; n[1]=R.choice("pqr")
        if t=="m" and n[1]!=o: return b,r
        if t=="{" and len(n)>2 and k<0.5:
            i=R.randrange(1,len(n)-1); n[i],n[i+1]=n[i+1],n[i]; return b,r
        if t=="{" and len(n)>2: del n[R.randrange(1,len(n))]; return b,r
        if t=="t": n[2],n[3]=n[3],n[2]; return b,r
        if t=="u": o=n[1]; n[1]=R.choice(UN)
        if t=="u" and n[1]!=o: return b,r
    return b,r
A=open(D+"/a.c","w"); B=open(D+"/b.c","w")
for f in (A,B): f.write("extern long ext(long);\n")
for i in range(N):
    body,ret=["{"]+[stmt(2) for _ in range(R.randrange(1,5))],expr(2)
    A.write(fn("f%d"%i,body,ret))
    if i%8: body,ret=mutate(body,ret)
    B.write(fn("f%d"%i,body,ret))
H=open(D+"/h.c","w")
H.write('#define N %d\n'%N+"typedef long F(long, long, int, unsigned, long*, int*, unsigned char*);\n"+"".join("F f%d, m_f%d;\n"%(i,i) for i in range(N))+"static F* const A[N] = {"+",".join("f%d"%i for i in range(N))+"};\nstatic F* const B[N] = {"+",".join("m_f%d"%i for i in range(N))+"};\n"+open(D+"/../harness.c").read())
