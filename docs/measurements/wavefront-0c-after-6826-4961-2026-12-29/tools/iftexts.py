import subprocess,os,re,collections
W=os.environ['WF_SCRATCH']
rd=lambda c,e:open(f'{W}/args/{c}.{e}','rb').read()
for c,ks in [('lua33',range(0,33,3)),('shell',[0]),('musl1336',range(0,1336,60))]:
    fl=[x.decode() for x in rd(c,'flags').split(b'\0')[:-1]]; un=[x.decode() for x in rd(c,'units').split(b'\0')[:-1]]; cwd=rd(c,'cwd').decode() or '.'; F=collections.Counter(); X={}; big=0
    for k in ks:
        r=subprocess.run([W+'/bin/cnt/buster-cc']+fl+[un[k],'-o','/dev/shm/x.o'],cwd=cwd,capture_output=True); t=r.stderr.decode('latin1')
        for m in re.finditer(r'@if (\d+) \d (.*?)(?=\n@if |\Z)',t,re.S):
            n=int(m.group(1)); e=re.sub(r'/\*.*?\*/',' ',m.group(2),flags=re.S); big+=n>64
            y=re.sub(r'\\\n',' ',e); y=re.sub(r'\bdefined\b','D',y); y=re.sub(r'\b(?!D\b)[A-Za-z_$]\w*\b','N',y); y=re.sub(r'\b\d\w*','1',y); y=re.sub(r'\s+','',y); F[y]+=1; X.setdefault(y,re.sub(r'\s+',' ',e)[:110])
    N=len(ks); T=sum(F.values()); print('==',c,'%.0f a file, longer than 64: %.0f'%(T/N,big/N))
    for y,q in F.most_common(26): print('  %6.1f %4.1f%% %-34s %s'%(q/N,100*q/T,y[:34],X[y]))
