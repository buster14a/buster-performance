#!/bin/bash
# tiny.sh OUT TURNS NAME...: a one-function unit with no include, a process each as a build runs it, 1,000 times in a
# loop by the harness of each NAME on CPU 2; the loop's user and kernel cycles, instructions and page faults by
# perf stat, each loop a hold of the lock. results/OUT-tiny-NAME-TURN.txt.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
out=$1; turns=$2; shift 2
printf 'int add(int a, int b)\n{\n    return a + b;\n}\n' > "$W/results/$out-tiny.c"
cat > "$W/results/$out-tiny-loop.sh" <<LOOP
#!/bin/bash
# \$1: the harness.
export FEATURES=$W/features.txt
for i in \$(seq 1 1000); do
  "\$1" --predefines $C/provenance/gnu17-pinned-predefines.txt "$W/results/$out-tiny.c" -o /dev/shm/3703-front-tiny.o > /dev/null 2>&1
done
rm -f /dev/shm/3703-front-tiny.o
LOOP
chmod +x "$W/results/$out-tiny-loop.sh"
for turn in $(seq 1 "$turns"); do
  for name in "$@"; do
    "$W/lock.sh" "a one-function unit, $name" perf stat -x, -e cycles:u,instructions:u,cycles:k,page-faults,task-clock -o "$W/results/$out-tiny-$name-$turn.txt" taskset -c 2 "$W/results/$out-tiny-loop.sh" "$W/bin/direct-$name" > "$W/results/$out-tiny-$name-$turn.log" 2>&1
  done
done
touch "$W/results/$out-tiny.done"
