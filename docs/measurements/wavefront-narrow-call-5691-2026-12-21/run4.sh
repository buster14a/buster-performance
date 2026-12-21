#!/usr/bin/env bash
# main 2bca995 versus head f5f0aa3 (#5691): build both under the lock, the gates on head (one grant per gate), the
# paired benchmarks (one grant per wf_bench run), then perf counters on sqlite3.c.
W=/home/david/buster-fast-bench/5669-claude
B=2bca9952c2689999c295dd4ccce055167ddc7c65
H=f5f0aa3b2e814608c292783f2230bd4eb83d73e3
cd $W/buster && git fetch -q https://github.com/buster14a/buster main claude/awesome-cerf-3gigyo-5669 || { echo FETCH-FAILED; exit 1; }
git -C $W/base checkout -q --detach $B && git -C $W/head checkout -q --detach $H || { echo CHECKOUT-FAILED; exit 1; }
git -C $W/base log -1 --format='base %H'; git -C $W/head log -1 --format='head %H'
$W/lock.sh timeout -k 5 600 bash $W/build.sh base 0 16 32 48 1040 || { echo BUILD-BASE-FAILED; exit 1; }
$W/lock.sh timeout -k 5 600 bash $W/build.sh head 0 16 32 48 1040 || { echo BUILD-HEAD-FAILED; exit 1; }
echo BUILD-DONE
sh $W/gates.sh head || { echo GATES-FAILED; exit 1; }
bash $W/pair.sh $W/pair4
bash $W/perf.sh 0 > $W/perf4.log 2>&1; echo "perf rc=$?"
echo RUN4-DONE
