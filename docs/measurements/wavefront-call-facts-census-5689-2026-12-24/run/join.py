# join.py PROF.txt POST.tsv CONSTANTS.tsv-or-minus: the share of the program's cycles in functions from which facts remove rows, weighted by the function's share of rows removed
import sys,re
prof={}; tot=0
for l in open(sys.argv[1]):
    m=re.match(r'\s*([\d.]+)%\s+\[(.)\]\s+(\S+)\s+(\S+)',l)
    if m: tot+=float(m[1]); prof[m[3]]=prof.get(m[3],0)+float(m[1]) if m[4]=='b' else prof.get(m[3],0)
fn={}
for l in open(sys.argv[2]):
    v=l.rstrip('\n').split('\t')
    if v[0]=='FN': fn[v[2]]=(int(v[5].split('=')[1]),*[int(x) for x in v[6].split('=')[1].split('/')],v[3])
inunit=sum(p for f,p in prof.items() if f in fn); hit=[(p,f,fn[f]) for f,p in prof.items() if f in fn and fn[f][2]>0]; hit.sort(reverse=True)
print(sys.argv[1],f'seen {tot:.1f}%, in the unit {inunit:.1f}%, in functions with a removed row {sum(h[0] for h in hit):.1f}%, times the share of their rows {sum(p*r[2]/r[0] for p,f,r in hit):.2f}%')
for p,f,r in hit[:12]: print(f'  {p:5.2f}% {f} rows {r[0]} gone {r[1]}/{r[2]} {r[3]}')
