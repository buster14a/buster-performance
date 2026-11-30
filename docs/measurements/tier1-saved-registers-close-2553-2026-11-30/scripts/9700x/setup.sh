#!/usr/bin/env bash
# Step 0: inputs copied from #2553's frame record's workspace (2553-claude-frame), checked by SHA-256; the objects come built by the
# base (the issue's baseline, main c5f0efb2) and head (main 7764f117) compilers in a cloud container, objects-*.sha256.
set -eu
. $(dirname $0)/common.sh
cd $W
[ -d inputs ] || cp -a $HOME/buster-fast-bench/2553-claude-frame/inputs inputs
(cd inputs && sha256sum sqlite/sqlite3.c st/speedtest1.c st/speedtest1-unity.c lua/*.lua ref/*.out lua/lua-5.4.8/src/lvm.c) > inputs.sha256
for t in base head; do (cd obj-$t && sha256sum -c --quiet ../objects-$t.sha256); done
