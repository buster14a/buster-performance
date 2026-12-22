#!/bin/bash
# run.sh NAME WFCC : compares WFCC's results with clang's over the 4 parts
one() { p=$1; [ -f s$p.c ] || { python3 gen.py $p 4 > s$p.c; }
  [ -f ref$p.txt ] || { clang -O0 -w s$p.c -o ref$p -lm && ./ref$p > ref$p.txt; }
  $3 -c s$p.c -o $2-$p.o > $2-$p.log 2>&1 || { echo "part $p: compile failed"; head -3 $2-$p.log; exit 1; }
  clang -w -no-pie $2-$p.o -o $2-$p && ./$2-$p > $2-$p.txt; echo "part $p exit $? lines $(wc -l < $2-$p.txt)"; }
for p in 0 1 2 3; do one $p $1 $2 & done; wait
python3 - $1 <<'P'
import sys, collections
tot=bad=0; by=collections.Counter(); ex={}; all_=collections.Counter()
for p in range(4):
    nm=dict(l.rstrip('\n').split('\t') for l in open(f'names{p}.txt'))
    a=dict(l.split(' ',1) for l in open(f'ref{p}.txt')); b=dict(l.split(' ',1) for l in open(f'{sys.argv[1]}-{p}.txt') if ' ' in l)
    for k,v in a.items():
        d=nm[k]; ty=d.split(' ')[0] if not d.startswith(('signed','unsigned')) else ' '.join(d.split(' ')[:2]); tot+=1; all_[ty]+=1
        if b.get(k)!=v: bad+=1; by[ty]+=1; ex.setdefault(ty,[]).append((d,v.strip(),str(b.get(k)).strip()))
print('total',tot,'wrong',bad)
for t in all_: print(f'{t:16} {by[t]:6} of {all_[t]}')
with open(sys.argv[1]+'.bad','w') as f:
    for t in ex:
        for d,v,w in ex[t]: f.write(f'{d}\t{v}\t{w}\n')
P
