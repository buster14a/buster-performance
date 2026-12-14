import json,collections,sys
ips, sym = sys.argv[1], sys.argv[2]
counts={}
for line in open(ips):
    c,ip=line.split(); counts['0x'+ip]=int(c)
total=sum(counts.values())
byline=collections.Counter(); byfunc=collections.Counter(); inpass=0; top=collections.Counter()
for line in open(sym):
    d=json.loads(line); a=d['Address']; c=counts.get(a,0)
    syms=d['Symbol']
    if not syms: continue
    top[syms[-1]['FunctionName']]+=c
    if any('ir_optimize_memory.c' in f['FileName'] for f in syms):
        inpass+=c
        f0=syms[0]
        byline[(f0['FileName'].split('/')[-1],f0['Line'],f0['FunctionName'])]+=c
        for f in syms:
            if 'ir_optimize_memory.c' in f['FileName']:
                byfunc[f['FunctionName']]+=c; break
print("total samples",total,"in pass",inpass, "%.2f%%"%(100*inpass/total))
for k,v in byfunc.most_common(20): print("%6d %5.1f%% %s"%(v,100*v/inpass,k))
print()
for k,v in byline.most_common(int(sys.argv[3]) if len(sys.argv)>3 else 40): print("%6d %5.1f%% %s:%d %s"%(v,100*v/inpass,k[0],k[1],k[2]))
