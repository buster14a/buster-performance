#!/usr/bin/env bash
# sqlite3.c's tape instructions as CI's gate counts them, for the pull request's tree (pr6) and main (main8) at 1c43124ad.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo fetch -q origin main
for t in main8 pr6; do git -C repo worktree add --detach ../$t 1c43124ad >/dev/null 2>&1; done
git -C pr6 -c user.name=x -c user.email=x@y am -q ../pr6-series/*.patch && git -C pr6 log --oneline -4
./bp-build.sh main8; tail -1 build-main8.log
./bp-build.sh pr6; tail -1 build-pr6.log
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
for t in main8 pr6; do
    echo "== $t"
    ( cd $t && ~/buster-fast-bench/exclusive.sh taskset -c 2 ./build/compiler measure-compile --runs 3 --instructions-baseline tools/ci/compile-instructions-tape.txt -- \
        --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c"; echo "status $?" )
done
echo done
} > measure-count.log 2>&1
