#!/usr/bin/env bash
# Step 0: inputs copied from the first #3824 record's workspace (3824-claude-store, itself #2553's), checked by SHA-256; the
# objects come built by the base (main d1993a4b) and head (the branch) compilers in a cloud container, objects-*.sha256.
set -eu
. $(dirname $0)/common.sh
cd $W
[ -d inputs ] || cp -a $HOME/buster-fast-bench/3824-claude-store/inputs inputs
(cd inputs && sha256sum sqlite/sqlite3.c st/speedtest1.c st/speedtest1-unity.c lua/lua-5.4.8/src/lvm.c) > inputs.sha256
for t in base head; do (cd obj-$t && sha256sum -c --quiet ../objects-$t.sha256); done
