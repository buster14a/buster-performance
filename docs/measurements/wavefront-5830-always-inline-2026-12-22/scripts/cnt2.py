import json,collections
S='/tmp/claude-0/s/634105549498/scratchpad/'
ai=json.load(open(S+'ai.json'));c={l.split()[1]:int(l.split()[0]) for l in open(S+'counts.txt')}
t=sum(c.values());g=collections.Counter()
for n,v in c.items(): g[ai[n][0]]+=v
print(t);[print('%-20s %9d %.1f%%'%(k,v,100*v/t)) for k,v in g.most_common()]
for n,v in sorted(c.items(),key=lambda x:-x[1])[:34]: print('%9d %-28s'%(v,n),ai[n])
