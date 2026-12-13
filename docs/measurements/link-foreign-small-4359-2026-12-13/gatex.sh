#!/bin/bash
# gatex.sh NAME INPUT ROUNDS COMPILER ENV: like gate.sh, one compiler, both paths, without and with ENV set (columns
# COMPILER and COMPILER+env), turns interleaved.
cd ~/buster-fast-bench/4359-claude || exit 1
export EXCLUSIVE_OWNER=claude-4359 EXCLUSIVE_TITLE='GitHub issue #4359' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4359
name=$1; input=$2; rounds=$3; c=$4; envvar=$5
rm -rf gates/$name; mkdir -p gates/$name
cp inputs/$input.args gates/$name/args.txt
echo "$c $c+env" > gates/$name/compilers.txt
cat > gates/$name/turn.sh <<TURN
#!/bin/bash
for e in 0 1; do
    for path in vector scalar; do
        flag=; [ \$path = scalar ] && flag=--scalar
        label=$c; [ \$e = 1 ] && label=$c+env
        for i in 1 2 3 4 5 6 7 8 9 10 11; do
            if [ \$e = 1 ]; then env $envvar=1 taskset -c 2-9 ./compiler-$c link-foreign \$flag --lanes 1 --time \$(cat gates/$name/args.txt) >> gates/$name/\$label-\$path.txt 2>&1
            else taskset -c 2-9 ./compiler-$c link-foreign \$flag --lanes 1 --time \$(cat gates/$name/args.txt) >> gates/$name/\$label-\$path.txt 2>&1; fi
        done
    done
done
TURN
chmod +x gates/$name/turn.sh
for round in $(seq 1 $rounds); do
    ~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./gates/$name/turn.sh
done
echo done > gates/$name/done
