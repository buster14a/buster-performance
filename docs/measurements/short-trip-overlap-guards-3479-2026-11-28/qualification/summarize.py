from pathlib import Path
from statistics import geometric_mean
import sys

root=Path(sys.argv[1] if len(sys.argv)>1 else 'receipts')
controls={'dot_f32','prefix_sum_i32','histogram_u8','find_u8','crc32_table','fnv1a'}

def read(p):
    values={}
    for row in p.read_text().splitlines():
        kernel,length,repeats,seconds,timing,digest=row.split()
        assert int(repeats)>0 and float(seconds)>0 and float(timing)>0
        values[kernel,int(length)]=float(timing),digest
    return values

print('target\tworkload\tlength\tkernels\treference\tgeomean_candidate_over_reference\tmin_ratio\tmax_ratio')
for arch in ['znver5','x86-64']:
    for prog in ['short','harness']:
        variants={k:read(root/f'{prog}-{k}-{arch}.tsv') for k in ['clang','scalar','baseline','group'] if (root/f'{prog}-{k}-{arch}.tsv').exists()}
        if 'clang' not in variants or 'group' not in variants:
            continue
        h=variants['group']
        assert len(h)==(625 if prog=='short' else 25)
        for side,b in variants.items():
            assert set(h)==set(b) and all(v[1]==h[k][1] for k,v in b.items())
            if side=='group':continue
            lengths=sorted({k[1] for k in h}) if prog=='short' else [None]
            for n in lengths:
                ratios=[h[k][0]/v[0] for k,v in b.items() if k[0] not in controls and (n is None or n==k[1])]
                assert len(ratios)==19
                print(arch,prog,'8KB' if n is None else str(n),19,side,f'{geometric_mean(ratios):.6f}',f'{min(ratios):.6f}',f'{max(ratios):.6f}',sep='\t')
