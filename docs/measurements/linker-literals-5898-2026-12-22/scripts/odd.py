# Which references through string sections' symbols, and which symbols in them, a map can't say.
import struct,sys,collections
def run(p):
    d=open(p,'rb').read()
    if d[:4]!=b'\x7fELF': return
    so,=struct.unpack_from('<Q',d,40); n,sx=struct.unpack_from('<HH',d,60)
    S=[struct.unpack_from('<IIQQQQIIQQ',d,so+64*i) for i in range(n)]
    st=S[sx][4]; name=lambda o,t: d[t+o:d.index(b'\0',t+o)].decode(errors='replace')
    strs={i:s for i,s in enumerate(S) if s[2]&0x30==0x30 and s[2]&2 and s[9]==1 and s[5]}
    for i,s in enumerate(S):
        if s[1]!=2: continue
        so2=S[s[6]][4]; syms=[struct.unpack_from('<IBBHQQ',d,s[4]+24*k) for k in range(s[5]//24)]
        for k,y in enumerate(syms):
            if y[3] in strs and y[1]&15!=3:
                sec=strs[y[3]]; b=d[sec[4]:sec[4]+sec[5]]
                if y[4]>=len(b) or (y[5]>1 and 0 in b[y[4]:y[4]+y[5]-1]): C['symbol']+=1; ex.setdefault('symbol',(p[-50:],name(y[0],so2),y[4],y[5],len(b)))
                else: C['symbol ok']+=1
        for r in S:
            if r[1]!=4 or r[6]!=i or not S[r[7]][2]&2: continue
            for o in range(r[4],r[4]+r[5],24):
                off,info,add=struct.unpack_from('<QQq',d,o); y=syms[info>>32]
                if y[3] in strs and y[1]&15==3:
                    sec=strs[y[3]]; b=d[sec[4]:sec[4]+sec[5]]
                    if 0<=add<len(b) and (add==0 or b[add-1]==0): C['ref start']+=1
                    elif 0<=add<len(b) and not(len(b)-add>4 and b[add+3]==0): C['ref inside']+=1
                    else: C['ref odd type %d'%(info&0xffffffff)]+=1; ex.setdefault('ref odd',(p[-60:],name(S[r[7]][0],st),off,add,b[max(0,add-12):add+8],name(sec[0],st)))
C=collections.Counter(); ex={}
for p in sys.argv[1:]: run(p)
print(dict(C)); [print(k,v) for k,v in ex.items()]
