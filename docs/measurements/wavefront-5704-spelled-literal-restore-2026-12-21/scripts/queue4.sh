#!/usr/bin/env bash
# queue4.sh: where the in-register walk's cycles go: profiles of both walks, and branch counts for both. A lock hold each.
cd ~/buster-fast-bench/5704-claude
./lock.sh ./profile2.sh raddbg 200 m16 400009 || echo "profile failed"
./lock.sh ./profile2.sh raddbg 200 m00 400009 || echo "profile failed"
EVENTS=cycles:u,instructions:u,branch-misses:u,branches:u ./lock.sh ./ab2.sh raddbg 9 5 br m00 m16 || echo "ab failed"
echo "queue4 done"
