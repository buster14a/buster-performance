#!/bin/bash
# linkgate.sh NAME ROUNDS BASE HEAD: link-foreign --time, one lane pinned to CPU 2, of the kept objects of
# benchmark-foreign-gc (gcdir, 4,097 objects, a static link) by the two compilers, 11 links a turn each, the order of
# the two swapped every round, a hold of the lock a turn. Into linkgate-NAME/COMPILER.txt.
cd ~/buster-fast-bench/3453-claude-epic || exit 1
export EXCLUSIVE_OWNER=claude-epic-3453 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
name=$1; rounds=$2; base=$3; head=$4
mkdir -p linkgate-$name; rm -f linkgate-$name.status
ls gcdir/*/gc_all_*_u*.o > linkgate-$name/objects.txt
cat > linkgate-$name/turn.sh <<'TURN'
#!/bin/bash
dir=$1; shift
for c in "$@"; do
    for i in 1 2 3 4 5 6 7 8 9 10 11; do
        taskset -c 2 ./compiler-$c link-foreign --lanes 1 --time -static -o /dev/shm/claude-epic-gc-out $(cat $dir/objects.txt) >> $dir/$c.txt 2>&1
    done
done
rm -f /dev/shm/claude-epic-gc-out
TURN
chmod +x linkgate-$name/turn.sh
for round in $(seq 1 $rounds); do
    if [ $((round % 2)) -eq 1 ]; then pair="$base $head"; else pair="$head $base"; fi
    ~/buster-fast-bench/exclusive.sh timeout -k 5 120 ./linkgate-$name/turn.sh linkgate-$name $pair
    echo "$round $?" >> linkgate-$name.status
done
echo done >> linkgate-$name.status
