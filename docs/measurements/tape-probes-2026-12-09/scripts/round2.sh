#!/usr/bin/env bash
cd -- "$(dirname -- "$0")"
export EXCLUSIVE_OWNER=claude-tape-probes EXCLUSIVE_TITLE='tape path scaling probes' EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLntrHihLRyddv51fbsu
~/buster-fast-bench/exclusive.sh timeout -k 5 60 clang -O1 -w -o gen gen.c
./sweep.sh w2.tsv 231 400
PROBE_FLAGS="" ./sweep.sh plain2.tsv 231 400
PROBE_FLAGS="-Wall" ./sweep.sh wall2.tsv 231 400
echo done > round2.done
./units-all.sh
