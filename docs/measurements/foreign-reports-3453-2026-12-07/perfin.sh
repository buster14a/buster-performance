#!/bin/bash
# perfin.sh INPUT LINKS COMPILER...: cycles by instruction address over LINKS links of inputs/INPUT.args by each
# compiler, in two alternating halves within one hold of the lock, as "count address" in ips-INPUT-COMPILER.txt, and
# foreign_parse's disassembly in parse-COMPILER.txt.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='foreign header and symbol reports' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
input=$1; links=$2; shift 2
rm -f perfin.status
{
    echo '#!/bin/bash'
    for half in 1 2; do
        for c in "$@"; do
            echo "perf record -q -o perf-$input-$c-$half.data -e cycles:u -c 200003 -- bash -c \"for i in \\\$(seq $((links / 2))); do taskset -c 2-9 ./compiler-$c link-foreign --lanes 1 \\\$(cat inputs/$input.args) > /dev/null 2>&1; done\" > /dev/null 2>&1"
        done
    done
} > perfin-turn.sh
chmod +x perfin-turn.sh
~/buster-fast-bench/exclusive.sh timeout -k 5 170 ./perfin-turn.sh
for c in "$@"; do
    for half in 1 2; do perf script -i perf-$input-$c-$half.data --comm compiler-$c -F ip 2>/dev/null; done | sort | uniq -c > ips-$input-$c.txt
    rm -f perf-$input-$c-1.data perf-$input-$c-2.data
    range=$(nm -S compiler-$c | awk '$4 == "foreign_parse" {print $1, $2; exit}')
    start=0x${range% *}; size=0x${range#* }
    objdump -d --no-show-raw-insn --start-address=$start --stop-address=$((start + size)) compiler-$c > parse-$c.txt
done
echo done > perfin.status
