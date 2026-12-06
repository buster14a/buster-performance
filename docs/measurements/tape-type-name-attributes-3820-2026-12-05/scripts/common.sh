# buster#3820: the type name's attribute check across windows (2026-12-05). W keeps scripts, trees and results.
W=$HOME/buster-fast-bench/3820-claude-ignattr
RAD=$W/raddebugger-tape-5b0d5f6
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE=$CORPUS/sqlite
O=$HOME/buster-fast-bench/compare-claude-hlhm2c
export EXCLUSIVE_OWNER=3820-claude-ignattr
export EXCLUSIVE_TITLE="buster#3820: the type name's attribute check across windows"
export EXCLUSIVE_LINK=https://claude.ai/code/session_01EgbxneWGbPwFSxGPhtsxxa
LOCK=$HOME/buster-fast-bench/exclusive.sh
SQLFLAGS="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE -I$O/inputs"
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
