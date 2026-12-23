# relocs.py LD: with --emit-relocs on one lane, each kept relocation of a loaded section recomputed (S + A, less P) against the output's bytes
import subprocess,sys,os,struct
ld=os.path.abspath(sys.argv[1]); os.chdir('/home/user/buster/build/5841/id')
def check(path):
    d=open(path,'rb').read(); shoff=struct.unpack_from('<Q',d,40)[0]; n,sx=struct.unpack_from('<HH',d,60)
    S=[struct.unpack_from('<IIQQQQIIQQ',d,shoff+64*i) for i in range(n)]
    name=lambda i:d[S[sx][4]+S[i][0]:].split(b'\0',1)[0].decode()
    load=[s for s in S if s[2]&2 and s[1]!=8]
    good={};bad={};strings=0
    ro=[s for i,s in enumerate(S) if name(i)=='.rodata']
    for i,s in enumerate(S):
        if s[1]!=4 or s[2]&2 or not S[s[7]][2]&2: continue
        t=S[s[7]]; sym=S[s[6]]
        for at in range(s[4],s[4]+s[5],24):
            off,info,add=struct.unpack_from('<QQq',d,at); ty=info&0xffffffff
            if ty not in (1,2,4,10,11) : continue
            v=struct.unpack_from('<IBBHQQ',d,sym[4]+24*(info>>32)); val=v[4]
            size=8 if ty==1 else 4; p=t[4]+off-t[3]
            if not t[3]<=off<=t[3]+t[5]-size: bad[(name(i),'place')]=bad.get((name(i),'place'),0)+1; continue
            if v[3]==0 or (v[1]&15) in (6,10) or (ty==4): continue
            want=(val+add-(off if ty in (2,4) else 0))%(1<<(8*size)); got=int.from_bytes(d[p:p+size],'little')
            strings+=any(r[3]<=val+add+(4 if ty==2 else 0)<r[3]+r[5] for r in ro)
            (good if want==got else bad)[(name(i),ty)]=(good if want==got else bad).get((name(i),ty),0)+1
    return sum(good.values()),bad,strings
for objs,cc in ((['cxx-a.cc.o','cxx-b.cc.o'],'clang++'),(['daemon-daemon.c.o'],'clang'),(['style-style.c.o'],'clang')):
    for kind in ('-pie','-no-pie','-static'):
        row=[]
        for opt in ('','-Wl,--no-merge-strings,--no-dedup-unwind'):
            r=subprocess.run([cc,kind,'--ld-path='+ld]+objs+['-lm','-Wl,--emit-relocs,--lanes=1']+([opt] if opt else [])+['-o','rel'],capture_output=True,text=True); assert r.returncode==0,r.stderr
            row.append(check('rel'))
        print(objs[0],kind,'default: %d right, wrong %s, %d to .rodata'%row[0],'| off: %d right, wrong %s, %d to .rodata'%row[1])
