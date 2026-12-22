import subprocess,sys,re
def f(p):
    d={};n=None
    for l in subprocess.run(['objdump','-d','--no-show-raw-insn',p],capture_output=True,text=True).stdout.split('\n'):
        m=re.match(r'^[0-9a-f]+ <(.*)>:$',l)
        if m: n=m.group(1);d[n]=[];continue
        x=l.split('\t')
        if n and len(x)>1:
            t=re.sub(r'\s*[#<].*','',x[1]).strip(); t=re.sub(r'(^| )(j\w+|call) +[0-9a-f]+$',r'\2',t); t=re.sub(r'-?0x[0-9a-f]+','N',t); d[n].append(t)
    return d
a,b=f(sys.argv[1]),f(sys.argv[2]); c=[k for k in a if k in b and a[k]!=b[k]]
print(len(a),'functions,',len(c),'differ:',' '.join(sorted(c)),'only in one:',sorted(set(a)^set(b)))
