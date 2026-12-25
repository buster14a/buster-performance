#!/bin/bash
# faults.sh NAME...: each fault in a copy of the tree at HEAD, built at -O1, against the suites that should notice it
S=/tmp/claude-0/s/828884553907/scratchpad; . $S/env.sh
R=/home/user/main-wt
for n in "$@"; do
  T=$S/fault/$n; rm -rf $T; mkdir -p $T; git -C $R archive HEAD | tar -x -C $T
  python3 $S/faults.py $n $T || { echo "$n: NOT PLANTED"; continue; }
  mapfile -d '' -t host < <(BUSTER_HOST_ARCH=vector $R/build.sh print-host-flags)
  mkdir $T/out
  for d in buster-wf:wf_driver.c buster-wf-cc:wf_cc.c buster-wf-opt:wf_opt_cc.c; do
    c=$(sed -n "s/^${d%%:*} compile //p" $T/tools/wavefront/drivers.flags); l=$(sed -n "s/^${d%%:*} link //p" $T/tools/wavefront/drivers.flags)
    clang "${host[@]}" $c -O1 -Wno-everything -I$T/src $T/tools/wavefront/${d##*:} -o $T/out/${d%%:*} $l > $T/out/build.log 2>&1 &
  done; wait
  [ -x $T/out/buster-wf ] && [ -x $T/out/buster-wf-cc ] && [ -x $T/out/buster-wf-opt ] || { echo "$n: BUILD FAILED"; head -5 $T/out/build.log; continue; }
  cd $T; o=
  r=ok; timeout 200 $S/wf_gates --fixture preamble $T/out/buster-wf-cc $(command -v clang) $T/out/buster-wf > $T/out/preamble.log 2>&1 || r="FAILS($(grep -o 'preamble [a-z]*: [1-9][0-9]* failures' $T/out/preamble.log | awk '{printf "%s ",$2}'))"; o="$o preamble:$r"
  r=ok; timeout 200 $T/out/buster-wf --test > $T/out/test.log 2>&1 || r=FAILS; o="$o test:$r"
  for v in types members deep_pointers stream_self; do for q in cc "opt -O2"; do set -- $q; r=ok
    if $T/out/buster-wf-$1 ${2:-} -w -c tests/wavefront/values/$v.c -o $T/out/t1.o 2>$T/out/t.err && $T/out/buster-wf-$1 ${2:-} -w -c tests/wavefront/values/${v}_main.c -o $T/out/t2.o 2>>$T/out/t.err && clang $T/out/t1.o $T/out/t2.o -o $T/out/t.exe -lm 2>>$T/out/t.err && $T/out/t.exe > $T/out/t.txt 2>&1; then clang -w -O0 tests/wavefront/values/$v.c tests/wavefront/values/${v}_main.c -o $T/out/r.exe -lm; $T/out/r.exe | cmp -s - $T/out/t.txt || r=FAILS; else r=FAILS; fi; o="$o $v-$1:$r"; done; done
  r=ok; timeout 200 $S/wf_gates --fixture names $T/out/buster-wf-cc $(command -v clang) $T/out/buster-wf-opt > $T/out/names.log 2>&1 || r=FAILS; o="$o names:$r"
  r=ok; timeout 200 $S/wf_gates --fixture errors $T/out/buster-wf-cc $(command -v clang) $T/out/buster-wf-opt > $T/out/errors.log 2>&1 || r=FAILS; o="$o errors:$r"
  case "$o" in *FAILS*) k=caught;; *) k=MISSED;; esac
  echo "$n: $k |$o"
  cd $S; rm -rf $T/src $T/docs
done
