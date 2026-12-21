#!/usr/bin/env bash
# queue6.sh: main (2bca995) against the branch, four placements each: user cycles on three units, wall time on two. A lock hold each.
cd ~/buster-fast-bench/5704-claude
./lock.sh ./mkfinal.sh fbase b || { echo "base build failed"; exit 1; }
./lock.sh ./mkfinal.sh fhead h || { echo "head build failed"; exit 1; }
CLANG=/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
./lock.sh "$CLANG" -O2 -Wall -Wextra -Werror fhead/tools/wavefront/wf_bench.c -o wf_bench -lm || { echo "wf_bench build failed"; exit 1; }
./lock.sh ./wf_bench --check-placements cc-b00 cc-b16 cc-b32 cc-b48 || echo "placements collide (base)"
./lock.sh ./wf_bench --check-placements cc-h00 cc-h16 cc-h32 cc-h48 || echo "placements collide (head)"
./lock.sh ./ab3.sh raddbg 15 5 fin b00 h00 b16 h16 b32 h32 b48 h48 || echo "ab failed"
./lock.sh ./ab3.sh sqlite 15 15 fin b00 h00 b16 h16 b32 h32 b48 h48 || echo "ab failed"
./lock.sh ./ab3.sh radbin 15 10 fin b00 h00 b16 h16 b32 h32 b48 h48 || echo "ab failed"
./lock.sh ./wall.sh raddbg 31 b00 h00 || echo "wall failed"
./lock.sh ./wall.sh sqlite 31 b00 h00 || echo "wall failed"
echo "queue6 done"
