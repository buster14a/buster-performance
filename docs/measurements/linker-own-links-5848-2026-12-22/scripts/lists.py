import os,re
D=os.path.expanduser('~/buster-fast-bench/5848-claude'); O=os.path.expanduser('~/buster-fast-bench/5842-claude')
os.makedirs(D+'/lists',exist_ok=True)
for f in sorted(os.listdir(O+'/lists')):
    if not f.endswith('.h1.list'): continue
    name=f[:-8]
    rows=[l.rstrip('\n').split('\t') for l in open(O+'/lists/'+f) if not l.startswith('#')]
    for mode in ('1t','mt'):
        src=[r for r in rows if r[0]=='main_'+mode]
        if not src: print('no main_'+mode,name,[r[0] for r in rows]); continue
        r=src[0]; out=[]
        for b in ('main','optA','optD','optI'):
            for p in ('0','1344','2752'):
                q=[x.replace(O,D).replace('/dev/shm/5842-claude','/dev/shm/5848-claude') for x in r]
                q[0]=b+'-'+p; q[3]=D+'/bin/'+b+'-'+p
                q=[('/dev/shm/5848-claude/%s/%s.out'%(name,q[0]) if i and q[i-1]=='-o' else x) for i,x in enumerate(q)]
                out.append('\t'.join(q))
        open(D+'/lists/%s.%s.list'%(name,mode),'w').write('\n'.join(out)+'\n')
        print(name,mode,len(r),r[3:6])
