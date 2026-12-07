#!/bin/bash
# 4392-tests.sh: after the after-build, the disassembly check and the link, foreign, import and bind checks, each under the lock.
cd ~/buster-fast-bench/4392-claude/after || exit 1
export EXCLUSIVE_OWNER=claude-haiku-4392 EXCLUSIVE_TITLE='#4392 link_hash word loads' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4392
run() { ~/buster-fast-bench/exclusive.sh timeout -k 5 900 "$@"; }
until grep -q "build after" ../status.txt 2>/dev/null; do sleep 20; done
objdump -d --no-show-raw-insn build/compiler > ../disasm-after.s
objdump -d --no-show-raw-insn ../before/build/compiler > ../disasm-before.s 2>/dev/null
for f in before after; do
    echo "== $f: functions with the hash multiplier and their memcpy calls"
    awk '/^[0-9a-f]+ <.*>:$/{fn=$0} /9e3779b97f4a7c15|0x9e3779b97f4a7c15|movabs.*\$0x9e3779b97f4a7c15/{hit[fn]=1} /call.*memcpy/{if(fn in hit) m[fn]++} END{for(f in m) print m[f], f; print "functions with the multiplier:", length(hit)}' ../disasm-$f.s 2>/dev/null
done > ../disasm-check.txt
run ./build/compiler test-link > ../test-link.txt 2>&1; echo "status $?" >> ../test-link.txt
run ./build/compiler test-foreign --cross-check > ../test-foreign.txt 2>&1; echo "status $?" >> ../test-foreign.txt
run ./build/compiler test-import --cross-check > ../test-import.txt 2>&1; echo "status $?" >> ../test-import.txt
run ./build/compiler test-bind --cross-check > ../test-bind.txt 2>&1; echo "status $?" >> ../test-bind.txt
echo tests done >> ../status.txt
