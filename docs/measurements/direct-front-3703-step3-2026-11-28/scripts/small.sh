#!/bin/bash
# small.sh OUT TURNS NAME...: small units, a process a unit as a build runs them, by the harness of each NAME on CPU 2;
# a loop's user cycles and instructions by perf stat, each loop a hold of the lock. Two sets: every unit of the frozen
# musl (1,355 files), and Lua 5.4.8's 35 units ten times over (./lua, from tools/ci/hosted-offline.sh lua).
# results/OUT-small-SET-NAME-TURN.txt.
W=$(cd "$(dirname "$0")" && pwd)
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
out=$1; turns=$2; shift 2
musl=$C/libc/musl
ls "$musl"/src/*/*.c "$musl"/src/*/x86_64/*.c > "$W/results/$out-small-musl.list"
for round in 1 2 3 4 5 6 7 8 9 10; do ls "$W"/lua/src/*.c; done > "$W/results/$out-small-lua.list"
cat > "$W/results/$out-small-loop.sh" <<LOOP
#!/bin/bash
# \$1: the harness; \$2: musl or lua.
export FEATURES=$W/features.txt
if [ "\$2" = musl ]; then
  options=(-D_XOPEN_SOURCE=700 -I$musl/arch/x86_64 -I$musl/arch/generic -I$C/musl-generated/obj/src/internal -I$musl/src/include -I$musl/src/internal -I$C/musl-generated/obj/include -I$musl/include)
else
  options=(-DLUA_COMPAT_5_3 -DLUA_USE_LINUX -I$W/lua/src -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include)
fi
while read -r unit; do
  "\$1" --predefines $C/provenance/gnu17-pinned-predefines.txt "\${options[@]}" "\$unit" -o /dev/shm/3703-front-small.o > /dev/null 2>&1
done < "$W/results/$out-small-\$2.list"
rm -f /dev/shm/3703-front-small.o
LOOP
chmod +x "$W/results/$out-small-loop.sh"
for turn in $(seq 1 "$turns"); do
  for set in musl lua; do
    for name in "$@"; do
      "$W/lock.sh" "small units ($set), $name" perf stat -x, -e cycles:u,instructions:u,cycles:k,page-faults,task-clock -o "$W/results/$out-small-$set-$name-$turn.txt" taskset -c 2 "$W/results/$out-small-loop.sh" "$W/bin/direct-$name" "$set" > "$W/results/$out-small-$set-$name-$turn.log" 2>&1
    done
  done
done
touch "$W/results/$out-small.done"
