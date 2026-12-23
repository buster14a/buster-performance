import re,sys,glob,collections
pads=[0,528,1056,1584,2112,2640,3168,3696]; D=sys.argv[1]; T=collections.OrderedDict()
for p in pads:
    c=None
    for l in open(f'{D}/pad{p}.log',errors='replace'):
        m=re.match(r'wavefront-corpus (\S+)',l)
        if m:c=m[1];inm=False
        if l.startswith('copies |'):inm=True
        m=re.match(r'\s+(head|main-again)\s.*to main: after itself ([\d.]+)',l)
        if m and inm:T.setdefault(c,{}).setdefault(m[1],[]).append(float(m[2]))
        m=re.search(r"main's copies spread ([\d.]+)%",l)
        if m:T[c].setdefault('spread',[]).append(float(m[1]))
g=lambda v:__import__('math').exp(sum(map(__import__('math').log,v))/len(v))
print('| corpus | '+' | '.join(f'p{p}' for p in pads)+' | mean | main again, mean | main copies\' spread, max |\n|'+' --- |'*12)
for c,d in T.items(): print(f"| {c} | "+' | '.join(f'{x:.4f}' for x in d['head'])+f" | **{g(d['head']):.4f}** | {g(d['main-again']):.4f} | {max(d['spread']):.2f}% |")
