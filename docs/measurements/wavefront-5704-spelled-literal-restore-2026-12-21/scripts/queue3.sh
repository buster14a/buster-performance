#!/usr/bin/env bash
# queue3.sh: the experiment's driver with its mode taken from its name, and the A/B on both units, a lock hold each.
cd ~/buster-fast-bench/5704-claude
rm -rf exp && mv exp.new exp && ./lock.sh ./build.sh exp exp || { echo "exp build failed"; exit 1; }
cp cc-stock cc-stk
./lock.sh ./ab2.sh raddbg 15 5 ab2 m00 stk m01 m02 m04 m16 m18 || echo "ab failed"
./lock.sh ./ab2.sh sqlite 15 15 ab2 m00 stk m01 m02 m04 m16 m18 || echo "ab failed"
echo "queue3 done"
