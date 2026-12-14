#!/bin/bash
# synth.sh OUT ROUNDS VARIANT...: the verifier's ticks by part on benchmark-ir's synthetic functions, per size.
cd ~/buster-fast-bench/3449-claude-fable || exit 1
out=$1; rounds=$2; shift 2
mkdir -p $out
for ((r = 0; r < rounds; r++)); do
    for v in "$@"; do
        for size in 32 128 512 2048 8192 32768 262144; do
            t=$out/synth-$v-$size-$r.bin; rm -f $t
            BUSTER_VERIFY_TICKS=$PWD/$t taskset -c 2 ./compiler-t$v benchmark-ir --only verify --instructions $size > $out/synth-$v-$size-$r.txt 2>&1
        done
    done
done
for v in "$@"; do for size in 32 128 512 2048 8192 32768 262144; do for ((r = 0; r < rounds; r++)); do
    echo "$v $size $r $(python3 ticks_read.py $out/synth-$v-$size-$r.bin | awk '$3 > 0 {printf "k%s b%s %.3f  ", $1, $2, $5 / $4}') $(grep '^verify' $out/synth-$v-$size-$r.txt | tail -1 | awk '{print $3}')"
done; done; done > $out/synth.txt
echo done > $out/synth.done
