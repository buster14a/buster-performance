#!/usr/bin/env bash
# Step 0: inputs copied from the second #3824 record's workspace (3824-claude-rest, #2553's inputs), checked by SHA-256; the
# objects come built by the base (main 7edaaff1a) and head compilers in a cloud container, objects-*.sha256.
set -eu
. $(dirname $0)/common.sh
cd $W
[ -d inputs ] || cp -a $HOME/buster-fast-bench/3824-claude-rest/inputs inputs
(cd inputs && sha256sum sqlite/sqlite3.c st/speedtest1.c st/speedtest1-unity.c lua/*.lua ref/*.out lua/lua-5.4.8/src/lvm.c) > inputs.sha256
for t in base head; do (cd obj-$t && sha256sum -c --quiet ../objects-$t.sha256); done
