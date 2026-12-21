#!/usr/bin/env bash
# pages.sh CORPUS: the census driver's table map and present pages, huge pages off and as mapped. One lock hold.
set -euo pipefail
DIR=~/buster-fast-bench/m0-census-claude
OUT=/dev/shm/m0-census; mkdir -p "$OUT" "$DIR/res"
source "$DIR/corp.sh"; args_for "$1"
cd "$DIR"
for thp in off on; do
  pre=(); [ "$thp" = off ] && pre=("$DIR/thpoff")
  rm -f "$OUT/o.o"
  env -i WF_M0_OUT="$DIR/res/$1.pages.thp-$thp.map" WF_M0_PAGES=1 "${pre[@]}" setarch -R taskset -c 2 "$DIR/cc-census" "${ARGS[@]}"
  echo "$1 thp=$thp exit $? object $(stat -c %s "$OUT/o.o") bytes $(sha256sum < "$OUT/o.o" | cut -c1-16)"
done
rm -f "$OUT/o.o"
env -i setarch -R taskset -c 2 "$DIR/cc-stock" "${ARGS[@]}"; echo "$1 stock object $(sha256sum < "$OUT/o.o" | cut -c1-16)"
rm -rf "$OUT"
