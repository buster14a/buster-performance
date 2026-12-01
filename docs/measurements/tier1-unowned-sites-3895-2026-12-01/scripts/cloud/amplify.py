import re,sys,os,collections
# amplify.py CGDIR SDIR OUTDIR K SPEC...: copy SDIR's .s files to OUTDIR, repeating in place (K copies in all) every
# instruction of a site that callgrind's tags name. SPEC is FILE:FUNC:TAGS (e.g. lvm:luaV_finishset:hx). CGDIR holds
# lua.dis (the linked binary's disassembly, by the same compiler) and the five scripts' tag TSVs (#1189's gap.c).
cg,sdir,odir,K=sys.argv[1],sys.argv[2],sys.argv[3],int(sys.argv[4]); specs=[s.split(':') for s in sys.argv[5:]]
counts=collections.defaultdict(int); tags={}
for p in ['calls','tables','strings','arithmetic','closures']:
    for ln in open(f'{cg}/{p}.tsv'):
        if ln.startswith('#ins\t'):
            l=ln.rstrip('\n').split('\t'); counts[l[1],int(l[2],16)]+=int(l[5]); tags[l[1],int(l[2],16)]=l[3]
binfn=collections.defaultdict(list); cur=None
for ln in open(f'{cg}/lua.dis'):
    m=re.match(r'^([0-9a-f]+) <(.*)>:',ln)
    if m: cur=m.group(2); continue
    m=re.match(r'^\s*([0-9a-f]+):\s*(\S+)',ln)
    if m and cur and m.group(2)!='int3': binfn[cur].append(int(m.group(1),16))
os.makedirs(odir,exist_ok=True)
byfile=collections.defaultdict(list)
for f,fn,t in specs: byfile[f].append((fn,t))
for name in os.listdir(sdir):
    lines=open(f'{sdir}/{name}').read().split('\n'); f=name[:-2]
    for fn,t in byfile.get(f,[]):
        start=lines.index(fn+':'); end=next(i for i in range(start,len(lines)) if lines[i].startswith(f'\t.size {fn},'))
        ins=[i for i in range(start+1,end) if lines[i].startswith('\t') and not lines[i].startswith('\t.')]
        addrs=binfn[fn]
        assert len(ins)==len(addrs),(fn,len(ins),len(addrs))
        added=0; n=0; forms=collections.Counter()
        for i,a in zip(ins,addrs):
            if tags.get((fn,a),'') in t and tags.get((fn,a),'')!='' and counts[fn,a]>0:
                text=lines[i]; body=re.sub(r'^\t(\{\w+\}\s*)?','',text)
                m=re.match(r'(\w+)\s+(.*)$',body); op,args=m.group(1),m.group(2)
                parts=[x.strip() for x in re.split(r',\s*(?![^()]*\))',args)]
                dst=parts[-1]; srcs=' '.join(parts[:-1])
                regs=lambda s: set(re.findall(r'%r(\w+?)(?:d|w|b)?\b',s.replace('%e','%r')))
                ok=op in('mov','movl','movq','movzbl','movzwl','movsbl','movswl','movslq','lea','movb','movw') and (not dst.startswith('%') or not (regs(dst)&regs(srcs)))
                ok=ok or (op=='xor' and parts[0]==parts[1])
                assert ok,(fn,hex(a),text)
                lines[i]='\n'.join([text]*K); added+=(K-1)*counts[fn,a]; n+=1; forms[op]+=1
        print(f'{fn}: {n} instructions x{K}, +{added/1e6:.2f} M executed; {dict(forms)}')
    open(f'{odir}/{name}','w').write('\n'.join(lines))
