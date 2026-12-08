#!/bin/bash
# prof1.sh: main's phases on each input (three runs each), then precise-sample profiles of two AT&T inputs.
cd ~/buster-fast-bench/3452-claude-epic || exit 1
export EXCLUSIVE_OWNER=claude-epic-3452 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3452
L=~/buster-fast-bench/exclusive.sh
mkdir -p prof1
cat > prof1/run.sh <<'RUN'
#!/bin/bash
for i in sqlite3-gcc sqlite3-clang sqlite3-gcc-intel sqlite3-clang-intel lvm-gcc lvm-clang; do
    for r in 1 2 3; do
        echo "am $i $(taskset -c 2 ./compiler-am benchmark-assembler --input inputs/$i.s 2>&1 | tail -1)"
    done
done
taskset -c 2 ./compiler-am benchmark-assembler --input inputs/sqlite3-gcc.s 2>&1 | tail -12
RUN
chmod +x prof1/run.sh
$L timeout -k 5 300 ./prof1/run.sh > prof1/phases.txt 2>&1
for i in sqlite3-gcc sqlite3-clang; do
    $L timeout -k 5 120 perf record -q -e cycles:pp -c 100003 -o prof1/$i.data taskset -c 2 ./compiler-am benchmark-assembler --input inputs/$i.s > prof1/$i-run.txt 2>&1
    perf report -i prof1/$i.data --stdio --no-children -n 2>/dev/null | grep -v '^#' | grep -v '^$' | head -50 > prof1/$i-symbols.txt
    for f in asm_instruction asm_expression_mode asm_parse asm_parse_source; do
        perf annotate -i prof1/$i.data $f --stdio -l 2>/dev/null | grep -E '^ +[0-9]+\.[0-9]+ +[a-z_0-9]+\.[ch]:[0-9]+' | sort -rn | head -70 > prof1/$i-$f-lines.txt
    done
done
echo done > prof1.status
