# refs.py DEFAULT MERGED (each OUTPUT with OUTPUT.map) OBJECT...: every loaded reference of the objects to a section that is
# SHF_MERGE, in both position-dependent outputs, by the places that -Map gives their sections: what the field's address
# reaches must be the same bytes, a constant's from there to its end, and a string's to its own.
import struct,sys,os,collections
def members(f):
    d=open(f,'rb').read()
    if d[:8]==b'!<arch>\n':
        at,names=8,b''
        while at+60<=len(d):
            n=d[at:at+16].decode().rstrip(); size=int(d[at+48:at+58]); b=d[at+60:at+60+size]
            if n=='//': names=b
            elif n not in('/','/SYM64/'):
                if n[0]=='/' : k=int(n[1:]); n=names[k:names.index(b'\n',k)].decode()
                if b[:4]==b'\x7fELF': yield f+'('+n.rstrip('/')+')',b
            at+=60+size+(size&1)
    else: yield f,d
def image(p):
    d=open(p,'rb').read(); ph,=struct.unpack_from('<Q',d,32); n,=struct.unpack_from('<H',d,56)
    L=[struct.unpack_from('<IIQQQQQQ',d,ph+56*i) for i in range(n)]; L=[(s[3],s[3]+s[5],s[2]) for s in L if s[0]==1]
    def read(a,n):
        for lo,hi,o in L:
            if lo<=a<hi: return d[a-lo+o:min(a+n,hi)-lo+o]
        return None
    M=collections.defaultdict(list)
    for l in open(p+'.map'):
        if l.startswith(' ') and '0x' in l and not l.startswith(' <internal>'):
            q=l.rsplit(None,2)
            if len(q)!=3 or not q[1].startswith('0x'): continue
            name,a,s=q; a=int(a,16); s=int(s,16)
            if (a,s) not in M[name.strip()]: M[name.strip()].append((a,s))
    return read,M
A,B=image(sys.argv[1]),image(sys.argv[2]); done=collections.Counter(); bad=0; skipped=collections.Counter()
for f in sys.argv[3:]:
    for name,o in members(f):
        sh,=struct.unpack_from('<Q',o,40); cnt,sx=struct.unpack_from('<HH',o,60)
        if sh==0: continue
        H=[struct.unpack_from('<IIQQQQIIQQ',o,sh+64*i) for i in range(cnt or struct.unpack_from('<Q',o,sh+32)[0])]
        if sx==0xffff: sx=H[0][6]
        st=[i for i,h in enumerate(H) if h[1]==2]
        if not st: continue
        T=H[st[0]]; nm=lambda x:o[H[sx][4]+x:o.index(b'\0',H[sx][4]+x)].decode()
        short=name if '(' not in name else name
        seen=collections.Counter(); order={}
        for i,h in enumerate(H):
            if h[2]&2 and h[5]: k=nm(h[0]); order[i]=(k,seen[k,h[5]]); seen[k,h[5]]+=1
        def place(M,i):
            k,n=order[i]; L=[x for x in M[1].get(short+'('+k+')',[]) if x[1]==H[i][5]]
            return L[n][0] if len(L)==seen[k,H[i][5]] and n<len(L) else None
        for h in H:
            if h[1]!=4 or not H[h[7]][2]&2 or h[7] not in order or H[h[7]][2]&0x10: continue
            pa=pb=None; first=True
            for at in range(h[4],h[4]+h[5],24):
                off,info,add=struct.unpack_from('<QQq',o,at); t=info&0xffffffff
                if t not in(1,2,10,11): continue
                s=struct.unpack_from('<IBBHQQ',o,T[4]+24*(info>>32)); x=s[3]
                if x==0 or x>=0xff00 or not H[x][2]&0x10 or not H[x][2]&2: continue
                if first: pa,pb,first=place(A,h[7]),place(B,h[7]),False
                if pa is None or pb is None: skipped['no place in the map']+=1; continue
                n=8 if t==1 else 4; fmt={1:'<Q',2:'<i',10:'<I',11:'<i'}[t]
                va=struct.unpack(fmt,A[0](pa+off,n))[0]; vb=struct.unpack(fmt,B[0](pb+off,n))[0]
                if t==2: va+=pa+off; vb+=pb+off
                own=(s[1]&15)!=3; at0=s[4] if own else s[4]+add; E=H[x][9] or 1; S=o[H[x][4]:H[x][4]+H[x][5]]
                # the symbol's own place, or the addend's: both outputs' values less the same bias
                base=add if own else 0; va-=base; vb-=base
                if not own and t==2: skipped['PC-relative through a section']+=0
                if H[x][2]&0x20:
                    e=at0
                    while e+E<=len(S) and S[e-e%E:e-e%E+E]!=bytes(E): e+=E
                    n=e-e%E+E-at0
                else: n=E-at0%E
                w=S[at0:at0+n]; ga=A[0](va,n); gb=B[0](vb,n)
                done['strings' if H[x][2]&0x20 else 'constants',E,'own' if own else 'section',t]+=1
                if ga!=w: skipped['the default output differs']+=1
                elif gb!=w:
                    bad+=1
                    if bad<6: print('WRONG',name,nm(H[h[7]][0]),hex(off),t,nm(H[x][0]),at0,add,w[:16],(gb or b'')[:16])
print(sum(done.values()),'references,',bad,'wrong'); print({str(k):v for k,v in sorted(done.items())}); print(dict(skipped))
