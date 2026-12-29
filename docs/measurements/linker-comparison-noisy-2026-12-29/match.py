import re,glob
P='/tmp/claude-0/s/161655274137/scratchpad/lk/'; L=['hello','hello static','SQLite -g','C++ -g','static-pie']
for c in '53ee43e64 7d8c54e7a e0c6b1fbe 0800396d6 d1e076509 19021edce b9646c7a4'.split():
    t=open(P+f'same-{c}.txt').read().split('\n'); ch=[l.strip() for l in t if re.fullmatch(r'    [A-Za-z_][\w.]*',l)]
    ran=[set(open(P+f'tr/{c}-{i}').read().split()) for i in range(1,6)]
    print(c,len(ch),'changed |',' | '.join(f"{n}: {len([x for x in ch if x in r])}" for n,r in zip(L,ran))); 
    if len(ch)<12: print('     run by SQLite:',[x for x in ch if x in ran[2]],' not run:',[x for x in ch if not any(x in r for r in ran)])
