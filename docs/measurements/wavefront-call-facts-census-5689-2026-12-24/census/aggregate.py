# aggregate.py: SUM and TOTAL lines of all units, as tables
import glob,collections
sets={'sqlite3.c':'out/sqlite3','lnk.c':'out/lnk','radbin_main.c':'out/radbin','raddbg_main.c':'out/raddbg','lvm.c':'out/lua/lvm','all of Lua':'out/lua/*','musl, 1,336 units':'out/musl/*'}
tot={}; data={}
for n,g in sets.items():
    for way in ('pre','post'):
        d=collections.defaultdict(lambda:[0]*11); t=collections.Counter()
        fs=glob.glob(f'{g}.{way}.tsv'); assert fs,(g,way)
        for f in fs:
            for l in open(f):
                v=l.rstrip('\n').split('\t')
                if v[0]=='SUM':
                    for i,x in enumerate(v[4:]): d[v[2],v[3]][i]+=int(x)
                elif v[0]=='TOTAL':
                    for x in v[2:]: k,y=x.split('='); t[k]+=int(y)
        data[n,way]=d; tot[n,way]=t
print('| | | rows | functions with code | inner | with one call | their parameters | calls of them | calls through a pointer |\n| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
for n in sets:
    for way in ('pre','post'):
        t=tot[n,way]; r=data[n,way]['constants','shown'][0]
        print(f'| {n if way=="pre" else ""} | {"before" if way=="pre" else "after"} | {r:,} | {t["functions"]:,} | {t["inner"]:,} | {t["once"]:,} | {t["params"]:,} | {t["inner_calls"]:,} | {t["pointer_calls"]:,} |')
parts=['constants','callbacks','addresses of data','small ranges','non-null','returned facts','all together','all, and fields of structures passed','ceiling: no pointer parameter is null']
for way in ('pre','post'):
    print(f'\n### {"Before" if way=="pre" else "After"} inlining: rows gone, share of all rows, and weighted\n\n| | '+' | '.join(sets)+' |\n| --- |'+' ---: |'*len(sets))
    for p in parts:
        for b in ('shown','fixed point'):
            if p.startswith('ceiling') and b=='shown': continue
            print(f'| {p}{", "+b if not p.startswith("ceiling") else ""} | '+' | '.join((lambda s:f'{s[2]:,} ({100*s[2]/s[0]:.2f}%; {100*s[3]/s[1]:.2f}%)')(data[n,way][p,b]) for n in sets)+' |')
    print('| pointer calls that become direct, fixed point | '+' | '.join(str(data[n,way]['callbacks','fixed point'][7]) for n in sets)+' |')
