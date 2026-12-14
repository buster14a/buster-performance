#!/bin/bash
# decldiff.sh BASE VARIANT [FUNCTION]: sizes of the tape functions that differ, and FUNCTION's first copy's code diff
# (stack offsets and nops normalized).
S=/tmp/claude-0/s/324296502123/scratchpad
f=${3:-tape_cc_declaration}
for v in "$1" "$2"; do
    n=$(basename "$v")
    nm -S -t d -n "$v" | awk '$3 ~ /^[tT]$/ {k=$4; c[k]++; print k"#"c[k], $2+0}' | sort > $S/$n.sizes
    read a s < <(nm -S -n "$v" | awk -v f=$f '$4==f {print $1, $2; exit}')
    start=$((16#$a)); end=$((start + 16#$s))
    objdump -d --no-show-raw-insn --start-address=$start --stop-address=$end "$v" | tail -n +4 | sed -E 's/^ *[0-9a-f]+:\t//; s/[0-9a-f]{6,} <[^>]*>/ADDR/g; s/0x[0-9a-f]{5,}/IMM/g; s/-?0x[0-9a-f]+\(%rsp\)/S(%rsp)/g; s/^(nop|data16|cs|xchg ).*/NOP/' > $S/$n.$f.n
done
b=$(basename "$1"); h=$(basename "$2")
join $S/$b.sizes $S/$h.sizes | awk '$2 != $3 {print $1, $2, $3, $3-$2}' | grep -v "run_c_tape_unit_tests\|_test" | head -30
diff $S/$b.$f.n $S/$h.$f.n | head -${4:-40}
