d={}
for l in open('units.txt'):
    p=l.split()
    if len(p)>=5 and p[0] in('base','head') and p[1].isdigit(): d[(p[0],int(p[1]))]=(p[2] if not p[2].isdigit() else '',int(p[-3]),float(p[-1]))
s=[0,0]; t=[0,0]
for n in sorted({k[1] for k in d}):
    b=d.get(('base',n)); h=d.get(('head',n))
    if b and h: s[0]+=b[1]; s[1]+=h[1]; t[0]+=b[2]; t[1]+=h[2]; print(n,b[0],'%+.2f%%'%(100*(h[1]/b[1]-1)))
print('all','%+.3f%%'%(100*(s[1]/s[0]-1)),'cpu %+.2f%%'%(100*(t[1]/t[0]-1)), s)
