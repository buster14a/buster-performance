#!/bin/bash
# at.sh: waits for the formatter's chain, then builds main (am) and main with the AT&T rows in the batch (aa), gates
# benchmark-assembler's phases by both at each workload and size, and profiles main's AT&T parse.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3452 EXCLUSIVE_TITLE='assembler operand grammar' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3452
until test -f f3.done; do sleep 10; done
commit=976f6bda1$(git -C ../3449-claude-fable/base rev-parse 976f6bda1 2>/dev/null | cut -c10-)
commit=$(cat at.commit)
sed -e 's/claude-fable-3451/claude-fable-3452/' -e "s/'disassembly formatter'/'assembler operand grammar'/" -e 's/issues\/3451/issues\/3452/' mkd.sh > mka.sh; chmod +x mka.sh
[ -f compiler-am ] || ./mka.sh am $commit
[ -f compiler-aa ] || ./mka.sh aa $commit att.patch
[ -f compiler-am ] && [ -f compiler-aa ] || { echo build > at.done; exit 1; }
mkdir -p at
cat > at/turn.sh <<'TURN'
#!/bin/bash
for c in am aa; do
    for w in att mixed registers simd; do
        for n in 1 4 16 64 256 1024; do
            echo "$c $w $n $(taskset -c 2 ./compiler-$c benchmark-assembler --workload $w --functions $n 2>&1 | tail -1)" >> at/gate.txt
        done
    done
done
TURN
chmod +x at/turn.sh
for round in 1 2 3 4 5; do
    ~/buster-fast-bench/exclusive.sh ./at/turn.sh
done
~/buster-fast-bench/exclusive.sh perf record -q -e cycles:u -c 100003 -o at/am.data taskset -c 2 ./compiler-am benchmark-assembler --workload att --functions 256 > at/perf-run.txt 2>&1
perf report -i at/am.data --stdio --no-children -n 2>/dev/null | grep -v '^#' | grep -v '^$' | head -70 > at/am-report.txt
~/buster-fast-bench/exclusive.sh perf stat -x, -e cycles:u,instructions:u,branch-misses:u,L1-dcache-load-misses:u -o at/am.stat taskset -c 2 ./compiler-am benchmark-assembler --workload att --functions 256 > at/stat-run.txt 2>&1
echo done > at.done
