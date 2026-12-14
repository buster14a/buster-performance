#!/bin/bash
# #1432 (branch of #4132): sqlite3.c's default-compile user instructions at main's merges, built natively here (./build.sh --config
# Release, as 9700x.yml) and counted as c077 does. Arguments: MODE:SHA pairs (tape before #4132's 4ac7e36c0, else
# plain). Each build and each count holds the lock for itself alone.
set -u
D=~/buster-fast-bench/1432-claude-bisect
mkdir -p "$D/bins" && cd "$D"

cd pr-src
git cat-file -e 4ac7e36c0^2 || exit 1
export EXCLUSIVE_OWNER=claude-1432 EXCLUSIVE_TITLE="1432: bisect sqlite3.c's compile instructions" \
    EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743#issuecomment-7456456448
for pair in "$@"
do
    sha=${pair#*:}
    if [ ! -x "$D/bins/$sha.compiler" ]
    then
        git checkout -q --detach "$sha" || { echo "BUILD $sha checkout FAILED"; continue; }
        start=$(date +%s)
        ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > "$D/build-$sha.log" 2>&1
        status=$?
        echo "BUILD $sha exit $status $(( $(date +%s) - start ))s"
        [ $status -eq 0 ] && cp -L build/compiler "$D/bins/$sha.compiler"
    fi
    if [ -x "$D/bins/$sha.compiler" ]
    then
        ~/buster-fast-bench/exclusive.sh bash "$D/count-sqlite.sh" "$D/bins" "$pair" > "$D/count-$sha-${pair%%:*}.log" 2>&1
        echo "COUNTED $sha ${pair%%:*} exit $?: $(grep -h '^instructions:' "$D/count-$sha-${pair%%:*}.log" | head -1)"
    fi
done
echo "BRANCH DONE"
