import sys,collections
ix=[l.rstrip('\n').split('\t') for l in open('index.txt')]
rd=lambda n:[l.rstrip('\n').split(' ',2) for l in open(n+'.txt')]
cl=rd('clang'); show=int(sys.argv[1])
print('clang accepts',sum(c[1]=='0' for c in cl),'of',len(cl))
for n in sys.argv[2:]:
    o=rd(n); g=collections.defaultdict(list)
    for x,c,r in zip(ix,cl,o):
        if r[1] not in '01': g[('exit '+r[1],x[1])].append(f'{x[3]} = {x[2]}')
        elif (c[1]=='0')!=(r[1]=='0'): g[('INVALID ACCEPTED' if r[1]=='0' else 'valid refused',x[1])].append(f'{x[3]} = {x[2]}'+('' if r[1]=='0' else ' ['+r[2].split('error: ')[-1][:50]+']'))
    print('==',n)
    for k,v in sorted(g.items()): print('  ',k,len(v),'; '.join(v[:show]))
