#!/bin/bash
# The lists abrun reads (a directory, then the compiler's arguments, tab-separated): each corpus's units with -S, the
# tape path's way (A, the default) and the full pipeline's (B, --no-tape), and -c the tape path's way (C), from the
# comparison's -c lists.
set -e
D=$(cd "$(dirname "$0")" && pwd)
L=$HOME/buster-fast-bench/compare-claude-hlhm2c/lists
mkdir -p "$D/lists" "$D/work/sqlite" "$D/work/lua" "$D/work/musl" "$D/work/empty"
for corpus in sqlite lua musl; do
  awk -v dir="$D/work/$corpus" '{
      out = dir; skip = 0
      for (i = 2; i <= NF; i += 1) {
        if ($i == "--tape") continue
        if ($i == "-c") { out = out "\t-S"; continue }
        if ($i == "-o") { sub(/\.o$/, ".s", $(i + 1)); }
        out = out "\t" $i
      }
      print out
    }' "$L/$corpus.buster-tape" > "$D/lists/$corpus.A"
  sed 's/\t/\t--no-tape\t/' "$D/lists/$corpus.A" > "$D/lists/$corpus.B"
  # -c on the tape path (C), for what -S's writer adds to the compile.
  sed 's/\t-S\t/\t-c\t/; s/\.s$/.o/' "$D/lists/$corpus.A" > "$D/lists/$corpus.C"
done
: > "$D/work/empty/empty.c"
printf '%s\t-S\t%s\t-o\tempty.s\n' "$D/work/empty" "$D/work/empty/empty.c" > "$D/lists/empty1.A"
printf '%s\t--no-tape\t-S\t%s\t-o\tempty.s\n' "$D/work/empty" "$D/work/empty/empty.c" > "$D/lists/empty1.B"
printf '%s\t-c\t%s\t-o\tempty.o\n' "$D/work/empty" "$D/work/empty/empty.c" > "$D/lists/empty1.C"
# The empty unit a hundred times a round.
for i in $(seq 100); do cat "$D/lists/empty1.A"; done > "$D/lists/empty.A"
for i in $(seq 100); do cat "$D/lists/empty1.B"; done > "$D/lists/empty.B"
for i in $(seq 100); do cat "$D/lists/empty1.C"; done > "$D/lists/empty.C"
wc -l "$D"/lists/*.A "$D"/lists/*.B "$D"/lists/*.C
head -1 "$D/lists/sqlite.A" | tr '\t' ' '
head -1 "$D/lists/musl.B" | tr '\t' ' ' | cut -c1-300
head -1 "$D/lists/lua.C" | tr '\t' ' ' 
