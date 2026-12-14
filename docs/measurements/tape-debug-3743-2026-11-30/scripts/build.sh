#!/bin/bash
# build.sh TREE: on the 9700X, one hold of the lock: a Release build of the work tree TREE (base: main; head: the
# branch), its baked compiler copied to bin/TREE.
W=$(cd "$(dirname "$0")" && pwd)
cd "$W/$1" || exit 1
EXCLUSIVE_OWNER=claude-3743-debug EXCLUSIVE_TITLE="Tape path -g (#3743): build $1" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 \
  timeout -k 5 900 ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > "$W/build-$1.log" 2>&1
status=$?
mkdir -p "$W/bin"
[ $status -eq 0 ] && cp build/compiler "$W/bin/$1" && git rev-parse HEAD > "$W/bin/$1.commit"
echo "exit $status" >> "$W/build-$1.log"
