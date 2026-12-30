#!/usr/bin/env python3
# hdrstat.py: for a corpus, the files one unit opens: files, bytes, lines, directive lines by keyword, comments
import subprocess,sys,re,collections,os
W=os.environ['WF_SCRATCH']
def rd(c,e): return open(f'{W}/args/{c}.{e}','rb').read()
for c in sys.argv[1:]:
    c,_,k=c.partition(':'); fl=[x.decode() for x in rd(c,'flags').split(b'\0')[:-1]]; un=[x.decode() for x in rd(c,'units').split(b'\0')[:-1]]; cwd=rd(c,'cwd').decode() or '.'
    u=un[int(k)] if k else un[0]
    r=subprocess.run(['strace','-f','-y','-e','trace=openat','%s/bin/B/buster-cc'%W]+fl+[u,'-o','/dev/shm/x.o'],cwd=cwd,capture_output=True,text=True)
    fs=collections.OrderedDict()
    for l in r.stderr.split('\n'):
        m=re.search(r'= \d+<([^>]+)>',l)
        if m and os.path.isfile(m.group(1)) and not m.group(1).endswith('.o'): fs[m.group(1)]=1
    main=os.path.realpath(os.path.join(cwd,u)); S=collections.Counter(); K=collections.Counter(); 
    for f in fs:
        b=open(f,'rb').read(); own=(os.path.realpath(f)==main) or not f.startswith('/usr'); g='own' if own else 'hdr'
        S[g+' files']+=1; S[g+' KB']+=len(b)/1024; S[g+' lines']+=b.count(b'\n')
        for m in re.finditer(rb'^[ \t]*#[ \t]*([a-z_]*)',b,re.M): K[g+' '+m.group(1).decode()]+=1; S[g+' directives']+=1
        S[g+' /*']+=b.count(b'/*'); S[g+' //']+=b.count(b'//'); S[g+' quotes']+=b.count(b'"')+b.count(b"'")
    print(c,os.path.basename(u),' '.join('%s=%d'%x for x in S.items())); print('    ',' '.join('%s=%d'%x for x in K.most_common(22)))
