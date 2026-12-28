import re,sys
def funcs(p):
    out={};name=None;body=[]
    for line in open(p,errors='replace'):
        m=re.match(r'^([A-Za-z_][\w.$]*):',line)
        if m:
            if name: out.setdefault(name,[]).append(body)
            name=m.group(1);body=[];continue
        t=line.split('#')[0].strip()
        if not t or t.startswith('.') : continue
        t=re.sub(r'\.L\w+','L',t)
        body.append(t)
    if name: out.setdefault(name,[]).append(body)
    return out
a,b=funcs(sys.argv[1]),funcs(sys.argv[2])
num=re.compile(r'-?\b(0x[0-9a-f]+|\d+)\b')
exact=normd=0
print('only one side',sorted(set(a)^set(b))[:10])
for n in sorted(set(a)&set(b)):
    x,y=a[n],b[n]
    if x!=y:
        exact+=1
        nx=[[num.sub('N',l) for l in f] for f in x]; ny=[[num.sub('N',l) for l in f] for f in y]
        ins=(sum(map(len,x)),sum(map(len,y)))
        d=[(int(p,0),int(q,0)) for f,g in zip(x,y) for l,k in zip(f,g) if l!=k for p,q in zip(num.findall(l),num.findall(k)) if p!=q] if nx==ny else None
        if nx!=ny: normd+=1
        print(n,ins,'numbers only' if nx==ny else 'OTHER',sorted({q-p for p,q in d}) if d is not None else '')
print('functions with another text',exact,'of which not only numbers',normd)
