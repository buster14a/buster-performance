#!/bin/bash
# gate.sh NAME INPUT ROUNDS COMPILER...: link-foreign --lanes 1 --time with inputs/INPUT.args, by each compiler on the
# default path and with --scalar (a compiler named *-v links the default path alone), 11 links a turn, ROUNDS turns,
# each turn under the lock, the compilers' order rotated each turn.
cd ~/buster-fast-bench/4359-claude || exit 1
export EXCLUSIVE_OWNER=claude-4359 EXCLUSIVE_TITLE='GitHub issue #4359' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4359
name=$1; input=$2; rounds=$3; shift 3
rm -rf gates/$name; mkdir -p gates/$name
cp inputs/$input.args gates/$name/args.txt
echo "$*" > gates/$name/compilers.txt
cat > gates/$name/turn.sh <<TURN
#!/bin/bash
# turn.sh ROUND: one turn, the compilers rotated by ROUND.
compilers=($*)
n=\${#compilers[@]}
for ((k = 0; k < n; k += 1)); do
    c=\${compilers[\$(( (k + \$1) % n ))]}
    for path in vector scalar; do
        flag=; [ \$path = scalar ] && flag=--scalar
        case \$c in *-v) [ \$path = scalar ] && continue;; esac
        for i in 1 2 3 4 5 6 7 8 9 10 11; do
            taskset -c 2-9 ./compiler-\$c link-foreign \$flag --lanes 1 --time \$(cat gates/$name/args.txt) >> gates/$name/\$c-\$path.txt 2>&1
        done
    done
done
TURN
chmod +x gates/$name/turn.sh
for round in $(seq 1 $rounds); do
    ~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./gates/$name/turn.sh $round
done
echo done > gates/$name/done
