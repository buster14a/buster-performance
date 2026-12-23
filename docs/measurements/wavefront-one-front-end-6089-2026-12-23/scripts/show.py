import collections,sys
rows=[l.rstrip('\n').split('\t') for l in open(sys.argv[1]+'/results.tsv')][1:]
for col,n in ((6,'cc'),(7,'opt')):
    first={}
    for r in rows:
        if r[col] not in ('right','refused') and r[0] not in first: first[r[0]]=r
    c=collections.Counter((r[2],r[3]) for r in first.values()); ex={}
    for r in first.values(): ex.setdefault((r[2],r[3]),[]).append(r[1]+(' [O0 code]' if 'by -O0' in r[col] else ''))
    print(f'== {n}: {len(first)} wrong cells'); 
    for k,v in c.most_common(): print(f'{v:5d}  {k[0]:32s} -> {k[1]:32s} {"; ".join(ex[k][:5])}'[:230])
