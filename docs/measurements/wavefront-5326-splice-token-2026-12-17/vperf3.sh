#!/bin/bash
D=~/buster-fast-bench/5326-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
for v in base head3 base head3 base head3; do
  if [ $v = base ]; then b=$D/bin/buster-wf-base; else b=$D/var3/wf-$v; fi
  printf "%-6s " $v; taskset -c 2 $b --perf-stages 3 $C/sqlite3.c /tmp/5326-claude-v.o -w -I$C 2>&1 | grep -E "^LEX |^PP |^INTERN |uninstr" | head -4 | tr '\n' ' '; echo
done
rm -f /tmp/5326-claude-v.o
