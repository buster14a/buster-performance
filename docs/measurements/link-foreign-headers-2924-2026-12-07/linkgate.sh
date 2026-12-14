#!/bin/bash
# linkgate.sh NAME LANES ROUNDS COMPILER...: link-foreign --time on the kept objects of benchmark-foreign-gc (gcdir), by
# each compiler on the default path and with --scalar, interleaved, 11 links a turn, ROUNDS turns each under the lock.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-2924 EXCLUSIVE_TITLE='link-foreign twins' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2924
name=$1; lanes=$2; rounds=$3; shift 3
mkdir -p $name
ls gcdir/*/gc_all_*_u*.o > $name/objects.txt
cat > $name/turn.sh <<TURN
#!/bin/bash
for c in $*; do
    for path in vector scalar; do
        flag=; [ \$path = scalar ] && flag=--scalar
        for i in 1 2 3 4 5 6 7 8 9 10 11; do
            taskset -c 2-9 ./compiler-\$c link-foreign \$flag --lanes $lanes --time -static -o /tmp/claude-fable-gc-out \$(cat $name/objects.txt) >> $name/\$c-\$path.txt 2>&1
        done
    done
done
TURN
chmod +x $name/turn.sh
for round in $(seq 1 $rounds); do
    ~/buster-fast-bench/exclusive.sh ./$name/turn.sh
done
echo done > $name/done
