# rules.py DIR: the wrong cells by the rule behind them, and for each place how many of its cells are wrong
import collections,sys,re
b=sys.argv[1]+'/'; cells=[l.rstrip('\n').split('\t') for l in open(b+'cells.tsv')]
rows=[l.rstrip('\n').split('\t') for l in open(b+'results.tsv')][1:]
def rule(r):
    name,src,place=r[1],r[2],r[3]
    if place=='builtin': return "a builtin's argument isn't converted to its parameter (#5996)"
    if '_Atomic' in src and 'unary' in src: return '`-` on an `_Atomic` object (#5853)'
    if src=='unary': return '`-` and `~` on a `_Bool` (#5839)'
    if place.startswith('compound'): return "a compound assignment isn't done in the common type (#6060)"
    if place=='?: arm': return "the arms of `?:` aren't converted (#6181)"
    if '_Atomic' in src or '_Atomic' in place: return '`_Atomic _Bool` (#6186)'
    return '?'
for col,n in ((6,'buster-wf-cc'),(7,'buster-wf-opt -O2')):
    first={}
    for r in rows:
        if r[col] not in ('right','refused'): first.setdefault(r[0],r)
    c=collections.Counter(rule(r) for r in first.values()); print(n,len(first)); 
    for k,v in c.most_common(): print('   ',v,k)
    p=collections.Counter(r[3] for r in first.values()); print('    by place:',dict(p.most_common()))
print('cells by place:',dict(collections.Counter(c[3] for c in cells).most_common()))
