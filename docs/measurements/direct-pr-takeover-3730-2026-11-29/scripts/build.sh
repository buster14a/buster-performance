#!/bin/bash
# build.sh NAME...: the harness of each tree-NAME, each build a hold of the lock, all waiting at once.
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
mkdir -p results
for name in "$@"; do
  ./lock.sh "build the harness, $name" ./mk.sh $name $W/tree-$name > results/build-$name.log 2>&1 &
done
wait
for name in "$@"; do ls -la bin/direct-$name 2>&1 | tail -1; done
