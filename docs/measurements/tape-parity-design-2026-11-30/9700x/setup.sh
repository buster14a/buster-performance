#!/bin/bash
# Setup for the tape-parity design's measurements: the corpus and a Release build of main, each under the lock.
set -u
D=~/buster-fast-bench/tape-parity-claude-fnhlkd
cd $D/buster
export EXCLUSIVE_OWNER=tape-parity-claude-fnhlkd
export EXCLUSIVE_TITLE="Design: tape as the only path (parity issue), measurements"
export EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLnuo8jpVv5NVWnxAG8W
if [ ! -f $D/corpus/sqlite/sqlite3.c ]; then
    BUSTER_CI_CACHE=~/.cache/buster/ci bash tools/ci/fetch-corpus.sh $D/corpus || echo "corpus failed"
fi
sha256sum $D/corpus/sqlite/sqlite3.c
~/buster-fast-bench/exclusive.sh ./build.sh --config Release
echo "build exit $?"
git rev-parse HEAD
ls -la build/compiler
echo setup-done
