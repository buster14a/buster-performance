# top.py FUNC [N]: the lines of a function of the head's build with the most instructions, per unit of the musl sample
import collections,subprocess,sys
fn=sys.argv[1]; N=int(sys.argv[2]) if len(sys.argv)>2 else 18; f=sys.argv[3] if len(sys.argv)>3 else 'unit.c'
o=subprocess.run(['python3','/root/t4/step/lines.py','/root/t4/sw5cc/head/p0/buster-cc','/tmp/mh.cnt',fn,'/root/t4/gh6/buster-cc'],capture_output=True,text=True)
if not o.stdout: print(o.stderr[-300:])
L=open('/root/t4/tmpsrc/src/buster/compiler/'+f).read().split('\n'); t=collections.Counter()
for l in o.stdout.split('\n'):
    a=l.split()
    if a: i=int(a[0]); t[(i,L[i-1].strip()[:120] if 0<i<=len(L) else '',a[1] if len(a)==3 else '')]+=int(a[-1])
print(fn,'%.0f a unit'%(sum(t.values())/164))
for k,n in t.most_common(N): print('%7.0f  %d %s [%s]'%(n/164,k[0],k[1],k[2]))
