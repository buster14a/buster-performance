#!/bin/bash
cd /home/user/buster; S=/tmp/claude-0/s/898559805498/scratchpad
t(){ local s=$(date +%s.%N); "$@" >/dev/null 2>&1; echo "$? $(echo "$(date +%s.%N) - $s" | bc)"; }
for c in test-baked-tables test-branch-sizing test-x86-encoder test-x86-semantics test-refinement test-lexer; do
  a=(); [ $c = test-refinement ] && a=(src)
  echo "$c base: $(t $S/native/compiler $c "${a[@]}") vex2: $(t $S/vex2/compiler $c "${a[@]}") stage1: $(t ./build/compiler $c "${a[@]}")"
done
