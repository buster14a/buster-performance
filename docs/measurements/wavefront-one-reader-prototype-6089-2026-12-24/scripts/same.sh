#!/bin/bash
# same.sh NAME NEW BASE: objects of SQLite, Lua, musl and the RAD Debugger from two buster-wf-opt, at -O2, and functions with -O0's code
S=/tmp/claude-0/s/895168080754/scratchpad; R=/home/user/buster-performance/docs/measurements/wavefront-one-front-end-6089-2026-12-23/scripts; C=/home/user/buster/build/one-reader/corpus3; L=/home/user/buster/build/one-reader/lua
bash $R/corpus-same.sh $C $L $S/cs/$1 $2 $3
T=$S/rad; bash $R/rad.sh $T/raddebugger $T/clanginc $S/cs/rad-$1 $2 --opt-report | sort > $S/cs/rad-$1.tsv
[ -s $S/cs/rad-of-$(basename $(dirname $3))-$(date +%d).tsv ] || bash $R/rad.sh $T/raddebugger $T/clanginc $S/cs/rad-base $3 --opt-report | sort > $S/cs/rad-of-$(basename $(dirname $3))-$(date +%d).tsv
paste $S/cs/rad-$1.tsv $S/cs/rad-of-$(basename $(dirname $3))-$(date +%d).tsv | awk -F'\t' '{print $1,$2,$4,($4==$8?"same":"DIFFERS from " $8 " with " $6)}'
