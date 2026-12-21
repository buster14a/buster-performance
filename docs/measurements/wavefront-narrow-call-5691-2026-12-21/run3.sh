#!/usr/bin/env bash
# Fetch head d4945f9, build it under the lock, run the gates (one grant per gate), then the paired benchmarks.
W=/home/david/buster-fast-bench/5669-claude
cd $W/buster && git fetch -q https://github.com/buster14a/buster claude/awesome-cerf-3gigyo-5669 && git -C $W/head checkout -q --detach d4945f93db21a7b1a64b9099ecb79ccfbe9aae43 && git -C $W/head log -1 --format='head %H'
$W/lock.sh timeout -k 5 600 bash $W/build.sh head 0 16 32 48 1040 || { echo BUILD-FAILED; exit 1; }
echo BUILD-DONE
sh $W/gates.sh head || { echo GATES-FAILED; exit 1; }
bash $W/pair.sh $W/pair3
