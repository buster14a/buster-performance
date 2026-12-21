#!/usr/bin/env bash
# queue2.sh: the experiment's build and the A/B of its modes on both units, a lock hold each.
cd ~/buster-fast-bench/5704-claude
./lock.sh ./mkexp.sh || { echo "exp build failed"; exit 1; }
./lock.sh ./ab.sh raddbg 9 5 ab1 stk m00 m01 m02 m04 m16 m18 || echo "ab failed"
./lock.sh ./ab.sh sqlite 9 15 ab1 stk m00 m01 m02 m04 m16 m18 || echo "ab failed"
echo "queue2 done"
