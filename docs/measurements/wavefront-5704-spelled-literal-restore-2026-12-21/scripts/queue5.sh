#!/usr/bin/env bash
# queue5.sh: the batched eight-wide decode (m32) against the stock walk (m00) and the four-wide decode (m16). A lock hold each.
cd ~/buster-fast-bench/5704-claude
rm -rf exp && mv exp.new exp && ./lock.sh ./build.sh exp exp || { echo "exp build failed"; exit 1; }
./lock.sh ./ab2.sh raddbg 15 5 ab3 m00 m16 m32 || echo "ab failed"
./lock.sh ./ab2.sh sqlite 15 15 ab3 m00 m16 m32 || echo "ab failed"
./lock.sh ./profile2.sh raddbg 200 m32 400009 || echo "profile failed"
./lock.sh ./profile2.sh sqlite 600 m32 400009 || echo "profile failed"
./lock.sh ./profile2.sh sqlite 600 m00 400009 || echo "profile failed"
echo "queue5 done"
