#!/usr/bin/env python3
# typediff.py DIR SET...: the differences between the two readers' types, by what differs
import sys,glob,collections
SIZE,UNS,FLT,PTR,STRUCT=3,4,8,0x70,0x80; ATOMIC,I128,BF,VOID,ARRAY,PUNS=1<<17,1<<18,1<<20,1<<21,1<<22,1<<23
def bf(t): return (t&BF)!=0 and (t&(PTR|STRUCT|VOID|ARRAY))==0
def text(t):
    if bf(t): return f"bit-field of {['8','16','32','64'][t&3]} bits{' unsigned' if t&UNS else ''} [{t:06x}]"
    lv=(t&PTR)>>4; s='struct#%d'%((t&0x1fff00)>>8) if t&STRUCT else None
    if s is None:
        if lv: b=('void' if t&VOID else ['i8','i16','i32','i64'][(t>>19)&3]+('u' if t&PUNS else ''))
        elif t&VOID and not t&3: b='void'
        elif t&I128: b='i128'
        elif t&FLT: b='float' if t&3==2 else 'double' if t&3==3 else 'ld'
        else: b=['i8','i16','i32','i64'][t&3]+('u' if t&UNS else '')
        s=b
    return s+'*'*lv+('[]' if t&ARRAY else '')+(' atomic' if (t&ATOMIC) and not t&STRUCT else '')+f' [{t:06x}]'
ops={}
def group(w,op,a,b):
    if bf(a)!=bf(b): return 'one keeps the bit-field'
    if (a^b)==ATOMIC and not a&STRUCT: return 'one keeps _Atomic'
    if (a^b)==ARRAY: return 'one keeps the array, the other has the pointer'
    if (a&PTR)and(b&PTR): return 'pointers to other types'
    if ((a&PTR)!=0)!=((b&PTR)!=0): return 'pointer or not'
    if (a|b)&STRUCT: return 'struct'
    if (a&FLT)!=(b&FLT): return 'floating or not'
    if (a&3)!=(b&3): return 'another size'
    if (a&UNS)!=(b&UNS): return 'signed or not'
    return 'other'
g=collections.Counter(); ex=collections.defaultdict(collections.Counter); where={}
for st in sys.argv[2:]:
    for f in glob.glob(f'{sys.argv[1]}/{st}.*.tsv'):
        for l in open(f):
            c=l.rstrip('\n').split('\t')
            if c[0]!='diff' or c[1]!='0': continue
            w,op,a,b,n=c[2],int(c[3]),int(c[4],16),int(c[5],16),int(c[6]); k=group(w,op,a,b); g[k]+=n; e=(w,op,text(a),text(b)); ex[k][e]+=n; where[e]=(c[7],c[8],c[9])
for k,n in g.most_common():
    print(f'{n:6d}  {k}')
    for e,m in ex[k].most_common(6): print(f"          {m:5d}  {e[0]} op {e[1]:3d}: -O0 {e[2]:34s} B1 {e[3]:34s} {' '.join(where[e])}")
