#!/bin/bash
# cells.sh TAG ROUNDS NAME...: each compiler-NAME, and main's twice (m and its second copy, aa, the A/A control), times
# every fold cell (`test-ir-optimize --measure-folds`), ROUNDS rounds, one lock hold a round, fresh copies on tmpfs each
# round, the order rotating by round. Writes cells-TAG/NAME-ROUND.txt.
cd ~/buster-fast-bench/3445-claude-epic || exit 1
tag=$1; rounds=$2; shift 2
export EXCLUSIVE_OWNER=claude-epic-3445 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3445
L=~/buster-fast-bench/exclusive.sh
out=cells-$tag; mkdir -p $out; rm -f $out.status
names="m aa $*"
cat > $out/round.sh <<'RUN'
#!/bin/bash
out=$1; round=$2; shift 2
names=("$@")
count=${#names[@]}
dir=/dev/shm/3445-claude-epic-$$
mkdir -p $dir
for n in "${names[@]}"; do
    source=$n; [ $n = aa ] && source=m
    cp --reflink=never compiler-$source $dir/$n
done
sync
for n in "${names[@]}"; do taskset -c 2 $dir/$n test-ir-optimize --measure-folds > /dev/null 2>&1; done
for ((k = 0; k < count; k++)); do
    n=${names[$(((k + round) % count))]}
    taskset -c 2 $dir/$n test-ir-optimize --measure-folds > $out/$n-$round.txt 2>> $out/errors.txt
done
rm -f $dir/*; rmdir $dir
RUN
chmod +x $out/round.sh
for ((r = 1; r <= rounds; r++)); do
    $L timeout -k 5 300 ./$out/round.sh $out $r $names
done
echo done > $out.status
