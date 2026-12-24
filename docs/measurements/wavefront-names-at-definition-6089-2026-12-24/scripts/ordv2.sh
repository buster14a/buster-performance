#!/bin/bash
# ordv2.sh FILE CC MAINOPT OPT: for each line of FILE, with \n for a newline: the words of the three, and of the last two with --opt-strict
d=$(mktemp -d -p /tmp/claude-0/s/895168080754/scratchpad/t); n=0; w() { grep -v "takes -O0" | sed 's/^.*failed ([^)]*): //' | cut -c1-80 | head -1; }
while IFS= read -r u; do n=$((n+1)); printf '%b\n' "$u" > $d/u.c; q() { x=$("$@" -w -c $d/u.c -o $d/u.o 2>&1 | w); echo "${x:-ok}"; }
  a=$(q $2); m=$(q $3 -O2); o=$(q $4 -O2); ms=$(q $3 -O2 --opt-strict); os=$(q $4 -O2 --opt-strict); f=""; [ "$m" = "$o" ] || f="$f WORDS"; [ "$ms" = "$os" ] || f="$f STRICT"; [ "$a" = "$o" ] || f="$f cc"
  r=$($4 -O2 --opt-report -w -c $d/u.c -o $d/u.o 2>&1 | grep "takes -O0" | sed "s/^.*wf-opt: '\([^']*\)' takes -O0's code: /\1: /" | cut -c1-60 | tr '\n' ';')
  echo "$n:$f | cc: $a | main: $m | opt: $o | main strict: $ms | strict: $os | -O0: $r"; [ -z "$V" ] || echo "     $(echo "$u" | sed 's/^#define AI[^\\]*\\n//')"; done < $1; rm -r $d
