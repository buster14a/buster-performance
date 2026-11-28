from collections import defaultdict
from pathlib import Path
from statistics import geometric_mean, median
from hashlib import sha256
import argparse
import re
import subprocess
import sys

def function_code(obj):
    text=subprocess.check_output(['objcopy','--dump-section','.text=/dev/stdout',str(obj),'/dev/null'])
    symbols=subprocess.check_output(['readelf','-sW',str(obj)],text=True)
    result={}
    for row in symbols.splitlines():
        fields=row.split()
        if len(fields)>=8 and fields[3]=='FUNC' and fields[-1].startswith('k_'):
            at,size=int(fields[1],16),int(fields[2])
            assert size>0
            result[fields[-1][2:]]=sha256(text[at:at+size]).hexdigest()
    assert len(result)==25
    return result

ap=argparse.ArgumentParser()
ap.add_argument('measurement',choices=['2755','2829'])
ap.add_argument('root',type=Path)
ap.add_argument('objects',type=Path)
ap.add_argument('output',type=Path)
args=ap.parse_args()
labels=['base-default','head-default','base-unroll','head-unroll']
ratios=[('base-default','head-default'),('base-unroll','head-unroll'),('base-default','base-unroll'),('base-default','head-unroll')]
trials=5 if args.measurement=='2755' else 3
args.output.mkdir(exist_ok=True,parents=True)
summary=(args.output/'per-kernel.tsv').open('w')
aggregates=(args.output/'groups.tsv').open('w')
print('target','pad','kernel','reference','candidate','function_bytes_equal','reference_ns_per_element','candidate_ns_per_element','time_change_pct','reference_cycles_per_element','candidate_cycles_per_element','cycle_change_pct','reference_instructions_per_element','candidate_instructions_per_element','instruction_change_pct',sep='\t',file=summary)
print('target','pad','group','reference','candidate','time_change_pct','cycle_change_pct','instruction_change_pct',sep='\t',file=aggregates)
for arch in ['znver5','x86-64']:
    bodies={}
    for label in labels:
        side,mode=label.split('-')
        name=f'{arch}-{side}_{mode}.full.o' if args.measurement=='2755' else f'{side}-{arch}-{mode}.o'
        bodies[label]=function_code(args.objects/name)
    for pad in [0,16,32,48]:
        file=args.root/f'{arch}-{pad}.tsv'
        if not file.exists():continue
        digests=defaultdict(set);data=defaultdict(dict)
        for row in file.read_text().splitlines():
            label,r,k,n,reps,sec,cycles,ins,digest=row.split()
            assert int(cycles)>0 and int(ins)>0 and float(sec)>0
            work=int(reps)*int(n)
            data[k,label][int(r)]=[float(sec)*1e9/work,int(cycles)/work,int(ins)/work]
            digests[k].add(digest)
        assert len(digests)==25 and len(data)==100 and all(len(d)==trials for d in data.values()) and all(len(d)==1 for d in digests.values())
        controls={'dot_f32','prefix_sum_i32','histogram_u8','find_u8','crc32_table','fnv1a'}
        assert len(set(digests)-controls)==19
        for a,b in ratios:
            g=defaultdict(list)
            for k in digests:
                before,after=data[k,a],data[k,b]
                med=[median(after[i][j]/before[i][j] for i in range(trials)) for j in range(3)]
                g['scalar-controls' if k in controls else 'vectorizable'].append(med)
                out=[arch,pad,k,a,b,str(bodies[a][k]==bodies[b][k]).lower()]
                for j in range(3):out += [f'{median(v[j] for v in before.values()):.6f}',f'{median(v[j] for v in after.values()):.6f}',f'{100*(med[j]-1):+.3f}']
                print(*out,sep='\t',file=summary)
            for group,r in g.items():
                print(arch,pad,group,a,b,*(f'{(geometric_mean(x[j] for x in r)-1)*100:+.3f}' for j in range(3)),sep='\t',file=aggregates)
