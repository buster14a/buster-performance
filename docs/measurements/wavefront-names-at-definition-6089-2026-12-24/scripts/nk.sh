#!/bin/bash
# nk.sh DRIVER: the names check over SQLite, Lua, musl, c-testsuite, the value and names fixtures, and RAD
S=/tmp/claude-0/s/895168080754/scratchpad; D=$1; C=/home/user/buster/build/one-reader; R=/home/user/buster-performance/docs/measurements/wavefront-one-front-end-6089-2026-12-23/scripts; O=$S/nkout; rm -rf $O; mkdir -p $O
export D S O NK=v
one() { f=$1; $D -O2 -w $2 -I$(dirname $f) -c $f -o /dev/null 2>&1 | grep "^nk:" ; }
export -f one
sum() { awk -v n="$1" '/names read/{a+=$2; b+=$5; c+=$7; u+=1; next} {print > "/dev/stderr"} END{printf "%-12s %6d units %9d names, %d differ, %d with other bits\n",n,u,a,b,c}' 2>$O/$1.txt; }
one $C/corpus3/sqlite/sqlite3.c | sum sqlite
ls $C/lua/src/*.c | xargs -P4 -I{} bash -c 'one {} -DLUA_USE_POSIX' | sum lua
find $S/wf-inputs/c-testsuite -name '*.c' | xargs -P4 -I{} bash -c 'one {}' | sum c-testsuite
ls ${TREE:-$S/C}/tests/wavefront/values/*.c ${TREE:-$S/C}/tests/wavefront/opt_exec/*.c | xargs -P4 -I{} bash -c 'one {}' | sum fixtures
python3 - <<'P'
import os
S=os.environ['S']; os.makedirs(S+'/nm',exist_ok=True)
for l in open(os.environ.get("TREE",S+"/C")+"/tests/wavefront/names/names.txt"):
    if l.startswith('#') or not l.strip(): continue
    n,e,k,u=l.rstrip('\n').split('|',3); open(f'{S}/nm/{n}.c','w').write(u.replace('\\n','\n')+'\n')
P
ls $S/nm/*.c | xargs -P4 -I{} bash -c 'one {}' | sum names
bash $R/rad.sh $S/rad/raddebugger $S/rad/clanginc $O/rad $D > /dev/null; cat $O/rad/*.log | grep "^nk:" | sum rad
