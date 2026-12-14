#!/bin/bash
# rx.sh: main (am) against main with the relaxation's pass over sixteen events at a time (ar): the objects each makes of
# the real inputs, then benchmark-assembler's phases by each at every workload and size and on the real inputs, the turn
# order alternating by round, each turn under the lock on CPU 2; then a profile of each on sqlite3 by gcc.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3429 EXCLUSIVE_TITLE='assembler layout relaxation' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3429
L=~/buster-fast-bench/exclusive.sh
commit=$(cat at.commit)
[ -f compiler-ar ] || ./mka.sh ar $commit relax-a.patch
[ -f compiler-ar ] || { echo build > rx.done; exit 1; }
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$corpus/sqlite
mkdir -p inputs rx
S=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$sqlite" "$sqlite/sqlite3.c")
[ -f inputs/sqlite3-gcc-g.s ] || $L timeout -k 5 900 gcc -O2 -g -S -o inputs/sqlite3-gcc-g.s "${S[@]}" > rx/inputs.log 2>&1
ls -l inputs > rx/inputs-sizes.txt
inputs="sqlite3-gcc sqlite3-clang-intel lvm-clang sqlite3-gcc-g"
: > rx/objects.txt
for i in $inputs; do
    ./compiler-am assemble -o rx/$i.am.o inputs/$i.s > rx/$i.am.log 2>&1; a=$?
    ./compiler-ar assemble -o rx/$i.ar.o inputs/$i.s > rx/$i.ar.log 2>&1; b=$?
    as -o rx/$i.gas.o inputs/$i.s > rx/$i.gas.log 2>&1; g=$?
    cmp -s rx/$i.am.o rx/$i.ar.o; same=$?
    echo "$i main=$a change=$b gas=$g differ=$same sha256=$(sha256sum < rx/$i.ar.o | cut -d' ' -f1) text=$(size -A rx/$i.ar.o | awk '$1==".text"{print $2}') gas_text=$(size -A rx/$i.gas.o 2>/dev/null | awk '$1==".text"{print $2}')" >> rx/objects.txt
    ./compiler-ar assemble --timing -o rx/timing.o inputs/$i.s 2>&1 | grep -o 'rounds=[0-9]*' >> rx/objects.txt
done
rm -f rx/*.o
cat > rx/turn.sh <<'TURN'
#!/bin/bash
# turn.sh ORDER WORKLOAD...: each workload at every size by the compilers in ORDER.
order=$1; shift
for w in "$@"; do
    for n in 1 4 16 64 256 1024 2048; do
        for c in $order; do
            echo "$c $w $n $(taskset -c 2 ./compiler-$c benchmark-assembler --workload $w --functions $n 2>&1 | tail -1)" >> rx/gate.txt
        done
    done
done
TURN
cat > rx/input.sh <<'TURN'
#!/bin/bash
# input.sh ORDER INPUT: one real input by the compilers in ORDER.
for c in $1; do
    echo "$c $2 0 $(taskset -c 2 ./compiler-$c benchmark-assembler --input inputs/$2.s 2>&1 | tail -1)" >> rx/gate.txt
done
TURN
chmod +x rx/turn.sh rx/input.sh
: > rx/gate.txt
for round in 1 2 3 4 5 6; do
    if [ $((round % 2)) = 1 ]; then order="am ar"; else order="ar am"; fi
    for w in att mixed registers simd; do $L ./rx/turn.sh "$order" $w; done
    for i in $inputs; do $L ./rx/input.sh "$order" $i; done
done
for c in ar am; do
    $L perf record -q -e cycles:u -c 100003 -o rx/$c.data taskset -c 2 ./compiler-$c benchmark-assembler --input inputs/sqlite3-gcc.s > rx/perf-run-$c.txt 2>&1
    perf report -i rx/$c.data --stdio --no-children -n 2>/dev/null | grep -v '^#' | grep -v '^$' | head -40 > rx/$c-report.txt
    perf annotate -i rx/$c.data asm_assemble --stdio -l 2>/dev/null | grep -E '^ +[0-9]+\.[0-9]+ +[a-z_0-9]+\.c:[0-9]+' | sort -rn | head -50 > rx/$c-lines.txt
done
echo done > rx.done
