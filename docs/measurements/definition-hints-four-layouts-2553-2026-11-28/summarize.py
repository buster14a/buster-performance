import gzip
import sys
from collections import Counter
from pathlib import Path
root=Path(sys.argv[1])
families={'edge_moves':'ehx','edge_stores':'Tt','edge_reloads':'Uu','spills':'S','reloads':'L','call_saves':'C','call_restores':'R'}
print('bytes\tprogram\tcategory\tbase\thead\tdelta')
increase=[]
for pad in (0,16,32,48):
    for group in ('speedtest1','lua'):
        totals={}
        for side in ('base','head'):
            origins=Counter()
            for name in (['speedtest1'] if group=='speedtest1' else ['calls','closures','strings','arithmetic','tables']):
                with gzip.open(root/f'{side}-{pad}-{name}.tsv.gz','rt') as f:
                    flags=[]
                    for line in f:
                        fields=line.rstrip().split('\t')
                        if fields[0]=='#check':
                            assert fields[1:] == ['unmatched','0'], fields
                            flags.append(fields[1])
                        elif fields[0]=='#total':
                            origins['#','total']+=int(fields[1])
                        elif not fields[0].startswith('#'):
                            function,tag,op,value=fields
                            origins[function,tag]+=int(value)
                    assert flags==['unmatched']
            totals[side]=origins
        for family,kinds in [*families.items(),('all','')]:
            b,h=[sum(v for (_,k),v in totals[s].items() if (k=='total' if family=='all' else k in kinds)) for s in ('base','head')]
            print(pad,group,family,b,h,h-b,sep='\t')
        for f,k in (totals['base']|totals['head']):
            if k in 'SLTtUuCR' and (d:=totals['head'][f,k]-totals['base'][f,k])>0:
                increase.append((pad,group,f,k,d))
print('bytes\tprogram\tfunction\torigin\tincrease',file=sys.stderr)
for row in increase:
    print(*row,sep='\t',file=sys.stderr)
