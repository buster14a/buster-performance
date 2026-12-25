# show.py DIR UNIT FUNCTION BLOCK...: the code of some blocks, with causes and values
import sys; S='/tmp/claude-0/s/038137940478/scratchpad'; sys.path.insert(0,S+'/step0')
from check import *
d,unit,name=sys.argv[1:4]; want=set(map(int,sys.argv[4:]))
for f in read_dump(d+'/'+unit+'.dump',d+'/'+unit+'.o'):
    if f.name==name:
        for b in f.order:
            if b in want:
                off,depth,term,so,sc=f.blocks[b]; print('b%d depth %d -> %s   from %s'%(b,depth,[f.src[e][1] for e in range(so,so+sc)],sorted({s for e,(s,t) in f.src.items() if t==b})))
                for o in f.ops:
                    w=o.where; e=w-f.nb if w>=f.nb else -1; e=e-f.ne if e>=f.ne else e
                    if w==b or (e>=0 and f.src[e][0]==b):
                        for a,x,r,ww in o.text: print('   %6x %-9s %-7s %6d  %s'%(a,'' if w==b else 'e%d'%e,CAUSE[o.cause][:7] if o.cause else 'fold' if o.flags&0x40 else '',o.val,x[:70]))
