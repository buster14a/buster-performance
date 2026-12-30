import subprocess,sys,re,collections,os
W=os.environ['WF_SCRATCH']
def rd(c,e): return open(f'{W}/args/{c}.{e}','rb').read()
for c in sys.argv[1:]:
    c,_,k=c.partition(':'); fl=[x.decode() for x in rd(c,'flags').split(b'\0')[:-1]]; un=[x.decode() for x in rd(c,'units').split(b'\0')[:-1]]; cwd=rd(c,'cwd').decode() or '.'
    u=un[int(k)] if k else un[0]
    r=subprocess.run(['strace','-f','-y','-e','trace=openat,open','%s/bin/B/buster-cc'%W]+fl+[u,'-o','/dev/shm/x.o'],cwd=cwd,capture_output=True,text=True)
    fs=collections.OrderedDict()
    for l in r.stderr.split('\n'):
        m=re.search(r'= \d+<([^>]+)>',l)
        if m and os.path.isfile(m.group(1)) and not m.group(1).endswith('.o'): fs[m.group(1)]=1
    F=collections.Counter(); n=0
    for f in fs:
        b=open(f,'rb').read().decode('latin1'); b=re.sub(r'\\\r?\n',' ',b); b=re.sub(r'/\*.*?\*/',lambda m:' '+'\n'*m.group(0).count('\n'),b,flags=re.S)
        for m in re.finditer(r'^[ \t]*#[ \t]*(if|elif)\b(.*)$',b,re.M):
            t=re.sub(r'//.*','',m.group(2)).strip(); t=re.sub(r'\bdefined\b','D',t); t=re.sub(r'\b(?!D\b)[A-Za-z_$]\w*\b',lambda x:'N',t); t=re.sub(r'\b\d\w*','1',t); t=re.sub(r'\s+','',t); F[t]+=1; n+=1
    print('==',c,os.path.basename(u),n); s=0
    for t,k in F.most_common(16): s+=k; print('   %4d %5.1f%% %s'%(k,100*s/n,t[:90]))
