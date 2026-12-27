set -euo pipefail
out=/workspace/c2-work/initial/references
mkdir -p "$out"
units=/workspace/c2-src/tests/wavefront/values
cd /workspace/c2-performance/docs/measurements/wavefront-c2-5715-2026-12-27
for unit in $(awk 'NR>1 && $2!="control" {print $3}' seeds.tsv | sort -u); do
  mkdir -p "$out/$unit"
  cd "$out/$unit"
  clang -std=gnu17 -O0 -Wall -Wextra -Werror -I"$units" -DBUSTER_C2_"$unit" -c /workspace/c2-performance/docs/measurements/wavefront-c2-5715-2026-12-27/observe.c -o observe.o
  gcc -std=gnu17 -O0 -w -c "$units/$unit.c" -o gcc.o > gcc.log 2>&1 || { echo "gcc rejected $unit"; head -3 gcc.log; }
  for compiler in clang wf gcc; do
      object=../../base/objects/$unit-$compiler.o
      if test "$compiler" = gcc; then object=gcc.o; fi
      if test -f "$object"; then
        rc=0
        clang -pthread observe.o "$object" -lm -o "$compiler" > "$compiler.link" 2>&1 || { echo "Link failed $unit $compiler"; head -3 "$compiler.link"; continue; }
        timeout 10s "./$compiler" > "$compiler.out" || rc=$?
        printf '%s %s %s ' "$unit" "$compiler" "$rc"
        cat "$compiler.out"
        echo "$rc" > "$compiler.rc"
      fi
  done
  cd /workspace/c2-performance/docs/measurements/wavefront-c2-5715-2026-12-27
done
