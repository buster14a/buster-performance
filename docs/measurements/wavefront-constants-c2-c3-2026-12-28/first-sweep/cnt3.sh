cd ~/buster-fast-bench/claude-6202-c2-sweep-b0d3896968cff7ee
for f in $PWD/wavefront-inputs/c-testsuite/tests/single-exec/*.c; do for arm in base head; do
 perf stat -x, -e instructions:u,cycles:u $arm/p0/buster-cc -c -w $f -o /dev/shm/c2cnt.o 2>&1 | awk -F, -v n="$arm $(basename $f)" '{s=s" "$1} END{print n, s}'
done; done
