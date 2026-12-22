# Each 8-byte debug address (.debug_addr, .debug_info by lld's own offsets) of two links that points into .rodata: the same string?
import sys,struct
def load(p):
    d=open(p,'rb').read(); so,=struct.unpack_from('<Q',d,40); n,sx=struct.unpack_from('<HH',d,60)
    S=[struct.unpack_from('<IIQQQQIIQQ',d,so+64*i) for i in range(n)]; st=S[sx][4]
    return d,{d[st+s[0]:d.index(b'\0',st+s[0])].decode():s for s in S}
(a,A),(b,B)=load(sys.argv[1]),load(sys.argv[2])
def text(d,S,v):
    for n in ('.rodata',):
        s=S[n]
        if s[3]<=v<s[3]+s[5]: o=s[4]+v-s[3]; return d[o:d.index(b'\0',o)]
    return None
for sec in ('.debug_addr','.debug_info'):
    if sec not in A: continue
    x,y=A[sec],B[sec]; assert x[5]==y[5],sec
    p,q=a[x[4]:x[4]+x[5]],b[y[4]:y[4]+y[5]]; step=8 if sec=='.debug_addr' else 1; n=bad=moved=0
    if step==1:
        # only where the bytes differ: a field that a merge moved
        i=0
        while i+8<=len(p):
            if p[i:i+64]==q[i:i+64]: i+=64; continue
            while i+8<=len(p) and p[i]==q[i]: i+=1
            ok=False
            for k in range(0,8):
                j=i-k
                if j<0: break
                u,=struct.unpack_from('<Q',p,j); v,=struct.unpack_from('<Q',q,j); t=text(a,A,u); w=text(b,B,v)
                if t is not None and t==w: ok=True; break
            n+=1; bad+=not ok; i=(j if ok else i)+8
    else:
        for i in range(0,len(p)-7,8):
            u,=struct.unpack_from('<Q',p,i); v,=struct.unpack_from('<Q',q,i); t=text(a,A,u)
            if t is not None: n+=1; moved+=u!=v; bad+=t!=text(b,B,v)
    print(sec,'literal addresses',n,'moved',moved,'different strings',bad)
