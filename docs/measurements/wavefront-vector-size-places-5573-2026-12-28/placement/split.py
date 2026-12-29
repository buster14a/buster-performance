import subprocess,re,json,collections,sys
S='/tmp/claude-0/s/044765836380/scratchpad/'
def code(s):
    o=subprocess.run(['llvm-objdump','-dr','--no-show-raw-insn','--no-leading-addr',S+f'si/o.{s}.o'],capture_output=True,text=True).stdout; r={}; f=None
    for l in o.split('\n'):
        m=re.match(r'^(?:[0-9a-f]+ )?<(.+)>:$',l)
        if m: f=m[1]; r.setdefault(f,[]); continue
        if f and l.strip():
            l=re.sub(r'<([\w.]+)\+0x[0-9a-f]+>',lambda m:'<self>' if m[1]==f else '<'+m[1]+'>',l); l=re.sub(r'\b0x[0-9a-f]+ <','<',l); l=re.sub(r'^\s*[0-9a-f]+:\s','',l)
            l=re.sub(r'(R_X86_64_\w+)\s+(\.[\w.]+)[+-]0x[0-9a-f]+',r'\1 \2',l); l=re.sub(r'\t[0-9a-f]{16}:','',l); l=re.sub(r'LCPI\d+_\d+|\.LJTI\d+_\d+|\.Lstr[\w.]*|\.L[\w.]+','LC',l); l=re.sub(r'^nop.*','nop',l.strip()); r[f].append(l.strip())
    return r
b,h=code('base'),code('fix')
ch={k for k in set(b)|set(h) if b.get(k)!=h.get(k)}
print('functions',len(b),len(h),'differ or new or gone',len(ch))
t=open(S+'prof/raw3.txt').read(); d=json.loads(t[t.index('{"base'):]); P=['p0','p528','p1056','p1584','p2112','p2640','p3168','p3696']
def agg(a,ps):
    c=collections.Counter(); n=0
    for p in ps:
        for x in d[a+'.'+p]: c.update(x); n+=1
    return {k:v/n for k,v in c.items()}
B,H=agg('base',P),agg('fix',P); T=sum(B.values())
for nm,sel in(('changed',lambda k:k in ch),('same code',lambda k:k not in ch)):
    x=sum(v for k,v in B.items() if sel(k)); y=sum(v for k,v in H.items() if sel(k)); print(nm,'%.1f -> %.1f  %+.3f%% of all'%(x,y,100*(y-x)/T))
for p in P:
    b1,h1=agg('base',[p]),agg('fix',[p]); t1=sum(b1.values()); print(p,*['%s %+.2f%%'%(nm,100*(sum(v for k,v in h1.items() if sel(k))-sum(v for k,v in b1.items() if sel(k)))/t1) for nm,sel in(('changed',lambda k:k in ch),('same',lambda k:k not in ch))])
print('changed, most:'); 
for k in sorted(ch,key=lambda k:-abs(H.get(k,0)-B.get(k,0)))[:28]: print('   %-40s %6.1f %+5.2f %+.3f%%'%(k,B.get(k,0),H.get(k,0)-B.get(k,0),100*(H.get(k,0)-B.get(k,0))/T))
