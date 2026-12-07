#!/bin/bash
# shiftchain.sh NAME...: each tree-NAME's Release build linked again at four placements of main.c's code
# (./build.sh shifts), kept as compiler-NAMEsSHIFT. One hold of the lock a tree. Writes shift-NAME.status.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='whole-archive reader' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
for name in "$@"; do
    rm -rf shifts-$name
    (cd tree-$name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1200 ./build.sh shifts --config Release ../shifts-$name import_benchmark.c 64 448 1024 2560) > shift-$name.log 2>&1
    status=$?
    if [ $status -eq 0 ]; then
        for s in 64 448 1024 2560; do cp shifts-$name/compiler-$s compiler-${name}s$s; done
        sha256sum compiler-${name}s* > shift-$name.sha256
        echo ok > shift-$name.status
    else
        echo "failure $status" > shift-$name.status
    fi
done
echo done > shiftchain2.status
