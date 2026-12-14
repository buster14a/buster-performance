#!/usr/bin/env bash
# Step 0: #2553's inputs, copied from that record's workspace and checked by SHA-256; each revision's objects come
# assembled in a cloud container (objects.sh: GNU as of each compiler's --tier1 -S, padded by pad.py), objects-*.sha256.
set -eu
. $(dirname $0)/common.sh
cd $W
[ -d inputs ] || cp -a $HOME/buster-fast-bench/2553-claude-close/inputs inputs
(cd inputs && sha256sum lua/*.lua ref/*.out lua/lua-5.4.8/src/*.c st/*.c sqlite/sqlite3.c) > inputs.sha256
for t in $REVS; do (cd obj-$t && sha256sum -c --quiet ../objects-$t.sha256); done
