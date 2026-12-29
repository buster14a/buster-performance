# groups.py DIR FILE RUNS A B N: the same as warm.py's fold, summed by groups; prints the N largest changes too
import sys,re
sys.argv_saved=sys.argv[:]
D,F,R,A,B=sys.argv[1:6]
src=open('/tmp/claude-0/s/459211951832/scratchpad/tools/warm.py').read().split('def fold')[0].split('K=200.003')[0]
import subprocess,bisect,collections,statistics as st
t=collections.defaultdict(collections.Counter)
for l in open(F):
    c,ip,n=l.split()
    if re.search(r'-p\d+$',c): t[c][int(ip,16)]+=int(n)
K=200.003/int(R); ps=sorted({int(c.rsplit('-p',1)[1]) for c in t})
exec('def fold'+open('/tmp/claude-0/s/459211951832/scratchpad/tools/warm.py').read().split('def fold')[1].split('if len(sys.argv)')[0])
x,y=fold(A),fold(B)
new=set(y)-set(x)
g=collections.Counter()
for f in set(x)|set(y):
    d=y[f]-x[f]
    k='kernel' if f=='[kernel]' else 'new functions' if f in new else 'typer/type' if re.search(r'infer|_type_|convert|modifiable',f) else 'preprocessor' if re.search(r'_pp_|lex|intern|warp|directive|tile|define|macro|_fs_|scan_string|if_dead',f) else 'lowering (hot)' if x[f]>400 else 'lowering (others)'
    g[k]+=d
print({k:round(v) for k,v in g.items()},'total',round(sum(g.values())))
print('new:',', '.join(f'{f} {y[f]:.0f}' for f in sorted(new,key=lambda f:-y[f])[:24]))
