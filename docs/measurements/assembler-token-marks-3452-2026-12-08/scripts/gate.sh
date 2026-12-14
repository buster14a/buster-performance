#!/bin/bash
# gate.sh TAG ROUNDS NAME...: each compiler-NAME (and main's, am, twice: am and aa, the A/A control) on every row,
# ROUNDS rounds, one lock hold a round, fresh copies on tmpfs each round, the order rotating by round. Rows: the real
# inputs and four workloads at seven sizes. Lines: round name row lex parse match layout encode object total cfi.
cd ~/buster-fast-bench/3452-claude-epic || exit 1
tag=$1; rounds=$2; shift 2
export EXCLUSIVE_OWNER=claude-epic-3452 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3452
L=~/buster-fast-bench/exclusive.sh
out=gate-$tag; mkdir -p $out; rm -f $out.status
names="am aa $*"
cat > $out/round.sh <<'RUN'
#!/bin/bash
round=$1; shift
names=("$@")
count=${#names[@]}
dir=/dev/shm/3452-claude-epic-$$
mkdir -p $dir
for n in "${names[@]}"; do
    source=$n; [ $n = aa ] && source=am
    cp compiler-$source $dir/$n
done
row()
{
    label=$1; shift
    for ((k = 0; k < count; k++)); do
        n=${names[$(((k + round) % count))]}
        echo "$round $n $label $(taskset -c 2 $dir/$n benchmark-assembler "$@" 2>&1 | tail -1)"
    done
}
for i in sqlite3-gcc sqlite3-clang sqlite3-clang-intel lvm-gcc lvm-clang; do
    row $i --input inputs/$i.s
done
for w in att mixed registers simd; do
    for f in 1 4 16 64 256 1024 2048; do
        row $w-$f --workload $w --functions $f
    done
done
rm -f $dir/*; rmdir $dir
RUN
chmod +x $out/round.sh
for ((r = 1; r <= rounds; r++)); do
    $L timeout -k 5 420 ./$out/round.sh $r $names >> $out/rows.txt 2>> $out/errors.txt
done
echo done > $out.status
