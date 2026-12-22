# Each relocation that --emit-relocs wrote for .rodata targets: does its symbol + addend name what the field holds?
import struct,sys
d=open(sys.argv[1],'rb').read(); so,=struct.unpack_from('<Q',d,40); n,sx=struct.unpack_from('<HH',d,60)
S=[struct.unpack_from('<IIQQQQIIQQ',d,so+64*i) for i in range(n)]; st=S[sx][4]; nm=lambda s:d[st+s[0]:d.index(b'\0',st+s[0])].decode()
ro=[s for s in S if nm(s)=='.rodata'][0]; ok=bad=0
for r in S:
    if r[1]!=4 or not (S[r[7]][2]&2): continue
    sy=S[r[6]]; t=S[r[7]]
    for o in range(r[4],r[4]+r[5],24):
        off,info,add=struct.unpack_from('<QQq',d,o); y=struct.unpack_from('<IBBHQQ',d,sy[4]+24*(info>>32)); ty=info&0xffffffff; v=y[4]+add
        if not (ro[3]<=v+4<ro[3]+ro[5]+8) or not (t[3]<=off<t[3]+t[5]): continue
        f=t[4]+off-t[3]
        if ty==2: h=(struct.unpack_from('<i',d,f)[0]+off)
        elif ty==1: h=struct.unpack_from('<Q',d,f)[0]
        elif ty in (10,11): h=struct.unpack_from('<I',d,f)[0]
        else: continue
        if ty==1 and h==0: continue
        if h==v: ok+=1
        else: bad+=1; last=(nm(t),hex(off),ty,hex(v),hex(h))
print(sys.argv[2],'relocations to .rodata',ok,'wrong',bad,last if bad else '')
