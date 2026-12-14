#!/bin/bash
# batch.sh OUT TURNS TREE VARIANT=FLAGS...: builds each variant of tree-TREE (its harness with the extra flags, under
# the lock), then the stage counters of base and of each variant, TURNS times (stage.sh: a run a hold).
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
out=$1; turns=$2; tree=$3; shift 3
names=(base)
for spec in "$@"; do
  variant=${spec%%=*}; flags=${spec#*=}
  [ "$flags" = "$spec" ] && flags=
  EXTRA_FLAGS="$flags" ./lock.sh "build $variant" ./mk.sh "$variant" "tree-$tree" > "results/$out-build-$variant.log" 2>&1
  names+=("$variant")
done
./stage.sh "$out" "$turns" "${names[@]}"
