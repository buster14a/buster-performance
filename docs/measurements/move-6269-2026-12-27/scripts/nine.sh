#!/bin/bash
# nine.sh build|send PART...: the comparisons of mod2-soon and wip/mod2 for the 9700X. PART is sweep (buster-cc, eight corpora), times, or linker
S=/tmp/claude-0/s/807251852245/scratchpad; export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH; cd /home/user/wt-mod2 || exit 1
step=$1; shift; B=$(git rev-parse mod2-soon); H=$(git rev-parse wip/mod2); D=$S/nine; mkdir -p $D
export BUSTER_SWEEP_BASE=$B BUSTER_TIMES_BASE=$B BUSTER_LINKER_BASE=$B BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk BUSTER_HOST_ARCH=znver5
L=https://github.com/buster14a/buster/pull/6543; T="Move of files and names: no slower? One job at a time (#6269)"
[ $step = build ] && clang -O2 -Wall -Wextra -Werror -Isrc src/buster/tools/dev/bench.c -o build/wf_bench -lm
for p in "$@"; do case $step-$p in
  build-sweep) rm -rf $D/sweep; build/wf_bench --sweep build $D/sweep /home/user/wf-inputs $H > $D/sweep.log 2>&1; echo "$(date -u +%T) sweep built: $? $(tail -1 $D/sweep.log | cut -c1-150)";;
  build-times) rm -rf $D/times; build/wf_bench --build-times build $D/times $H > $D/times.log 2>&1; echo "$(date -u +%T) times exported: $? $(tail -1 $D/times.log | cut -c1-150)";;
  build-linker) rm -rf $D/linker; build/wf_bench --linker build $D/linker /home/user/wf-inputs $H > $D/linker.log 2>&1; echo "$(date -u +%T) linker built: $? $(tail -1 $D/linker.log | cut -c1-150)";;
  send-*) o=--$p; [ $p = times ] && o=--build-times; PATH=$S/mod2/shim:$PATH build/wf_bench $o send $D/$p claude-6269 "$T" $L 2>&1 | tail -2;;
esac; done
