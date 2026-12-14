#!/bin/bash
# dn2.sh: #4363 with the directive numbers (d1) against the same with one hash a symbol reference (n2):
# the objects each makes of the real inputs, benchmark-assembler's phases at every workload and size and on the real
# inputs, `assemble --timing` on sqlite3 by gcc -O2 -g (the benchmark's arena doesn't hold its line tables), and a
# profile of the change. Each turn runs under the lock on CPU 2, the turn order alternating by round.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-4363 EXCLUSIVE_TITLE='assembler directives by number' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4363
L=~/buster-fast-bench/exclusive.sh
commit=21d11ac55a639571877a5bf275bd033287c77dd4
sed 's/claude-fable-3429/claude-fable-4363/; s/assembler layout relaxation/assembler directives by number/; s|issues/3429|issues/4363|' mkn.sh > mkd4.sh; chmod +x mkd4.sh
:
[ -f compiler-n2 ] || ./mkd4.sh n2 $commit names.patch
[ -f compiler-d1 ] && [ -f compiler-n2 ] || { echo build > dn2.done; exit 1; }
mkdir -p dn2
(cd tree-n2 && $L timeout -k 5 1500 ./build/compiler test-assembler > ../dn2/test.log 2>&1; echo "exit $?" >> ../dn2/test.log)
(cd tree-n2 && $L timeout -k 5 1500 ./build/compiler test-assembler --cross-check > ../dn2/cross-check.log 2>&1; echo "exit $?" >> ../dn2/cross-check.log)
inputs="sqlite3-gcc sqlite3-clang-intel lvm-clang sqlite3-gcc-g"
: > dn2/objects.txt
for i in $inputs; do
    rm -f dn2/$i.d1.o dn2/$i.n2.o
    ./compiler-d1 assemble -o dn2/$i.d1.o inputs/$i.s > dn2/$i.d1.log 2>&1; a=$?
    ./compiler-n2 assemble -o dn2/$i.n2.o inputs/$i.s > dn2/$i.n2.log 2>&1; b=$?
    cmp -s dn2/$i.d1.o dn2/$i.n2.o; same=$?
    echo "$i before=$a change=$b differ=$same sha256=$(sha256sum < dn2/$i.n2.o | cut -d' ' -f1)" >> dn2/objects.txt
done
rm -f dn2/*.o
cat > dn2/turn.sh <<'TURN'
#!/bin/bash
# turn.sh ORDER WORKLOAD...: each workload at every size by the compilers in ORDER.
order=$1; shift
for w in "$@"; do
    for n in 1 4 16 64 256 1024 2048; do
        for c in $order; do
            echo "$c $w $n $(taskset -c 2 ./compiler-$c benchmark-assembler --workload $w --functions $n 2>&1 | tail -1)" >> dn2/gate.txt
        done
    done
done
TURN
cat > dn2/input.sh <<'TURN'
#!/bin/bash
# input.sh ORDER INPUT: one real input by the compilers in ORDER.
for c in $1; do
    echo "$c $2 0 $(taskset -c 2 ./compiler-$c benchmark-assembler --input inputs/$2.s 2>&1 | tail -1)" >> dn2/gate.txt
done
TURN
cat > dn2/debug.sh <<'TURN'
#!/bin/bash
# debug.sh ORDER: sqlite3 by gcc -O2 -g, a whole `assemble` by the compilers in ORDER.
for c in $1; do
    echo "$c $(taskset -c 2 ./compiler-$c assemble --timing -o dn2/timing-$c.o inputs/sqlite3-gcc-g.s 2>&1 | grep -o 'rounds=[0-9]*\|[a-z_]*_ns=[0-9]*' | tr '\n' ' ')" >> dn2/debug.txt
done
TURN
chmod +x dn2/turn.sh dn2/input.sh dn2/debug.sh
: > dn2/gate.txt; : > dn2/debug.txt
for round in 1 2 3 4 5 6; do
    if [ $((round % 2)) = 1 ]; then order="d1 n2"; else order="n2 d1"; fi
    for w in att mixed registers simd; do $L ./dn2/turn.sh "$order" $w; done
    for i in sqlite3-gcc sqlite3-clang-intel lvm-clang; do $L ./dn2/input.sh "$order" $i; done
    $L ./dn2/debug.sh "$order"
done
for c in n2; do
    $L perf record -q -e cycles:u -c 100003 -o dn2/$c.data taskset -c 2 ./compiler-$c benchmark-assembler --input inputs/sqlite3-gcc.s > dn2/perf-run-$c.txt 2>&1
    perf report -i dn2/$c.data --stdio --no-children -n 2>/dev/null | grep -v '^#' | grep -v '^$' | head -40 > dn2/$c-report.txt
    $L perf record -q -e cycles:u -c 100003 -o dn2/$c-g.data taskset -c 2 ./compiler-$c assemble -o dn2/perf.o inputs/sqlite3-gcc-g.s > dn2/perf-run-$c-g.txt 2>&1
    perf report -i dn2/$c-g.data --stdio --no-children -n 2>/dev/null | grep -v '^#' | grep -v '^$' | head -40 > dn2/$c-g-report.txt
done
rm -f dn2/*.o dn2/*.data
echo done > dn2.done
