#!/bin/bash
# perfhdr.sh LINKS COMPILER...: cycles by instruction address over LINKS links of the small input by each compiler (one
# hold of the lock a compiler), as "count address" in ips-COMPILER.txt, and foreign_parse's disassembly in
# parse-COMPILER.txt, to set the header pass's samples of two builds side by side.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='foreign header and symbol reports' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
links=$1; shift
rm -f perfhdr.status
for c in "$@"; do
    cat > perfhdr-turn.sh <<TURN
#!/bin/bash
rm -f perf-$c.data
perf record -q -o perf-$c.data -e cycles:u -c 200003 -- bash -c "for i in \\\$(seq $links); do taskset -c 2-9 ./compiler-$c link-foreign --lanes 1 \\\$(cat inputs/small.args) > /dev/null 2>&1; done" > /dev/null 2>&1
TURN
    chmod +x perfhdr-turn.sh
    ~/buster-fast-bench/exclusive.sh timeout -k 5 170 ./perfhdr-turn.sh
    perf script -i perf-$c.data --comm compiler-$c -F ip 2>/dev/null | sort | uniq -c > ips-$c.txt
    rm -f perf-$c.data
    range=$(nm -S compiler-$c | awk '$4 == "foreign_parse" {print $1, $2; exit}')
    start=0x${range% *}; size=0x${range#* }
    objdump -d --no-show-raw-insn --start-address=$start --stop-address=$((start + size)) compiler-$c > parse-$c.txt
done
echo done > perfhdr.status
