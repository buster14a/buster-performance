#!/usr/bin/env bash
# Runs test-raddebugger COUNT times with COMPILER while four busy loops load the CPUs; prints each run's verdict.
# usage: loaded-runs.sh COMPILER TREE DIRECTORY COUNT
set -u
compiler=${1:?} tree=${2:?} directory=${3:?} count=${4:?}
spin()
{
    while :; do :; done
}
pids=()
for k in 1 2 3 4; do
    spin &
    pids+=("$!")
done
for i in $(seq 1 "$count"); do
    "$compiler" test-raddebugger --clang clang --tree "$tree" --directory "$directory" > "$directory/loaded-$i.txt" 2>&1
    printf 'run %s: exit %s, %s DIFFERS, %s agree\n' "$i" "$?" "$(grep -c DIFFERS "$directory/loaded-$i.txt")" "$(grep -c "outputs are clang" "$directory/loaded-$i.txt")"
    grep -A1 DIFFERS "$directory/loaded-$i.txt" | cut -c1-220
done
kill "${pids[@]}"
wait 2> /dev/null
