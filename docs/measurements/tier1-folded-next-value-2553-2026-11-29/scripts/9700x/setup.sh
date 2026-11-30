#!/usr/bin/env bash
# Step 0: inputs copied from #2553's earlier record (checked by SHA-256), and clean clones of buster: base is main at
# BASE, head the same commit with the change's source patch (head.patch).
set -eu
. $(dirname $0)/common.sh
BASE=c1a22346
mkdir -p $W && cd $W
[ -d inputs ] || cp -a $HOME/buster-fast-bench/2553-claude-slots/inputs inputs
cp -n /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.h inputs/sqlite/
(cd inputs && sha256sum sqlite/sqlite3.c sqlite/sqlite3.h st/speedtest1.c st/speedtest1-unity.c) > inputs.sha256
for t in base head; do
    rm -rf $t
    git clone -q https://github.com/buster14a/buster.git $t
    git -C $t checkout -q $BASE
done
git -C head apply $W/head.patch
echo "base $(git -C base rev-parse HEAD) head $(git -C head rev-parse HEAD) + head.patch $(sha256sum $W/head.patch | cut -d' ' -f1)" > revisions.txt
git -C head status --short >> revisions.txt
