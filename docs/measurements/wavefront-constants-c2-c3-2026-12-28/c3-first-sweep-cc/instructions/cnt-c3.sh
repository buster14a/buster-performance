cd ~/buster-fast-bench/claude-6202-c3-sweep-b998de366db695a3
L=$(ls -d $PWD/wavefront-inputs/lua/src)
for f in $L/*.c $PWD/wavefront-inputs/corpus/sqlite/*/sqlite3.c $PWD/wavefront-inputs/corpus/sqlite/sqlite3.c; do [ -f $f ] || continue; for arm in base head; do
 perf stat -x, -e instructions:u,branch-misses:u,instructions:k $arm/p0/buster-cc -c -w -I$L $f -o /dev/shm/c3cnt.o 2>&1 | awk -F, -v n="$arm $(basename $f)" '{s=s" "$1} END{print n, s}'
done; done
for f in mg/*.c; do for arm in base head; do perf stat -x, -e instructions:u,branch-misses:u,instructions:k $arm/p0/buster-cc -c -w $f -o /dev/shm/c3cnt.o 2>&1 | awk -F, -v n="$arm $(basename $f)" '{s=s" "$1} END{print n, s}'; done; done; echo done
