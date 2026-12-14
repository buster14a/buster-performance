#!/usr/bin/env bash
# sqlite3.c's tape instructions as CI's gate counts them, with fast9 (#3980) and r26pr (round 26): each count
# holds the lock alone.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
for t in fast9 r26pr; do
    echo "== $t"
    ( cd $t && echo "\$ taskset -c 2 ./build/compiler measure-compile --runs 3 --instructions-baseline tools/ci/compile-instructions-tape.txt -- --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE \"-I\$sqlite\" \"\$sqlite/sqlite3.c\""; ~/buster-fast-bench/exclusive.sh taskset -c 2 ./build/compiler measure-compile --runs 3 --instructions-baseline tools/ci/compile-instructions-tape.txt -- \
        --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c"; echo "status $?" )
done
echo done
} > count-r26pr.log 2>&1
