#!/usr/bin/env bash
# objs.sh: objects of sqlite3.c, raddbg_main.c, Lua's 33 and musl's 1,336 units, base against head at p0, byte for byte.
set -uo pipefail
DIR=~/buster-fast-bench/5331-claude
T=/dev/shm/wf5317o_claude
rm -rf "$T"; trap 'rm -rf "$T"' EXIT
for arm in base new; do
  OUT="$T/$arm"; mkdir -p "$OUT"
  source "$DIR/scripts/corp.sh"
  for c in sqlite raddbg lua musl; do
    args_for "$c"; ( cd "$RUNDIR" && "$DIR/bin_$arm/buster-wf-cc-p0" "${ARGS[@]}" ) || echo "$arm $c exit $?"
    [ "$c" = sqlite ] && mv "$OUT/o.o" "$OUT/sqlite.o"
    [ "$c" = raddbg ] && mv "$OUT/o.o" "$OUT/raddbg.o"
  done
done
n=0; d=0
while read -r f; do n=$((n+1)); cmp -s "$T/base/$f" "$T/new/$f" || { d=$((d+1)); echo "differs: $f"; }; done < <(cd "$T/base" && find . -name '*.o' | sort)
echo "objects compared $n, differ $d"
