#!/bin/bash
# More rounds, fixed before they ran, for the two rows whose upper bound was over 1%: pooled with what is there.
D=$HOME/buster-fast-bench/5843-claude; cd $D
export EXCLUSIVE_OWNER=claude-5843 EXCLUSIVE_TITLE="buster-ld --incremental's slack (#5843)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5843
hold() { ~/buster-fast-bench/exclusive.sh timeout -k 5 118 "$@" || echo "FAILED $*"; }
hold scripts/hold.sh ab 3 pad_synth_g.mt:300
hold scripts/hold.sh ab 4 pad_synth_g.mt:220 pad_sqlite_g.mt:1000
hold scripts/hold.sh ab 5 pad_synth_g.mt:300
echo QUEUE4 DONE
