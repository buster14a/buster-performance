#!/bin/bash
# mutants.sh: plants one fault at a time in the driver's defaults, in a worktree, and counts the tests' failures
cd /home/user/buster && [ -d build/5841/mut ] || git worktree add -q --detach build/5841/mut HEAD
export BUSTER_TOOLCHAIN=path
cd build/5841/mut && git -C /home/user/buster diff > ../head.diff && git checkout -q . && git apply ../head.diff && git add -A
F=src/buster/compiler/foreign_driver.c
try() { git checkout -q -- $F; python3 - "$2" "$3" <<'PY'
import sys
p='src/buster/compiler/foreign_driver.c'; t=open(p).read(); a,b=[s.encode().decode('unicode_escape') for s in sys.argv[1:3]]
assert t.count(a)==1,(t.count(a),a); open(p,'w').write(t.replace(a,b))
PY
./build.sh > ../t/mut-$1.build 2>&1 || { echo "$1: doesn't build"; return; }
./build/compiler test-foreign > ../t/mut-$1.log 2>&1; echo "$1: exit $?, $(grep -E '[1-9][0-9]* failures' ../t/mut-$1.log | tr '\n' ';')"; }
try merge-off '        .merge_strings = true,\n' ''
try pool-off '        .dedup_unwind = true,\n' ''
try relink-refuses-default 'dedup_asked || merge_asked ||' 'driver->dedup_unwind || driver->merge_strings ||'
try relink-takes-both '(driver->gc || dedup_asked || merge_asked ||' '(driver->gc ||'
try no-merge-ignored '            driver->merge_strings = merge_asked;\n' ''
try asked-is-sticky 'merge_asked = strcmp(argument, "--merge-strings") == 0;' 'merge_asked = merge_asked || strcmp(argument, "--merge-strings") == 0;'
echo finished
