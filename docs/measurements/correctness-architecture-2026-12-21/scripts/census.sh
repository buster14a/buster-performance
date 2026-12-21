#!/usr/bin/env bash
# sqlite3.c's size in the units the design prices checks in: the engine's own census (tokens, functions, mops) and the
# object's instructions, branches, calls and relocations. Usage: census.sh BUSTER_CHECKOUT CORPUS_DIR SCRATCH_DIR
# (CORPUS_DIR is tools/ci/fetch-corpus.sh's output). Counts only; no timing.
set -euo pipefail
repo=$1 corpus=$2 scratch=$3
mkdir -p "$scratch"
(cd "$repo" && clang -O2 -march=native -fno-strict-aliasing -Isrc tools/wavefront/wf_driver.c -o "$scratch/buster-wf" -lm)
"$scratch/buster-wf" --census -c "$corpus/sqlite/sqlite3.c" -o "$scratch/sqlite3.o"
size -A "$scratch/sqlite3.o"
objdump -d --no-show-raw-insn "$scratch/sqlite3.o" | grep -E '^\s+[0-9a-f]+:\s' | awk '
    { n += 1 } $2 ~ /^j/ { b += 1 } $2 == "call" { c += 1 } $2 == "ret" { r += 1 }
    END { printf "instructions %d\nbranches %d\ncalls %d\nrets %d\n", n, b, c, r }'
readelf -r "$scratch/sqlite3.o" | awk '/R_X86/ { t[$3] += 1; n += 1 } END { for (k in t) print k, t[k]; print "relocations", n }' | sort
