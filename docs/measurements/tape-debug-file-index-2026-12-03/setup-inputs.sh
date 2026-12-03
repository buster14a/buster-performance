#!/usr/bin/env bash
set -euo pipefail
out=${1:?destination}; src=${2:?generated SQLite build}; corpus=${3:?frozen corpus}
root=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$out"; cd "$out"
cp "$src/sqlite3.c" sqlite-marked.c
cp "$corpus/sqlite/sqlite3.c" sqlite-unmarked.c
cp -R "$src/tsrc" .
cp "$src/parse.c" lemon.c
ln -sfn "$corpus" corpus
for n in 2 256 4096 16384; do python3 "$root/generate.py" "$n" "map-$n.c" "map-$n.tsv"; done
