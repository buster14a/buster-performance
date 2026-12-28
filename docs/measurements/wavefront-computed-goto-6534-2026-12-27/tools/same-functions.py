import struct,sys
from collections import defaultdict
def elf(p):
    b=open(p,'rb').read(); so=struct.unpack_from('<Q',b,40)[0]; n,si=struct.unpack_from('<HH',b,60)
    S=[struct.unpack_from('<IIQQQQIIQQ',b,so+64*i) for i in range(n)]
    syms=[];rel=defaultdict(list)
    for i,s in enumerate(S):
        if s[1]==2:
            st=S[s[6]][4]
            for j in range(s[5]//24):
                nm,info,oth,shn,val,sz=struct.unpack_from('<IBBHQQ',b,s[4]+24*j)
                e=b.index(b'\0',st+nm); syms.append((b[st+nm:e].decode(),info&15,shn,val,sz))
        if s[1]==4:
            for j in range(s[5]//24):
                off,inf,add=struct.unpack_from('<QQq',b,s[4]+24*j); rel[s[7]].append((off,inf&0xffffffff))
    return b,S,syms,rel
o,x=sys.argv[1:3]
b,S,sy,rel=elf(o); xb,XS,xsy,_=elf(x)
X=defaultdict(list)
for n,t,sh,v,z in xsy:
    if t==2 and 0<sh<0xff00: X[n].append(xb[XS[sh][4]+v-XS[sh][3]:][:z])
same=diff=miss=0;bad=[]
for n,t,sh,v,z in sy:
    if t!=2 or not 0<sh<0xff00: continue
    f=bytearray(b[S[sh][4]+v:][:z]); m=[]
    for off,ty in rel[sh]:
        if v<=off<v+z: m.append((off-v,8 if ty in(1,24) else 4))
    def mask(q):
        q=bytearray(q)
        for a,l in m: q[a:a+l]=b'\0'*l
        return q
    if n not in X: miss+=1;continue
    if any(len(c)==z and mask(c)==mask(f) for c in X[n]): same+=1
    else: diff+=1;bad.append((n,z,[len(c) for c in X[n]]))
print(o,x.split('/')[-1],'same',same,'diff',diff,'missing',miss,bad[:8])
