#!/bin/bash
D=$HOME/buster-fast-bench/4376-claude
export BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=vector BUSTER_DEBUG_INFO=0 LC_ALL=C
for t in main after; do
  cd $D/$t || exit 1
  ./build.sh print-compile-flags --config Release > $D/flags-$t.nul || exit 1
  mapfile -d '' -t flags < $D/flags-$t.nul
  clang "${flags[@]}" --analyze -Xanalyzer -analyzer-output=text -Xclang -analyzer-werror -ferror-limit=0 -fno-color-diagnostics src/buster/compiler/c_tape_front.c > $D/analyze-$t.log 2>&1
  echo $t $? >> $D/analyze-rc.txt
done
