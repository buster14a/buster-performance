import sys,collections
ix=[l.rstrip('\n').split('\t') for l in open('index.txt')]
rd=lambda n:[l.rstrip('\n').split(' ',2) for l in open(n+'.txt')]
cl=rd('clang')
for n in sys.argv[1:]:
    o=rd(n); assert len(o)==len(cl)==len(ix)
    miss=collections.Counter(); over=collections.Counter(); crash=0; ex={}
    for x,c,r in zip(ix,cl,o):
        if r[1] not in('0','1'): crash+=1; ex.setdefault('crash',(x,r))
        if c[1]!='0' and r[1]=='0': miss[x[1]]+=1; ex.setdefault(('miss',x[1]),x)
        if c[1]=='0' and r[1]!='0': over[x[1]]+=1; ex.setdefault(('over',x[1]),(x,r[2]))
    print(f'== {n}: accepts invalid {sum(miss.values())}, refuses valid {sum(over.values())}, other exits {crash}')
    print('  invalid accepted:',dict(miss)); print('  valid refused:',dict(over)); 
    for k,v in list(ex.items())[:400]:
        if k=='crash' or k[0]=='over': print('   ',k,v)
