#!/usr/bin/env bash
# RAD's objects by the last revision that compiled the units (40feac918) and by the fix: hashes, and the functions that
# differ. Usage: bp-objects.sh OLD_COMPILER HEAD_COMPILER OUTDIR   (under exclusive.sh)
set -uo pipefail
old=$(realpath -- "$1")
head=$(realpath -- "$2")
out=$(realpath -m -- "$3")
here=$(cd -- "$(dirname -- "$0")" && pwd)
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
mkdir -p "$out"
source "$kit/options.sh"
cd "$kit/raddebugger/build"
: > "$out/objects.txt"
for unit in "${rad_units[@]}"; do
    name=$(basename "$unit")
    # The two compiles of a unit follow each other at once: radlink has __TIME__, every unit __DATE__.
    "$old" "${rad_flags[@]}" "../src/$unit.c" -o "/dev/shm/3743-claude-rad-old-$name.o" > "$out/old-$name.log" 2>&1
    "$head" "${rad_flags[@]}" "../src/$unit.c" -o "/dev/shm/3743-claude-rad-new-$name.o" > "$out/new-$name.log" 2>&1
    {
        echo "== $name"
        sha256sum "/dev/shm/3743-claude-rad-old-$name.o" "/dev/shm/3743-claude-rad-new-$name.o" | sed 's|/dev/shm/3743-claude-rad-||'
        python3 "$here/fndiff.py" "/dev/shm/3743-claude-rad-old-$name.o" "/dev/shm/3743-claude-rad-new-$name.o" 60
    } >> "$out/objects.txt" 2>&1
    rm -f "/dev/shm/3743-claude-rad-old-$name.o" "/dev/shm/3743-claude-rad-new-$name.o"
done
cat "$out/objects.txt"
