import sys,re,statistics as st
def tm(v): v=sorted(v); k=len(v)//10; return st.mean(v[k:len(v)-k])
A={};b=None
for l in open(sys.argv[1]):
    if l.startswith('@'): b=l.split()[2]; continue
    m=re.match(r'link-foreign: ([\d.]+) ms',l)
    if m: A.setdefault('TOTAL',{}).setdefault(b,[]).append(float(m[1])); continue
    m=re.match(r'  (convert|resolve|write)\s+([\d.]+) ms(.*)',l)
    if m:
        A.setdefault(m[1],{}).setdefault(b,[]).append(float(m[2]))
        for k,v in re.findall(r'([a-z+]+) ([\d.]+)(?= |$)',m[3]): A.setdefault(m[1]+'.'+k,{}).setdefault(b,[]).append(float(v))
print('runs a file',len(next(iter(A['TOTAL'].values()))),'; ms by shift 0 16 32 48 (each two files)')
for k in ('TOTAL','resolve','resolve.symbols','resolve.resolve','convert','convert.sections','convert.names','convert.relocations','convert.exports','write','write.count'):
    r=[]
    for b in ('rb1','rb3'): r.append([[tm(A[k][f'{b}.{p}-{c}']) for c in (1,2)] for p in (0,16,32,48)])
    print(f'{k:20}',*[b+' '+' '.join('/'.join(f'{x:.3f}' for x in f) for f in v) for b,v in zip(('main','head'),r)],f'| mean {st.mean(x for f in r[0] for x in f):.3f} -> {st.mean(x for f in r[1] for x in f):.3f} ({100*(st.mean(x for f in r[1] for x in f)/st.mean(x for f in r[0] for x in f)-1):+.2f}%)')
