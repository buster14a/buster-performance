#!/bin/bash
# st.sh: #4363, the counters behind the simd rows: main (m4), the directive numbers (d1) and the same with one hash
# a name (n2), `perf stat` of benchmark-assembler on CPU 2. Each turn under the lock, order alternating by round.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-4363 EXCLUSIVE_TITLE='assembler directives by number' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4363
L=~/buster-fast-bench/exclusive.sh
mkdir -p st
cat > st/turn.sh <<'TURN'
#!/bin/bash
# turn.sh ORDER WORKLOAD FUNCTIONS: the counters of one benchmark run by each compiler in ORDER.
for c in $1; do
    perf stat -x, -e instructions:u,cycles:u,branches:u,branch-misses:u,L1-icache-load-misses:u,L1-dcache-load-misses:u -o st/stat.tmp taskset -c 2 ./compiler-$c benchmark-assembler --workload $2 --functions $3 > st/run.tmp 2>&1
    echo "$c $2 $3 $(tail -1 st/run.tmp) | $(grep -v '^#' st/stat.tmp | grep -v '^$' | cut -d, -f1,3 | tr '\n' ' ')" >> st/stat.txt
done
TURN
chmod +x st/turn.sh
: > st/stat.txt
for round in 1 2 3 4; do
    if [ $((round % 2)) = 1 ]; then order="m4 d1 n2"; else order="n2 d1 m4"; fi
    for w in simd registers; do
        for n in 16 1024; do $L ./st/turn.sh "$order" $w $n; done
    done
done
echo done > st.done
