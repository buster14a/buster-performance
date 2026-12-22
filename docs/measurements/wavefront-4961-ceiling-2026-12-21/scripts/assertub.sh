#!/usr/bin/env bash
# benchpress side: how much sqlite3.c's assert() expansions cost: as they are, (void)0 without the outer parentheses, nothing.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; . scripts/corp.sh; b="${1:-skip}"
mkdir -p "$T/as"; S="$CORP/sqlite/sqlite3.c"
sed 's|^#include <assert.h>$|#define assert(X)|' "$S" > "$T/as/none.c"
sed 's|^#include <assert.h>$|#define assert(X) (void)0|' "$S" > "$T/as/void0.c"
sed 's|^#include <assert.h>$|#define assert(X) ((void)0)|' "$S" > "$T/as/pvoid0.c"
sed 's|^#include <assert.h>$|#define assert(X) 0|' "$S" > "$T/as/zero.c"
cmp "$S" "$T/as/none.c" | head -1
args_for sqlite "$T/as/x.o"; n=${#ARGS[@]}; fl=("${ARGS[@]:0:$((n-3))}")
for f in "$S" "$T/as/pvoid0.c" "$T/as/void0.c" "$T/as/zero.c" "$T/as/none.c"; do
  for r in 1 2; do echo "$(basename $f) $(taskset -c 2 "$D/bin-$b/buster-wf" --perf-stages 7 "$f" "$T/as/x.o" "${fl[@]}" 2>&1 | awk '/^Pass 2/{exit} /^(LEX|INTERN|PP|STRUCT|FUNC_BODY|ENCODE|SUM_STAGES)/{printf "%s %.2f/%.2f/%.0f  ", $1, $2, $3, $6} /toks=/{match($0,/toks=[0-9]+/); printf "%s ", substr($0,RSTART,RLENGTH)}')  $(stat -c %s "$T/as/x.o")"; done
done
rm -rf "$T/as"
