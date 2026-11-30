#!/bin/bash
# Build each mutant in /home/user/buster-mut and run test-ir-optimize; log failures per mutant.
S=/tmp/claude-0/-home-user/5e3285ec-5270-5e2d-a2b3-0ebfd603a862/scratchpad
cd /home/user/buster-mut
F=src/buster/compiler/ir_optimize_memory.c
cp $F $S/mut-original.c
count=$(python3 -c "exec(open('$S/mutants.py').read()); print(len(mutants))")
for k in $(seq 0 $((count - 1))); do
    cp $S/mut-original.c $F
    name=$(python3 -c "
exec(open('$S/mutants.py').read())
name, old, new = mutants[$k]
s = open('$F').read()
assert s.count(old) == 1, name
open('$F', 'w').write(s.replace(old, new, 1))
print(name)")
    ./build.sh --config Release > $S/mut-build-$k.log 2>&1 || { echo "$name: build failed" >> $S/mutants.log; continue; }
    result=$(timeout 1200 ./build/compiler test-ir-optimize 2>&1 | tail -1)
    echo "$name: $result" >> $S/mutants.log
done
cp $S/mut-original.c $F
echo "mutants done" >> $S/mutants.log
