#!/usr/bin/env bash
# count.sh: the census driver's counts on both units, and its objects against the stock driver's. One lock hold.
set -euo pipefail
DIR=~/buster-fast-bench/5704-claude
OUT=/dev/shm/5704-claude; mkdir -p "$OUT" "$DIR/res"
source "$DIR/corp.sh"
for c in sqlite raddbg; do
  args_for "$c"
  env -i setarch -R taskset -c 2 "$DIR/cc-count" "${ARGS[@]}" 2> "$DIR/res/$c.count.txt"; echo "$c count exit $?"
  sha256sum < "$OUT/o.o" | cut -c1-16 > "$OUT/h1"; stat -c %s "$OUT/o.o" >> "$OUT/h1"
  env -i setarch -R taskset -c 2 "$DIR/cc-stock" "${ARGS[@]}"; echo "$c stock exit $?"
  sha256sum < "$OUT/o.o" | cut -c1-16 > "$OUT/h2"; stat -c %s "$OUT/o.o" >> "$OUT/h2"
  cmp "$OUT/h1" "$OUT/h2" && echo "$c objects identical: $(tr '\n' ' ' < "$OUT/h1")" | tee -a "$DIR/res/$c.count.txt"
  cat "$DIR/res/$c.count.txt"
done
rm -rf "$OUT"
