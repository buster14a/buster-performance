#!/bin/bash
# dn3.sh: main (m4), #4363's directive numbers with one hash a name (n2), and the same with #3452's table of mnemonic
# facts (mt): the objects main and mt make of the real inputs, benchmark-assembler's phases at every workload and size
# and on the real inputs, `assemble --timing` on sqlite3 by gcc -O2 -g, and a profile of mt. Each turn runs under the
# lock on CPU 2, the turn order rotating by round.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-4363 EXCLUSIVE_TITLE='assembler directives by number' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4363
L=~/buster-fast-bench/exclusive.sh
commit=21d11ac55a639571877a5bf275bd033287c77dd4
sed 's/claude-fable-3429/claude-fable-4363/; s/assembler layout relaxation/assembler directives by number/; s|issues/3429|issues/4363|' mkn.sh > mkd4.sh; chmod +x mkd4.sh
:
[ -f compiler-mt ] || ./mkd4.sh mt $commit mnemonics.patch
[ -f compiler-m4 ] && [ -f compiler-n2 ] && [ -f compiler-mt ] || { echo build > dn3.done; exit 1; }
mkdir -p dn3
(cd tree-mt && $L timeout -k 5 1500 ./build/compiler test-assembler > ../dn3/test.log 2>&1; echo "exit $?" >> ../dn3/test.log)
(cd tree-mt && $L timeout -k 5 1500 ./build/compiler test-assembler --cross-check > ../dn3/cross-check.log 2>&1; echo "exit $?" >> ../dn3/cross-check.log)
inputs="sqlite3-gcc sqlite3-clang-intel lvm-clang sqlite3-gcc-g"
: > dn3/objects.txt
for i in $inputs; do
    rm -f dn3/$i.m4.o dn3/$i.mt.o
    ./compiler-m4 assemble -o dn3/$i.m4.o inputs/$i.s > dn3/$i.m4.log 2>&1; a=$?
    ./compiler-mt assemble -o dn3/$i.mt.o inputs/$i.s > dn3/$i.mt.log 2>&1; b=$?
    cmp -s dn3/$i.m4.o dn3/$i.mt.o; same=$?
    echo "$i before=$a change=$b differ=$same sha256=$(sha256sum < dn3/$i.mt.o | cut -d' ' -f1)" >> dn3/objects.txt
done
rm -f dn3/*.o
cat > dn3/turn.sh <<'TURN'
#!/bin/bash
# turn.sh ORDER WORKLOAD...: each workload at every size by the compilers in ORDER.
order=$1; shift
for w in "$@"; do
    for n in 1 4 16 64 256 1024 2048; do
        for c in $order; do
            echo "$c $w $n $(taskset -c 2 ./compiler-$c benchmark-assembler --workload $w --functions $n 2>&1 | tail -1)" >> dn3/gate.txt
        done
    done
done
TURN
cat > dn3/input.sh <<'TURN'
#!/bin/bash
# input.sh ORDER INPUT: one real input by the compilers in ORDER.
for c in $1; do
    echo "$c $2 0 $(taskset -c 2 ./compiler-$c benchmark-assembler --input inputs/$2.s 2>&1 | tail -1)" >> dn3/gate.txt
done
TURN
cat > dn3/debug.sh <<'TURN'
#!/bin/bash
# debug.sh ORDER: sqlite3 by gcc -O2 -g, a whole `assemble` by the compilers in ORDER.
for c in $1; do
    echo "$c $(taskset -c 2 ./compiler-$c assemble --timing -o dn3/timing-$c.o inputs/sqlite3-gcc-g.s 2>&1 | grep -o 'rounds=[0-9]*\|[a-z_]*_ns=[0-9]*' | tr '\n' ' ')" >> dn3/debug.txt
done
TURN
chmod +x dn3/turn.sh dn3/input.sh dn3/debug.sh
: > dn3/gate.txt; : > dn3/debug.txt
for round in 1 2 3 4 5 6; do
    case $((round % 3)) in 1) order="m4 n2 mt";; 2) order="mt m4 n2";; *) order="n2 mt m4";; esac
    for w in att mixed registers simd; do $L ./dn3/turn.sh "$order" $w; done
    for i in sqlite3-gcc sqlite3-clang-intel lvm-clang; do $L ./dn3/input.sh "$order" $i; done
    $L ./dn3/debug.sh "$order"
done
for c in mt; do
    $L perf record -q -e cycles:u -c 100003 -o dn3/$c.data taskset -c 2 ./compiler-$c benchmark-assembler --input inputs/sqlite3-gcc.s > dn3/perf-run-$c.txt 2>&1
    perf report -i dn3/$c.data --stdio --no-children -n 2>/dev/null | grep -v '^#' | grep -v '^$' | head -40 > dn3/$c-report.txt
    $L perf record -q -e cycles:u -c 100003 -o dn3/$c-g.data taskset -c 2 ./compiler-$c assemble -o dn3/perf.o inputs/sqlite3-gcc-g.s > dn3/perf-run-$c-g.txt 2>&1
    perf report -i dn3/$c-g.data --stdio --no-children -n 2>/dev/null | grep -v '^#' | grep -v '^$' | head -40 > dn3/$c-g-report.txt
done
rm -f dn3/*.o dn3/*.data
echo done > dn3.done
