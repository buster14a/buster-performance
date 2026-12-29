import subprocess,re,sys
def dis(p):
    d={}; cur=None
    for l in subprocess.run(['llvm-objdump','-d','--no-show-raw-insn','--no-leading-addr',p],capture_output=True,text=True).stdout.split('\n'):
        m=re.match(r'^(?:[0-9a-f]+ )?<(\S+)>:$',l)
        if m: cur=m[1]; d[cur]=[]; continue
        if cur and l.strip():
            l=re.sub(r'\s+#.*','',l); l=re.sub(r'0x[0-9a-f]+ <([^>+]+)(\+0x[0-9a-f]+)?>',lambda m:'<'+m[1]+(m[2] or '' if m[1]==cur else '')+'>',l); l=re.sub(r'-?0x[0-9a-f]+\(%rip\)','RIP',l); l=re.sub(r'\$0x[4-9a-f][0-9a-f]{5}\b','ADDR',l); l=re.sub(r'\b0x[4-9a-f][0-9a-f]{5}\(','ADDR(',l); d[cur].append(l.strip())
    return d
def nm(p): return {f[3]:int(f[0],16) for f in (l.split() for l in subprocess.run(['llvm-nm','-S','--defined-only',p],capture_output=True,text=True).stdout.split('\n')) if len(f)==4 and f[2] in 'tT'}
res={}
for t in ('cc','opt'):
    for s in ('t8','t9'):
        P=f'/home/user/buster/build/sweep-5573-{s}-{t}/%s/p528/buster-cc'; b,h=dis(P%'base'),dis(P%'head'); a=nm(P%'base'); lo=a['wf_dm_walk_cold']; 
        ch={n for n in b if n in h and b[n]!=h[n]}; hot={n for n in ch if a.get(n,0)>=min(lo,a['wf_eval_expr'],a['wf_t1s_update_kind'])}
        res[t,s]=(ch,hot); print(t,s,'functions',len(b),'changed',len(ch),'of them at or behind the warm part',len(hot))
    c6,c8=res[t,'t8'][1],res[t,'t9'][1]; print('  only before:',sorted(c6-c8)); print('  only now:',sorted(c8-c6)); print('  both:',len(c6&c8))
