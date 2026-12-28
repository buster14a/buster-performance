import subprocess,re,sys,collections
def f(b,fn):
    n={int(a,16):int(c) for a,c in (l.split() for l in open(b+'.cnt'))}
    t=subprocess.run(['objdump','-d','--no-show-raw-insn',b],capture_output=True,text=True).stdout
    m=re.search(r'^[0-9a-f]+ <'+fn+r'>:\n(.*?)\n\n',t,re.M|re.S)
    r=[]
    for l in m[1].split('\n'):
        a,x=l.split(':',1); r.append((int(a,16),n.get(int(a,16),0),x.strip().replace('\t',' ')))
    return r
fn=sys.argv[3]; X=[f(b,fn) for b in sys.argv[1:3]]
H=[collections.Counter(c for _,c,_ in x) for x in X]
print('count: instructions in each (sum difference)')
ks=sorted(set(H[0])|set(H[1]),reverse=True)
for k in ks[:26]:
    if k and H[0][k]!=H[1][k]: print(f'  ran {k:5d}: {H[0][k]:4d} {H[1][k]:4d}  {k*(H[1][k]-H[0][k]):+d}')
for b,x in zip(sys.argv[1:3],X): open(b+'.'+fn+'.ann','w').write('\n'.join(f'{c:6d} {a:x} {i}' for a,c,i in x))
