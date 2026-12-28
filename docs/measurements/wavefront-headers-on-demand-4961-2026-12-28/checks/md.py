# md.py NEW: -MD and -MMD batches: objects and depfiles of main and NEW, a batch and alone; then time and instructions by perf-less rusage
import sys,subprocess,os,shutil,filecmp,time,resource
S='/tmp/claude-0/s/744440734721/scratchpad'; main=os.environ.get('MAIN',S+'/base4/buster-cc'); new=sys.argv[1]
rd=lambda p:[x for x in open(p,'rb').read().split(b'\0') if x]
for c in sys.argv[2:]:
    fl=rd(f'{S}/args/{c}.flags'); un=rd(f'{S}/args/{c}.units')
    for md in ('-MD','-MMD'):
        out={}
        for k,b in (('main',main),('new',new)):
            d=f'/dev/shm/md.{k}'; shutil.rmtree(d,ignore_errors=True); os.makedirs(d)
            t=[]
            for i in range(5):
                a=time.monotonic(); r=subprocess.run([b.encode(),md.encode()]+fl+un,cwd=d,capture_output=True); t.append(time.monotonic()-a)
            out[k]=(r.returncode,min(t),d)
        a,b=out['main'][2],out['new'][2]; fs=sorted(os.listdir(a))
        bad=[f for f in fs if not os.path.exists(b+'/'+f) or not filecmp.cmp(a+'/'+f,b+'/'+f,shallow=False)]
        print(f"{c} {md}: exit {out['main'][0]}/{out['new'][0]} files {len(fs)}/{len(os.listdir(b))} differ {len(bad)} {bad[:5]}; best of 5: {out['main'][1]*1e3:.1f} ms, {out['new'][1]*1e3:.1f} ms")
        if bad and bad[0].endswith('.d'): 
            x=sorted(open(a+'/'+bad[0]).read().replace('\\\n','').split()); y=sorted(open(b+'/'+bad[0]).read().replace('\\\n','').split()); print('   sets equal:',x==y,'only main',[f for f in x if f not in y][:4],'only new',[f for f in y if f not in x][:4])
