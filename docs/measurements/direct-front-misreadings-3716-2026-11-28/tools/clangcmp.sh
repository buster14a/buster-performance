#!/bin/bash
# clangcmp.sh FILE [tokdump options: --c23 --small --strict] : the head front's stream of FILE against its stream of
# clang -E -P's output for FILE (the macros expanded and the groups skipped by clang): the same tokens where both
# readings agree. A string's "escaped" mark is left out (clang's output has no line splice in a string). Prints one
# line: SAME, LEAVES (the head front leaves; clang's status says whether clang found an error), or DIFFERS.
D=${DEV:-/scratch/dev}
F=${FUZZ:-/scratch/fuzz}
f=$1; shift
std=gnu17; case " $* " in *" --c23 "*) std=gnu23;; esac
case " $* " in *" --strict "*) std=${std/gnu/c};; esac
t=$(mktemp -d)
cp "$f" "$t/unit.c"
(cd "$t" && clang -std=$std -E -P -w -I "$F/inc" unit.c -o e.c 2> clang.err)
cs=$?
(cd "$t" && $D/${TOK:-tokdump-head} "$@" --noplace -I "$F/inc" unit.c | sed -e 's/^\(5 str [0-9]*\) e[01]/\1/' -e 's/^6 1$/6 0/' > direct.tok; $D/${TOK:-tokdump-head} "$@" --noplace -I "$F/inc" e.c | sed -e 's/^\(5 str [0-9]*\) e[01]/\1/' -e 's/^6 1$/6 0/' > clang.tok)
hb=$(tail -n 1 "$t/direct.tok" | cut -d' ' -f4-)
if [ "$hb" != "-" ]; then echo "LEAVES ($hb); clang status $cs"
elif cmp -s "$t/direct.tok" "$t/clang.tok"; then echo "SAME; clang status $cs"
else echo "DIFFERS; clang status $cs: $(tail -n 1 "$t/direct.tok") | $(tail -n 1 "$t/clang.tok") | $(diff "$t/direct.tok" "$t/clang.tok" | head -${SHOW:-3} | tr '\n' ' ' | cut -c1-200)"
fi
rm -f "$t/unit.c" "$t/e.c" "$t/clang.err" "$t/direct.tok" "$t/clang.tok"; rmdir "$t"
