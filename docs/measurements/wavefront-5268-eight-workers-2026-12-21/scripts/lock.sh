#!/bin/bash
# usage: lock.sh COMMAND... ; runs COMMAND under the 9700X lock, held for that one run
export EXCLUSIVE_OWNER="claude-scaling8" EXCLUSIVE_TITLE="Eight simultaneous sqlite3.c compiles: what limits 7.5x (wavefront, #5268)" EXCLUSIVE_LINK="https://claude.ai/code/session_01TiDLnuH1FvggNY37pKdvbA"
exec ~/buster-fast-bench/exclusive.sh "$@"
