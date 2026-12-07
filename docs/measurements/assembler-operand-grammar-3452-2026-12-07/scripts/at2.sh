#!/bin/bash
# at2.sh: main (am) against main with the alias compare, operands read in place and the shifts' names in one compare (ab):
# benchmark-assembler's phases by each at every workload and size and on three real inputs, the turn order alternating by
# round, each turn under the lock on CPU 2; then a profile of the change's AT&T parse.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3452 EXCLUSIVE_TITLE='assembler operand grammar' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3452
L=~/buster-fast-bench/exclusive.sh
commit=$(cat at.commit)
[ -f compiler-ab ] || ./mka.sh ab $commit asm-a.patch
[ -f compiler-ab ] || { echo build > at2.done; exit 1; }
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$corpus/sqlite
mkdir -p inputs at2
S=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$sqlite" "$sqlite/sqlite3.c")
[ -f inputs/sqlite3-gcc.s ] || $L timeout -k 5 900 gcc -O2 -S -o inputs/sqlite3-gcc.s "${S[@]}" > at2/inputs.log 2>&1
[ -f inputs/sqlite3-clang-intel.s ] || $L timeout -k 5 900 clang -O2 -S -masm=intel -o inputs/sqlite3-clang-intel.s "${S[@]}" >> at2/inputs.log 2>&1
# inputs/lvm-clang.s: Lua 5.4.8's lvm.c by clang -O2 -S, made in the session's container (clang 23.1.4) and uploaded.
ls -l inputs > at2/inputs-sizes.txt
cat > at2/turn.sh <<'TURN'
#!/bin/bash
# turn.sh ORDER WORKLOAD...: each workload at every size by the compilers in ORDER.
order=$1; shift
for w in "$@"; do
    for n in 1 4 16 64 256 1024 2048; do
        for c in $order; do
            echo "$c $w $n $(taskset -c 2 ./compiler-$c benchmark-assembler --workload $w --functions $n 2>&1 | tail -1)" >> at2/gate.txt
        done
    done
done
TURN
cat > at2/input.sh <<'TURN'
#!/bin/bash
# input.sh ORDER INPUT: one real input by the compilers in ORDER.
for c in $1; do
    echo "$c $2 0 $(taskset -c 2 ./compiler-$c benchmark-assembler --input inputs/$2.s 2>&1 | tail -1)" >> at2/gate.txt
done
TURN
chmod +x at2/turn.sh at2/input.sh
for round in 1 2 3 4 5; do
    if [ $((round % 2)) = 1 ]; then order="am ab"; else order="ab am"; fi
    for w in att mixed registers simd; do $L ./at2/turn.sh "$order" $w; done
    for i in sqlite3-gcc sqlite3-clang-intel lvm-clang; do $L ./at2/input.sh "$order" $i; done
done
$L perf record -q -e cycles:u -c 100003 -o at2/ab.data taskset -c 2 ./compiler-ab benchmark-assembler --input inputs/sqlite3-gcc.s > at2/perf-run.txt 2>&1
perf report -i at2/ab.data --stdio --no-children -n 2>/dev/null | grep -v '^#' | grep -v '^$' | head -60 > at2/ab-report.txt
perf annotate -i at2/ab.data asm_instruction --stdio -l 2>/dev/null | grep -E '^ +[0-9]+\.[0-9]+ +[a-z_0-9]+\.c:[0-9]+' | sort -rn | head -60 > at2/ab-lines.txt
$L perf record -q -e cycles:u -c 100003 -o at2/am.data taskset -c 2 ./compiler-am benchmark-assembler --input inputs/sqlite3-gcc.s > at2/perf-run-am.txt 2>&1
perf report -i at2/am.data --stdio --no-children -n 2>/dev/null | grep -v '^#' | grep -v '^$' | head -60 > at2/am-report.txt
echo done > at2.done
