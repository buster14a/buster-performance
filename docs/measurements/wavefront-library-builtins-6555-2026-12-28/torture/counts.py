from collections import Counter
import re
R=[l.rstrip('\n').split('|') for l in open('/tmp/w/tort.txt')]
bad=[r for r in R if len(r)!=6]; R=[r for r in R if len(r)==6]; print(len(R),'bad',bad[:3])
k=lambda s:s.split(':')[0].split(' ')[0]
for i,n in enumerate(['main cc','head cc','main opt','head opt','clang'],1): print(n,dict(Counter(k(r[i]) for r in R)))
for a,b,n in((1,2,'cc'),(3,4,'opt')):
    print(n,'moves',dict(Counter((k(r[a]),k(r[b])) for r in R if k(r[a])!=k(r[b]))))
    print(' lost',[(r[0],r[b]) for r in R if r[a]=='pass' and r[b]!='pass'])
    print(' builtin refusals main',sum("unknown builtin" in r[a] for r in R),'head',Counter((re.findall(r"'(\w+)",r[b])+['?'])[0] for r in R if "unknown builtin" in r[b]).most_common(40))
    print(' newly compiled, not pass',[(r[0],r[b],r[5][:50]) for r in R if k(r[a])=='refused' and k(r[b]) in('exit','link')])
