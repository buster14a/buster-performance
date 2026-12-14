#!/usr/bin/env bash
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cd ~/buster-fast-bench/3743-claude-rad
for side in main scaf; do
  for mode in "--tape" ""; do
    tag=${mode:+tape}; tag=${tag:-direct}
    $side/build/compiler $mode -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o /dev/shm/3743-claude-rad-sq-$side-$tag.o || echo "$side $tag failed"
  done
done
sha256sum /dev/shm/3743-claude-rad-sq-*.o
readelf -p .comment /dev/shm/3743-claude-rad-sq-main-tape.o | grep -o "buster.*"
rm -f /dev/shm/3743-claude-rad-sq-*.o
