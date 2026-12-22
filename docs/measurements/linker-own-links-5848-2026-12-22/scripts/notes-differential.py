import struct,sys,subprocess,itertools,collections
S,CL=sys.argv[1:3]
T={1:'LOAD',2:'DYN',3:'INTERP',4:'NOTE',6:'PHDR',7:'TLS',0x6474e550:'EHF',0x6474e551:'STACK',0x6474e552:'RELRO',0x6474e553:'PROP',0:'NULL'}
def look(p):
    b=open(p,'rb').read()
    phoff,shoff=struct.unpack_from('<QQ',b,32); pn=struct.unpack_from('<H',b,56)[0]; sn,sx=struct.unpack_from('<HH',b,60)
    sh=[struct.unpack_from('<IIQQQQIIQQ',b,shoff+64*i) for i in range(sn)]
    so=sh[sx][4]; name=lambda s:b[so+s[0]:b.index(b'\0',so+s[0])].decode()
    secs=[(name(s)[6:],s[4],s[5],s[8]) for s in sh if s[1]==7 and s[2]&2]
    ph=[struct.unpack_from('<IIQQQQQQ',b,phoff+56*i) for i in range(pn)]
    out=[];cov=set()
    for h in ph:
        if h[0]==4:
            inside=[s[0] for s in secs if s[1]>=h[2] and s[1]+s[2]<=h[2]+h[5]]
            cov|=set(inside); at=h[2]; end=h[2]+h[5]; n=0; ok=True; a=h[7]
            while at<end:
                if end-at<12: ok=False;break
                ns,ds,ty=struct.unpack_from('<III',b,at)
                at2=at+12+ns; at2=h[2]+((at2-h[2]+a-1)//a*a) if a>4 else (at2+3)//4*4
                at2+=ds; at2=h[2]+((at2-h[2]+a-1)//a*a) if a>4 else (at2+3)//4*4
                if ns!=4 or b[at+12:at+16]!=b'GNU\0' or at2>end+7: ok=False;break
                at=at2;n+=1
            out.append(f"{'+'.join(inside)}@{a}{'' if ok else '!WALK'}x{n}")
    missing=[s[0] for s in secs if s[0] not in cov]
    c=collections.Counter(T.get(h[0],hex(h[0])) for h in ph)
    return pn,c,[f'{s[0]}:{s[2]}@{s[3]}' for s in secs],out,missing
L={'buster':[S+'/q'],'gnu':['ld.bfd'],'lld':[CL+'/ld.lld']}
opts=['abi','prop','n8','n4','pkg','pkg8']
bad=0
for r in range(len(opts)+1):
  for combo in itertools.combinations(opts,r):
    if 'pkg' in combo and 'pkg8' in combo: continue
    for dt in ([0,1] if any(c.startswith('pkg') for c in combo) else [0]):
      for bid in ('none','sha1'):
        res={}
        for k,l in L.items():
            cmd=l+['-static','--build-id='+bid]+(['-dT','dt.ld'] if dt else [])+['start.o']+[c+'.o' for c in combo]+['-o',k+'.out']
            p=subprocess.run(cmd,capture_output=True,text=True)
            if p.returncode: res[k]=('ERR',p.stderr.strip()[:160]); continue
            run=subprocess.run(['./'+k+'.out']).returncode
            res[k]=(run,)+look(k+'.out')
        b=res['buster']
        prob=[]
        if b[0]!=42: prob.append('run '+str(b[:2]))
        else:
            if b[5]: prob.append('uncovered')
            if any('WALK' in x for x in b[4]): prob.append('walk')
            if 'NULL' in b[2]: prob.append('nullphdr')
            for o in ('gnu','lld'):
                if res[o][0]==42 and sorted(x.split(':')[0]for x in res[o][3])!=sorted(x.split(':')[0] for x in b[3]): prob.append('inventory-'+o)
                if res[o][0]==42 and res[o][2]['NOTE']!=b[2]['NOTE']: prob.append(f"notes-{o}")
        hard=[p for p in prob if not p.startswith('notes-')]
        if prob and (hard or len(sys.argv)>3): 
            bad+=bool(hard); print('dT' if dt else '--',bid,'+'.join(combo),prob)
            for k in res: print('    ',k,res[k][0], *( [res[k][1],res[k][3:]] if res[k][0]==42 else res[k][1:]))
print('hard',bad)
