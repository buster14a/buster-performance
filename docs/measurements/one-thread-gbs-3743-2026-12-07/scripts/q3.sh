#!/bin/bash
D=~/buster-fast-bench/3743-opencode-gbs
cd $D; mkdir -p results
export EXCLUSIVE_OWNER=opencode-fable-3743-research EXCLUSIVE_TITLE="one-thread GB/s research on main 86ddcaf3b" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
X=~/buster-fast-bench/exclusive.sh
O=/dev/shm/opencode-gbs/o; t=$'\t'
while [ ! -f results/q2.done ]; do sleep 5; done
mkdir -p $O/empty $O/lua1 $O/musl1
: > $O/empty/e.c
for i in $(seq 100); do echo "$O/empty${t}-c${t}e.c${t}-o${t}e.o"; done > lists/empty.list
# every unit of a corpus in one process, on one lane (objects in the working directory, as clang names them)
awk -F'\t' -v d=$O/lua1 'BEGIN {printf "%s\t--lanes\t1\t-std=gnu99\t-DLUA_COMPAT_5_3\t-DLUA_USE_LINUX\t-c", d} {printf "\t%s", $6} END {print ""}' lists/lua.list > lists/lua1.list
python3 - <<'PY'
import os
d = '/dev/shm/opencode-gbs/o/musl1'
seen = set(); units = []; flags = None
for line in open('lists/muslw.list'):
    f = line.rstrip('\n').split('\t')
    o = f.index('-o'); src = f[o - 1]
    if flags is None: flags = f[1:o - 2]
    b = os.path.basename(src)
    if b in seen: continue
    seen.add(b); units.append(src)
open('lists/musl1.list', 'w').write('\t'.join([d, '--lanes', '1'] + flags + ['-c'] + units) + '\n')
# the same units a process each, for the comparison
out = []
for line in open('lists/muslw.list'):
    f = line.rstrip('\n').split('\t'); o = f.index('-o')
    if f[o - 1] in units: out.append(line)
open('lists/muslu.list', 'w').write(''.join(out))
print('musl units with distinct names', len(units))
PY
$X ./stat.sh empty 10 > results/stat-empty.txt 2>&1
$X ./stat.sh lua1 20 bails > results/stat-lua1.txt 2>&1
$X ./stat.sh muslu 5 bails > results/stat-muslu.txt 2>&1
$X ./stat.sh musl1 5 bails > results/stat-musl1.txt 2>&1
S=$D/corpus/sqlite
B=$D/buster/build/compiler
$X taskset -c 3 $B benchmark-lexer $S/sqlite3.c > results/bench-lexer.txt 2>&1
$X taskset -c 3 $B benchmark-refinement $S/sqlite3.c > results/bench-refinement.txt 2>&1
$X taskset -c 3 $B benchmark-parser -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$S $S/sqlite3.c > results/bench-parser.txt 2>&1
$X taskset -c 3 $B benchmark-preprocessor -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$S $S/sqlite3.c > results/bench-preprocessor.txt 2>&1
$X ./prof.sh empty 30 > results/prof-empty.txt 2>&1
echo Q3-DONE > results/q3.done
