cd ~/buster-fast-bench/claude-6202-c2-sweep-b0d3896968cff7ee
F=$(ls $PWD/wavefront-inputs/c-testsuite/tests/single-exec/*.c)
for round in 1 2 3; do for pad in p0 p1056 p2112 p3168; do for arm in base head; do
 cp $arm/$pad/buster-cc /dev/shm/c2cc-$arm-$round
 perf stat -x, -e instructions:u,cycles:u,instructions:k,cycles:k taskset -c 2 /dev/shm/c2rep 5 /dev/shm/c2cc-$arm-$round $F 2>&1 | awk -F, -v n="$pad $arm" '{s=s" "sprintf("%.1f",$1/1100)" ("$5")"} END{print n, s}'
done; done; done; rm -f /dev/shm/c2cc-*
