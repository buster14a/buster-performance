# Shared settings of the tape-parity design's measurements (2026-11-30).
D=$HOME/buster-fast-bench/tape-parity-claude-fnhlkd
T=/tmp/tape-parity-claude-fnhlkd
B=$D/buster/build/compiler
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE=$CORPUS/sqlite
INPUTS=$HOME/buster-fast-bench/compare-claude-hlhm2c/inputs
RUNLIST=$HOME/buster-fast-bench/compare-claude-hlhm2c/runlist
SQFLAGS="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE"
export EXCLUSIVE_OWNER=tape-parity-claude-fnhlkd
export EXCLUSIVE_TITLE="Design: tape as the only path (parity issue), measurements"
export EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLnuo8jpVv5NVWnxAG8W
LOCK=$HOME/buster-fast-bench/exclusive.sh
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
