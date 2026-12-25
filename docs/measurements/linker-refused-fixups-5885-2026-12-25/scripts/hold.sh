#!/bin/bash
# hold.sh SEED SECONDS OUT: the five arms' counters on hello_pie, one lane
set -eu
here=$HOME/buster-fast-bench
new=$here/claude-5885-linker-d243f0d1b117408e; old=$here/claude-5885-linker-966ead1d8228b183
cd $here/linker-inputs/f5cf1c344517031c
b=(); for d in $new/base $new/head $new/base $old/base $old/head; do for p in 0 1 2 3; do b+=($d/p$p/buster-ld); done; done
$here/claude-5885-hpc/hpc hello_pie.line "$2" "$1" "${b[@]}" > $here/claude-5885-hpc/$3
