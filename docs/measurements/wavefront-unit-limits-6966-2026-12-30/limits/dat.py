# values of every object symbol, with relocations applied as symbol+addend text
import sys,subprocess as sp,hashlib,struct,re
f=sys.argv[1]; out=[]
S=sp.run(['readelf','-SW',f],capture_output=True,text=True).stdout; secs={}
for m in re.finditer(r'\[\s*(\d+)\] (\S+)\s+(\S+)\s+(\w+) (\w+) (\w+)',S): secs[int(m[1])]=(m[2],m[3],int(m[5],16),int(m[6],16))
data=open(f,'rb').read(); sy=[]
for l in sp.run(['readelf','-sW',f],capture_output=True,text=True).stdout.split('\n'):
    p=l.split()
    if len(p)==8 and p[3] in('OBJECT','TLS') and p[6].isdigit(): sy.append((p[7],int(p[6]),int(p[1],16),int(p[2],0)))
rel={}; symv={}
raw=sp.run(['readelf','-rW',f],capture_output=True,text=True).stdout; cur=None
for l in raw.split('\n'):
    m=re.match(r"Relocation section '\.rela(\S+)'",l)
    if m: cur=m[1]; continue
    p=l.split()
    if len(p)>=5 and cur and re.fullmatch(r'[0-9a-f]{16}',p[0]):
        rel.setdefault(cur,{})[int(p[0],16)]=(p[4],p[-1] if len(p)>5 else '0')
def sec(n):
    for i,s in secs.items():
        if s[0]==n: return s
def tgt(n,a):
    a=int(a,16)
    if n.startswith('.L.str') or n.startswith('.rodata') or n.startswith('.L'):
        if n.startswith('.L'): 
            for l in ssym: 
                pass
        s=sec(n) 
        if s: q=data[s[2]+a:s[2]+a+40].split(b'\0')[0]; return repr(q)
    return f'{n}+{a}'
ssym=[]
for n,ix,v,z in sorted(sy):
    if ix not in secs or secs[ix][1]=='NOBITS': out.append(f'{n} {z} bss'); continue
    nm,_,o,_s=secs[ix]; b=data[o+v:o+v+z]; h=hashlib.md5(b)
    for q,(t,a) in sorted(rel.get(nm,{}).items()):
        if v<=q<v+z: h.update(f'{q-v} {tgt(t,a)}'.encode())
    out.append(f'{n} {z} {h.hexdigest()}')
print('\n'.join(o for o in out if not o.startswith('.L')))
