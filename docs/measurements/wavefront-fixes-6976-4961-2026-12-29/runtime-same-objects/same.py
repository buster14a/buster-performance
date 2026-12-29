#!/usr/bin/env python3
# same.py BASE HEAD OUT: the objects that two builds of buster-opt make of #5520's runtime programs: speedtest1 with sqlite3.c, radbin and Lua, at -O2, -O1 and -O2 -march=x86-64-v3 (radbin's intrinsics need the baseline)
import subprocess,os,sys,hashlib
W='/root/w'; B,H,out=sys.argv[1:4]; rd=lambda c,e:[x.decode() for x in open(f'{W}/args/{c}.{e}','rb').read().split(b'\0')[:-1]]
S=f'{W}/inputs/corpus/sqlite'; P=[('speedtest1',['-w','-DSQLITE_THREADSAFE=0','-I'+S],['/dev/shm/rt/speedtest1.c',S+'/sqlite3.c'],None),
 ('radbin',[f for f in rd('radbin','flags') if f not in('-c','-O0')],rd('radbin','units'),open(f'{W}/args/radbin.cwd').read().strip()),
 ('lua',[f for f in rd('lua33','flags') if f not in('-c','-O0')],rd('lua33','units'),None)]
rows=[]; bad=0
for lv in (['-O2'],['-O1'],['-O2','-march=x86-64-v3']):
    for name,fl,us,cwd in P:
        if name=='radbin' and len(lv)>1: continue
        n=same=0; hs=hashlib.sha256()
        for u in us:
            o=[]
            for b in (B,H):
                f='/dev/shm/rt/x.o'
                if os.path.exists(f): os.remove(f)
                r=subprocess.run([b,'-c']+lv+fl+[u,'-o',f],cwd=cwd or '/dev/shm/rt',capture_output=True)
                o.append((r.returncode,open(f,'rb').read() if r.returncode==0 else r.stderr))
            n+=1; same+=o[0]==o[1]; ok=o[0][0]==0; hs.update(hashlib.sha256(o[1][1]).digest())
            if not ok: print('  not compiled:',os.path.basename(u),lv,o[0][1][:120])
        rows.append((' '.join(lv),name,n,same,hs.hexdigest()[:16])); bad+=n-same; print(rows[-1],flush=True)
open(out,'w').write('level\tprogram\tunits\tsame objects\tsha256 of the head\'s object hashes\n'+''.join('\t'.join(map(str,r))+'\n' for r in rows))
print('differ:',bad)
