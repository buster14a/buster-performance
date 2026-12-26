# Expected results by binary lifting: for each key, the map of 2^k turns is affine in the un-reduced
# state. No period is looked for. Checked against plain runs for small counts.
M=1<<64
def lift(step, key, keys, start, n, lin):
    # state s = tuple; for start key k, after t turns: s' = s + D[k], and total' = total + W[k] + t*lin(s)
    D={k:step(k) for k in keys}                    # k -> (delta tuple, W)
    s,total=start,0; t=1
    while n:
        if n&1:
            d,w=D[key(s)]
            total=(total+w+t*lin(s))%M; s=tuple((a+b)%M for a,b in zip(s,d))
        N={}
        for k in keys:
            d,w=D[k]; k2=key(tuple(a+b for a,b in zip(keys[k],d))); e,v=D[k2]
            N[k]=(tuple(a+b for a,b in zip(d,e)), w+v+t*lin(d))
        D=N; t*=2; n>>=1
    return s,total
rate=[3,8,2,5,6,9,0,7]
def relative(n,a,b):
    key=lambda s:(s[0]-s[1])%8
    keys={k:(k,0) for k in range(8)}
    def step(k):
        d=(rate[k],rate[k^1]+8); return d,d[0]-d[1]
    s,t=lift(step,key,keys,(a,b),n,lambda s:s[0]-s[1])
    return ((3*s[0])^(11*s[1])^t)%M
def rel0(n,a,b):
    w=0
    for _ in range(n):
        q=(a-b)%8; a=(a+rate[q])%M; b=(b+rate[q^1]+8)%M; w=(w+a-b)%M
    return ((3*a)^(11*b)^w)%M
def remainder(n,x,m):   # valid while x stays below 2^64
    keys={k:(k,) for k in range(m)}
    s,t=lift(lambda k:((rate[k],),rate[k]),lambda s:s[0]%m,keys,(x,),n,lambda s:s[0])
    assert x+9*n<M
    return s[0]^t
def rem0(n,x,m):
    y=0
    for _ in range(n): x+=rate[x%m]; y=(y+x)%M
    return x^y
def tiled(first,cnt,m):
    x,y=1,0
    keys={(k):(k,0) for k in range(m)}           # s = (i, x)
    s,t=lift(lambda k:((1,rate[k]),rate[k]),lambda s:s[0]%m,keys,(first,1),cnt,lambda s:s[1])
    return s[1]^t
def til0(first,cnt,m):
    x,y=1,0
    for i in range(first,first+cnt): x+=rate[i%m]; y=(y+x)%M
    return x^y
for n in (0,1,2,5,127,128,777,5000):
    for a,b in ((M-8,12),(5,0),(0,3)): assert relative(n,a,b)==rel0(n,a,b)
    for m in (1,3,5,6,7,8):
        for x in (0,1,11): assert remainder(n,x,m)==rem0(n,x,m)
        assert tiled(71,n,m)==til0(71,n,m)
P=(1<<60)+12345
print("relative %#x"%relative(P,M-8,12)); 
for m,x in ((7,11),(5,1),(6,1)): print("remainder",m,x,"%#x"%remainder(P,x,m))
print("tiled %#x"%tiled(71,P,7))
# orbits, to choose inputs with a real period
for m,x in ((7,11),(5,1),(6,1),(3,1),(5,0),(7,0)):
    seq=[];y=x
    for _ in range(24): seq.append(y%m); y+=rate[y%m]
    print(m,x,seq)
s=[];a,b=M-8,12
for _ in range(24): q=(a-b)%8; s.append(q); a+=rate[q]; b+=rate[q^1]+8
print(s)
