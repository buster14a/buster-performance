import subprocess,collections,bisect,sys,os,glob,json
O=sys.argv[1]; D=sys.argv[2]; P=sys.argv[3].split(','); raw=len(sys.argv)>4; out={}
for a in('base','head'):
    for p in P:
        syms=[]
        for l in subprocess.run(['nm','-n',f'{D}/{a}/{p}/buster-cc'],capture_output=True,text=True).stdout.splitlines():
            t=l.split()
            if len(t)==3 and t[1] in 'tTwW': syms.append((int(t[0],16),t[2]))
        ad=[x[0] for x in syms]; files=[]
        for f in sorted(glob.glob(f'{O}/{a}.{p}.*.data')):
            c=collections.Counter(); r=subprocess.run(['perf','script','-i',f,'-F','comm,ip'],capture_output=True,text=True).stdout
            for l in r.splitlines():
                t=l.split()
                if len(t)>=2 and t[-2].startswith('cc.'):
                    ip=int(t[-1],16); i=bisect.bisect_right(ad,ip)-1
                    n=syms[i][1] if 0<=i and ip<ad[-1]+65536 else 'other'
                    c[n+('+%x'%(ip-ad[i]) if raw and n!='other' else '')]+=1
            files.append(dict(c))
        out[a+'.'+p]=files
print(json.dumps(out))
