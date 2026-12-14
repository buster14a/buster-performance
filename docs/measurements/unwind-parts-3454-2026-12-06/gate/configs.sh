#!/bin/bash
# configs.sh: the gate's configurations, a line each: a name, then benchmark-unwind --writer's options.
# Shapes without tail calls, by the functions a call writes.
for f in 1 2 8 9 64 1024; do
    echo "plain-s00-f$f --functions $f"
    echo "plain-s03-frame64-f$f --functions $f --saved 0x03 --frame 64"
    echo "plain-s3f-frame4096-f$f --functions $f --saved 0x3f --frame 4096"
    echo "pointer-s00-f$f --functions $f --pointer"
    echo "pointer-s01-f$f --functions $f --pointer --saved 0x01"
    echo "pointer-s3d-f$f --functions $f --pointer --saved 0x3d"
    echo "open-s00-f$f --functions $f --open"
    echo "open-s03-frame64-f$f --functions $f --open --saved 0x03 --frame 64"
    echo "open-pointer-s01-f$f --functions $f --open --pointer --saved 0x01"
done
# Tail calls, by their count, in one function a call and in 64.
for f in 1 64; do
    for t in 1 2 3 4 5 8 9 10 16 17 64 256; do
        echo "tails-s00-f$f-t$t --functions $f --tails $t"
        echo "tails-s00-frame64-f$f-t$t --functions $f --frame 64 --tails $t"
        echo "tails-s03-frame64-f$f-t$t --functions $f --saved 0x03 --frame 64 --tails $t"
        echo "tails-s3f-frame64-f$f-t$t --functions $f --saved 0x3f --frame 64 --tails $t"
        echo "tails-pointer-s00-f$f-t$t --functions $f --pointer --tails $t"
        echo "tails-pointer-s3d-f$f-t$t --functions $f --pointer --saved 0x3d --tails $t"
        echo "tails-open-s03-frame64-f$f-t$t --functions $f --open --saved 0x03 --frame 64 --tails $t"
    done
done
# The longer advances: one, two and four operand bytes.
for d in 100 300 70000; do
    echo "delta$d-plain-s03-frame64-f64 --functions 64 --saved 0x03 --frame 64 --delta $d"
    echo "delta$d-pointer-s01-f64 --functions 64 --pointer --saved 0x01 --delta $d"
    echo "delta$d-tails-s00-f64-t9 --functions 64 --tails 9 --delta $d"
    echo "delta$d-tails-s03-frame64-f64-t4 --functions 64 --saved 0x03 --frame 64 --tails 4 --delta $d"
done
