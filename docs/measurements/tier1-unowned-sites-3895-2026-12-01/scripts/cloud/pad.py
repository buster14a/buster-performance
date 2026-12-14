import sys,os,hashlib
# pad.py SDIR OUTDIR ORDER: SDIR's .s files with each function moved by K bytes of NOPs after its alignment, K from 0 to
# 63 hashed from ORDER, the file and the function's name (order 0: none). Every revision gets the same K in one order,
# so a change's code shift lands at a random alignment across orders rather than at one fixed offset (buster#3895).
sdir,odir,order=sys.argv[1],sys.argv[2],int(sys.argv[3]); os.makedirs(odir,exist_ok=True)
for n in sorted(os.listdir(sdir)):
    lines=open(f'{sdir}/{n}').read().split('\n'); out=[]; typed=None
    for ln in lines:
        if ln.startswith('\t.type ') and ln.endswith('@function'): typed=ln.split()[1].rstrip(',')
        if typed is not None and ln==typed+':':
            k=0 if order==0 else hashlib.sha256(f'{order}:{n}:{typed}'.encode()).digest()[0]%64
            if k: out.append(f'\t.nops {k}')
            typed=None
        out.append(ln)
    open(f'{odir}/{n}','w').write('\n'.join(out))
