#!/bin/sh
# #4414 before/after on the 9700X. Inputs: one function, one left-associative chain of N operands,
# `a == K` (the cliff) or `a == b + K` (the issue's reference). For each tree and input: check-program's
# milliseconds from --time-stages (best of 5) and whole-process wall time (best of 5) of -fsyntax-only,
# --no-tape -c and -c, pinned to CPU 2. Runs as one hold of the lock per tree (about a minute each).
D=$HOME/buster-fast-bench/4414-claude
mkdir -p $D/in
cd $D/in
for n in 1000 4000 8000 16000 32000; do
    [ -f eq$n.c ] || awk -v n=$n 'BEGIN { printf "int f(int a)\n{\n    return a == 0"; for (i = 1; i < n; i++) printf " || a == %d", i; printf ";\n}\n" }' > eq$n.c
    [ -f sum$n.c ] || awk -v n=$n 'BEGIN { printf "int f(int a, int b)\n{\n    return a == b + 0"; for (i = 1; i < n; i++) printf " || a == b + %d", i; printf ";\n}\n" }' > sum$n.c
done
sha256sum eq*.c sum*.c > $D/inputs.sha256
cat > $D/one.sh <<'INNER'
#!/bin/sh
# One tree's table, run inside one hold.
tree=$1
C=$HOME/buster-fast-bench/4414-claude/$tree/build/compiler
cd $HOME/buster-fast-bench/4414-claude/in
echo "# $tree $(git -C ../$tree rev-parse --short=9 HEAD)"
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
for f in eq1000 eq4000 eq8000 eq16000 eq32000 sum1000 sum8000 sum16000; do
    if [ "$tree" = before ] && [ "$f" = eq32000 ]; then reps=1; else reps=5; fi
    best=
    for r in $(seq $reps); do
        t=$(taskset -c 2 $C --time-stages -fsyntax-only $f.c 2>&1 | awk '$2 == "check-program" { print $3 }')
        best=$(printf '%s\n%s\n' "$best" "$t" | awk 'NF { if (b == "" || $1 < b) b = $1 } END { print b }')
    done
    line="$tree	$f	check-program-ms	$best"
    echo "$line"
    for mode in "-fsyntax-only" "--no-tape -c -o /dev/null" "-c -o /dev/null"; do
        best=
        for r in $(seq $reps); do
            s=$(date +%s%N); taskset -c 2 $C $mode $f.c > /dev/null 2>&1; e=$(date +%s%N)
            t=$(( (e - s) / 1000 ))
            best=$(printf '%s\n%s\n' "$best" "$t" | awk 'NF { if (b == "" || $1 < b) b = $1 } END { print b }')
        done
        echo "$tree	$f	wall-us	$mode	$best"
    done
done
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
INNER
chmod +x $D/one.sh
for tree in after before; do
    EXCLUSIVE_OWNER=claude-4414 EXCLUSIVE_TITLE="#4414 branch fold chain memo: 9700X before/after" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4414 \
        ~/buster-fast-bench/exclusive.sh timeout -k 10 900 $D/one.sh $tree > $D/results-$tree.tsv 2> $D/results-$tree.err
    echo "EXIT $tree $?" >> $D/measure.log
done
