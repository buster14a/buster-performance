import sys,re,glob,collections,math
R=sys.argv[1]; A,B=sys.argv[2:4]
for u in sys.argv[4].split(','):
    for e in ('ex_ret_brn_misp','ic_tag_hit_miss.instruction_cache_miss','cycles'):
        D={}
        for a in (A,B):
            c=collections.Counter(); pads=[]
            for f in sorted(glob.glob(f'{R}/{u}.{e}.{a}.p*.txt')):
                t=0
                for l in open(f):
                    m=re.match(r'\s*[\d.]+%\s+(\d+)\s+(\S+)\s+\[(.)\] (\S+)',l)
                    if m and m.group(2).startswith(a+'-p') and m.group(3)=='.': n=re.sub(r'\.\d+$','',m.group(4)); c[n]+=int(m.group(1)); t+=int(m.group(1))
                pads.append(t)
            D[a]=(c,pads)
        a,b=D[A][0],D[B][0]; ta,tb=sum(a.values()),sum(b.values())
        if not ta: print(u,e,'none'); continue
        print(f'{u} {e}: {ta} -> {tb} ({100*(tb/ta-1):+.2f}%) per pad {[round(100*(y/x-1),2) for x,y in zip(D[A][1],D[B][1])]}')
        k=sorted(set(a)|set(b),key=lambda n:-(b[n]-a[n]))
        f=lambda n:f'{n}:{b[n]-a[n]:+d}({(b[n]-a[n])/math.sqrt(max(a[n]+b[n],1)):.0f}s)'
        print('  +',' '.join(f(n) for n in k[:26])); print('  -',' '.join(f(n) for n in k[::-1][:20]))
