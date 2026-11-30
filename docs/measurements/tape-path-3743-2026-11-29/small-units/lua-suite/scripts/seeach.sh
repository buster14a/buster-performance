#!/bin/bash
# seeach.sh BINARY REFERENCE-OUTPUT: each of the generated functions in a process of its own, compared with the
# reference's lines for it; prints the functions that differ (or crash) by context and by body.
bin=$1; ref=$2
n=$(grep -c '^static long f[0-9]' "$(dirname "$0")/se.c")
bad=0; : > "$bin.bad"
for ((f = 1; f <= n; f += 1)); do
  got=$("$bin" "$f" 2>/dev/null); want=$(grep "^$f (" "$ref")
  if [ "$got" != "$want" ]; then bad=$((bad + 1)); echo "$want" | head -1 | sed -E 's/^[0-9]+ \(([^)]*)\).*/\1/' >> "$bin.bad"; fi
done
echo "$bin: $bad of $n functions differ from the reference"
echo "by context:"; cut -d, -f1 "$bin.bad" | sort | uniq -c | sort -rn | awk '{printf "  %s %s\n", $1, $2}' | tr '\n' ';'; echo
echo "by body:"; cut -d, -f2 "$bin.bad" | sort | uniq -c | sort -rn | awk '{printf "  %s %s\n", $1, $2}' | tr '\n' ';'; echo
