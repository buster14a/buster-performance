#!/bin/bash
# dn.sh: main 21d11ac55 (m4) against main with #4363's directive numbers (d1): the tests, GNU as's verdict on them,
# the objects each makes of the real inputs, benchmark-assembler's phases at every workload and size and on the real
# inputs, `assemble --timing` on sqlite3 by gcc -O2 -g (the benchmark's arena doesn't hold its line tables), and a
# profile of the change. Each turn runs under the lock on CPU 2, the turn order alternating by round.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-4363 EXCLUSIVE_TITLE='assembler directives by number' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4363
L=~/buster-fast-bench/exclusive.sh
commit=21d11ac55a639571877a5bf275bd033287c77dd4
sed 's/claude-fable-3429/claude-fable-4363/; s/assembler layout relaxation/assembler directives by number/; s|issues/3429|issues/4363|' mkn.sh > mkd4.sh; chmod +x mkd4.sh
[ -f compiler-m4 ] || ./mkd4.sh m4 $commit
[ -f compiler-d1 ] || ./mkd4.sh d1 $commit directives.patch
[ -f compiler-m4 ] && [ -f compiler-d1 ] || { echo build > dn.done; exit 1; }
mkdir -p dn
(cd tree-d1 && $L timeout -k 5 1500 ./build/compiler test-assembler > ../dn/test.log 2>&1; echo "exit $?" >> ../dn/test.log)
(cd tree-d1 && $L timeout -k 5 1500 ./build/compiler test-assembler --cross-check > ../dn/cross-check.log 2>&1; echo "exit $?" >> ../dn/cross-check.log)
inputs="sqlite3-gcc sqlite3-clang-intel lvm-clang sqlite3-gcc-g"
: > dn/objects.txt
for i in $inputs; do
    rm -f dn/$i.m4.o dn/$i.d1.o
    ./compiler-m4 assemble -o dn/$i.m4.o inputs/$i.s > dn/$i.m4.log 2>&1; a=$?
    ./compiler-d1 assemble -o dn/$i.d1.o inputs/$i.s > dn/$i.d1.log 2>&1; b=$?
    cmp -s dn/$i.m4.o dn/$i.d1.o; same=$?
    echo "$i main=$a change=$b differ=$same sha256=$(sha256sum < dn/$i.d1.o | cut -d' ' -f1)" >> dn/objects.txt
done
rm -f dn/*.o
cat > dn/turn.sh <<'TURN'
#!/bin/bash
# turn.sh ORDER WORKLOAD...: each workload at every size by the compilers in ORDER.
order=$1; shift
for w in "$@"; do
    for n in 1 4 16 64 256 1024 2048; do
        for c in $order; do
            echo "$c $w $n $(taskset -c 2 ./compiler-$c benchmark-assembler --workload $w --functions $n 2>&1 | tail -1)" >> dn/gate.txt
        done
    done
done
TURN
cat > dn/input.sh <<'TURN'
#!/bin/bash
# input.sh ORDER INPUT: one real input by the compilers in ORDER.
for c in $1; do
    echo "$c $2 0 $(taskset -c 2 ./compiler-$c benchmark-assembler --input inputs/$2.s 2>&1 | tail -1)" >> dn/gate.txt
done
TURN
cat > dn/debug.sh <<'TURN'
#!/bin/bash
# debug.sh ORDER: sqlite3 by gcc -O2 -g, a whole `assemble` by the compilers in ORDER.
for c in $1; do
    echo "$c $(taskset -c 2 ./compiler-$c assemble --timing -o dn/timing-$c.o inputs/sqlite3-gcc-g.s 2>&1 | grep -o 'rounds=[0-9]*\|[a-z_]*_ns=[0-9]*' | tr '\n' ' ')" >> dn/debug.txt
done
TURN
chmod +x dn/turn.sh dn/input.sh dn/debug.sh
: > dn/gate.txt; : > dn/debug.txt
for round in 1 2 3 4 5 6; do
    if [ $((round % 2)) = 1 ]; then order="m4 d1"; else order="d1 m4"; fi
    for w in att mixed registers simd; do $L ./dn/turn.sh "$order" $w; done
    for i in sqlite3-gcc sqlite3-clang-intel lvm-clang; do $L ./dn/input.sh "$order" $i; done
    $L ./dn/debug.sh "$order"
done
for c in d1 m4; do
    $L perf record -q -e cycles:u -c 100003 -o dn/$c.data taskset -c 2 ./compiler-$c benchmark-assembler --input inputs/sqlite3-gcc.s > dn/perf-run-$c.txt 2>&1
    perf report -i dn/$c.data --stdio --no-children -n 2>/dev/null | grep -v '^#' | grep -v '^$' | head -40 > dn/$c-report.txt
    $L perf record -q -e cycles:u -c 100003 -o dn/$c-g.data taskset -c 2 ./compiler-$c assemble -o dn/perf.o inputs/sqlite3-gcc-g.s > dn/perf-run-$c-g.txt 2>&1
    perf report -i dn/$c-g.data --stdio --no-children -n 2>/dev/null | grep -v '^#' | grep -v '^$' | head -40 > dn/$c-g-report.txt
done
rm -f dn/*.o dn/*.data
echo done > dn.done
