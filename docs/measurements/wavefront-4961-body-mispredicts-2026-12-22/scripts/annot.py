# annot.py BIN START STOP TOTALK PREFIX: disassembly with K op samples, and for branches K runs, K misses, taken share, source line.
import subprocess,sys,glob,re
b,st,en,total,pat=sys.argv[1],int(sys.argv[2],16),int(sys.argv[3],16),float(sys.argv[4]),sys.argv[5]
rows={}; lines={}
for f in glob.glob(pat+'*.txt'):
    for l in open(f):
        a,o,br,t,m,lat=l.split(); r=rows.setdefault(int(a,16),[0,0,0,0,0])
        for i,v in enumerate((o,br,t,m,lat)): r[i]+=int(v)
sc=total/sum(r[3] for r in rows.values())
out=subprocess.run(['objdump','-d','--no-show-raw-insn','-l','--start-address=%d'%st,'--stop-address=%d'%en,b],capture_output=True,text=True).stdout
cur=''
for l in out.split('\n'):
    m=re.match(r'^\S*?([\w.]+\.[ch]):(\d+)',l)
    if m: cur=m.group(1).replace('c_wavefront_','').replace('.c','')+':'+m.group(2); continue
    m=re.match(r'^\s*([0-9a-f]+):\s+(.*)$',l)
    if not m: continue
    a=int(m.group(1),16); r=rows.get(a,[0]*5); t=' '.join(m.group(2).split()); t=re.sub(r'<([^+>]*)\+?.*>',r'<\1>',t)
    s='%6.0f'%(r[0]*sc) if r[0]*sc>=1 else '      '
    x=''
    if r[1]>0 or t[0]=="j" or t.startswith("call"): x='  runs %.1f miss %.2f (%.0f%%) taken %.0f%%'%(r[1]*sc,r[3]*sc,100*r[3]/max(1,r[1]),100*r[2]/max(1,r[1]))
    print('%x %s  %-62s%s  %s'%(a,s,t[:62],x,cur))
