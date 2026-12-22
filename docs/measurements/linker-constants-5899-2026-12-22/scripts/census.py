# census.py LINE...: the SHF_MERGE sections of the objects of a link's line, and the references to them
import struct,sys,re,os,collections
def objs(f):
    d=open(f,'rb').read()
    if d[:8]==b'!<arch>\n':
        at=8
        while at<len(d):
            size=int(d[at+48:at+58]); b=d[at+60:at+60+size]
            if b[:4]==b'\x7fELF': yield b
            at+=60+size+(size&1)
    elif d[:4]==b'\x7fELF' and d[16]==1: yield d
for line in sys.argv[1:]:
    S=collections.Counter(); B=collections.Counter(); D=collections.defaultdict(set); R=collections.Counter(); odd=collections.Counter(); n=0
    for f in open(line).read().split():
        f=f.strip('"\'')
        if f.startswith('-') or not os.path.isfile(f): continue
        for o in objs(f):
            n+=1; sh=struct.unpack_from('<Q',o,40)[0]; cnt,sx=struct.unpack_from('<HH',o,60)
            H=[struct.unpack_from('<IIQQQQIIQQ',o,sh+64*i) for i in range(cnt)]
            if cnt==0: H=[struct.unpack_from('<IIQQQQIIQQ',o,sh+64*i) for i in range(H and 0 or struct.unpack_from('<IIQQQQIIQQ',o,sh)[5])]
            names=H[sx][4] if sx<len(H) else 0
            nm=lambda x:o[names+x:o.index(b'\0',names+x)].decode()
            M={}
            for i,h in enumerate(H):
                if h[2]&0x10 and h[2]&2 and not (h[2]&0x20 and h[9]==1):
                    k=(nm(h[0])[:20],'S' if h[2]&0x20 else '',h[9],h[8],hex(h[2])); M[i]=k; S[k]+=1; B[k]+=h[5]
                    e=h[9] or 1
                    if not h[2]&0x20:
                        for a in range(h[4],h[4]+h[5]-e+1,e): D[k].add(o[a:a+e])
                        if h[5]%e: odd['size not a multiple']+=1
            if not M: continue
            st=[h for h in H if h[1]==2]
            if not st: continue
            st=st[0]; sym=lambda i:struct.unpack_from('<IBBHQQ',o,st[4]+24*i)
            for h in H:
                if h[1]==4:
                    for a in range(h[4],h[4]+h[5],24):
                        off,info,add=struct.unpack_from('<QQq',o,a); s=sym(info>>32); t=info&0xffffffff
                        if s[3] in M:
                            e=M[s[3]][2] or 1; sec=(s[1]&15)==3; dbg=not H[h[7]][2]&2; bias=4 if t in (2,4,9,41,42) else 0
                            if sec: R['section symbol',t,'debug' if dbg else 'loaded','start' if (s[4]+add)%e==0 else 'inside',M[s[3]][1],e]+=1
                            else: R['own symbol',t,'debug' if dbg else 'loaded','in' if 0<=add+bias<e or M[s[3]][1] else 'OUT %d'%(add+bias),M[s[3]][1],e]+=1; odd['symbol size over the entry']+= (s[5]>e and not M[s[3]][1]); odd['symbol inside an entry']+=s[4]%e!=0
    print(line.split('/')[-1],n,'objects'); 
    for k in sorted(S): print('  ',k,'sections',S[k],'bytes',B[k],'distinct',len(D[k]),'=',len(D[k])*(k[2] or 1))
    t=collections.defaultdict(set)
    for k in D: t[k[2]]|=D[k]
    if t: print('   by entry size:',{e:(len(v),len(v)*e) for e,v in t.items()},'total',sum(len(v)*e for e,v in t.items()))
    for k,v in sorted(R.items(),key=str): print('    ref',k,v)
    print('   ',dict(odd))
