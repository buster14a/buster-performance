#!/bin/bash
# The ceilings of two things a compiler can do without changing what it is: headers whose declarations are not
# read (shadow.py), and a process that starts as a small static program does.
D=~/buster-fast-bench/3743-opencode-gbs
cd $D; mkdir -p results
export EXCLUSIVE_OWNER=opencode-fable-3743-research EXCLUSIVE_TITLE="one-thread GB/s research: header and start ceilings" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
X=~/buster-fast-bench/exclusive.sh
T=/dev/shm/opencode-gbs; O=$T/o; t=$'\t'
B=$D/buster/build/compiler
mkdir -p $O/lua $O/muslw $O/sqlite $O/rad $O/none $T/prelude/sqlite $T/prelude/rad
# the preludes again (q4.sh's), then sqlite3.c's and RAD's
python3 - <<'PY'
import os, re
for name in ('lua', 'muslw'):
    out = []
    for line in open('lists/%s.list' % name):
        f = line.rstrip('\n').split('\t')
        i = max(k for k, a in enumerate(f) if a.endswith('.c') and k > 0 and f[k - 1] != '-o')
        src = f[i]; text = open(src, 'rb').read().split(b'\n')
        last = max((k for k, l in enumerate(text) if re.match(rb'\s*#\s*include\b', l)), default=-1)
        prelude = text[:last + 1]; depth = 0
        for l in prelude:
            if re.match(rb'\s*#\s*if', l): depth += 1
            elif re.match(rb'\s*#\s*endif', l): depth -= 1
        if depth != 0: continue
        p = '/dev/shm/opencode-gbs/prelude/%s/%s' % (name, src.replace('/', '_'))
        os.makedirs(os.path.dirname(p), exist_ok=True); open(p, 'wb').write(b'\n'.join(prelude) + b'\n')
        f[i] = p; f.insert(1, '-I' + os.path.dirname(src)); out.append('\t'.join(f) + '\n')
    open('lists/%s-prelude.list' % name, 'w').write(''.join(out))
PY
S=$D/corpus/sqlite
# sqlite3.c's prelude: the headers it enters itself, in order (the entering markers that follow one of its own)
$X bash -c "$B -E -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$S $S/sqlite3.c 2>/dev/null | grep '^# [0-9]* \"' > $T/sqlite.markers"
python3 - <<'PY'
import re
stack = []; out = []; seen = set()
for line in open('/dev/shm/opencode-gbs/sqlite.markers'):
    m = re.match(r'# \d+ "([^"]*)"((?: \d)*)', line)
    if not m: continue
    name, flags = m.group(1), m.group(2).split()
    if '1' in flags:
        if stack and stack[-1].endswith('sqlite3.c') and name not in seen: out.append('#include "%s"\n' % name); seen.add(name)
        stack.append(name)
    elif '2' in flags:
        if stack: stack.pop()
    elif not stack: stack.append(name)
open('/dev/shm/opencode-gbs/prelude/sqlite/prelude.c', 'w').write(''.join(out))
print('sqlite prelude headers', len(out))
PY
echo "$O/sqlite${t}-c${t}-w${t}$T/prelude/sqlite/prelude.c${t}-o${t}$O/sqlite/prelude.o" > lists/sqlite-prelude.list
printf '#include <tmmintrin.h>\n#include <immintrin.h>\n' > $T/prelude/rad/prelude.c
head -1 lists/rad.list | awk -F'\t' -v p=$T/prelude/rad/prelude.c -v o=$O/rad/prelude.o 'BEGIN {OFS = "\t"} {for (i = 1; i <= NF; i++) if ($i ~ /^\.\.\/src\/.*\.c$/) $i = p; else if ($(i - 1) == "-o") $i = o; print}' > lists/rad-prelude.list
for n in lua muslw sqlite rad; do
    $X python3 shadow.py $n lists/$n-prelude.list $B $T/copy $T/shadow
done > results/shadow.txt 2>&1
runs() { case $1 in muslw*) echo 5;; *) echo 20;; esac; }
for n in lua muslw sqlite rad; do
    for arm in copy shadow; do $X ./stat.sh $n-$arm $(runs $n) bails > results/stat-$n-$arm.txt 2>&1; done
done
# a process that does nothing, as the empty unit was timed
printf 'int main(void) { return 0; }\n' > $T/none.c && cc -O2 -static -o $T/none $T/none.c
for i in $(seq 100); do echo "$O/none${t}x"; done > lists/none.list
: > $O/none/e.c
for i in $(seq 100); do echo "$O/none${t}-c${t}e.c${t}-o${t}e.o"; done > lists/empty2.list
COMPILER=$T/none $X ./stat.sh none 10 > results/stat-none.txt 2>&1
$X ./stat.sh empty2 10 > results/stat-empty2.txt 2>&1
echo Q6-DONE > results/q6.done
