#!/bin/bash
# gate.sh NAME ARGUMENTS LANES ROUNDS COMPILER...: fhgate.sh of foreign-reports-3453-2026-12-07: link-foreign --time
# with the arguments in ARGUMENTS by each compiler, on the default path and with --scalar, interleaved, 11 links a
# turn, ROUNDS turns, each turn a hold of the lock.
cd ~/buster-fast-bench/4393-claude || exit 1
export EXCLUSIVE_OWNER=claude-opus-4393 EXCLUSIVE_TITLE='#4393 link-foreign header pass: prefetch section headers' EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4512
name=$1; arguments=$2; lanes=$3; rounds=$4; shift 4
rm -rf $name; mkdir -p $name
cp $arguments $name/args.txt
cat > $name/turn.sh <<TURN
#!/bin/bash
for c in $*; do
    for path in vector scalar; do
        flag=; [ \$path = scalar ] && flag=--scalar
        for i in 1 2 3 4 5 6 7 8 9 10 11; do
            taskset -c 2-9 ./compiler-\$c link-foreign \$flag --lanes $lanes --time \$(cat $name/args.txt) >> $name/\$c-\$path.txt 2>&1
        done
    done
done
TURN
chmod +x $name/turn.sh
for round in $(seq 1 $rounds); do
    ~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./$name/turn.sh 2>> $name/lock.log
done
echo done > $name/done
