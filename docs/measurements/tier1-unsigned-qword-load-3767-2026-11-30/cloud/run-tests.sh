#!/bin/bash
# Runs a list of test commands with one compiler, one log each, and prints each one's exit and last line.
compiler=$1
shift
out=$1
shift
mkdir -p "$out"
for t in "$@"; do
    name=$(echo "$t" | tr ' /' '__')
    start=$EPOCHREALTIME
    $compiler $t > "$out/$name.log" 2>&1
    status=$?
    end=$EPOCHREALTIME
    printf '%-45s exit %d  %6.1fs  %s\n' "$t" $status $(echo "$end - $start" | bc) "$(tail -1 "$out/$name.log" | cut -c1-120)"
done
