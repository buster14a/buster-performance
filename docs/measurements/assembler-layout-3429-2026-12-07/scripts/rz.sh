#!/bin/bash
# rz.sh: main 416ec6ff1 (am2) against main with #3429's layout (ao): GNU as's verdict on the tests, the objects each
# makes of the real inputs, benchmark-assembler's phases at every workload and size and on the real inputs, `assemble
# --timing` on sqlite3 by gcc -O2 -g (the benchmark's arena doesn't hold its line tables), GNU as's own time on each
# input, and a profile of each compiler. Each turn runs under the lock on CPU 2, the turn order alternating by round.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3429 EXCLUSIVE_TITLE='assembler layout relaxation' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3429
L=~/buster-fast-bench/exclusive.sh
commit=416ec6ff183833f5f9071e668ed7f974cbc7e3b7
sed 's/claude-fable-3452/claude-fable-3429/; s/assembler operand grammar/assembler layout relaxation/; s|issues/3452|issues/3429|' mka.sh > mkn.sh; chmod +x mkn.sh
[ -f compiler-am2 ] || ./mkn.sh am2 $commit
[ -f compiler-ao ] || ./mkn.sh ao $commit relax-final2.patch
[ -f compiler-am2 ] && [ -f compiler-ao ] || { echo build > rz.done; exit 1; }
mkdir -p rz
(cd tree-ao && $L timeout -k 5 1500 ./build/compiler test-assembler > ../rz/test.log 2>&1; echo "exit $?" >> ../rz/test.log)
(cd tree-ao && $L timeout -k 5 1500 ./build/compiler test-assembler --cross-check > ../rz/cross-check.log 2>&1; echo "exit $?" >> ../rz/cross-check.log)
(cd tree-am2 && $L timeout -k 5 1500 ./build/compiler test-assembler --cross-check > ../rz/cross-check-main.log 2>&1; echo "exit $?" >> ../rz/cross-check-main.log)
as --version | head -1 > rz/gas-version.txt
inputs="sqlite3-gcc sqlite3-clang-intel lvm-clang sqlite3-gcc-g"
: > rz/objects.txt
for i in $inputs; do
    ./compiler-am2 assemble -o rz/$i.am2.o inputs/$i.s > rz/$i.am2.log 2>&1; a=$?
    ./compiler-ao assemble -o rz/$i.ao.o inputs/$i.s > rz/$i.ao.log 2>&1; b=$?
    cmp -s rz/$i.am2.o rz/$i.ao.o; same=$?
    echo "$i main=$a change=$b differ=$same sha256=$(sha256sum < rz/$i.ao.o | cut -d' ' -f1) $(./compiler-ao assemble --timing -o rz/timing.o inputs/$i.s 2>&1 | grep -o 'rounds=[0-9]*')" >> rz/objects.txt
done
rm -f rz/*.o
cat > rz/turn.sh <<'TURN'
#!/bin/bash
# turn.sh ORDER WORKLOAD...: each workload at every size by the compilers in ORDER.
order=$1; shift
for w in "$@"; do
    for n in 1 4 16 64 256 1024 2048; do
        for c in $order; do
            echo "$c $w $n $(taskset -c 2 ./compiler-$c benchmark-assembler --workload $w --functions $n 2>&1 | tail -1)" >> rz/gate.txt
        done
    done
done
TURN
cat > rz/input.sh <<'TURN'
#!/bin/bash
# input.sh ORDER INPUT: one real input by the compilers in ORDER.
for c in $1; do
    echo "$c $2 0 $(taskset -c 2 ./compiler-$c benchmark-assembler --input inputs/$2.s 2>&1 | tail -1)" >> rz/gate.txt
done
TURN
cat > rz/debug.sh <<'TURN'
#!/bin/bash
# debug.sh ORDER: sqlite3 by gcc -O2 -g, a whole `assemble` by the compilers in ORDER.
for c in $1; do
    echo "$c $(taskset -c 2 ./compiler-$c assemble --timing -o rz/timing-$c.o inputs/sqlite3-gcc-g.s 2>&1 | grep -o 'rounds=[0-9]*\|[a-z_]*_ns=[0-9]*' | tr '\n' ' ')" >> rz/debug.txt
done
TURN
cat > rz/gas.sh <<'TURN'
#!/bin/bash
# gas.sh INPUT: GNU as's wall, user and system seconds on one input.
TIMEFORMAT='%R %U %S'
echo "$1 $( { time taskset -c 2 as -o rz/gas.o inputs/$1.s > /dev/null 2> rz/gas.err; } 2>&1 )" >> rz/gas.txt
TURN
chmod +x rz/turn.sh rz/input.sh rz/debug.sh rz/gas.sh
: > rz/gate.txt; : > rz/debug.txt; : > rz/gas.txt
for round in 1 2 3 4 5 6; do
    if [ $((round % 2)) = 1 ]; then order="am2 ao"; else order="ao am2"; fi
    for w in att mixed registers simd; do $L ./rz/turn.sh "$order" $w; done
    for i in sqlite3-gcc sqlite3-clang-intel lvm-clang; do $L ./rz/input.sh "$order" $i; done
    $L ./rz/debug.sh "$order"
    for i in sqlite3-gcc sqlite3-gcc-g; do $L ./rz/gas.sh $i; done
done
for c in ao am2; do
    $L perf record -q -e cycles:u -c 100003 -o rz/$c.data taskset -c 2 ./compiler-$c benchmark-assembler --input inputs/sqlite3-gcc.s > rz/perf-run-$c.txt 2>&1
    perf report -i rz/$c.data --stdio --no-children -n 2>/dev/null | grep -v '^#' | grep -v '^$' | head -30 > rz/$c-report.txt
    $L perf record -q -e cycles:u -c 100003 -o rz/$c-g.data taskset -c 2 ./compiler-$c assemble -o rz/perf.o inputs/sqlite3-gcc-g.s > rz/perf-run-$c-g.txt 2>&1
    perf report -i rz/$c-g.data --stdio --no-children -n 2>/dev/null | grep -v '^#' | grep -v '^$' | head -30 > rz/$c-g-report.txt
done
rm -f rz/*.o rz/*.data
echo done > rz.done
