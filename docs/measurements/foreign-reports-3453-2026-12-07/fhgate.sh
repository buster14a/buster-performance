#!/bin/bash
# fhgate.sh NAME ARGUMENTS LANES ROUNDS COMPILER...: link-foreign --time with the arguments in the file ARGUMENTS, by each
# compiler on the default path and with --scalar, interleaved, 11 links a turn, ROUNDS turns, each turn under the lock.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='foreign header and symbol reports' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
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
    ~/buster-fast-bench/exclusive.sh ./$name/turn.sh
done
echo done > $name/done
